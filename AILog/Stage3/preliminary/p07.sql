SELECT p.p_partkey FROM part AS p WHERE (NOT p.p_partkey = 5) AND (p.p_partkey + 1 < 10);
