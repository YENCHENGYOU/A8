SELECT c.c_nationkey, SUM (1) FROM customer AS c JOIN supplier AS s ON c.c_nationkey = s.s_nationkey WHERE (s.s_acctbal > 9900.0) GROUP BY c.c_nationkey;
