# The stage prompts

Each stage of A8 starts with ONE opening prompt to an AI tool. Use one
continuing conversation for the whole assignment if you can, so that the
tool remembers the decisions it has already asked you about; the preambles
below mark where each stage begins. If you start a new conversation for a
stage, its opening prompt must carry forward every decision already made.
The opening prompt begins with the preamble for that stage, copied exactly
from below, followed by your own specification, written by you.

The specification is the DESIGN. The handout (Section 4) lists the
questions that each stage's design has to settle: what an op's execute ()
returns and who kills which table, how the optimizer's predicates become the
strings that the relational operators take, how a join decides between a
scan join and a sort-merge join, what one line of physical.txt says
(Stage 1); how a sorted table is loaded, what every op's output is sorted on
and how that is known, and exactly when a merge join may be used (Stage 2);
which predicates let a B+-tree be read over a range, and how the range is
computed (Stage 3); and, for every stage, how the tool is to test what it
built before it reports the stage done. Pasting the handout and saying
"implement this" is not a specification. Follow-up prompts are fine and expected: a design
decision made in an answer to the tool's question counts exactly as much as
one made in the opening prompt.

There are no hidden tests in A8 and no test suites to write. The tests are
the fifteen queries in Queries/ and the row counts and hashes in the handout:
every stage's specification tells the tool to run them (or the ones that the
current state of the data allows) and to compare, before it reports a stage
done.

This file is what we grade. Fill in each opening prompt here, in full, as
you send it, and after it paste your interactions with the AI for that
stage: its questions and your answers, the follow-up instructions you gave
it, and what it reported when it ran the queries. Do this as you go, not
from a log afterwards: every AI tool compacts a long conversation sooner or
later, and after that the history is gone. Export the conversation into
AILog/ too, at the end of every stage, if your tool can; but PROMPTS.md is
the record.

---

## Stage 1: running queries: table scans, scan joins and sort-merge joins, and physical.txt.

This is Stage 1 of COMP 530 (Database System Implementation) Assignment 8
at Rice University. This assignment is being completed for academic purposes
by a student, with the help of an AI tool. The AI tool must restrict any code
or documentation it develops to the tasks directly requested in the remainder
of this prompt, and must complete those tasks using only general knowledge of
database systems and C++, the assignment handout, and the distributed code
base: no web search, and no code repositories. Where the handout leaves a
design decision open and this prompt does not settle it, the tool must ask the
student rather than choose. Any other questions or clarifications needed to
complete the task must be directed back to the student who wrote this prompt.
In Stage 1, development is restricted to the following existing file:

- Main/Execution/source/MyDB_LogicalOps.cc

New header and source files may be created as necessary under
Main/Execution/headers and Main/Execution/source (the build picks them up
automatically). No other existing file may be changed -- in particular not
MyDB_LogicalOps.h, Execute.cc, SFWQuery.h, SFWQuery.cc, main.cc, anything
under Main/RelOps or Main/SQL, and nothing under Main/Catalog, Main/Record,
Main/DatabaseTable or Main/BufferMgr.
The student may paste parts of the handout or of the code base into this
conversation for reference. Such text is background, not a specification:
the tool must not work out from it the design decisions that the handout
says the student's prompt has to settle. When the tool needs a decision, it
asks a question and waits for the answer; it does not propose candidate
answers, list options, or say what it would do by default.

## My Stage 1 specification

Implement only Stage 1: execution of logical table scans and logical joins over heap files. Reuse the supplied relational operators rather than modifying or reimplementing them.

Before writing code, inspect the distributed implementation and confirm that the following design is compatible with the existing interfaces. If there is an unresolved design decision, ask me and wait for my answer.

### 1. Execution results, ownership, and cleanup

Both execute() methods must return a MyDB_TableReaderWriterPtr over their materialized output table.

Every executed logical operator creates a temporary output table and sets returnedBaseTable to false. I do not want an executed scan to return a base table directly.

