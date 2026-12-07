# A8 Stage 1 results: heap-file baseline

**Status: Stage 1 formally validated.** All fifteen official queries produced the expected row
count and hash against the full scale-factor-one TPC-H database, with every table stored as a heap
file and 1024 buffer pages. They passed both in one `All.sql` run and in fifteen separate runs.

## Environment

- **Machine:** Clear, jade.clear9.rice.edu. Run on 2026-12-06.
- **Build:** SCons option `1c` (clang++), `Build/bin/sqlUnitTest`.
- **Buffer pool:** 1024 pages of 128 KB (the default).
- **Database:** created and loaded from `Build/bin` with the supplied `Queries/CreateTables.sql` and
  `Queries/LoadTables.sql`. All eight tables are heap files (no `AS SORTED` / `AS BPLUSTREE` clauses).
- **Data location:** the professor-provided data was uploaded to `A8/TPC-H/`. `LoadTables.sql` reads
  `../../tpch/`, so the symlink `A8/tpch -> TPC-H` was added; the script was not edited. Neither the
  data nor the symlink is to be committed.

## Data files

| Table | .tbl size (bytes) | Records | Expected for SF1 |
|---|---:|---:|---:|
| customer | 24,357,279 | 150,000 | 150,000 ✓ |
| lineitem | 759,861,366 | 6,001,215 | 6,001,215 ✓ |
| nation | 2,103 | 25 | 25 ✓ |
| orders | 171,915,496 | 1,500,000 | 1,500,000 ✓ |
| part | 24,207,151 | 200,000 | 200,000 ✓ |
| partsupp | 118,812,986 | 800,000 | 800,000 ✓ |
| region | 396 | 5 | 5 ✓ |
| supplier | 1,408,798 | 10,000 | 10,000 ✓ |

Record counts are from `wc -l`, and the loader reported the same numbers.

## Load (heap files)

| Table | Organization | Load time (s) | .bin size (bytes) | Pages (128 KB) |
|---|---|---:|---:|---:|
| customer | heap | 0.551 | 26,869,760 | 205 |
| lineitem | heap | 13.866 | 965,607,424 | 7,367 |
| nation | heap | 0.000454 | 131,072 | 1 |
| orders | heap | 2.196 | 192,020,480 | 1,465 |
| part | heap | 0.306 | 27,787,264 | 212 |
| partsupp | heap | 0.837 | 125,304,832 | 956 |
| region | heap | 0.000224 | 131,072 | 1 |
| supplier | heap | 0.0179 | 1,572,864 | 12 |
| **Total** | | **17.78** (18.57 s wall clock for the whole script) | **1,339,424,768** | |

## Query results (1024 buffer pages)

The "All.sql time" column comes from one process running `Queries/All.sql`. The "Individual time"
column comes from running `Queries/N.sql` in its own process; each such run reloads the catalog and
starts with an empty buffer. Times are the program's own "Query time" output and include
optimization.

The two columns are **different measurement methods** and should not be mixed. In All.sql, later queries
can benefit from pages earlier queries left in the buffer; in individual runs every query starts cold.
Later performance comparisons (for example, Stage 2 against this baseline) should compare All.sql time
with All.sql time and individual time with individual time, using the same buffer size (1024 pages).

| Q | Rows | Hash | Expected rows / hash | Result | All.sql time (s) | Individual time (s) | Physical joins |
|---|---:|---|---|---|---:|---:|---|
| 1 | 1 | 0x1bfc07baf975ce23 | 1 / 0x1bfc07baf975ce23 | PASS | 1.797 | 1.708 | table scan only |
| 2 | 1057 | 0xe89b3c9161b6c3d2 | 1057 / 0xe89b3c9161b6c3d2 | PASS | 1.575 | 2.222 | table scan only |
| 3 | 1 | 0xb28021a22c0a3300 | 1 / 0xb28021a22c0a3300 | PASS | 0.419 | 0.962 | table scan only |
| 4 | 5 | 0x7d24e0190de13daf | 5 / 0x7d24e0190de13daf | PASS | 0.617 | 1.329 | table scan only |
| 5 | 1 | 0xdfb44c597d176c62 | 1 / 0xdfb44c597d176c62 | PASS | 1.649 | 2.484 | table scan only |
| 6 | 2 | 0xd1fa019452122848 | 2 / 0xd1fa019452122848 | PASS | 5.351 | 6.199 | 1 sort-merge |
| 7 | 119448 | 0xc1242232bbe1052d | 119448 / 0xc1242232bbe1052d | PASS | 0.552 | 1.200 | 4 scan |
| 8 | 2347 | 0xc6a4c46e8572cae6 | 2347 / 0xc6a4c46e8572cae6 | PASS | 6.509 | 7.430 | 1 sort-merge, 4 scan |
| 9 | 10000 | 0xf29274a8d8074c40 | 10000 / 0xf29274a8d8074c40 | PASS | 25.436 | 26.252 | 1 sort-merge, 3 scan |
| 10 | 155 | 0x683dc2aaf44911aa | 155 / 0x683dc2aaf44911aa | PASS | 0.421 | 0.599 | 5 scan (1 with no key) |
| 11 | 72172 | 0x11f64c9c8941708 | 72172 / 0x11f64c9c8941708 | PASS | 10.003 | 10.984 | 1 sort-merge, 3 scan |
| 12 | 1581 | 0x9b1fe230e3b1a5da | 1581 / 0x9b1fe230e3b1a5da | PASS | 2.841 | 3.491 | 6 scan |
| 13 | 97 | 0x7366492098b9c582 | 97 / 0x7366492098b9c582 | PASS | 0.401 | 0.787 | 1 scan |
| 14 | 36 | 0x3d65202ffc290432 | 36 / 0x3d65202ffc290432 | PASS | 0.243 | 0.457 | 2 scan |
| 15 | 6 | 0x5941f94d6acb4fff | 6 / 0x5941f94d6acb4fff | PASS | 6.041 | 6.390 | 1 sort-merge, 1 scan |

**All.sql total:** 64.6 s wall clock, including startup. **Passed: 15 / 15.**

## What the physical plans show

The plans are saved in `AILog/Stage1/physical/qN.physical.txt`, with each query's program output in
`qN.out`, for N = 1 to 15 (from the individual runs). `AILog/Stage1/all.log` is the complete All.sql
output (including the first rows of each result), and `create.log` / `load.log` are the table creation
and loading output.

| Q | Physical plan | Query output |
|---|---|---|
| 1 | [q1.physical.txt](AILog/Stage1/physical/q1.physical.txt) | [q1.out](AILog/Stage1/physical/q1.out) |
| 2 | [q2.physical.txt](AILog/Stage1/physical/q2.physical.txt) | [q2.out](AILog/Stage1/physical/q2.out) |
| 3 | [q3.physical.txt](AILog/Stage1/physical/q3.physical.txt) | [q3.out](AILog/Stage1/physical/q3.out) |
| 4 | [q4.physical.txt](AILog/Stage1/physical/q4.physical.txt) | [q4.out](AILog/Stage1/physical/q4.out) |
| 5 | [q5.physical.txt](AILog/Stage1/physical/q5.physical.txt) | [q5.out](AILog/Stage1/physical/q5.out) |
| 6 | [q6.physical.txt](AILog/Stage1/physical/q6.physical.txt) | [q6.out](AILog/Stage1/physical/q6.out) |
| 7 | [q7.physical.txt](AILog/Stage1/physical/q7.physical.txt) | [q7.out](AILog/Stage1/physical/q7.out) |
| 8 | [q8.physical.txt](AILog/Stage1/physical/q8.physical.txt) | [q8.out](AILog/Stage1/physical/q8.out) |
| 9 | [q9.physical.txt](AILog/Stage1/physical/q9.physical.txt) | [q9.out](AILog/Stage1/physical/q9.out) |
| 10 | [q10.physical.txt](AILog/Stage1/physical/q10.physical.txt) | [q10.out](AILog/Stage1/physical/q10.out) |
| 11 | [q11.physical.txt](AILog/Stage1/physical/q11.physical.txt) | [q11.out](AILog/Stage1/physical/q11.out) |
| 12 | [q12.physical.txt](AILog/Stage1/physical/q12.physical.txt) | [q12.out](AILog/Stage1/physical/q12.out) |
| 13 | [q13.physical.txt](AILog/Stage1/physical/q13.physical.txt) | [q13.out](AILog/Stage1/physical/q13.out) |
| 14 | [q14.physical.txt](AILog/Stage1/physical/q14.physical.txt) | [q14.out](AILog/Stage1/physical/q14.out) |
| 15 | [q15.physical.txt](AILog/Stage1/physical/q15.physical.txt) | [q15.out](AILog/Stage1/physical/q15.out) |

