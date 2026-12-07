
#ifndef MERGE_JOIN_C
#define MERGE_JOIN_C

#include "MergeJoin.h"
#include "MyDB_Record.h"
#include "MyDB_PageReaderWriter.h"
#include "MyDB_TableReaderWriter.h"
#include "Sorting.h"
#include <iostream>

// Stage 2: a join of two inputs that are already sorted on the join attributes, with no
// sorting.  The merge itself is the last pass of SortMergeJoin.cc; the difference is where
// the records come from (the input tables, read once each, in the order they are stored),
// and that the per-side selection predicates have to be applied as the records are read

MergeJoin :: MergeJoin (MyDB_TableReaderWriterPtr leftInputIn, MyDB_TableReaderWriterPtr rightInputIn,
	MyDB_TableReaderWriterPtr outputIn, string finalSelectionPredicateIn,
	vector <string> projectionsIn, pair <string, string> equalityCheckIn,
	string leftSelectionPredicateIn, string rightSelectionPredicateIn) {

	output = outputIn;
	finalSelectionPredicate = finalSelectionPredicateIn;
	projections = projectionsIn;
	equalityCheck = equalityCheckIn;
	leftTable = leftInputIn;
	rightTable = rightInputIn;
	leftSelectionPredicate = leftSelectionPredicateIn;
	rightSelectionPredicate = rightSelectionPredicateIn;
}

// one input of the merge, read once, in stored order, skipping the records its selection
// predicate rejects.  The predicate is compiled once, over a probe record of this stream's own;
// after advance () returns true the underlying iterator rests on the accepted record, which the
// caller reads (as often as it needs to) with getCurrent ()
namespace {

class FilteredStream {

public:

	FilteredStream (MyDB_TableReaderWriterPtr table, string predicate) {
		probe = table->getEmptyRecord ();
		accept = probe->compileComputation (predicate);
		iter = table->getIteratorAlt ();
	}

	// moves to the next accepted record; false once the input is exhausted
	bool advance () {
		while (iter->advance ()) {
			iter->getCurrent (probe);
			if (accept ()->toBool ())
				return true;
		}
		return false;
	}

	// the accepted record the stream is on (also held in getProbe ())
	void getCurrent (MyDB_RecordPtr intoMe) {
		iter->getCurrent (intoMe);
	}

	MyDB_RecordPtr getProbe () {
		return probe;
	}

private:

	MyDB_RecordPtr probe;
	func accept;
	MyDB_RecordIteratorAltPtr iter;
};

}

void MergeJoin :: run () {

	MyDB_BufferManager &mgr = *(leftTable->getBufferMgr ());

	// the two filtered input streams
	FilteredStream left (leftTable, leftSelectionPredicate);
	FilteredStream right (rightTable, rightSelectionPredicate);

	// the working records: the current left and right records, combined into the record the
	// final predicate, the key comparisons and the projections are compiled over
	MyDB_RecordPtr leftRec = leftTable->getEmptyRecord ();
	MyDB_RecordPtr rightRec = rightTable->getEmptyRecord ();
	MyDB_SchemaPtr combinedSchema = make_shared <MyDB_Schema> ();
	for (auto &p : leftTable->getTable ()->getSchema ()->getAtts ())
		combinedSchema->appendAtt (p);
	for (auto &p : rightTable->getTable ()->getSchema ()->getAtts ())
		combinedSchema->appendAtt (p);
	MyDB_RecordPtr combinedRec = make_shared <MyDB_Record> (combinedSchema);
	combinedRec->buildFrom (leftRec, rightRec);

	func finalPredicate = combinedRec->compileComputation (finalSelectionPredicate);
	vector <func> finalComputations;
	for (string &s : projections)
		finalComputations.push_back (combinedRec->compileComputation (s));
	func leftSmaller = combinedRec->compileComputation (" < (" + equalityCheck.first + ", " + equalityCheck.second + ")");
	func rightSmaller = combinedRec->compileComputation (" > (" + equalityCheck.first + ", " + equalityCheck.second + ")");
	func areEqual = combinedRec->compileComputation (" == (" + equalityCheck.first + ", " + equalityCheck.second + ")");

	// the first record of the current left group, kept apart from everything the iterators
	// write into, and comparators between it and the left stream's probe record
	MyDB_RecordPtr groupKeyRec = leftTable->getEmptyRecord ();
	MyDB_RecordPtr leftProbe = left.getProbe ();
	function <bool ()> keyBeforeProbe = buildRecordComparator (groupKeyRec, leftProbe, equalityCheck.first);
	function <bool ()> probeBeforeKey = buildRecordComparator (leftProbe, groupKeyRec, equalityCheck.first);

	MyDB_RecordPtr outputRec = output->getEmptyRecord ();

	bool haveLeft = left.advance ();
	bool haveRight = right.advance ();
	if (haveLeft)
		left.getCurrent (leftRec);
	if (haveRight)
		right.getCurrent (rightRec);

	while (haveLeft && haveRight) {

		if (leftSmaller ()->toBool ()) {
			if ((haveLeft = left.advance ()))
				left.getCurrent (leftRec);
			continue;
		}

		if (rightSmaller ()->toBool ()) {
			if ((haveRight = right.advance ()))
				right.getCurrent (rightRec);
			continue;
		}

		// neither smaller nor equal (the keys cannot be ordered): no match for this left record
		if (!areEqual ()->toBool ()) {
			if ((haveLeft = left.advance ()))
				left.getCurrent (leftRec);
			continue;
		}

		// the keys match: buffer every accepted left record with this key in anonymous pages
		// (unpinned, so the buffer manager can write them out if the group is large).  The first
		// record with a different key stays the left stream's current record
		left.getCurrent (groupKeyRec);
		vector <MyDB_PageReaderWriter> groupPages;
		groupPages.push_back (MyDB_PageReaderWriter (mgr));
		groupPages.back ().append (groupKeyRec);
		while ((haveLeft = left.advance ())) {
			if (keyBeforeProbe () || probeBeforeKey ())
				break;
			if (!groupPages.back ().append (leftProbe)) {
				groupPages.push_back (MyDB_PageReaderWriter (mgr));
				groupPages.back ().append (leftProbe);
			}
		}

		// every right record with this key, against every buffered left record.  leftRec holds
		// a record of the group (the same key) whenever areEqual () is evaluated
		while (true) {
			if (!areEqual ()->toBool ())
				break;
			MyDB_RecordIteratorAltPtr groupIter = groupPages.size () == 1 ?
				groupPages[0].getIteratorAlt () : getIteratorAlt (groupPages);
			while (groupIter->advance ()) {
				groupIter->getCurrent (leftRec);
				if (finalPredicate ()->toBool ()) {
					int i = 0;
					for (auto &f : finalComputations)
						outputRec->getAtt (i++)->set (f ());
					outputRec->recordContentHasChanged ();
					output->append (outputRec);
				}
			}
			if (!(haveRight = right.advance ()))
				break;
			right.getCurrent (rightRec);
		}

		// release the group's pages before the next group, and go on from the first left
		// record after the group
		groupPages.clear ();
		if (haveLeft)
			left.getCurrent (leftRec);
	}
}

#endif
