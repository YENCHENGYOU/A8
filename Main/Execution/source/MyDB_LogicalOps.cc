
#ifndef LOG_OP_CC
#define LOG_OP_CC

#include "MyDB_LogicalOps.h"
#include "Aggregate.h"
#include "BlockNestedLoopJoin.h"
#include "BPlusSelection.h"
#include "MergeJoin.h"
#include "RegularSelection.h"
#include "ScanJoin.h"
#include "SortMergeJoin.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <set>
#include <sys/stat.h>

// This is where a logical plan gets executed.  A logical plan is a tree of LogicalJoin and
// LogicalTableScan objects, built by the A7 optimizer; execute () is called on the root
// (by SFWQuery :: execute, in Execute.cc) and recursively runs the tree, each op writing
// its result to a table and handing a reader-writer over that table back to its parent.
//
// Stage 1 design (heap files only):
//  * every executed op writes a temporary heap table and returns a reader-writer over it,
//    with returnedBaseTable = false; the caller kills it when done
//  * a LogicalJoin folds a direct LogicalTableScan child into itself: the scan's aliased base
//    table is the physical join input, and the scan's predicates become that side's selection
//    predicate.  A join child is executed recursively, and killed once the join has finished
//  * a join is a ScanJoin if the smaller input takes up at most half of the buffer; otherwise
//    a SortMergeJoin on the first type-compatible equality key, or, if there is no such key,
//    a BlockNestedLoopJoin
//  * one line per physical operation is written to the plan (physical.txt)
//
// Stage 2 additions (sorted tables):
//  * every executed op records the known physical order of its output with setSortAtt on the
//    output table ("none" if no order is guaranteed).  A base table is sorted on getSortAtt ()
//    only if its file type is "sorted"; heap and B+-tree tables are not sorted
//  * a join is a MergeJoin if an equality's two operands are plain attributes equal to the
//    known sort attributes of the left and right inputs (the first such equality); otherwise
//    the Stage 1 rule applies
//  * MergeJoin / SortMergeJoin outputs are sorted on the merge key (left attribute if it is in
//    the output, else the right one); ScanJoin and BlockNestedLoopJoin outputs are not sorted
//
// Stage 3 additions (B+-trees):
//  * a scan of a B+-tree whose predicates bound the index attribute (analyzeIndexRange) is run
//    as a BPlusSelection over the inclusive range, with the complete predicate; its output is not
//    sorted.  A join executes and materializes such a scan child instead of folding it
//  * a B+-tree's getSortAtt () is its index key only, never a physical order (baseOrder)

// ---------------------------------------------------------------------------------------------
// helpers
// ---------------------------------------------------------------------------------------------