The caller owns responsibility for deleting the returned temporary table. A LogicalJoin executes its non-folded children before running its physical join. Once the physical join and its iterators are finished, kill each temporary child table using ctx.bufferMgr->killTable(child->getTable()). Never kill a base table, including a folded scan's aliased reader-writer.

Do not delete an operator's own output before returning it. Execute.cc is responsible for deleting the root result when it finishes consuming it. Avoid double deletion and release active operator and iterator references before deleting their input tables.

### 2. Aliased schemas and temporary output tables

Use LogicalTableScan's existing inputSpec or getInputTable() as the aliased table description.

For example, orders AS o must use the original orders storage file but expose attributes such as o_o_orderkey.

Look up the stored table using its original table name in ctx.allTableReaderWriters. Construct a separate reader-writer using the aliased MyDB_Table metadata and the same buffer manager. Preserve its storage location and page information.

Do not modify the shared base table's schema or the catalog. Two aliases of the same table must be usable independently in a self-join.

Use the optimizer's existing outputSpec name and schema for each temporary output. Set its storage location to ctx.tempDir + "/" + outputSpec->getName() + ".bin".

Temporary tables are heap files and must not be inserted into the catalog. Ensure their names and paths cannot collide with persistent tables.

### 3. Predicate strings and projections

Convert each ExprTree predicate using toString().

Combine the predicate vector using nested binary conjunctions:

`&& (predicate1, && (predicate2, predicate3))`

For an empty predicate vector, use `bool[true]`.

Build projections by iterating through the output schema in its existing attribute order and converting each attribute name into `[attribute_name]`.

Do not reorder the attributes or substitute original, unaliased attribute names.

### 4. Extracting join equalities

Inspect each top-level conjunct using ExprTree::isEq(), getLHS(), and getRHS().

Recursively collect the identifier references of each operand and determine their ownership using the schemas of the two inputs.

An equality qualifies as a join key only when one operand references attributes exclusively from the left input and the other references attributes exclusively from the right input, and both operands contain at least one attribute reference.

Reverse the operands when necessary so that the left expression always comes first in the equality pair.

Pass all compatible extracted equality pairs to ScanJoin. For SortMergeJoin, use the first qualifying equality pair in predicate-vector order.

Keep the complete original join predicate as the final selection predicate, including the equality predicates. This is necessary to reject hash collisions and enforce additional equality, arithmetic, inequality, OR, and NOT conditions.

Do not extract equalities from inside OR or NOT expressions.

If there is no qualifying equality, the join must still produce the correct cross product or theta join. For ScanJoin, use an empty equality vector so that all qualifying records share the same hash bucket.

If a large cross product requires SortMergeJoin under the page-count rule, use a constant key such as `int[0]` on both inputs, retaining the complete final predicate. Verify that this is compatible with the provided comparator and merge implementation. If not, ask me before changing the design.

### 5. Choosing the physical join algorithm

Use the actual input reader-writers' getNumPages() values and ctx.bufferMgr->getNumPages().

If min(leftPages, rightPages) is greater than bufferPages / 2, use SortMergeJoin. Otherwise use ScanJoin.

Equality at exactly half of the buffer uses ScanJoin.

Use the actual inputs to the physical join, not the optimizer's estimated tuple counts.

Allow the existing ScanJoin constructor to choose and hash the smaller input. It already handles swapping the equality pairs and the per-side predicates.

Verify that the extracted hash keys have compatible hashing semantics. Do not silently use incompatible key types that could miss valid matches.

### 6. Physical plan logging

Use ctx.line(depth) to write the physical plan. The root has depth zero, and child operations use depth + 1.

Write one line per executed operator after its output is produced.

For a table scan, record:

- TABLE SCAN and the base table name.
- The complete selection predicate.
- The temporary output table name.
- The actual number of output records.

For a join, record:

