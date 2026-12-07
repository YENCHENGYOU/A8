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