namespace {

// the predicate vector as one string: && (p1, && (p2, p3)); bool[true] if empty
string conjunction (vector <ExprTreePtr> &preds) {
	if (preds.empty ())
		return "bool[true]";
	string res = preds.back ()->toString ();
	for (int i = (int) preds.size () - 2; i >= 0; i--)
		res = "&& (" + preds[i]->toString () + ", " + res + ")";
	return res;
}

// one [att] projection per attribute of the output schema, in schema order
vector <string> projectionsFor (MyDB_SchemaPtr schema) {
	vector <string> res;
	for (auto &a : schema->getAtts ())
		res.push_back ("[" + a.first + "]");
	return res;
}

bool schemaHas (MyDB_SchemaPtr schema, const string &att) {
	for (auto &a : schema->getAtts ())
		if (a.first == att)
			return true;
	return false;
}

bool fileExists (const string &path) {
	struct stat buf;
	return stat (path.c_str (), &buf) == 0;
}

// every physical temporary table name this process has handed out
set <string> &tempNamesUsed () {
	static set <string> names;
	return names;
}

// creates the temporary output table for an op.  The optimizer's outputSpec name is used
// unless it collides with a persistent table, a temporary table already handed out, or an
// existing file, in which case _exec_N (N increasing) is appended until name and path are free.
// The optimizer's output schema is used as is
MyDB_TableReaderWriterPtr makeTempOutput (ExecContext &ctx, MyDB_TablePtr outputSpec) {
	static long execSuffix = 0;
	string base = outputSpec->getName ();
	string name = base;
	auto locFor = [&ctx] (const string &n) { return ctx.tempDir + "/" + n + ".bin"; };
	while (ctx.allTableReaderWriters.count (name) > 0 || ctx.allBPlusReaderWriters.count (name) > 0 ||
		tempNamesUsed ().count (name) > 0 || fileExists (locFor (name))) {
		name = base + "_exec_" + to_string (++execSuffix);
	}
	tempNamesUsed ().insert (name);
	MyDB_TablePtr table = make_shared <MyDB_Table> (name, locFor (name), outputSpec->getSchema ());
	return make_shared <MyDB_TableReaderWriter> (table, ctx.bufferMgr);
}

// a reader-writer over the stored base table, through the scan's aliased table description
// (same name and file, aliased attribute names).  The shared base table and the catalog are
// not touched.  nullptr if the table is not in the database
MyDB_TableReaderWriterPtr openAliasedBase (ExecContext &ctx, MyDB_TablePtr inputSpec) {
	string name = inputSpec->getName ();
	if (ctx.allTableReaderWriters.count (name) == 0) {
		cout << "Execution error: table " << name << " is not in the database.\n";
		return nullptr;
	}
	MyDB_TablePtr stored = ctx.allTableReaderWriters[name]->getTable ();
	if (stored->getStorageLoc () != inputSpec->getStorageLoc ()) {
		cout << "Execution error: the aliased description of " << name << " does not match its storage.\n";
		return nullptr;
	}
	// carry over the stored table's current page information
	if (stored->lastPage () >= 0 && inputSpec->lastPage () != stored->lastPage ())
		inputSpec->setLastPage (stored->lastPage ());
	return make_shared <MyDB_TableReaderWriter> (inputSpec, ctx.bufferMgr);
}

// a sort attribute as a known order: "none" for none or empty
string normalizeOrder (const string &att) {
	return (att == "" || att == "none") ? "none" : att;
}

// the guaranteed physical order of a (possibly aliased) base table: its sort attribute if it is
// a sorted file; a heap file or a B+-tree has none
string baseOrder (MyDB_TablePtr table) {
	if (table->getFileType () != "sorted")
		return "none";
	return normalizeOrder (table->getSortAtt ());
}

// an order is kept in an output only if that exact attribute is in the output schema
string orderIfKept (const string &order, MyDB_SchemaPtr outSchema) {
	if (order != "none" && schemaHas (outSchema, order))
		return order;
	return "none";
}

string orderDesc (const string &order) {
	return order == "none" ? "not sorted" : "sorted on " + order;
}

// ---- Stage 3: B+-tree ranges ----

// the inclusive index range a scan's predicates allow on a B+-tree's index attribute.
// usable: at least one top-level conjunct bounds the index attribute; empty: the bounds contradict
struct IndexRange {
	bool usable = false;
	bool empty = false;
	string att;
	MyDB_AttValPtr low, high;
};

bool isLiteral (ExprTreePtr e) {
	ExprKind k = e->kind ();
	return k == INT_LITERAL || k == DOUBLE_LITERAL || k == STRING_LITERAL;
}

// works out the range for a scan of table (the aliased input table) with these predicates.  Only
// top-level conjuncts of the form att = c, att < c, att > c (or with c on the left, reversed),
// where att is exactly the index attribute and c is a literal of a matching kind, contribute.
// The constants are evaluated through the record computation of the same literal text the
// predicate uses.  The bounds are inclusive; the complete predicate is still applied, so strict
// comparisons stay exact
IndexRange analyzeIndexRange (MyDB_TablePtr table, vector <ExprTreePtr> &preds) {

	IndexRange r;
	if (table->getFileType () != "bplustree")
		return r;
	string att = normalizeOrder (table->getSortAtt ());
	if (att == "none" || !schemaHas (table->getSchema (), att))
		return r;
	MyDB_AttTypePtr type = table->getSchema ()->getAttByName (att).second;
	string typeName = type->toString ();
	bool isInt = typeName == "int", isDouble = typeName == "double", isString = typeName == "string";
	if (!isInt && !isDouble && !isString)
		return r;

	MyDB_RecordPtr rec = make_shared <MyDB_Record> (table->getSchema ());
	bool haveLow = false, haveHigh = false;
	double lowD = 0, highD = 0;
	string lowS, highS;

	for (auto &p : preds) {
		ExprKind k = p->kind ();
		if (k != EQ_OP && k != LT_OP && k != GT_OP)
			continue;
		ExprTreePtr lhs = p->getLHS (), rhs = p->getRHS ();
		if (lhs == nullptr || rhs == nullptr)
			continue;
		bool attLeft = lhs->isId () && lhs->getId () == att && isLiteral (rhs);
		bool attRight = rhs->isId () && rhs->getId () == att && isLiteral (lhs);
		if (!attLeft && !attRight)
			continue;
		ExprTreePtr lit = attLeft ? rhs : lhs;
		bool numericLit = lit->kind () == INT_LITERAL || lit->kind () == DOUBLE_LITERAL;
		if (isString ? lit->kind () != STRING_LITERAL : !numericLit)
			continue;

		// normalize to att OP c
		ExprKind op = k;
		if (attRight && k == LT_OP) op = GT_OP;
		else if (attRight && k == GT_OP) op = LT_OP;
		bool givesLow = (op == EQ_OP || op == GT_OP);
		bool givesHigh = (op == EQ_OP || op == LT_OP);

		MyDB_AttValPtr v = rec->compileComputation (lit->toString ()) ();
		r.usable = true;
		if (isString) {
			string c = v->toString ();
			if (givesLow && (!haveLow || c > lowS)) { lowS = c; haveLow = true; }
			if (givesHigh && (!haveHigh || c < highS)) { highS = c; haveHigh = true; }
		} else {
			double c = v->toDouble ();
			// an int key: the smallest int >= c and the largest int <= c lose no record
			double cLow = isInt ? ceil (c) : c;
			double cHigh = isInt ? floor (c) : c;
			if (givesLow && (!haveLow || cLow > lowD)) { lowD = cLow; haveLow = true; }
			if (givesHigh && (!haveHigh || cHigh < highD)) { highD = cHigh; haveHigh = true; }
		}
	}
	if (!r.usable)
		return r;
	r.att = att;

	if (isString) {
		auto lo = make_shared <MyDB_StringAttVal> ();
		lo->set (haveLow ? lowS : string (""));
		r.low = lo;
		if (haveHigh) {
			auto hi = make_shared <MyDB_StringAttVal> ();
			hi->set (highS);
			r.high = hi;
		} else {
			r.high = type->createAttMax ();
		}
		r.empty = r.low->toString () > r.high->toString ();
	} else if (isInt) {
		double lo = haveLow ? lowD : (double) numeric_limits <int> :: lowest ();
		double hi = haveHigh ? highD : (double) numeric_limits <int> :: max ();
		// a bound outside the int range: no int can be below / above it
		if (lo > (double) numeric_limits <int> :: max () || hi < (double) numeric_limits <int> :: lowest ())
			r.empty = true;
		lo = max (lo, (double) numeric_limits <int> :: lowest ());
		hi = min (hi, (double) numeric_limits <int> :: max ());
		auto l = make_shared <MyDB_IntAttVal> (); l->set ((int) lo); r.low = l;
		auto h = make_shared <MyDB_IntAttVal> (); h->set ((int) hi); r.high = h;
		if (lo > hi)
			r.empty = true;
	} else {
		double lo = haveLow ? lowD : numeric_limits <double> :: lowest ();
		double hi = haveHigh ? highD : numeric_limits <double> :: max ();
		auto l = make_shared <MyDB_DoubleAttVal> (); l->set (lo); r.low = l;
		auto h = make_shared <MyDB_DoubleAttVal> (); h->set (hi); r.high = h;
		r.empty = lo > hi;
	}
	return r;
}

// a B+-tree reader-writer over the stored tree, through the scan's aliased table description
// (same file, root location and last page; aliased attribute names and index attribute).  The
// stored table and its reader-writer are not changed.  nullptr if it is not a stored B+-tree
MyDB_BPlusTreeReaderWriterPtr openAliasedBPlus (ExecContext &ctx, MyDB_TablePtr inputSpec) {
	string name = inputSpec->getName ();
	if (ctx.allBPlusReaderWriters.count (name) == 0) {
		cout << "Execution error: " << name << " is not a stored B+-tree.\n";
		return nullptr;
	}
	MyDB_TablePtr stored = ctx.allBPlusReaderWriters[name]->getTable ();
	if (stored->getStorageLoc () != inputSpec->getStorageLoc ()) {
		cout << "Execution error: the aliased description of " << name << " does not match its storage.\n";
		return nullptr;
	}
	if (stored->lastPage () >= 0 && inputSpec->lastPage () != stored->lastPage ())
		inputSpec->setLastPage (stored->lastPage ());
	inputSpec->setRootLocation (stored->getRootLocation ());
	return make_shared <MyDB_BPlusTreeReaderWriter> (inputSpec->getSortAtt (), inputSpec, ctx.bufferMgr);
}

// the number of records actually in a table
long countRecords (MyDB_TableReaderWriterPtr table) {
	long n = 0;
	MyDB_RecordPtr rec = table->getEmptyRecord ();
	MyDB_RecordIteratorAltPtr it = table->getIteratorAlt ();
	while (it->advance ()) {
		it->getCurrent (rec);
		n++;
	}
	return n;
}

// every attribute (alias_att) referenced in an expression
void collectIds (ExprTreePtr e, vector <string> &ids) {
	if (e == nullptr)
		return;
	if (e->isId ()) {
		ids.push_back (e->getId ());
		return;
	}
	collectIds (e->getLHS (), ids);
	collectIds (e->getRHS (), ids);
	collectIds (e->getChild (), ids);
}

// which input an expression refers to: 1 only the left, 2 only the right, 0 neither
// (no attributes), -1 both, or an attribute that is in neither or in both
int sideOf (ExprTreePtr e, MyDB_SchemaPtr left, MyDB_SchemaPtr right) {
	vector <string> ids;
	collectIds (e, ids);
	if (ids.empty ())
		return 0;
	bool anyLeft = false, anyRight = false;
	for (auto &id : ids) {
		bool inL = schemaHas (left, id), inR = schemaHas (right, id);
		if (inL == inR)
			return -1;
		if (inL) anyLeft = true; else anyRight = true;
	}
	if (anyLeft && anyRight)
		return -1;
	return anyLeft ? 1 : 2;
}

// the class of a key type for hashing and ordering: numeric (int, double: MyDB_AttVal hashes
// both through std :: hash <int>, and compares them numerically), string, or none
string keyClass (MyDB_AttTypePtr t) {
	string s = t->toString ();
	if (s == "int" || s == "double")
		return "numeric";
	if (s == "string")
		return "string";
	return "";
}

// pulls the join keys out of the top-level conjuncts: an equality with one operand over only
// left attributes and the other over only right attributes, put in (left, right) order.  It is
// a key only if both operands are numeric or both are strings; other cross-input equalities are
// returned in residual (they stay in the final predicate either way)
// keyIds gets, for each key, the attribute names of its left and right operands ("" for an
// operand that is not a plain attribute)
void extractKeys (vector <ExprTreePtr> &preds, MyDB_TableReaderWriterPtr left, MyDB_TableReaderWriterPtr right,
	vector <pair <string, string>> &keys, vector <string> &residual, vector <pair <string, string>> &keyIds) {

	MyDB_SchemaPtr ls = left->getTable ()->getSchema ();
	MyDB_SchemaPtr rs = right->getTable ()->getSchema ();
	for (auto &p : preds) {
		if (!p->isEq ())
			continue;
		int lhsSide = sideOf (p->getLHS (), ls, rs);
		int rhsSide = sideOf (p->getRHS (), ls, rs);
		pair <string, string> key;
		ExprTreePtr lOp, rOp;
		if (lhsSide == 1 && rhsSide == 2) {
			lOp = p->getLHS (); rOp = p->getRHS ();
		} else if (lhsSide == 2 && rhsSide == 1) {
			lOp = p->getRHS (); rOp = p->getLHS ();
		} else
			continue;
		key = make_pair (lOp->toString (), rOp->toString ());

		MyDB_RecordPtr lRec = left->getEmptyRecord ();
		MyDB_RecordPtr rRec = right->getEmptyRecord ();
		string lc = keyClass (lRec->getType (key.first));
		string rc = keyClass (rRec->getType (key.second));
		if (lc != "" && lc == rc) {
			keys.push_back (key);
			keyIds.push_back (make_pair (lOp->isId () ? lOp->getId () : string (""),
				rOp->isId () ? rOp->getId () : string ("")));
		} else
			residual.push_back (p->toString ());
	}
}

// one physical input of a join
struct JoinInput {
	MyDB_TableReaderWriterPtr rw;
	string selection;	// the per-side selection predicate passed to the join
	bool owned;		// a temporary table this join must kill once it is done
	string description;	// for the plan
	string order;		// the attribute its records are known to be sorted on, or "none"
};

// gets one input ready: a scan child is folded (its aliased base table, its predicates);
// any other child is executed and its (temporary) output is used with bool[true]
bool prepareInput (LogicalOpPtr child, ExecContext &ctx, int depth, const string &side, JoinInput &in) {
	bool indexScan = false;
	if (child->isTableScan ()) {
		LogicalTableScan *scan = child->toTableScan ();
		indexScan = analyzeIndexRange (scan->getInputTable (), scan->getPredicates ()).usable;
	}
	if (child->isTableScan () && !indexScan) {
		LogicalTableScan *scan = child->toTableScan ();
		in.rw = openAliasedBase (ctx, scan->getInputTable ());
		if (in.rw == nullptr)
			return false;
		in.selection = conjunction (scan->getPredicates ());
		in.owned = false;
		in.order = baseOrder (scan->getInputTable ());
		in.description = scan->getInputTableName () + " (base table, folded scan)";
		ctx.line (depth + 1) << "FOLDED TABLE SCAN " << scan->getInputTableName () << " (" << in.rw->getTable ()->getFileType ()
			<< " file, " << orderDesc (in.order) << ") into the " << side
			<< " input of the join, selection: " << in.selection << " (no table materialized)\n";
	} else {
		in.rw = child->execute (ctx, depth + 1);
		if (in.rw == nullptr)
			return false;
		in.selection = "bool[true]";
		in.owned = !child->returnedBaseTable;
		in.order = normalizeOrder (in.rw->getTable ()->getSortAtt ());
		in.description = in.rw->getTable ()->getName ();
	}
	return true;
}

// drops this join's reference to an input and, if it is a temporary table the join owns,
// kills it.  A base table (a folded scan's aliased reader-writer) is never killed
void releaseInput (ExecContext &ctx, JoinInput &in) {
	if (in.rw == nullptr)
		return;
	MyDB_TablePtr table = in.rw->getTable ();
	in.rw = nullptr;
	if (in.owned)
		ctx.bufferMgr->killTable (table);
}

string keysToString (vector <pair <string, string>> &keys) {
	if (keys.empty ())
		return "none";
	string res;
	for (auto &k : keys) {
		if (res != "")
			res += ", ";
		res += "(" + k.first + " = " + k.second + ")";
	}
	return res;
}

}