- SCAN JOIN or SORT MERGE JOIN.
- The two actual input tables.
- The chosen equality keys.
- Left and right selection predicates.
- The complete final join predicate.
- Both input page counts and the buffer page count.
- The output table name and actual number of output records.

Count records using an iterator over the materialized output if the supplied operator does not expose its actual output count. Do not substitute estimated cardinalities for actual counts.

Report all Stage 1 outputs as not sorted.

### 7. Folding scans into joins

Fold a direct LogicalTableScan child into its parent join instead of materializing a separate filtered table.

Use its aliased base-table reader-writer as the physical join input. Pass its selection predicates as the leftSelectionPredicate or rightSelectionPredicate.

The folded input may contain additional columns, but the join's output projections must still follow the optimizer's output schema.

A standalone root scan must execute RegularSelection and materialize its output. A child that is itself a join must execute recursively.

For a materialized child, pass `bool[true]` as the corresponding per-side selection predicate because its predicates have already been applied.

Print a separate indented line identifying each folded scan, its table name, and its predicate. Do not claim that a folded scan produced a materialized temporary table.

Keep explicit ownership information for each join input so that a folded base table is never deleted.

### 8. Testing and Stage 1 completion

Build using SCons option 1, or option 1c when running on Clear.

Start with the available small tables and existing queries to check execution and cleanup.

Then use the complete scale-factor-one TPC-H database, with all eight tables stored as heap files and the default 1024 buffer pages.

Run Queries/All.sql and all fifteen numbered queries as needed to preserve their individual physical.txt files.

The expected results are:

| Query |   Rows | Hash               |
| ----- | -----: | ------------------ |
| 1     |      1 | 0x1bfc07baf975ce23 |
| 2     |   1057 | 0xe89b3c9161b6c3d2 |
| 3     |      1 | 0xb28021a22c0a3300 |
| 4     |      5 | 0x7d24e0190de13daf |
| 5     |      1 | 0xdfb44c597d176c62 |
| 6     |      2 | 0xd1fa019452122848 |
| 7     | 119448 | 0xc1242232bbe1052d |
| 8     |   2347 | 0xc6a4c46e8572cae6 |
| 9     |  10000 | 0xf29274a8d8074c40 |
| 10    |    155 | 0x683dc2aaf44911aa |
| 11    |  72172 | 0x11f64c9c8941708  |
| 12    |   1581 | 0x9b1fe230e3b1a5da |
| 13    |     97 | 0x7366492098b9c582 |
| 14    |     36 | 0x3d65202ffc290432 |
| 15    |      6 | 0x5941f94d6acb4fff |

Compare both the row count and hash for every query.

Pay particular attention to:

- Q6: SortMergeJoin between large heap files.
- Q9: self-joins and NOT predicates.
- Q10: OR predicates and independent table aliases.
- Q11 and Q12: multiway joins and recursive temporary-table cleanup.
- Repeated queries in the same process: no leaked temporary tables or damaged base tables.

Save the Stage 1 heap-file query times, load times, and individual physical plans for the later reload exercise.

Do not change the supplied queries, expected hashes, aggregation code, or result hashing code. Do not create a new test suite.

If the TPC-H data is missing or the environment cannot run a query, report the limitation and mark that query as not tested. Do not report Stage 1 as fully passing without actual results.

Show me the files changed, explain the implementation and report the actual test results. Stop after Stage 1. Do not start Stage 2, commit, push, or delete persistent data without my permission.

<your interactions with the AI for Stage 1 go here, as they happen>

---

## Stage 2: sorted tables, sort orders, and the merge join.

This is Stage 2 of COMP 530 (Database System Implementation) Assignment 8
at Rice University. This assignment is being completed for academic purposes
by a student, with the help of an AI tool. The AI tool must restrict any code
or documentation it develops to the tasks directly requested in the remainder
of this prompt, and must complete those tasks using only general knowledge of
database systems and C++, the assignment handout, and the distributed code
base: no web search, and no code repositories. Where the handout leaves a
design decision open and this prompt does not settle it, the tool must ask the
student rather than choose. Any other questions or clarifications needed to
complete the task must be directed back to the student who wrote this prompt.
In Stage 2, development is restricted to the following existing files:

