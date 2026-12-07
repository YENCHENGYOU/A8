SELECT p.p_partkey, ps.ps_suppkey FROM part AS p JOIN partsupp AS ps ON p.p_partkey = ps.ps_partkey WHERE (p.p_partkey > 100) AND (p.p_partkey < 120) AND (ps.ps_partkey > 110);
