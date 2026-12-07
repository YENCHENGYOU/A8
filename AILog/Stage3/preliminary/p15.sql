SELECT SUM (1) FROM part AS p JOIN partsupp AS ps ON p.p_partkey = ps.ps_partkey WHERE (p.p_size = 7);
