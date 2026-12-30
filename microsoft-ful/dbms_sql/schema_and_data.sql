-- Small company + e-commerce schema used by all exercises. sqlite3 dialect (window functions need SQLite >= 3.25).
PRAGMA foreign_keys = ON;
CREATE TABLE departments (id INTEGER PRIMARY KEY, name TEXT NOT NULL UNIQUE, location TEXT);
CREATE TABLE employees (
  id INTEGER PRIMARY KEY, name TEXT NOT NULL, dept_id INTEGER REFERENCES departments(id),
  manager_id INTEGER REFERENCES employees(id), salary INTEGER NOT NULL CHECK (salary > 0), hired TEXT NOT NULL);
CREATE TABLE customers (id INTEGER PRIMARY KEY, name TEXT NOT NULL, city TEXT, signup TEXT NOT NULL);
CREATE TABLE products (id INTEGER PRIMARY KEY, name TEXT NOT NULL, category TEXT NOT NULL, price INTEGER NOT NULL);
CREATE TABLE orders (id INTEGER PRIMARY KEY, customer_id INTEGER NOT NULL REFERENCES customers(id), order_date TEXT NOT NULL, status TEXT NOT NULL);
CREATE TABLE order_items (order_id INTEGER REFERENCES orders(id), product_id INTEGER REFERENCES products(id), qty INTEGER NOT NULL, PRIMARY KEY (order_id, product_id));
CREATE TABLE logins (user_id INTEGER, login_date TEXT);

INSERT INTO departments VALUES (1,'Engineering','Hyderabad'),(2,'Sales','Bengaluru'),(3,'HR','Noida'),(4,'Research','Hyderabad');
INSERT INTO employees VALUES
 (1,'Asha',1,NULL,300000,'2015-03-01'),(2,'Ravi',1,1,180000,'2018-07-15'),(3,'Meera',1,1,210000,'2017-01-10'),
 (4,'John',1,2,120000,'2021-06-01'),(5,'Priya',1,2,120000,'2022-02-20'),(6,'Karan',2,1,150000,'2016-11-11'),
 (7,'Sara',2,6,90000,'2020-05-05'),(8,'Vikram',2,6,95000,'2019-09-09'),(9,'Neha',3,1,80000,'2018-04-04'),
 (10,'Arjun',NULL,1,70000,'2023-01-01');
INSERT INTO customers VALUES (1,'Alice','Delhi','2023-01-05'),(2,'Bob','Mumbai','2023-02-10'),(3,'Chen','Delhi','2023-03-15'),
 (4,'Dia','Pune','2023-04-20'),(5,'Eve','Mumbai','2023-05-25');
INSERT INTO products VALUES (1,'Laptop','Electronics',60000),(2,'Mouse','Electronics',800),(3,'Desk','Furniture',12000),
 (4,'Chair','Furniture',7000),(5,'Pen','Stationery',20),(6,'Monitor','Electronics',15000);
INSERT INTO orders VALUES (1,1,'2024-01-03','DELIVERED'),(2,1,'2024-02-14','DELIVERED'),(3,2,'2024-02-20','CANCELLED'),
 (4,3,'2024-03-01','DELIVERED'),(5,2,'2024-03-05','DELIVERED'),(6,1,'2024-03-18','SHIPPED'),(7,4,'2024-03-20','DELIVERED');
INSERT INTO order_items VALUES (1,1,1),(1,2,2),(2,5,10),(3,3,1),(4,4,4),(4,2,1),(5,6,2),(5,5,5),(6,3,1),(6,4,1),(7,2,3);
INSERT INTO logins VALUES (1,'2024-01-01'),(1,'2024-01-02'),(1,'2024-01-03'),(1,'2024-01-05'),(2,'2024-01-01'),(2,'2024-01-03'),
 (3,'2024-01-10'),(3,'2024-01-11'),(3,'2024-01-12'),(3,'2024-01-13'),(1,'2024-01-03');
