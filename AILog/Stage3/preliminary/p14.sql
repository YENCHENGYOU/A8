SELECT p.p_partkey, ps.ps_suppkey FROM part AS p JOIN partsupp AS ps ON p.p_partkey = ps.ps_partkey WHERE (p.p_partkey = 5) AND (p.p_partkey = 6);