- **Join algorithm choice follows the half-buffer rule.**
  - SortMergeJoin was used only where both inputs exceed 512 pages: lineitem (7,367) joined with
    orders (1,465) in Q6, Q9, Q11 and Q15, and lineitem with partsupp (956) in Q8.
  - Every other join's smaller input was at most 512 pages, so it was a ScanJoin. In Q12, for
    example, lineitem (7,367 pages) is joined with a 1-page temporary table.
  - No join needed the block nested loop fallback.
- **Scan folding.** Every scan below a join was folded into it, with its selection predicate passed
  as that side's predicate. For example, in Q6 lineitem gets the shipmode/date predicates and orders
  gets `o_orderstatus = "F"`. Q1–Q5 are single-table scans and materialized one RegularSelection
  output each.
- **Self-joins and aliases.** Q9 (l1/l2 lineitem) and Q11 (l1/l2 lineitem) read the same base file
  through independent aliases. Q10 joins region with region and nation with nation the same way.
- **Residual predicates.**
  - The full final predicate is evaluated at every join. Q9's top join applies
    `!(== ([l2_l_suppkey], [l1_l_suppkey]))` together with the key equality.
  - Q10's last join keeps the OR predicate `c_nationkey = n2_nationkey OR n1_regionkey =
    n2_regionkey` as residual, and only `n2_regionkey = r2_regionkey` is used as a key.
  - Q10's region-with-region join has no usable key, so it is a ScanJoin with an empty key vector.
  - Q8's sort-merge uses the first qualifying key (`l_suppkey = ps_suppkey`), and
    `l_partkey = ps_partkey` is checked as a residual predicate.
- **Output counts** in the plans are counted by iterating over each materialized output. For each
  query, the root join's count is what the aggregation or projection consumed.
- **Temporary-table cleanup.** After the 15-query `All.sql` process and after all fifteen separate
  runs, `Build/bin` held only the eight base `.bin` files, `myCat`, `sqlUnitTest` and the last
  `physical.txt`. No `tempTable*`, `aggOut`, `out` or `tempFile` files were left behind.

## Disk quota

- Before loading, with the text files in place: 5,343 MB used of 10,240 MB.
- After loading and all query runs: 6,621 MB used. That leaves 3,619 MB under the soft limit and
  6,691 MB under the hard limit.

## Known limitations (from the Stage 1 review; none affected these results)

1. The ScanJoin plan line names the logical left and right inputs, not which side ScanJoin chose to
   hash.
2. The path that leaves a type-incompatible equality out of the keys cannot be reached from SQL,
   because the semantic checker rejects number/string comparisons.
3. The distributed SortMergeJoin keeps each group of equal-key rows in pinned pages. These queries'
   key groups are small.
4. The block nested loop join with `--pages 1` would leave no page for the inner input.
5. A double join key outside the int range is converted to int when hashed (undefined behaviour in
   C++). The TPC-H keys are ints.


---

# A8 Stage 2 results: sorted tables and the merge join

**Status: Stage 2 validated.** The Stage 2 code passed all fifteen official queries (row count and hash)
against the Stage 1 heap database (regression) and against the new database in which lineitem and
orders are sorted files, both in one `All.sql` run and in fifteen separate runs, with 1024 buffer pages.
The Stage 1 section above is unchanged and remains the heap baseline.

## Modified implementation files

| File | Responsibility |
|---|---|
| `Main/SQLTest/source/main.cc` (only the marked Stage 2 sorted-load branch) | Loads an `AS SORTED ON att` table: rejects a nonempty target or an unreadable text file without changing anything; otherwise loads the text file into a uniquely named temporary heap staging table (keeping the statistics `loadFromTextFile()` returns), sorts it with the supplied TPMMS `sort(runSizeFor(myMgr), staging, target, comparator, lhs, rhs)` ascending on `[att]` into the empty target, and deletes the staging table with `killTable()`. |
| `Main/RelOps/source/MergeJoin.cc` | `MergeJoin::run()`: one forward pass over each already-sorted input, applying each side's selection while reading; equal-key left groups are buffered in unpinned (spillable) anonymous pages and joined with every matching right record under the full final predicate; no sorting. |
| `Main/Execution/source/MyDB_LogicalOps.cc` | Records each operator output's known sort order (`setSortAtt`); chooses MergeJoin when the first equality whose two plain-attribute operands equal the inputs' known sort attributes exists, otherwise the Stage 1 rule; reports input and output orders in `physical.txt`. |

No other existing file was changed; `Queries/` is unchanged.

### Sort-order rules as implemented

- A base table is sorted on `getSortAtt()` only if its file type is `sorted`. Heap and B+-tree tables are not sorted.
- Table scan (RegularSelection) and folded scans keep the input order if that attribute is in the output schema.
- MergeJoin and SortMergeJoin outputs are ordered on the merge key: the left attribute if it is in the output, else the right one, else none.
- ScanJoin and the Stage 1 Block Nested Loop Join outputs have no guaranteed order ("not sorted").
- Aggregate output (Execute.cc, unchanged) has no guaranteed order.

### Loading restrictions (student decision)

- **Nonempty sorted target:** `LOAD` into a sorted table that already contains records (checked by iterating the table, not from its page count) is rejected with an error. The file, sort attribute, tuple count and distinct-value statistics are left unchanged, and no staging table is created. This differs from the heap path, where `loadFromTextFile()` empties the table and reloads it.
- **Missing text file:** if the text file cannot be opened, the load is rejected the same way; no zero statistics are written to the catalog.

## Heap regression (Stage 2 code, Stage 1 heap database)

Run on the eight heap tables and catalog from Stage 1 before they were replaced. Evidence:
`AILog/Stage2/heap-regression/`. This is a separate measurement from the Stage 1 benchmark.

| Q | Expected rows / hash | All.sql rows / hash | Individual rows / hash | Result | All.sql time (s) | Individual time (s) | Plan | Output |
|---|---|---|---|---|---:|---:|---|---|
| 1 | 1 / 0x1bfc07baf975ce23 | 1 / 0x1bfc07baf975ce23 | 1 / 0x1bfc07baf975ce23 | PASS | 1.885 | 1.764 | [q1.physical.txt](AILog/Stage2/heap-regression/physical/q1.physical.txt) | [q1.out](AILog/Stage2/heap-regression/physical/q1.out) |
| 2 | 1057 / 0xe89b3c9161b6c3d2 | 1057 / 0xe89b3c9161b6c3d2 | 1057 / 0xe89b3c9161b6c3d2 | PASS | 1.654 | 2.210 | [q2.physical.txt](AILog/Stage2/heap-regression/physical/q2.physical.txt) | [q2.out](AILog/Stage2/heap-regression/physical/q2.out) |
| 3 | 1 / 0xb28021a22c0a3300 | 1 / 0xb28021a22c0a3300 | 1 / 0xb28021a22c0a3300 | PASS | 0.449 | 0.901 | [q3.physical.txt](AILog/Stage2/heap-regression/physical/q3.physical.txt) | [q3.out](AILog/Stage2/heap-regression/physical/q3.out) |
| 4 | 5 / 0x7d24e0190de13daf | 5 / 0x7d24e0190de13daf | 5 / 0x7d24e0190de13daf | PASS | 0.603 | 1.181 | [q4.physical.txt](AILog/Stage2/heap-regression/physical/q4.physical.txt) | [q4.out](AILog/Stage2/heap-regression/physical/q4.out) |
| 5 | 1 / 0xdfb44c597d176c62 | 1 / 0xdfb44c597d176c62 | 1 / 0xdfb44c597d176c62 | PASS | 1.583 | 2.571 | [q5.physical.txt](AILog/Stage2/heap-regression/physical/q5.physical.txt) | [q5.out](AILog/Stage2/heap-regression/physical/q5.out) |
| 6 | 2 / 0xd1fa019452122848 | 2 / 0xd1fa019452122848 | 2 / 0xd1fa019452122848 | PASS | 6.619 | 6.178 | [q6.physical.txt](AILog/Stage2/heap-regression/physical/q6.physical.txt) | [q6.out](AILog/Stage2/heap-regression/physical/q6.out) |
| 7 | 119448 / 0xc1242232bbe1052d | 119448 / 0xc1242232bbe1052d | 119448 / 0xc1242232bbe1052d | PASS | 0.586 | 1.320 | [q7.physical.txt](AILog/Stage2/heap-regression/physical/q7.physical.txt) | [q7.out](AILog/Stage2/heap-regression/physical/q7.out) |
| 8 | 2347 / 0xc6a4c46e8572cae6 | 2347 / 0xc6a4c46e8572cae6 | 2347 / 0xc6a4c46e8572cae6 | PASS | 6.916 | 7.285 | [q8.physical.txt](AILog/Stage2/heap-regression/physical/q8.physical.txt) | [q8.out](AILog/Stage2/heap-regression/physical/q8.out) |
| 9 | 10000 / 0xf29274a8d8074c40 | 10000 / 0xf29274a8d8074c40 | 10000 / 0xf29274a8d8074c40 | PASS | 29.419 | 26.785 | [q9.physical.txt](AILog/Stage2/heap-regression/physical/q9.physical.txt) | [q9.out](AILog/Stage2/heap-regression/physical/q9.out) |
| 10 | 155 / 0x683dc2aaf44911aa | 155 / 0x683dc2aaf44911aa | 155 / 0x683dc2aaf44911aa | PASS | 0.421 | 1.025 | [q10.physical.txt](AILog/Stage2/heap-regression/physical/q10.physical.txt) | [q10.out](AILog/Stage2/heap-regression/physical/q10.out) |
| 11 | 72172 / 0x11f64c9c8941708 | 72172 / 0x11f64c9c8941708 | 72172 / 0x11f64c9c8941708 | PASS | 10.354 | 10.857 | [q11.physical.txt](AILog/Stage2/heap-regression/physical/q11.physical.txt) | [q11.out](AILog/Stage2/heap-regression/physical/q11.out) |
| 12 | 1581 / 0x9b1fe230e3b1a5da | 1581 / 0x9b1fe230e3b1a5da | 1581 / 0x9b1fe230e3b1a5da | PASS | 2.531 | 3.509 | [q12.physical.txt](AILog/Stage2/heap-regression/physical/q12.physical.txt) | [q12.out](AILog/Stage2/heap-regression/physical/q12.out) |
| 13 | 97 / 0x7366492098b9c582 | 97 / 0x7366492098b9c582 | 97 / 0x7366492098b9c582 | PASS | 0.268 | 0.758 | [q13.physical.txt](AILog/Stage2/heap-regression/physical/q13.physical.txt) | [q13.out](AILog/Stage2/heap-regression/physical/q13.out) |
| 14 | 36 / 0x3d65202ffc290432 | 36 / 0x3d65202ffc290432 | 36 / 0x3d65202ffc290432 | PASS | 0.165 | 0.474 | [q14.physical.txt](AILog/Stage2/heap-regression/physical/q14.physical.txt) | [q14.out](AILog/Stage2/heap-regression/physical/q14.out) |
| 15 | 6 / 0x5941f94d6acb4fff | 6 / 0x5941f94d6acb4fff | 6 / 0x5941f94d6acb4fff | PASS | 5.552 | 6.363 | [q15.physical.txt](AILog/Stage2/heap-regression/physical/q15.physical.txt) | [q15.out](AILog/Stage2/heap-regression/physical/q15.out) |

**All.sql:** 70.8 s wall clock. **Passed: 15 / 15.** The join algorithms and plan shapes were the same as
in Stage 1 for every query, MergeJoin was never selected, every heap base table was reported "not sorted",
and the only "sorted on" outputs were SortMergeJoin outputs (Q6, Q8, Q9, Q11, Q15). No temporary files
were left in `Build/bin`.

## Preliminary sorted-load and MergeJoin checks

Run in the session scratchpad (outside the home quota) on customer, supplier, nation and region from
`A8/TPC-H`. Evidence: `AILog/Stage2/preliminary/` (CREATE scripts, test SQL, outputs, plans).

- Loads with customer sorted on `c_nationkey`, supplier on `s_nationkey`, nation on `n_nationkey`, at
  1024 pages and at 16 pages (8-page runs, so a multi-run TPMMS): all files globally ordered; catalog
  statistics identical to a heap load except file type and sort attribute; no staging or temporary file left.
- Rejections: a second `LOAD` into a loaded sorted table and a `LOAD` from a nonexistent file were both
  rejected; the file checksum and catalog were unchanged.
- Seven join queries (`t1`–`t7`) gave the same row counts and hashes on the heap database (ScanJoin) and on
  both sorted databases (MergeJoin). They cover a many-to-many join with ~6,000-record (~9-page) left groups
  under a 16-page buffer, a three-way join where a propagated intermediate order enabled a second MergeJoin,
  an empty input, a second equality kept as a residual, a self-join through aliases, and an ordered table scan.

## Database replacement (authorized)

Checks before replacement: Stage 1 commit `8fee970` in local history and at `origin/main`; this file's
Stage 1 benchmark and all thirty Stage 1 plan/output files present; the eight text files' sizes and line
counts as recorded above; `tpch` resolving to `A8/TPC-H`; no `sqlUnitTest` process and no open files in
`Build/bin`. Then exactly nine files were deleted by full path: the eight Stage 1 `.bin` files and `myCat`.

## Sorted-table database

- **Organizations:** lineitem `AS SORTED ON l_orderkey`, orders `AS SORTED ON o_orderkey`; the other six
  tables are heap files.
- **CREATE script:** [`AILog/Stage2/sorted/CreateTablesSorted.sql`](AILog/Stage2/sorted/CreateTablesSorted.sql),
  identical to `Queries/CreateTables.sql` except for those two clauses. Loaded with the supplied
  `Queries/LoadTables.sql` from `Build/bin`.

| Table | Organization | Load time (s) | .bin size (bytes) | Pages (128 KB) |
|---|---|---:|---:|---:|
| customer | heap | 0.532 | 26,869,760 | 205 |
| lineitem | sorted on l_orderkey | 47.385 | 965,607,424 | 7,367 |
| nation | heap | 0.00134 | 131,072 | 1 |
| orders | sorted on o_orderkey | 9.288 | 192,020,480 | 1,465 |
| part | heap | 0.434 | 27,787,264 | 212 |
| partsupp | heap | 1.487 | 125,304,832 | 956 |
| region | heap | 0.000524 | 131,072 | 1 |
| supplier | heap | 0.0317 | 1,572,864 | 12 |
| **Total** | | **59.16** (63.18 s wall clock for the whole script) | **1,339,424,768** | |

File sizes and page counts are the same as the heap files. Staging tables and `tempFile` were removed
when loading finished.

### Sort-order and statistics verification

- A read-only checker ([`verify_sorted.py`](AILog/Stage2/sorted/verify_sorted.py)) walked every record of
  every page in file order: lineitem 6,001,215 records over 7,367 pages and orders 1,500,000 records over
  1,465 pages, **0 order violations** in each, including across page boundaries (1,500,000 distinct keys
  in both). Output: `AILog/Stage2/sorted/verify_lineitem.txt`, `verify_orders.txt`.
- The catalog statistics (tuple counts, distinct-value counts, last pages) were compared with a heap load of
  the same eight text files made in the scratchpad: identical except `fileType` and `sortAtt` of lineitem
  and orders.
- That heap load also showed that `lineitem.tbl` is already in `l_orderkey` order in the text file (0
  violations). The Stage 1 heap file was therefore physically ordered too, but a heap organization does not
  guarantee any order, so nothing could rely on it.

### Correctness (1024 buffer pages)

Evidence: `AILog/Stage2/sorted/`.

| Q | Expected rows / hash | All.sql rows / hash | Individual rows / hash | Result | All.sql time (s) | Individual time (s) | Plan | Output |
|---|---|---|---|---|---:|---:|---|---|
| 1 | 1 / 0x1bfc07baf975ce23 | 1 / 0x1bfc07baf975ce23 | 1 / 0x1bfc07baf975ce23 | PASS | 1.843 | 1.754 | [q1.physical.txt](AILog/Stage2/sorted/physical/q1.physical.txt) | [q1.out](AILog/Stage2/sorted/physical/q1.out) |
| 2 | 1057 / 0xe89b3c9161b6c3d2 | 1057 / 0xe89b3c9161b6c3d2 | 1057 / 0xe89b3c9161b6c3d2 | PASS | 1.629 | 2.112 | [q2.physical.txt](AILog/Stage2/sorted/physical/q2.physical.txt) | [q2.out](AILog/Stage2/sorted/physical/q2.out) |
| 3 | 1 / 0xb28021a22c0a3300 | 1 / 0xb28021a22c0a3300 | 1 / 0xb28021a22c0a3300 | PASS | 0.428 | 0.563 | [q3.physical.txt](AILog/Stage2/sorted/physical/q3.physical.txt) | [q3.out](AILog/Stage2/sorted/physical/q3.out) |
| 4 | 5 / 0x7d24e0190de13daf | 5 / 0x7d24e0190de13daf | 5 / 0x7d24e0190de13daf | PASS | 0.588 | 0.907 | [q4.physical.txt](AILog/Stage2/sorted/physical/q4.physical.txt) | [q4.out](AILog/Stage2/sorted/physical/q4.out) |
| 5 | 1 / 0xdfb44c597d176c62 | 1 / 0xdfb44c597d176c62 | 1 / 0xdfb44c597d176c62 | PASS | 1.496 | 2.465 | [q5.physical.txt](AILog/Stage2/sorted/physical/q5.physical.txt) | [q5.out](AILog/Stage2/sorted/physical/q5.out) |
| 6 | 2 / 0xd1fa019452122848 | 2 / 0xd1fa019452122848 | 2 / 0xd1fa019452122848 | PASS | 1.931 | 3.093 | [q6.physical.txt](AILog/Stage2/sorted/physical/q6.physical.txt) | [q6.out](AILog/Stage2/sorted/physical/q6.out) |
| 7 | 119448 / 0xc1242232bbe1052d | 119448 / 0xc1242232bbe1052d | 119448 / 0xc1242232bbe1052d | PASS | 0.557 | 1.384 | [q7.physical.txt](AILog/Stage2/sorted/physical/q7.physical.txt) | [q7.out](AILog/Stage2/sorted/physical/q7.out) |
| 8 | 2347 / 0xc6a4c46e8572cae6 | 2347 / 0xc6a4c46e8572cae6 | 2347 / 0xc6a4c46e8572cae6 | PASS | 6.222 | 7.197 | [q8.physical.txt](AILog/Stage2/sorted/physical/q8.physical.txt) | [q8.out](AILog/Stage2/sorted/physical/q8.out) |
| 9 | 10000 / 0xf29274a8d8074c40 | 10000 / 0xf29274a8d8074c40 | 10000 / 0xf29274a8d8074c40 | PASS | 8.360 | 6.237 | [q9.physical.txt](AILog/Stage2/sorted/physical/q9.physical.txt) | [q9.out](AILog/Stage2/sorted/physical/q9.out) |
| 10 | 155 / 0x683dc2aaf44911aa | 155 / 0x683dc2aaf44911aa | 155 / 0x683dc2aaf44911aa | PASS | 0.406 | 0.529 | [q10.physical.txt](AILog/Stage2/sorted/physical/q10.physical.txt) | [q10.out](AILog/Stage2/sorted/physical/q10.out) |
| 11 | 72172 / 0x11f64c9c8941708 | 72172 / 0x11f64c9c8941708 | 72172 / 0x11f64c9c8941708 | PASS | 9.513 | 5.382 | [q11.physical.txt](AILog/Stage2/sorted/physical/q11.physical.txt) | [q11.out](AILog/Stage2/sorted/physical/q11.out) |
| 12 | 1581 / 0x9b1fe230e3b1a5da | 1581 / 0x9b1fe230e3b1a5da | 1581 / 0x9b1fe230e3b1a5da | PASS | 2.441 | 3.360 | [q12.physical.txt](AILog/Stage2/sorted/physical/q12.physical.txt) | [q12.out](AILog/Stage2/sorted/physical/q12.out) |
| 13 | 97 / 0x7366492098b9c582 | 97 / 0x7366492098b9c582 | 97 / 0x7366492098b9c582 | PASS | 0.265 | 0.790 | [q13.physical.txt](AILog/Stage2/sorted/physical/q13.physical.txt) | [q13.out](AILog/Stage2/sorted/physical/q13.out) |
| 14 | 36 / 0x3d65202ffc290432 | 36 / 0x3d65202ffc290432 | 36 / 0x3d65202ffc290432 | PASS | 0.165 | 0.461 | [q14.physical.txt](AILog/Stage2/sorted/physical/q14.physical.txt) | [q14.out](AILog/Stage2/sorted/physical/q14.out) |
| 15 | 6 / 0x5941f94d6acb4fff | 6 / 0x5941f94d6acb4fff | 6 / 0x5941f94d6acb4fff | PASS | 0.976 | 1.465 | [q15.physical.txt](AILog/Stage2/sorted/physical/q15.physical.txt) | [q15.out](AILog/Stage2/sorted/physical/q15.out) |

**All.sql:** 37.3 s wall clock. **Passed: 15 / 15.**

## Query times and join algorithms

Times are the program's "Query time" (seconds). All.sql columns come from one process running
`Queries/All.sql`; individual columns from one process per query (cold buffer). The two methods are
compared only with themselves.

| Q | S1 All | Reg All | Sorted All | S1 ind | Reg ind | Sorted ind | heap joins | sorted joins |
| 1 | 1.797 | 1.885 | 1.843 | 1.708 | 1.764 | 1.754 | table scan only | table scan only |
| 2 | 1.575 | 1.654 | 1.629 | 2.222 | 2.210 | 2.112 | table scan only | table scan only |
| 3 | 0.419 | 0.449 | 0.428 | 0.962 | 0.901 | 0.563 | table scan only | table scan only |
| 4 | 0.617 | 0.603 | 0.588 | 1.329 | 1.181 | 0.907 | table scan only | table scan only |
| 5 | 1.649 | 1.583 | 1.496 | 2.484 | 2.571 | 2.465 | table scan only | table scan only |
| 6 | 5.351 | 6.619 | 1.931 | 6.199 | 6.178 | 3.093 | 1 sort-merge | 1 merge |
| 7 | 0.552 | 0.586 | 0.557 | 1.200 | 1.320 | 1.384 | 4 scan | 4 scan |
| 8 | 6.509 | 6.916 | 6.222 | 7.430 | 7.285 | 7.197 | 1 sort-merge, 4 scan | 1 sort-merge, 4 scan |
| 9 | 25.436 | 29.419 | 8.360 | 26.252 | 26.785 | 6.237 | 1 sort-merge, 3 scan | 1 merge, 3 scan |
| 10 | 0.421 | 0.421 | 0.406 | 0.599 | 1.025 | 0.529 | 5 scan | 5 scan |
| 11 | 10.003 | 10.354 | 9.513 | 10.984 | 10.857 | 5.382 | 1 sort-merge, 3 scan | 2 merge, 2 scan |
| 12 | 2.841 | 2.531 | 2.441 | 3.491 | 3.509 | 3.360 | 6 scan | 6 scan |
| 13 | 0.401 | 0.268 | 0.265 | 0.787 | 0.758 | 0.790 | 1 scan | 1 scan |
| 14 | 0.243 | 0.165 | 0.165 | 0.457 | 0.474 | 0.461 | 2 scan | 2 scan |
| 15 | 6.041 | 5.552 | 0.976 | 6.390 | 6.363 | 1.465 | 1 sort-merge, 1 scan | 1 merge, 1 scan |

(S1 = Stage 1 heap benchmark; Reg = Stage 2 code on the heap database; Sorted = Stage 2 code on the sorted
database. Join columns: Stage 1 heap plans and sorted-database plans.)

## Performance analysis (Stage 1 heap vs. Stage 2 sorted)

| Measurement (same method on both sides) | Stage 1 (s) | Stage 2 (s) | Speedup | Reduction |
|---|---:|---:|---:|---:|
| All.sql wall clock | 64.6 | 37.3 | 1.73× | 42.2% |
| Sum of the fifteen separate-run query times | 72.5 | 37.7 | 1.92× | 48.0% |
| Q6, separate run | 6.2 | 3.1 | 2.00× | 50.1% |
| Q9, separate run | 26.3 | 6.2 | 4.21× | 76.2% |
| Q11, separate run | 11.0 | 5.4 | 2.04× | 51.0% |
| Q15, separate run | 6.4 | 1.5 | 4.36× | 77.1% |

Speedups and reductions are computed from the unrounded measurements (for example 26.252 s and 6.237 s
for Q9). The other queries changed little; their plans are the same as on the heap database.

**Loading trade-off.** Loading took 18.6 s (wall clock) for the heap database and 63.2 s for the sorted
database, an extra 44.6 s, almost all of it in the lineitem (47.4 s vs. 13.9 s) and orders (9.3 s vs.
2.2 s) sorts. One All.sql execution saves 64.6 − 37.3 = 27.3 s. The break-even point is 44.6 / 27.3 ≈ 1.63
workload executions: under these measured conditions, about two complete workloads pay back the extra
loading cost. This assumes similar execution times on later runs and ignores the cost of later updates
(which, for a sorted table, are not supported by this implementation except into an empty table).

## Physical-plan findings

- **Q6:** MergeJoin of lineitem and orders on `l_l_orderkey = o_o_orderkey`. Neither key survives into the
  output, so the output is marked not sorted.
- **Q9:** MergeJoin of lineitem (l1) and orders; its output keeps and is marked sorted on `l1_l_orderkey`.
  The next join (with supplier/nation) is a ScanJoin, whose output is not sorted, so the top join with the
  second lineitem (l2, sorted on `l2_l_orderkey`) is a ScanJoin.
- **Q11:** MergeJoin of lineitem (l2) and orders. `l2_l_orderkey` is projected away, so the output is
  recorded as sorted on the surviving right key `o_o_orderkey` (its schema is `o_o_orderkey, o_o_custkey`).
  That enables a second MergeJoin with lineitem (l1) on `l1_l_orderkey = o_o_orderkey`, whose output keeps
  only `o_o_custkey` and is not sorted.
- **Q15:** MergeJoin of lineitem and orders replaces the SortMergeJoin of Stage 1.
- **Q8:** still a SortMergeJoin: its large join is lineitem with partsupp on supplier/part keys, which match
  no declared sort attribute.
- ScanJoin and Block Nested Loop Join outputs never carry a sort order. No query needed the Block Nested
  Loop Join.
- **Q11 timing discrepancy:** separate run 11.0 s → 5.4 s, but inside All.sql only 10.0 s → 9.5 s. The cause
  has not been investigated and no explanation is claimed.

## Disk quota

- Before the database replacement: 6,626 MB used of 10,240 MB (soft) / 13,312 MB (hard).
- After deleting the nine Stage 1 files: 5,349 MB.
- During the sorted load, `quota` was sampled every 2 s, but each call was slow, so **only three samples**
  were recorded (5,810, 5,810 and 6,297 MB; `AILog/Stage2/sorted/quota-during-load.log`). The largest
  sample is not a confirmed peak: usage between samples (for example while the lineitem staging table, the
  sort's spilled runs and the sorted target all existed) was not measured.
- After loading and all runs: 6,626–6,627 MB.

## Known limitations (Stage 2)

1. Loading into a sorted table is supported only when the table has no records (student decision).
2. The order a temporary table claims is execution metadata only; its file type stays heap.
3. MergeJoin requires one equality whose two operands are plain attributes equal to the two inputs' known
   sort attributes; an equality over expressions never qualifies, and only the first qualifying equality is
   used as the merge key.
4. Q11's All.sql timing is not explained (above).
5. The loading peak disk use was not measured (above).
6. The Stage 1 limitations listed above still apply.

# A8 Stage 3 results: B+-tree range selection

**Status: Stage 3 validated.** On the B+-tree database (below), the Stage 3 code passed all fifteen
official queries (row count and hash), both in one `Queries/All.sql` run and in fifteen separate runs,
with 1024 buffer pages (`AILog/Stage3/bplustree/compare.txt`: `passed 15 /15; All.sql results: 15`). It
also passed 15 / 15 on the Stage 2 sorted database and on a full heap database before the reload.

## Implementation (modified file scope)

Only `Main/Execution/source/MyDB_LogicalOps.cc` was changed in Stage 3 (no new files). `BPlusSelection`,
the B+-tree implementation, `MergeJoin.cc`, `main.cc` and all other files are unchanged.

| Part | Responsibility |
|---|---|
| `analyzeIndexRange(table, predicates)` | Decides whether a scan has a usable B+-tree range and computes its typed inclusive bounds. The table scan and the join both call it, so they cannot disagree. |
| `openAliasedBPlus(ctx, inputSpec)` | Builds a `MyDB_BPlusTreeReaderWriter` over the stored tree through the scan's aliased table (same file, root location and last page; aliased attribute names and index attribute). The stored table and its reader-writer are not changed. |
| `LogicalTableScan::execute` | With a usable range: `BPlusSelection` (aliased tree, temporary output, low, high, complete predicate, projections), output marked not sorted. With a contradictory range: an empty temporary output, base table not read. Otherwise the Stage 1/2 RegularSelection path. |
| `LogicalJoin::execute` (`prepareInput`) | A direct scan child with a usable range (including a contradictory one) is executed and materialized; the join gets `bool[true]` for that side, the materialized table's page count and "not sorted", and kills the table afterwards. Any other scan child is folded as in Stage 1. |

### Index range extraction rules

- Only a table with file type `bplustree`; the index attribute is the aliased table's `getSortAtt()`.
- Only top-level conjuncts of the form `att = c`, `att < c`, `att > c`, or the same with the constant on the
  left (normalized by reversing `<` / `>`), where `att` is exactly the aliased index attribute and `c` is a
  literal of a matching kind (INT or DOUBLE for an int/double key, STRING for a string key).
- Not used for bounds: disjunctions, negations, `<>`, comparisons between attributes, comparisons on other
  attributes, arithmetic on the index attribute.
- Constants are evaluated with the record computation of the same literal text the predicate uses.
- The greatest lower bound and the smallest upper bound are kept (`=` gives both).
- An int key with a double literal: lower bound rounded up, upper bound rounded down, clamped to the int
  range; this is exact and never excludes a matching record.
- Missing endpoints: `numeric_limits<int>` / `numeric_limits<double>` lowest and max; for strings `""` and
  `MyDB_StringAttType::createAttMax()` (`~~~~~~~~~`), which is the same sentinel the B+-tree uses for its own
  maximum key.

### Inclusive bounds, strict predicates and contradictions

The range passed to `BPlusSelection` is inclusive; the complete original predicate is always applied as
well, so `key > 100 AND key < 200` reads `[100, 200]` and the predicate removes 100 and 200. If the lower
bound exceeds the upper bound (for example `key = 5 AND key = 6`) the range is reported as empty and the base
table is not read; inside a join the empty materialized table is still used as that input.

### Sort order

A B+-tree base table is never physically sorted (only file type `sorted` is), its `getSortAtt()` is kept as
the index key, and every `BPlusSelection` output is marked not sorted.

## Pre-reload regressions (Stage 3 code)

| Database | Evidence | Result | All.sql wall clock | Plans |
|---|---|---|---:|---|
| Stage 2 sorted database (`Build/bin`) | `AILog/Stage3/sorted-regression/` | 15 / 15 in All.sql and separate runs | 38.9 s | same shapes as Stage 2 for all 15 |
| Full heap database (scratch copy in tmpfs, from the Stage 2 statistics check) | `AILog/Stage3/heap-regression/` | 15 / 15 in All.sql and separate runs | 63.4 s | same shapes as Stage 1 for all 15 |

## Preliminary B+-tree checks

Run in tmpfs (outside the home quota) on part `ON p_partkey`, partsupp `ON ps_partkey`, customer
`ON c_acctbal` (double key) and supplier `ON s_name` (string key), each result compared with the same query
on the full heap database. Evidence: `AILog/Stage3/preliminary/` (`tests.txt`, `pNN.sql`, outputs, plans).
All 17 match.

| Test | What it checks | Plan | Rows |
|---|---|---|---:|
| p01 | `key = 100` | B+-tree `[100, 100]` | 1 |
| p02 | `100 > key` (reversed, one-sided) | B+-tree `[-2147483648, 100]` | 99 |
| p03 | three bounds, strict endpoints | B+-tree `[1005, 1010]` | 4 |
| p04 | `key = 5 AND key = 6` | empty range `[6, 5]`, table not read | 0 |
| p05 | duplicate keys (`ps_partkey = 77`) | B+-tree `[77, 77]` | 4 |
| p06 | OR | table scan (no range) | 19 |
| p07 | NOT and arithmetic on the key | table scan (no range) | 7 |
| p08 | attribute = attribute | table scan (no range) | 0 |
| p09 | double literals on an int key | B+-tree `[4, 10]` | 7 |
| p10 | double key, two strict bounds | B+-tree `[9990, 9995.5]` | 83 |
| p11 | string key equality | B+-tree `[Supplier#000000010, Supplier#000000010]` | 1 |
| p12 | string key lower bound only | B+-tree `[Supplier#000009990, ~~~~~~~~~]` | 10 |
| p13 | join, both sides indexed | both materialized, ScanJoin on actual pages (1 and 86) | 36 |
| p14 | join, contradictory index side | empty materialized input; other side folded | 0 |
| p15 | join, B+-trees without a usable range | both folded (`bplustree file, not sorted`) | 1 |
| p16 | `int key = 2.5` | empty range `[3, 2]` | 0 |
| p17 | upper bound beyond the int range | B+-tree `[199995, 2147483647]` | 5 |

## Database replacement (authorized)

- **Organizations (student decision):** lineitem `AS BPLUSTREE ON l_shipdate`, orders
  `AS BPLUSTREE ON o_orderdate`, part `AS BPLUSTREE ON p_partkey`, partsupp `AS BPLUSTREE ON ps_partkey`;
  customer, supplier, nation and region heap. No other index or storage experiment was run on the home
  file system. Schema script: `AILog/Stage3/bplustree/CreateTablesBPlusTree.sql`.
- Prerequisites were checked first (build, all eight `.tbl` files and the `tpch` link present, quota). The
  nine Stage 2 files `lineitem.bin`, `orders.bin`, `part.bin`, `partsupp.bin`, `customer.bin`,
  `supplier.bin`, `nation.bin`, `region.bin` and `myCat` in `Build/bin` were deleted by exact literal
  path; nothing else was removed.
- Loaded from `Build/bin` with `./sqlUnitTest` and 1024 buffer pages (`create.log`, `load.log`).

## B+-tree database

| Table | Organization | Load time (s) | `.bin` bytes | Pages (lastPage + 1) | Root page | Heap pages (Stage 1) |
|---|---|---:|---:|---:|---:|---:|
| customer | heap | 0.553 | 26,869,760 | 205 | – | 205 |
| lineitem | B+-tree on l_shipdate | 1858.080 | 1,784,676,352 | 13,616 | 6,243 | 7,367 |
| nation | heap | 0.001 | 131,072 | 1 | – | 1 |
| orders | B+-tree on o_orderdate | 110.631 | 284,295,168 | 2,169 | 0 | 1,465 |
| part | B+-tree on p_partkey | 3.381 | 55,443,456 | 423 | 0 | 212 |
| partsupp | B+-tree on ps_partkey | 42.905 | 249,692,160 | 1,905 | 0 | 956 |
| region | heap | 0.001 | 131,072 | 1 | – | 1 |
| supplier | heap | 0.017 | 1,572,864 | 12 | – | 12 |
| **Total** | | **2015.57** (33 min 35.979 s wall clock for the whole script) | **2,402,811,904** | | | |

- Root page and index attribute (`l_shipdate`, `o_orderdate`, `p_partkey`, `ps_partkey`) are the catalog's
  `rootLocation` and `sortAtt`. (The other three trees report root page 0; that is the value the supplied
  B+-tree stores.)
- **Catalog check:** compared with the heap catalog built from the same text files, only `fileType`,
  `lastPage`, `rootLocation` and `sortAtt` differ. Tuple counts and per-attribute distinct-value counts are
  identical, so the optimizer's size estimates are the same as in Stages 1 and 2; only the page counts it
  sees (larger B+-tree files) differ.
- **Storage overhead (measured):** 2,402,811,904 bytes against 1,339,424,768 bytes for the heap (and sorted)
  database: 1.79× as large, i.e. about 79.4% more storage than Stage 1, an extra 1,063,387,136 bytes
  (about 1.06 GB). The four B+-tree files have 1.48–
  2.00× the pages of their heap versions (lineitem 1.85×).
- **Load cost (measured):** 2015.98 s wall clock against 18.57 s (Stage 1 heap) and 63.18 s (Stage 2
  sorted); lineitem alone took 1858 s (31 minutes).
- **Records loaded** (`load.log`): customer 150,000; lineitem 6,001,215; nation 25; orders 1,500,000;
  part 200,000; partsupp 800,000; region 5; supplier 10,000, the expected TPC-H counts.

## Correctness (1024 buffer pages)

| Run | Evidence | Result |
|---|---|---|
| All.sql (one process) | `AILog/Stage3/bplustree/all.log` | 15 / 15 match row count and hash; 1 min 7.296 s wall clock |
| Fifteen separate runs | `AILog/Stage3/bplustree/physical/qN.out`, `qN.physical.txt` | 15 / 15 match |
| Comparison | `AILog/Stage3/bplustree/compare.txt` | `passed 15 /15; All.sql results: 15` |

Expected (Stage 1 reference, PROMPTS.md section 8) and actual row counts and hashes:

| Q | Expected rows | Expected hash | All.sql rows | All.sql hash | Separate rows | Separate hash | Result |
|---|---:|---|---:|---|---:|---|---|
| 1 | 1 | `0x1bfc07baf975ce23` | 1 | `0x1bfc07baf975ce23` | 1 | `0x1bfc07baf975ce23` | PASS |
| 2 | 1,057 | `0xe89b3c9161b6c3d2` | 1,057 | `0xe89b3c9161b6c3d2` | 1,057 | `0xe89b3c9161b6c3d2` | PASS |
| 3 | 1 | `0xb28021a22c0a3300` | 1 | `0xb28021a22c0a3300` | 1 | `0xb28021a22c0a3300` | PASS |
| 4 | 5 | `0x7d24e0190de13daf` | 5 | `0x7d24e0190de13daf` | 5 | `0x7d24e0190de13daf` | PASS |
| 5 | 1 | `0xdfb44c597d176c62` | 1 | `0xdfb44c597d176c62` | 1 | `0xdfb44c597d176c62` | PASS |
| 6 | 2 | `0xd1fa019452122848` | 2 | `0xd1fa019452122848` | 2 | `0xd1fa019452122848` | PASS |
| 7 | 119,448 | `0xc1242232bbe1052d` | 119,448 | `0xc1242232bbe1052d` | 119,448 | `0xc1242232bbe1052d` | PASS |
| 8 | 2,347 | `0xc6a4c46e8572cae6` | 2,347 | `0xc6a4c46e8572cae6` | 2,347 | `0xc6a4c46e8572cae6` | PASS |
| 9 | 10,000 | `0xf29274a8d8074c40` | 10,000 | `0xf29274a8d8074c40` | 10,000 | `0xf29274a8d8074c40` | PASS |
| 10 | 155 | `0x683dc2aaf44911aa` | 155 | `0x683dc2aaf44911aa` | 155 | `0x683dc2aaf44911aa` | PASS |
| 11 | 72,172 | `0x11f64c9c8941708` | 72,172 | `0x11f64c9c8941708` | 72,172 | `0x11f64c9c8941708` | PASS |
| 12 | 1,581 | `0x9b1fe230e3b1a5da` | 1,581 | `0x9b1fe230e3b1a5da` | 1,581 | `0x9b1fe230e3b1a5da` | PASS |
| 13 | 97 | `0x7366492098b9c582` | 97 | `0x7366492098b9c582` | 97 | `0x7366492098b9c582` | PASS |
| 14 | 36 | `0x3d65202ffc290432` | 36 | `0x3d65202ffc290432` | 36 | `0x3d65202ffc290432` | PASS |
| 15 | 6 | `0x5941f94d6acb4fff` | 6 | `0x5941f94d6acb4fff` | 6 | `0x5941f94d6acb4fff` | PASS |

After the runs `Build/bin` contained only the eight `.bin` files, `myCat`, `physical.txt` and
`sqlUnitTest`: every temporary file (`tempFile`, `tempTableN.bin`, `aggOut.bin`) seen during the queries
had been removed.

## Query times and plans

Times are the program's query time in seconds (All.sql: one process; sep: one process per query). Every
column was measured the same way in its stage; All.sql times are compared only with All.sql times and
separate-run times only with separate-run times. Full table: `AILog/Stage3/bplustree/timings.txt`.

| Q | S1 All | S2 All | S3 All | S1 sep | S2 sep | S3 sep | S1/S3 sep | S2/S3 sep | Stage 3 plan |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---|
| 1 | 1.797 | 1.843 | 0.430 | 1.708 | 1.754 | 0.012 | 142.6× | 146.5× | B+-tree scan |
| 2 | 1.575 | 1.629 | 5.759 | 2.222 | 2.112 | 2.285 | 0.97× | 0.92× | table scan |
| 3 | 0.419 | 0.428 | 0.914 | 0.962 | 0.563 | 0.993 | 0.97× | 0.57× | table scan |
| 4 | 0.617 | 0.588 | 0.822 | 1.329 | 0.907 | 1.258 | 1.06× | 0.72× | table scan |
| 5 | 1.649 | 1.496 | 0.440 | 2.484 | 2.465 | 0.934 | 2.66× | 2.64× | B+-tree scan |
| 6 | 5.351 | 1.931 | 6.170 | 6.199 | 3.093 | 6.977 | 0.89× | 0.44× | 1 sort-merge |
| 7 | 0.552 | 0.557 | 0.671 | 1.200 | 1.384 | 0.857 | 1.40× | 1.61× | 4 scan |
| 8 | 6.509 | 6.222 | 1.747 | 7.430 | 7.197 | 2.625 | 2.83× | 2.74× | B+-tree scan, 5 scan |
| 9 | 25.436 | 8.360 | 28.078 | 26.252 | 6.237 | 29.104 | 0.90× | 0.21× | 1 sort-merge, 3 scan |
| 10 | 0.421 | 0.406 | 0.438 | 0.599 | 0.529 | 0.983 | 0.61× | 0.54× | 5 scan |
| 11 | 10.003 | 9.513 | 11.698 | 10.984 | 5.382 | 12.917 | 0.85× | 0.42× | 1 sort-merge, 3 scan |
| 12 | 2.841 | 2.441 | 3.116 | 3.491 | 3.360 | 4.096 | 0.85× | 0.82× | 6 scan |
| 13 | 0.401 | 0.265 | 0.029 | 0.787 | 0.790 | 0.095 | 8.3× | 8.4× | B+-tree scan, 1 scan |
| 14 | 0.243 | 0.165 | 0.202 | 0.457 | 0.461 | 0.023 | 19.9× | 20.0× | 2 B+-tree scans, 2 scan |
| 15 | 6.041 | 0.976 | 6.359 | 6.390 | 1.465 | 7.961 | 0.80× | 0.18× | 1 sort-merge, 1 scan |

(S1 = Stage 1 heap database; S2 = Stage 2 sorted database; S3 = Stage 3 B+-tree database. A ratio above 1
means Stage 3 is faster. No query used MergeJoin or the Block Nested Loop Join in Stage 3.)

| Measurement (same method in every stage) | Stage 1 | Stage 2 | Stage 3 | S3 vs S1 | S3 vs S2 |
|---|---:|---:|---:|---|---|
| All.sql wall clock | 64.6 s | 37.3 s | 67.3 s | 4.2% slower | 80.3% slower |
| Sum of the fifteen separate-run times | 72.5 s | 37.7 s | 71.1 s | 1.9% faster | 88.7% slower |
| Load wall clock | 18.6 s | 63.2 s | 2015.98 s | 108× longer | 32× longer |
| Database size (bytes) | 1,339,424,768 | 1,339,424,768 | 2,402,811,904 | +79.4% | +79.4% |

### Q1 and Q5: range on l_shipdate

- **Q1:** `B+-TREE SCAN of lineitem on l_l_shipdate in [1994-05-12, 1994-05-12]`, with the complete
  predicate (the shipdate equality plus the commitdate and receiptdate equalities) as residual; 1 record.
  Separate run 1.708 s (Stage 1) / 1.754 s (Stage 2) → 0.012 s; in All.sql 1.797 / 1.843 → 0.430 s.
- **Q5:** `in [1998-06-01, 1998-12-01]` from `l_shipdate < "1998-12-01" AND l_shipdate > "1998-06-01"`;
  the strict comparisons stay in the predicate; 307,068 records (5.1% of lineitem), then the hash
  aggregate. Separate 2.48 / 2.47 → 0.93 s; All.sql 1.65 / 1.50 → 0.44 s.
- The Q1 All.sql time (0.430 s) is much larger than its separate time (0.012 s). Q1 is the first query of
  All.sql; the cause was not investigated.

### Q13: range on o_orderdate

`B+-TREE SCAN of orders on o_o_orderdate in [1995-03-15, 1995-03-15]` with residual
`o_totalprice > 250000.0`, materialized as a 97-record, 1-page temporary table. The join is a ScanJoin of
customer (folded, 205 pages) and that table (1 page, its actual size); in Stages 1 and 2 the same ScanJoin
read orders as a folded 1,465-page input. Separate 0.787 / 0.790 → 0.095 s (8.3×).

### Q14: two indexed inputs

- part: `in [150000, 150010]` → 9 records; partsupp: `in [150000, 150010]` → 36 records. The range is
  inclusive; the strict predicates `> 150000` and `< 150010` are applied as residuals, and 9 records is
  exactly keys 150001–150009, so the endpoints were removed.
- Both are materialized; the ScanJoin uses their actual sizes (`pages: left 1, right 1`), against 212 and
  956 pages in Stage 2. The supplier join then gets the 1-page result.
- Separate 0.457 / 0.461 → 0.023 s (about 20×). In All.sql Stage 3 (0.202 s) is faster than Stage 1
  (0.243 s) but slower than Stage 2 (0.165 s); with times this small the difference is not analysed.

### Q8: index relevant, plan changed

The lineitem side has the shipdate range: `B+-TREE SCAN … in [1998-06-01, 1998-12-01]` with the shipmode
disjunction as residual; 87,329 records in 31 pages. In Stages 1 and 2, lineitem (7,367 pages) joined
partsupp (956 pages) by a SortMergeJoin; in Stage 3 the materialized 31-page table joins partsupp (1,905
pages) by a ScanJoin, so the plan has no sort-merge join at all (5 ScanJoins). Q8 shows that an index
selection can shrink the actual join input enough to change the join algorithm: a SortMergeJoin is chosen
only when both inputs exceed half the buffer (512 pages), and the materialized 31-page input no longer does. Separate 7.43 / 7.20 →
2.62 s; All.sql 6.51 / 6.22 → 1.75 s (2.7–3.7× faster across the two methods).

### Q6, Q9, Q11: MergeJoin lost

lineitem and orders are now B+-trees, which are never treated as sorted, so the lineitem–orders join has
no known input order and is a SortMergeJoin again (both inputs exceed 512 pages: 13,616 and 2,169 pages).

- **Q6:** SortMergeJoin of lineitem and orders (both folded, with their selections); output not sorted.
  Separate 3.09 s (Stage 2) → 6.98 s, also slower than Stage 1's 6.20 s.
- **Q9:** SortMergeJoin of l1 and orders; its output is marked sorted on `l1_l_orderkey` (a sort-merge
  output is ordered on its merge key). The next join (with the supplier–nation result) is a ScanJoin and
  loses the order, and l2 is a B+-tree (not sorted), so the top join with l2 is a ScanJoin over l2's 13,616
  pages. Same shape as Stage 1. Separate 6.24 → 29.10 s (Stage 1 26.25 s).
- **Q11:** SortMergeJoin of l2 and orders, output sorted on `o_o_orderkey`; the next join with l1 cannot be
  a MergeJoin because l1 (a B+-tree) is not sorted, so it is a ScanJoin. Stage 2 had two MergeJoins here.
  Separate 5.38 → 12.92 s (Stage 1 10.98 s).
- **Sorting cost:** each of these plans sorts the filtered lineitem and orders inputs, which Stage 2's
  MergeJoins avoided. Stage 3 is also slower than Stage 1 on all three, although the plan shapes are the
  same as Stage 1's. One measured difference is that a full read of the B+-tree files covers more pages
  (lineitem 13,616 instead of 7,367; orders 2,169 instead of 1,465), but the time was not broken down by
  operator, so how much of each slowdown comes from sorting, from the larger files or from run-to-run
  variability is not established.

### Q15: index not relevant

The selection is on `l_orderkey`, not on the index attribute `l_shipdate`, so no range is extracted;
lineitem is read in full, and the lineitem–orders join is a SortMergeJoin (output not sorted) followed by a
ScanJoin with part. Separate 1.46 s (Stage 2) → 7.96 s, and slower than Stage 1 (6.39 s); All.sql 0.98 s
(Stage 2) → 6.36 s (Stage 1 6.04 s). As for Q6/Q9/Q11, the cause of the extra time relative to Stage 1 was not
measured.

### Queries without an index range (Q2–Q4, Q7, Q10, Q12)

Same plans as Stage 1. Times mostly rose (for example Q12 separate 3.36 → 4.10 s); Q7's separate run was faster (1.38 → 0.86 s), its All.sql time slightly slower. Q2, a
full lineitem scan, took 5.76 s in All.sql against 1.63 s in Stage 2 but 2.28 s in its separate run; the
difference between the two methods was not investigated.

## Trade-offs

- **Selection cost falls** when a query has a selective range on the index attribute: Q1 (≈140×), Q13
  (≈8×), Q14 (≈20×), Q5 (≈2.6×).
- **Join input falls** when such a selection feeds a join: Q8, Q13 and Q14 join small materialized tables
  with their actual page counts; in Q8 that removed a sort-merge join.
- **MergeJoin is lost** for the lineitem–orders joins (Q6, Q9, Q11, Q15), because the files are no longer
  sorted on the join keys; these queries were 2.3–5.4× slower than in Stage 2 (separate runs).
- **Full scans read larger files:** the B+-tree files hold the same records in 1.48–2.00× the pages.
- **Construction and storage:** 2015.98 s to load instead of 18.6 s / 63.2 s, and about 79.4% (1.06 GB)
  more disk than Stage 1.
- **Overall on this workload:** Stage 2 (sorted lineitem and orders) is the fastest of the three
  organizations for this particular workload. The B+-tree database is slower than the sorted database (All.sql 67.3 s vs
  37.3 s) and about as fast as the heap database (67.3 s vs 64.6 s in All.sql; 71.1 s vs 72.5 s summed over
  separate runs). There is no break-even point against Stage 2 for this workload, because Stage 3 is slower
  per execution as well. Stage 3 is not universally faster: it wins on queries with selective ranges on
  the indexed attributes and loses on queries that relied on sorted lineitem and orders.

## Disk quota and temporary files

- Before the deletion: 6,633 MB used of 10,240 MB (soft) / 13,312 MB (hard). After deleting the nine
  files: 5,355 MB.
- **During the load (measured, sampled):** `quota` was sampled 117 times (about every 17 s; each call is
  slow): 5,375–7,473 MB (`quota-during-load.log`). `Build/bin` was also measured with `du -sb` (apparent size)
  878 times (about every 2 s; `dirsize-during-load.log`): it grew monotonically, the largest sample was
  2,416,001,949 bytes, equal to the final size, and no temporary file appeared in any sample. So the
  B+-tree load's directory size peaked at its final size *as far as the samples show*; usage between
  samples was not measured, and the largest quota sample is not a confirmed peak.
- After the load: 7,647 MB.
- **During the queries (sampled):** `Build/bin` (`du -sb`, about 1 s samples) ranged 2,416,000,361–3,148,037,481 bytes,
  i.e. up to about 732 MB of temporary tables above the database; only 8 quota samples were taken
  (7,649–8,308 MB). These are sampled values, not a confirmed peak.
- After the queries: 7,647 MB; all temporary files had been removed.

## Known limitations (Stage 3)

1. Bounds come only from top-level `=`, `<`, `>` between the exact index attribute and a literal; ranges
   inside OR/NOT, `<>`, or over expressions are not used (by the specification).
2. A B+-tree's key order is not exploited: B+-tree outputs are always "not sorted", so MergeJoin is never
   used on B+-tree tables.
3. The cost of the range scan (pages read) is not reported in the plan; the analysis above uses times,
   record counts and file sizes only.
4. The Q1 and Q2 All.sql timings and the per-operator causes of the Q6/Q9/Q11/Q15 slowdowns relative to
   Stage 1 were not investigated.
5. Peak disk use during loading and querying was sampled, not established.
6. The Stage 1 and Stage 2 limitations listed above still apply (except that no table is sorted now).
