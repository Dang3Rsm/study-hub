#!/usr/bin/env python3
"""SQL exercises, beginner to advanced. Each has a question, an expected result, and a reference solution.

  python3 exercises.py            # run all reference solutions (self-check)
  python3 exercises.py --practice # write YOUR answers in my_answers.sql (blocks separated by '-- Q<n>'), then they are checked
  python3 exercises.py --show 12  # print question 12 and its solution
"""
import re, sqlite3, sys
from pathlib import Path

HERE = Path(__file__).parent
EX = [
 # ---- Basics: SELECT, WHERE, ORDER BY, LIMIT
 ("Names of employees earning more than 150000, highest first.",
  "SELECT name FROM employees WHERE salary > 150000 ORDER BY salary DESC;"),
 ("Distinct cities of customers, alphabetically.",
  "SELECT DISTINCT city FROM customers ORDER BY city;"),
 ("Employees whose name starts with 'A' or ends with 'a'.",
  "SELECT name FROM employees WHERE name LIKE 'A%' OR name LIKE '%a' ORDER BY name;"),
 ("Employees without a department (NULL handling: use IS NULL, never = NULL).",
  "SELECT name FROM employees WHERE dept_id IS NULL;"),
 # ---- Aggregation
 ("Number of employees and average salary per department id (exclude NULL dept), ordered by dept_id.",
  "SELECT dept_id, COUNT(*), AVG(salary) FROM employees WHERE dept_id IS NOT NULL GROUP BY dept_id ORDER BY dept_id;"),
 ("Departments (ids) with more than 2 employees: WHERE filters rows, HAVING filters groups.",
  "SELECT dept_id FROM employees GROUP BY dept_id HAVING COUNT(*) > 2;"),
 ("Total revenue (sum of price*qty) of DELIVERED orders.",
  "SELECT SUM(p.price * oi.qty) FROM orders o JOIN order_items oi ON oi.order_id = o.id JOIN products p ON p.id = oi.product_id WHERE o.status = 'DELIVERED';"),
 # ---- Joins
 ("Employee name with department name; include employees with no department (LEFT JOIN). Order by employee id.",
  "SELECT e.name, d.name FROM employees e LEFT JOIN departments d ON d.id = e.dept_id ORDER BY e.id;"),
 ("Departments that have no employees (anti-join).",
  "SELECT d.name FROM departments d LEFT JOIN employees e ON e.dept_id = d.id WHERE e.id IS NULL;"),
 ("Each employee with their manager's name (self-join); top boss shows NULL. Order by employee id.",
  "SELECT e.name, m.name FROM employees e LEFT JOIN employees m ON m.id = e.manager_id ORDER BY e.id;"),
 ("Employees who earn more than their manager.",
  "SELECT e.name FROM employees e JOIN employees m ON m.id = e.manager_id WHERE e.salary > m.salary;"),
 ("Customers who never placed an order (NOT EXISTS).",
  "SELECT name FROM customers c WHERE NOT EXISTS (SELECT 1 FROM orders o WHERE o.customer_id = c.id);"),
 ("Customer name and number of orders, including zero, ordered by count desc then name.",
  "SELECT c.name, COUNT(o.id) AS n FROM customers c LEFT JOIN orders o ON o.customer_id = c.id GROUP BY c.id ORDER BY n DESC, c.name;"),
 # ---- Subqueries
 ("Employees earning above the company average.",
  "SELECT name FROM employees WHERE salary > (SELECT AVG(salary) FROM employees) ORDER BY name;"),
 ("Second highest DISTINCT salary (classic). Return NULL if it doesn't exist.",
  "SELECT (SELECT DISTINCT salary FROM employees ORDER BY salary DESC LIMIT 1 OFFSET 1);"),
 ("Employees earning the max salary in their department (correlated subquery).",
  "SELECT name FROM employees e WHERE salary = (SELECT MAX(salary) FROM employees x WHERE x.dept_id = e.dept_id) ORDER BY name;"),
 ("Products never ordered.",
  "SELECT name FROM products WHERE id NOT IN (SELECT product_id FROM order_items);"),
 # ---- Window functions (very frequently asked)
 ("Rank employees by salary within each department with DENSE_RANK; show name, dept_id, rank. Order by dept_id, rank, name.",
  "SELECT name, dept_id, DENSE_RANK() OVER (PARTITION BY dept_id ORDER BY salary DESC) r FROM employees WHERE dept_id IS NOT NULL ORDER BY dept_id, r, name;"),
 ("Top 2 earners per department (ties included).",
  "SELECT name FROM (SELECT name, DENSE_RANK() OVER (PARTITION BY dept_id ORDER BY salary DESC) r FROM employees WHERE dept_id IS NOT NULL) WHERE r <= 2 ORDER BY name;"),
 ("Nth highest salary for N=3 using a window function.",
  "SELECT DISTINCT salary FROM (SELECT salary, DENSE_RANK() OVER (ORDER BY salary DESC) r FROM employees) WHERE r = 3;"),
 ("Running total of revenue per order date (delivered + shipped), by date.",
  "WITH daily AS (SELECT o.order_date d, SUM(p.price*oi.qty) rev FROM orders o JOIN order_items oi ON oi.order_id=o.id JOIN products p ON p.id=oi.product_id WHERE o.status <> 'CANCELLED' GROUP BY o.order_date) SELECT d, SUM(rev) OVER (ORDER BY d) FROM daily ORDER BY d;"),
 ("For each customer's order, days since their previous order (LAG). Order by customer, date.",
  "SELECT customer_id, order_date, julianday(order_date) - julianday(LAG(order_date) OVER (PARTITION BY customer_id ORDER BY order_date)) FROM orders ORDER BY customer_id, order_date;"),
 ("Each employee's salary as a percentage of their department total, rounded to 1 decimal.",
  "SELECT name, ROUND(100.0 * salary / SUM(salary) OVER (PARTITION BY dept_id), 1) FROM employees WHERE dept_id IS NOT NULL ORDER BY id;"),
 # ---- CTEs, recursion, gaps & islands
 ("Full reporting chain under Ravi (id 2), all levels, via recursive CTE.",
  "WITH RECURSIVE sub(id, name) AS (SELECT id, name FROM employees WHERE manager_id = 2 UNION ALL SELECT e.id, e.name FROM employees e JOIN sub s ON e.manager_id = s.id) SELECT name FROM sub ORDER BY name;"),
 ("Depth of each employee in the org chart (Asha = 0).",
  "WITH RECURSIVE t(id, depth) AS (SELECT id, 0 FROM employees WHERE manager_id IS NULL UNION ALL SELECT e.id, t.depth+1 FROM employees e JOIN t ON e.manager_id = t.id) SELECT id, depth FROM t ORDER BY id;"),
 ("Longest streak of consecutive login days per user (gaps & islands; duplicates removed).",
  "WITH d AS (SELECT DISTINCT user_id, login_date FROM logins), g AS (SELECT user_id, julianday(login_date) - ROW_NUMBER() OVER (PARTITION BY user_id ORDER BY login_date) grp FROM d) SELECT user_id, MAX(c) FROM (SELECT user_id, grp, COUNT(*) c FROM g GROUP BY user_id, grp) GROUP BY user_id ORDER BY user_id;"),
 ("Duplicate rows in logins (same user and date), with count.",
  "SELECT user_id, login_date, COUNT(*) FROM logins GROUP BY user_id, login_date HAVING COUNT(*) > 1;"),
 ("Monthly revenue pivot: month, electronics revenue, furniture revenue (CASE inside SUM). Exclude cancelled.",
  "SELECT substr(o.order_date,1,7) m, SUM(CASE WHEN p.category='Electronics' THEN p.price*oi.qty ELSE 0 END), SUM(CASE WHEN p.category='Furniture' THEN p.price*oi.qty ELSE 0 END) FROM orders o JOIN order_items oi ON oi.order_id=o.id JOIN products p ON p.id=oi.product_id WHERE o.status<>'CANCELLED' GROUP BY m ORDER BY m;"),
 ("Customers who bought from BOTH Electronics and Furniture (excluding cancelled orders).",
  "SELECT c.name FROM customers c JOIN orders o ON o.customer_id=c.id JOIN order_items oi ON oi.order_id=o.id JOIN products p ON p.id=oi.product_id WHERE o.status<>'CANCELLED' GROUP BY c.id HAVING COUNT(DISTINCT CASE WHEN p.category IN ('Electronics','Furniture') THEN p.category END) = 2 ORDER BY c.name;"),
 ("Cumulative distinct customers by month of first order (first-touch cohort size).",
  "WITH f AS (SELECT customer_id, MIN(substr(order_date,1,7)) m FROM orders GROUP BY customer_id) SELECT m, COUNT(*), SUM(COUNT(*)) OVER (ORDER BY m) FROM f GROUP BY m ORDER BY m;"),
]