- Main/Execution/source/MyDB_LogicalOps.cc
- Main/RelOps/source/MergeJoin.cc
- Main/SQLTest/source/main.cc (only the part marked Stage 2: loading a
  sorted table)

New header and source files may be created as necessary under
Main/Execution/headers, Main/Execution/source, Main/RelOps/headers and
Main/RelOps/source (the build picks them up automatically). No other existing
file may be changed -- in particular not MyDB_LogicalOps.h, MergeJoin.h,
Execute.cc, SFWQuery.h, SFWQuery.cc, the other relational operators, anything
under Main/SQL, and nothing under Main/Catalog, Main/Record,
Main/DatabaseTable or Main/BufferMgr.
The student may paste parts of the handout or of the code base into this
conversation for reference. Such text is background, not a specification:
the tool must not work out from it the design decisions that the handout
says the student's prompt has to settle. When the tool needs a decision, it
asks a question and waits for the answer; it does not propose candidate
answers, list options, or say what it would do by default.

## My Stage 2 specification

Preserve the Stage 1 design for ownership, cleanup, aliased schemas, predicate construction, projections, scan folding, and physical plan logging.

Implement sorted table loading, sort-order propagation, and the new MergeJoin operator. Do not implement B+-tree range selections yet.

### 9. Loading a sorted table

Implement only the marked Stage 2 loading branch in main.cc.

When a table is created AS SORTED ON att, load its text file into a separate temporary heap table with the same schema as the target table.

Give the staging table a unique temporary name and storage location that cannot collide with persistent tables.

Call the staging reader-writer's loadFromTextFile() and preserve the returned pair containing the approximate distinct value counts and tuple count.

Use two independent records with the staging table's schema and construct an ascending comparator using buildRecordComparator() and the expression `[sort_attribute]`, where sort_attribute is table->getSortAtt().

Use the supplied runSizeFor(myMgr) to choose the run size, which is half of the buffer pages.

Call the existing TPMMS implementation in Sorting.h:

`sort(runSize, *staging, *target, comparator, lhs, rhs)`

The sort must write into the original empty target table, not back into the staging table.

For the reload exercise, use freshly created target tables. If loading into an existing nonempty sorted target would require a separate design decision, ask me before implementing that behavior.

Preserve the target's sorted file type and sort attribute.

Release all sorting records, iterators, and staging-related resources when finished. Delete the staging table through myMgr->killTable().

Return the original loadFromTextFile() statistics in res so that the existing code updates the catalog correctly.

Do not recompute the distinct counts by performing an unnecessary second scan.

### 10. Tracking and propagating sort orders

Use MyDB_Table::getSortAtt() and setSortAtt() as the representation of known physical order.

Use the existing value "none" for a table without a guaranteed sort order, and normalize an empty sort attribute as unknown.

Distinguish a guaranteed physical sort order from the key attribute of another storage organization.

The rules are:

**Base tables**

A base table with file type "sorted" is physically sorted on getSortAtt().

A heap table has no guaranteed sort order.

A B+-tree must not be considered sorted merely because getSortAtt() identifies its index key.

MyDB_Table::alias() already renames the sort attribute when it renames the schema attributes. Use the aliased name rather than modifying the original catalog table.

**RegularSelection**

Filtering preserves the relative order of input records.

The output remains sorted on the input's sort attribute only if that exact attribute survives in the output schema.

If the attribute is projected away, clear the output's known sort order.

For a folded scan, use the actual aliased base table's order because the physical join consumes its records directly and applies its selection predicate without reordering them.

**MergeJoin and SortMergeJoin**

The output is produced in nondecreasing order of the equality key selected for merging.

