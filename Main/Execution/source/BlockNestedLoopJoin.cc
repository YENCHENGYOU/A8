
#ifndef BNL_JOIN_CC
#define BNL_JOIN_CC

#include "BlockNestedLoopJoin.h"
#include "MyDB_PageReaderWriter.h"
#include "MyDB_Record.h"
#include <algorithm>

using namespace std;

BlockNestedLoopJoin :: BlockNestedLoopJoin (MyDB_TableReaderWriterPtr leftInput, MyDB_TableReaderWriterPtr rightInput,
	MyDB_TableReaderWriterPtr outputIn, string finalSelectionPredicateIn, vector <string> projectionsIn,
	string leftSelectionPredicateIn, string rightSelectionPredicateIn, int blockPagesIn) {

	leftTable = leftInput;
	rightTable = rightInput;
	output = outputIn;
	finalSelectionPredicate = finalSelectionPredicateIn;
	projections = projectionsIn;
	leftSelectionPredicate = leftSelectionPredicateIn;
	rightSelectionPredicate = rightSelectionPredicateIn;
	blockPages = max (1, blockPagesIn);
}

void BlockNestedLoopJoin :: run () {

	// the smaller physical input is the outer one
	bool leftIsOuter = leftTable->getNumPages () <= rightTable->getNumPages ();
	MyDB_TableReaderWriterPtr outer = leftIsOuter ? leftTable : rightTable;
	MyDB_TableReaderWriterPtr inner = leftIsOuter ? rightTable : leftTable;

	// one record per logical side; the outer/inner names are just views of them
	MyDB_RecordPtr leftRec = leftTable->getEmptyRecord ();
	MyDB_RecordPtr rightRec = rightTable->getEmptyRecord ();
	MyDB_RecordPtr outerRec = leftIsOuter ? leftRec : rightRec;
	MyDB_RecordPtr innerRec = leftIsOuter ? rightRec : leftRec;

	// the per-side predicates, compiled once against the record of their own side
	func outerPred = outerRec->compileComputation (leftIsOuter ? leftSelectionPredicate : rightSelectionPredicate);
	func innerPred = innerRec->compileComputation (leftIsOuter ? rightSelectionPredicate : leftSelectionPredicate);

	// the combined record is always (logical left, logical right)
	MyDB_SchemaPtr combinedSchema = make_shared <MyDB_Schema> ();
	for (auto &p : leftTable->getTable ()->getSchema ()->getAtts ())
		combinedSchema->appendAtt (p);
	for (auto &p : rightTable->getTable ()->getSchema ()->getAtts ())
		combinedSchema->appendAtt (p);
	MyDB_RecordPtr combinedRec = make_shared <MyDB_Record> (combinedSchema);
	combinedRec->buildFrom (leftRec, rightRec);

	// the final predicate and the projections, compiled once over the combined record
	func finalPred = combinedRec->compileComputation (finalSelectionPredicate);
	vector <func> finalComputations;
	for (string &s : projections)
		finalComputations.push_back (combinedRec->compileComputation (s));

	MyDB_RecordPtr outputRec = output->getEmptyRecord ();

	int numOuterPages = outer->getNumPages ();
	for (int start = 0; start < numOuterPages; start += blockPages) {

		int end = min (numOuterPages, start + blockPages);

		// everything in this scope belongs to the current block; the pinned pages
		// are released when the scope ends, before the next block is read
		{
			vector <MyDB_PageReaderWriter> blockData;
			for (int i = start; i < end; i++) {
				MyDB_PageReaderWriter page = outer->getPinned (i);
				if (page.getType () == MyDB_PageType :: RegularPage)
					blockData.push_back (page);
			}
			if (blockData.empty ())
				continue;

			// remember where every outer record of the block that passes its
			// selection predicate lives (the pages are pinned, so this is stable)
			vector <void *> blockRecs;
			MyDB_RecordIteratorAltPtr blockIter = getIteratorAlt (blockData);
			while (blockIter->advance ()) {
				blockIter->getCurrent (outerRec);
				if (outerPred ()->toBool ())
					blockRecs.push_back (blockIter->getCurrentPointer ());
			}
			blockIter = nullptr;
			if (blockRecs.empty ())
				continue;

			// one scan of the inner input per block
			MyDB_RecordIteratorAltPtr innerIter = inner->getIteratorAlt ();
			while (innerIter->advance ()) {

				innerIter->getCurrent (innerRec);
				if (!innerPred ()->toBool ())
					continue;

				for (void *v : blockRecs) {
					outerRec->fromBinary (v);
					if (finalPred ()->toBool ()) {
						int i = 0;
						for (auto &f : finalComputations)
							outputRec->getAtt (i++)->set (f ());
						outputRec->recordContentHasChanged ();
						output->append (outputRec);
					}
				}
			}
		}
	}
}

#endif
