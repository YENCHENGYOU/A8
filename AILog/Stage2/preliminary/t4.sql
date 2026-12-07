SELECT SUM (1) FROM customer AS c JOIN supplier AS s ON c.c_nationkey = s.s_nationkey WHERE (s.s_acctbal > 100000.0);