If the selected left equality operand is a plain attribute and appears in the output schema, record that attribute as the output sort attribute.

Otherwise, if the selected right equality operand is a plain attribute and appears in the output schema, record that attribute.

If both names survive, prefer the left attribute for a deterministic representation.

If neither name survives, or neither surviving key expression is a plain attribute, set the output sort attribute to "none".

Do not claim that the output is sorted on an unrelated secondary equality attribute.

The constant-key cross product fallback has no meaningful output sort attribute.

**ScanJoin**

Always record its output as not sorted, even if one of the inputs was sorted.

**Aggregate**

Leave Execute.cc unchanged. The hash-based Aggregate output has no guaranteed sort order.

Record the known order on the actual output MyDB_Table metadata returned by execute() so that the parent operator can inspect it.

Temporary tables remain ordinary materialized tables; their sort metadata describes how their records were produced.

### 11. When to choose MergeJoin

Extract and orient the equality pairs using the Stage 1 rules.

Before applying the Stage 1 buffer-size rule, examine the equality pairs for a qualifying merge key.

Both operands must be plain attribute identifiers, not arithmetic expressions or constants.

The left identifier must match the left input's known sort attribute exactly, and the right identifier must match the right input's known sort attribute exactly.

Both inputs must have a guaranteed physical sort order and compatible comparison semantics.

If multiple equality pairs qualify, choose the first qualifying pair in predicate-vector order.

If a pair qualifies, always use MergeJoin regardless of the input page counts.

If no equality qualifies, retain the Stage 1 algorithm selection rule: choose SortMergeJoin when the smaller input exceeds half of the buffer pages, otherwise choose ScanJoin.

Preserve all additional equalities and other predicates in the final selection predicate.

### 12. Implementing MergeJoin::run()

Reuse the merge-phase design of the supplied SortMergeJoin.cc, but do not invoke sort(), buildItertorOverSortedRuns(), or any other sorting operation.

Read the two input tables directly using getIteratorAlt() in their existing physical order.

Compile the left and right selection predicates once against their respective reusable input records.

Advance each input until an accepted record is found. Apply the selection predicates while consuming each stream, not in a separate materialization pass.

Build a combined record with the left schema followed by the right schema, following the existing relational operators.

Compile the final selection predicate, equality comparisons, and output projections once.

If the left key is smaller, advance the filtered left stream.

If the right key is smaller, advance the filtered right stream.

When the keys match, collect the qualifying left records with that key into temporary anonymous pages managed by the existing buffer manager.

Process every qualifying right record with that key against every buffered left record.

This must produce all m × n candidate pairs for a many-to-many equality group, subject to the complete final selection predicate.

Preserve the first record of the next key group instead of accidentally consuming it.

Use independent comparison or lookahead records as needed. Ensure that iterator advancement does not overwrite a record or key that must remain stable.

For each accepted pair, evaluate the projections, update the output record, call recordContentHasChanged(), and append the output.

Release a duplicate-key group's temporary pages before processing the next group. Use spillable anonymous pages rather than assuming that an entire duplicate group fits in RAM.

Each original input must be consumed in a single forward pass. Re-reading the buffered duplicate-key group is allowed; restarting an original input or sorting it is not.

Correctly handle empty inputs, unmatched keys, repeated keys, filtered-out records, and exhaustion of either stream.

### Physical plan reporting

Extend the existing Stage 1 logging to show each input's known sort order and the output's known sort order.

For a MergeJoin, print:

`MERGE JOIN (both inputs already sorted)`

Include the selected equality pair, complete final predicate, input page counts, buffer size, output name, output record count, and output sort attribute.

Continue to identify folded scans and their sort attributes in the physical plan.

### 13. Testing and Stage 2 completion

Rebuild the database using the permitted SCons option.

First run the supplied queries against the existing heap-file database to verify that Stage 1 behavior has not regressed.

Before reloading, preserve the heap-file timings and physical plans.

For the sorted-table experiment, my proposed physical organizations are:

