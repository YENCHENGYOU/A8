SELECT c.c_name, s.s_name FROM customer AS c JOIN supplier AS s ON c.c_nationkey = s.s_nationkey AND c.c_custkey = s.s_suppkey;