// ---------------------------------------------------------------------------------------------
// the ops
// ---------------------------------------------------------------------------------------------

// runs the scan.  Stage 1: a RegularSelection over the input table.  Stage 2: the output
// knows what it is sorted on, if anything.  Stage 3: a B+-tree whose attribute is bounded
// by the predicates is read over that range only (a BPlusSelection)
MyDB_TableReaderWriterPtr LogicalTableScan :: execute (ExecContext &ctx, int depth) {

	returnedBaseTable = false;
	string predicate = conjunction (selectionPred);

	// a B+-tree whose index attribute the predicates bound: a range selection (or, if the
	// bounds contradict, an empty output without reading the table).  Not sorted
	IndexRange range = analyzeIndexRange (inputSpec, selectionPred);
	if (range.usable) {
		MyDB_TableReaderWriterPtr output = makeTempOutput (ctx, outputSpec);
		if (!range.empty) {
			MyDB_BPlusTreeReaderWriterPtr tree = openAliasedBPlus (ctx, inputSpec);
			if (tree == nullptr) {
				ctx.bufferMgr->killTable (output->getTable ());
				return nullptr;
			}
			BPlusSelection op (tree, output, range.low, range.high, predicate,
				projectionsFor (outputSpec->getSchema ()));
			op.run ();
		}
		output->getTable ()->setSortAtt ("none");
		long n = countRecords (output);
		ctx.line (depth) << "B+-TREE SCAN of " << inputSpec->getName () << " on " << range.att << " in ["
			<< range.low->toString () << ", " << range.high->toString () << "]"
			<< (range.empty ? " (empty range: the bounds contradict, the table was not read)" : "")
			<< ", predicate " << predicate << " -> " << output->getTable ()->getName () << ": " << n
			<< " records, not sorted\n";
		return output;
	}

	MyDB_TableReaderWriterPtr input = openAliasedBase (ctx, inputSpec);
	if (input == nullptr)
		return nullptr;

	MyDB_TableReaderWriterPtr output = makeTempOutput (ctx, outputSpec);
	{
		RegularSelection op (input, output, predicate, projectionsFor (outputSpec->getSchema ()));
		op.run ();
	}
	input = nullptr;

	// filtering keeps the input order; it is known only if the attribute survives
	string inOrder = baseOrder (inputSpec);
	string outOrder = orderIfKept (inOrder, output->getTable ()->getSchema ());
	output->getTable ()->setSortAtt (outOrder);

	long n = countRecords (output);
	ctx.line (depth) << "TABLE SCAN " << inputSpec->getName () << " (" << inputSpec->getFileType () << " file, "
		<< orderDesc (inOrder) << "), selection: " << predicate
		<< " -> " << output->getTable ()->getName () << ": " << n << " records, " << orderDesc (outOrder) << "\n";
	return output;
}

