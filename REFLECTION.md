# Reflection

Half a page, written by you with no AI, after everything else is done.
Answer these, in prose or as a short list:

1. Of the design decisions in Section 4 of the handout, which one did the
   tool get wrong, or do something surprising with, before you corrected it?
   What did it do, and how did you notice (a wrong hash, a wrong line in
   physical.txt, a slow query, ...)?

   One mistake in the initial AI-generated design was using a constant key for SortMergeJoin when there was no usable equality predicate. During code inspection, Claude discovered that this would treat the entire input as one duplicate-key group and could exhaust the buffer manager's pinned pages. We caught this before implementation rather than through a failed query. I corrected the design by using Block Nested Loop Join as the fallback when neither input was small enough for ScanJoin and no usable equality key existed.

2. The reload exercise (handout, Section 3): which attributes did you sort
   on and build B+-trees on, which queries got faster and by how much, and
   which got slower or could not be helped?  A table has one organization,
   so you had to give something up: what, and why that?

   In Stage 2, I sorted lineitem on l_orderkey and orders on o_orderkey. Q6 improved from 6.2 to 3.1 seconds, Q9 from 26.3 to 6.2 seconds, and Q11 from 11.0 to 5.4 seconds in individual runs.

   In Stage 3, I built B+-trees on l_shipdate, o_orderdate, p_partkey, and ps_partkey. Q1 became approximately 146 times faster, Q13 became 8.3 times faster, and Q14 became about 20 times faster. However, giving up the sorted organization made Q6, Q9, and Q11 slower because they could no longer directly use MergeJoin on those base tables. Q15 also became slower because its predicate used l_orderkey rather than the indexed l_shipdate. I chose these indexes to explore the benefits of selective range queries. Overall, Stage 2 was the fastest organization for this workload.

3. If you ran out of time somewhere, or a stage is not complete, say so
   here, and say what works.

   All three stages were implemented, and all fifteen official queries passed both the row-count and hash checks in every stage. The main incomplete part is the AI conversation documentation, because the application's safety checks prevented a complete transcript export. The available excerpts and benchmark evidence were preserved, with missing content explicitly identified.

4. One thing about executing queries that you understand now and did not
   understand when you started.

   I now understand that selection can affect more than just the number of records being processed. It can also change which physical join algorithm should be used. For example, in Q8, B+-tree selection reduced the lineitem input to 31 pages, allowing ScanJoin instead of SortMergeJoin. This helped me understand why actual intermediate table sizes and physical properties are important during query execution.
