# DBMS & SQL

```bash
python3 exercises.py              # 30 SQL problems (basics → joins → subqueries → window functions → recursive CTEs, gaps & islands)
python3 exercises.py --show 26    # question + reference solution + output
python3 exercises.py --practice   # creates my_answers.sql; write answers; rerun to get PASS/FAIL per question
python3 internals_demo.py         # indexes, EXPLAIN plans, leftmost-prefix rule, ACID rollback, isolation, lost update
sqlite3 :memory: < schema_and_data.sql   # or explore interactively: sqlite3 then .read schema_and_data.sql
```
Theory (normalisation, keys, ACID, isolation levels, indexing, B+ trees, query processing, transactions, concurrency control,
recovery, NoSQL, CAP) is in [`../wiki/dbms.html`](../wiki/dbms.html); interview Q&A in [`../interview/cs_fundamentals_questions.html`](../interview/cs_fundamentals_questions.html).

SQL is asked in some Microsoft SDE interviews (more often in data/analytics-heavy teams) and DBMS theory is a standard
"CS fundamentals" topic in Indian campus rounds. After this set, do LeetCode's SQL 50 study plan.