- lineitem: AS SORTED ON l_orderkey.
- orders: AS SORTED ON o_orderkey.
- All other tables: heap files.

Use a separate working copy of the CREATE TABLE statements for the experiment. Do not alter the supplied query files or delete the existing database without my permission.

Load the complete scale-factor-one dataset using the new organizations. Verify that the sorted base tables are in nondecreasing key order and that their tuple counts and distinct-value statistics remain valid.

Use the same 1024-page buffer and run all fifteen supplied queries.

Compare every row count and hash against the expected results from my Stage 1 specification and Section 3.2.

Inspect the physical plans for Q6, Q9, and Q11. Verify that MergeJoin is selected wherever both actual inputs have qualifying sort orders.

Pay particular attention to Q11: verify whether an intermediate join preserves o_o_orderkey or the corresponding surviving join attribute and enables a later MergeJoin.

For Q6, verify that the output is marked not sorted when neither order-key attribute is retained.

Compare the heap and sorted-table query times. Record the actual loading times and preserve the individual physical plans.

Do not assume that every query becomes faster.

Do not create a new test suite, alter expected hashes, or fabricate test results.

Report the changed files, actual correctness results, timing measurements, and relevant physical plans. If the data or environment is unavailable, report which checks could not be completed.

Stop after Stage 2. Do not start Stage 3, commit, push, or delete persistent data without my permission.

<your interactions with the AI for Stage 2 go here, as they happen>

---

## Stage 3: B+-trees for selections.

This is Stage 3 of COMP 530 (Database System Implementation) Assignment 8
at Rice University. This assignment is being completed for academic purposes
by a student, with the help of an AI tool. The AI tool must restrict any code
or documentation it develops to the tasks directly requested in the remainder
of this prompt, and must complete those tasks using only general knowledge of
database systems and C++, the assignment handout, and the distributed code
base: no web search, and no code repositories. Where the handout leaves a
design decision open and this prompt does not settle it, the tool must ask the
student rather than choose. Any other questions or clarifications needed to
complete the task must be directed back to the student who wrote this prompt.
In Stage 3, development is restricted to the following existing file:

- Main/Execution/source/MyDB_LogicalOps.cc

New header and source files may be created as necessary under
Main/Execution/headers and Main/Execution/source (the build picks them up
automatically). No other existing file may be changed -- in particular not
MergeJoin.cc and main.cc (Stage 2 is closed), MyDB_LogicalOps.h, Execute.cc,
SFWQuery.h, SFWQuery.cc, anything under Main/RelOps or Main/SQL, and nothing
under Main/Catalog, Main/Record, Main/DatabaseTable or Main/BufferMgr.
The student may paste parts of the handout or of the code base into this
conversation for reference. Such text is background, not a specification:
the tool must not work out from it the design decisions that the handout
says the student's prompt has to settle. When the tool needs a decision, it
asks a question and waits for the answer; it does not propose candidate
answers, list options, or say what it would do by default.

## My Stage 3 specification

Preserve the Stage 1 and Stage 2 designs, including temporary-table ownership, scan folding, predicate construction, join algorithm selection, and sort-order propagation.

Add B+-tree range selection to LogicalTableScan::execute() and update LogicalJoin::execute() so that index-based scans are materialized instead of folded.

Reuse the supplied BPlusSelection operator and the supplied B+-tree implementation. Do not modify either implementation.

### 14. Identifying usable index predicates and computing bounds

A scan may use a B+-tree only when its input table has file type "bplustree" and its selection predicates contain at least one usable bound on the indexed attribute.

Identify the indexed attribute using the aliased input table's getSortAtt().

Inspect each top-level conjunct in the scan's predicate vector using the ExprTree interfaces.

A qualifying predicate must have one of these comparison operators:

- EQ_OP
- LT_OP
- GT_OP

One operand must be a plain identifier that exactly matches the aliased indexed attribute.

