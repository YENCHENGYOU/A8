
#ifndef BNL_JOIN_H
#define BNL_JOIN_H

#include "MyDB_TableReaderWriter.h"
#include <string>
#include <utility>
#include <vector>

// A block nested loop join.  This is the Stage 1 fallback for a join that has no
// usable (type-compatible) equality key and whose smaller input takes up more than
// half of the buffer, so that neither a ScanJoin (which hashes the whole smaller
// input in RAM) nor a SortMergeJoin (which needs a merge key) applies.
//
// The smaller physical input is the outer input.  It is read in blocks of at most
// blockPages pinned pages; for every block, the inner input is scanned once, and
// every (outer, inner) pair that passes the per-side selection predicates is checked
// against finalSelectionPredicate.  Only one block of the outer input is pinned at
// any time.
//
// Whichever input is the outer one, the predicate and the projections are evaluated
// over a record made by appending a leftInput record and a rightInput record, in that
// order, so the logical left/right attribute identities are preserved.
//
class BlockNestedLoopJoin {

public:

	BlockNestedLoopJoin (MyDB_TableReaderWriterPtr leftInput, MyDB_TableReaderWriterPtr rightInput,
		MyDB_TableReaderWriterPtr output, std :: string finalSelectionPredicate,
		std :: vector <std :: string> projections, std :: string leftSelectionPredicate,
		std :: string rightSelectionPredicate, int blockPages);

	// execute the join
	void run ();

private:

	MyDB_TableReaderWriterPtr leftTable;
	MyDB_TableReaderWriterPtr rightTable;
	MyDB_TableReaderWriterPtr output;
	std :: string finalSelectionPredicate;
	std :: vector <std :: string> projections;
	std :: string leftSelectionPredicate;
	std :: string rightSelectionPredicate;
	int blockPages;
};

#endif
