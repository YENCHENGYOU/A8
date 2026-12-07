CREATE TABLE customer (c_custkey INT, c_name STRING, c_address STRING, c_nationkey INT, c_phone STRING, c_acctbal DOUBLE, c_mktsegment STRING, c_comment STRING) AS SORTED ON c_nationkey;
CREATE TABLE nation (n_nationkey INT, n_name STRING, n_regionkey INT, n_comment STRING) AS SORTED ON n_nationkey;
CREATE TABLE region (r_regionkey INT, r_name STRING, r_comment STRING);
CREATE TABLE supplier (s_suppkey INT, s_name STRING, s_address STRING, s_nationkey INT, s_phone STRING, s_acctbal DOUBLE, s_comment STRING) AS SORTED ON s_nationkey;