def connect():
    db = sqlite3.connect(":memory:")
    db.executescript((HERE / "schema_and_data.sql").read_text())
    return db

def run(db, sql):
    return [tuple(round(x, 4) if isinstance(x, float) else x for x in r) for r in db.execute(sql).fetchall()]

def main():
    args = sys.argv[1:]
    if args[:1] == ["--show"]:
        i = int(args[1]); q, s = EX[i - 1]; print(f"Q{i}: {q}\n\n{s}\n"); db = connect(); [print(r) for r in run(db, s)]; return
    practice = args[:1] == ["--practice"]
    mine = {}
    if practice:
        p = HERE / "my_answers.sql"
        if not p.exists():
            p.write_text("".join(f"-- Q{i}: {q}\n\n" for i, (q, _) in enumerate(EX, 1)))
            print(f"Created {p}. Write each answer under its '-- Q<n>' header, then rerun."); return
        for m in re.finditer(r"-- Q(\d+):[^\n]*\n(.*?)(?=\n-- Q\d+:|\Z)", p.read_text(), re.S):
            if m.group(2).strip(): mine[int(m.group(1))] = m.group(2).strip()
    db = connect(); ok = 0
    for i, (q, sol) in enumerate(EX, 1):
        expected = run(db, sol)
        if practice:
            if i not in mine: print(f"Q{i:2} -- not attempted"); continue
            try: got = run(db, mine[i])
            except sqlite3.Error as e: print(f"Q{i:2} ERROR {e}"); continue
            good = sorted(map(repr, got)) == sorted(map(repr, expected))   # order-insensitive check
            ok += good; print(f"Q{i:2} {'PASS' if good else 'FAIL'}  {q[:70]}")
        else:
            ok += 1; print(f"Q{i:2} ok  rows={len(expected):2}  {q[:80]}")
    print(f"\n{ok}/{len(EX)} {'passed' if practice else 'reference solutions ran'}")

if __name__ == "__main__":
    main()
