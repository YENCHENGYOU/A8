SELECT n.n_name, SUM (c.c_acctbal) FROM customer AS c JOIN nation AS n ON c.c_nationkey = n.n_nationkey WHERE (c.c_mktsegment = "BUILDING") AND (n.n_regionkey = 1) GROUP BY n.n_name;
