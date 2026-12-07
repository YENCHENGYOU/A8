SELECT c1.c_nationkey, SUM (1) FROM customer AS c1 JOIN customer AS c2 ON c1.c_nationkey = c2.c_nationkey WHERE (c2.c_acctbal > 9990.0) AND (c1.c_mktsegment = "AUTOMOBILE") GROUP BY c1.c_nationkey;
