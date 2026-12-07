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