The other operand must be a constant literal of an appropriate type: INT_LITERAL, DOUBLE_LITERAL, or STRING_LITERAL.

Do not extract index bounds from disjunctions, negations, inequalities such as not-equal, comparisons between attributes, comparisons on other attributes, or arithmetic expressions involving the indexed attribute.

Normalize comparisons so that the indexed attribute is on the left. Reverse less-than and greater-than when the original constant is on the left.

For example:

- `key = 100` creates both a lower and an upper bound of 100.
- `key > 100` creates a lower bound of 100.
- `key < 200` creates an upper bound of 200.
- `100 < key` creates a lower bound of 100.
- `200 > key` creates an upper bound of 200.

Combine all qualifying conjuncts by taking the greatest lower bound and the smallest upper bound.

If several equality predicates produce incompatible bounds, treat the result as an empty range.

Use inclusive bounds for BPlusSelection. Preserve the complete original predicate so that strict comparisons are still enforced correctly.

For example, `key > 100 AND key < 200` may use the inclusive index range [100, 200], while the final predicate removes records equal to 100 or 200.

Determine the indexed attribute's actual MyDB_AttType from the aliased schema.

Construct the range bounds as MyDB_AttValPtr values with the corresponding actual type. Use the existing record computation or literal representation to evaluate constants rather than performing fragile string slicing.

Compare numeric bounds numerically and string bounds lexicographically, consistently with the database's own comparison semantics.

For a missing lower or upper endpoint, use the appropriate type-specific extreme:

- Integer: numeric_limits<int>::lowest() and numeric_limits<int>::max().
- Double: numeric_limits<double>::lowest() and numeric_limits<double>::max().
- String: the empty string as the minimum and the existing MyDB_StringAttType::createAttMax() sentinel as the maximum for the supported TPC-H string domain.

Verify compatibility with the B+-tree's existing maximum-key representation.

For mixed numeric literal and indexed attribute types, use conservative bounds consistent with the existing expression evaluator. Do not truncate or round a bound in a direction that could exclude a valid record. If the conversion cannot be made safely with the supplied interfaces, ask me before choosing another design.

If the computed lower bound is greater than the upper bound, return an empty temporary output table without scanning the base table.

If there is no usable bound, use the existing RegularSelection path.

### Executing BPlusSelection

Look up the stored B+-tree using the original table name in ctx.allBPlusReaderWriters.

Construct an aliased B+-tree reader-writer over the same physical storage and buffer manager using the existing aliased MyDB_Table metadata and its aliased index attribute.

Preserve the actual root location, last page, schema, file type, and storage location.

Do not change the original catalog table or its reader-writer.

Construct BPlusSelection with:

- The aliased B+-tree reader-writer.
- The normal temporary output reader-writer.
- The typed lower and upper bounds.
- The complete original selection predicate.
- The projections derived from the logical output schema.

Run the operator and return the materialized output with returnedBaseTable set to false.

### 15. B+-trees and sort-order metadata

A B+-tree's getSortAtt() identifies its index key, not a guaranteed physical order for ordinary table scans.

Never treat a B+-tree base table as physically sorted for MergeJoin.

The normal getIteratorAlt() reads physical pages in file order, and the existing BPlusSelection uses getRangeIteratorAlt(), not getSortedRangeIteratorAlt().

Therefore, always mark BPlusSelection output as not sorted.

Do not change BPlusSelection to use getSortedRangeIteratorAlt().

A B+-tree cannot participate directly in MergeJoin merely because its indexed attribute matches the join key.

However, a later SortMergeJoin can produce a sorted temporary result, and that temporary result may participate in a subsequent MergeJoin using the Stage 2 rules.

Do not clear the B+-tree's original getSortAtt() metadata, because the index still needs its key attribute. Instead, distinguish index-key metadata from known physical ordering when choosing join algorithms.

### 16. Integrating index scans with scan folding