// runs the join.  Stage 1: run the two inputs, then a ScanJoin, or a SortMergeJoin if the
// smaller input takes up more than half of the buffer.  Stage 2: a MergeJoin when both
// inputs are already sorted on the join attributes, and the output knows what it is sorted
// on.  Kill the temporary tables that you are done with
MyDB_TableReaderWriterPtr LogicalJoin :: execute (ExecContext &ctx, int depth) {

	returnedBaseTable = false;

	JoinInput left, right;
	if (!prepareInput (leftInputOp, ctx, depth, "left", left))
		return nullptr;
	if (!prepareInput (rightInputOp, ctx, depth, "right", right)) {
		releaseInput (ctx, left);
		return nullptr;
	}

	string finalPredicate = conjunction (outputSelectionPredicate);
	vector <string> projections = projectionsFor (outputSpec->getSchema ());

	vector <pair <string, string>> keys;
	vector <string> residual;
	vector <pair <string, string>> keyIds;
	extractKeys (outputSelectionPredicate, left.rw, right.rw, keys, residual, keyIds);

	// the first equality whose operands are the attributes both inputs are sorted on
	int mergeKey = -1;
	if (left.order != "none" && right.order != "none") {
		for (size_t i = 0; i < keys.size (); i++) {
			if (keyIds[i].first == left.order && keyIds[i].second == right.order) {
				mergeKey = (int) i;
				break;
			}
		}
	}

	long leftPages = left.rw->getNumPages ();
	long rightPages = right.rw->getNumPages ();
	long bufferPages = (long) ctx.bufferMgr->getNumPages ();
	bool smallerFits = 2 * min (leftPages, rightPages) <= bufferPages;

	MyDB_TableReaderWriterPtr output = makeTempOutput (ctx, outputSpec);
	string algorithm;
	vector <pair <string, string>> keysUsed;
	int orderedOn = -1;	// the key the output is in nondecreasing order of, if any
	{
		if (mergeKey >= 0) {
			algorithm = "MERGE JOIN (both inputs already sorted)";
			keysUsed.push_back (keys[mergeKey]);
			orderedOn = mergeKey;
			MergeJoin op (left.rw, right.rw, output, finalPredicate, projections, keys[mergeKey],
				left.selection, right.selection);
			op.run ();
		} else if (smallerFits) {
			algorithm = "SCAN JOIN";
			keysUsed = keys;
			ScanJoin op (left.rw, right.rw, output, finalPredicate, projections, keys,
				left.selection, right.selection);
			op.run ();
		} else if (!keys.empty ()) {
			algorithm = "SORT MERGE JOIN";
			keysUsed.push_back (keys[0]);
			orderedOn = 0;
			SortMergeJoin op (left.rw, right.rw, output, finalPredicate, projections, keys[0],
				left.selection, right.selection);
			op.run ();
		} else {
			algorithm = "BLOCK NESTED LOOP JOIN";
			BlockNestedLoopJoin op (left.rw, right.rw, output, finalPredicate, projections,
				left.selection, right.selection, (int) (bufferPages / 2));
			op.run ();
		}
	}

	// the output order: the merge key's left attribute if it is in the output, else its right
	// attribute, else none; ScanJoin and BlockNestedLoopJoin outputs are not sorted
	string outOrder = "none";
	if (orderedOn >= 0) {
		MyDB_SchemaPtr outSchema = output->getTable ()->getSchema ();
		string l = keyIds[orderedOn].first, r = keyIds[orderedOn].second;
		if (l != "" && schemaHas (outSchema, l))
			outOrder = l;
		else if (r != "" && schemaHas (outSchema, r))
			outOrder = r;
	}
	output->getTable ()->setSortAtt (outOrder);

	// the physical join is gone; now the temporary inputs can go
	string leftDesc = left.description, rightDesc = right.description;
	string leftOrder = left.order, rightOrder = right.order;
	string leftSel = left.selection, rightSel = right.selection;
	releaseInput (ctx, left);
	releaseInput (ctx, right);

	long n = countRecords (output);
	string residualDesc;
	for (auto &r : residual)
		residualDesc += (residualDesc == "" ? "" : ", ") + r;
	ctx.line (depth) << algorithm << " left: " << leftDesc << " (" << orderDesc (leftOrder) << "), right: "
		<< rightDesc << " (" << orderDesc (rightOrder) << ")"
		<< (mergeKey >= 0 ? ", merge equality: " : ", keys: ") << keysToString (keysUsed)
		<< (residual.empty () ? "" : ", type-incompatible equalities left to the final predicate: " + residualDesc)
		<< ", left selection: " << leftSel << ", right selection: " << rightSel
		<< ", final predicate: " << finalPredicate
		<< ", pages: left " << leftPages << ", right " << rightPages << ", buffer " << bufferPages
		<< " -> " << output->getTable ()->getName () << ": " << n << " records, " << orderDesc (outOrder) << "\n";
	return output;
}

#endif