Create a reusable helper in the permitted execution code that determines whether a LogicalTableScan has a usable B+-tree range and computes its typed bounds.

Use the same range-analysis logic in LogicalTableScan::execute() and in LogicalJoin::execute() so that they cannot disagree about index eligibility.

For each direct scan child of a join:

- If it has a usable B+-tree range, execute it and materialize the filtered output before running the join.
- If it does not have a usable B+-tree range, preserve the Stage 1 scan-folding behavior.

A contradictory but otherwise usable index range must also follow the materialized path and produce an empty temporary table.

For an executed B+-tree scan, pass `bool[true]` as the join's corresponding per-side selection predicate because its predicates have already been applied.

Choose the physical join using the actual materialized input's page count and known sort order, rather than the original B+-tree's page count.

Delete the materialized scan result after the parent join is finished consuming it. Never delete the persistent B+-tree.

For physical plan logging, an index-based scan must produce a line in the following form:

`B+-TREE SCAN of <table> on <aliased_index_attribute> in [<low>, <high>], predicate <complete_predicate> -> <temporary_table>: <actual_rows> records, not sorted`

Explicitly identify empty or contradictory ranges.

For an ordinary folded scan, continue to print that the scan was folded into the join, along with its predicate and known physical sort order.

Continue to indent all physical plan lines according to their logical depth.

### 17. Testing and Stage 3 completion

Rebuild the system using the permitted SCons option.

Before reloading the database, verify that the previously working heap and sorted-table execution paths still produce correct results using the available data.

Preserve the Stage 1 and Stage 2 timing measurements and individual physical plans.

For the B+-tree tuning experiment, my proposed physical organizations are:

- lineitem: AS BPLUSTREE ON l_shipdate.
- orders: AS BPLUSTREE ON o_orderdate.
- part: AS BPLUSTREE ON p_partkey.
- partsupp: AS BPLUSTREE ON ps_partkey.
- All remaining tables: heap files.

The reason for choosing l_shipdate is to target Q1 and Q5. I understand that Q15 filters on l_orderkey instead, and that a single lineitem table cannot have both index organizations. Do not build both versions without my permission.

Before deleting any existing database files or starting an expensive B+-tree reload, confirm the storage choices and verify that the available disk quota is sufficient.

Use a separate working copy of the CREATE TABLE statements for the reload experiment. Do not modify the supplied fifteen queries.

Load the complete scale-factor-one TPC-H database with the selected organizations and record each table's actual loading time.

Use 1024 buffer pages and run all fifteen supplied queries.

Compare all row counts and hashes with the Stage 1 expected results and Section 3.2.

Inspect the following queries particularly carefully:

- Q1: equality-based B+-tree range on l_shipdate, with additional date predicates retained.
- Q5: lower and upper ship-date bounds combined into a single range.
- Q13: materialized index selection on o_orderdate before joining customer.
- Q14: index selections on both p_partkey and ps_partkey, with strict endpoints enforced.
- Q15: confirm whether the selected physical organizations provide a usable range. Do not claim that the lineitem ship-date index can accelerate an order-key predicate.
- Q6, Q9, and Q11: check for the loss of previously available MergeJoins caused by replacing sorted tables with B+-trees.

Review the implemented logic for reversed comparisons, single-sided ranges, multiple bounds, contradictory bounds, duplicate keys, and predicates that must not be used as index bounds.

Use the existing fifteen queries as the formal tests. Do not create a separate test suite or modify the expected outputs.

Record actual row counts, hashes, loading times, query times, join algorithms, index ranges, and individual physical plans.

Compare the three physical organizations and report which queries became faster, which became slower, and why. Distinguish measured results from expected behavior.

Do not mark an unexecuted query as passing.

Report all changed files and confirm that Stage 3 stayed within its permitted modification scope.

Stop after Stage 3 and report the actual results. Do not commit, push, or delete persistent data without my permission.

<your interactions with the AI for Stage 3 go here, as they happen>

---
