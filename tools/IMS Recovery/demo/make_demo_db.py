#!/usr/bin/env python3
"""Creates demo/i_m_s.db with fake accounts, for testing IMS Recovery only.
The tables hold just the columns the tool uses; this is not the full IMS schema."""
import hashlib
import os
import sqlite3
import uuid

path = os.path.join(os.path.dirname(os.path.abspath(__file__)), "i_m_s.db")
if os.path.exists(path):
    os.remove(path)


def secret(password):
    salt = str(uuid.uuid4())
    return hashlib.sha256((password + salt).encode()).hexdigest(), salt


db = sqlite3.connect(path)
db.executescript("""
CREATE TABLE users(id INTEGER PRIMARY KEY, username TEXT UNIQUE, email TEXT UNIQUE, name TEXT,
    pin INTEGER, password_hash TEXT, password_salt TEXT, password_reset_token TEXT,
    account_locked INTEGER DEFAULT 0, failed_login_attempts INTEGER DEFAULT 0, lockout_time TEXT);
CREATE TABLE employees(employee_id INTEGER PRIMARY KEY, name TEXT, email TEXT UNIQUE,
    password_hash TEXT, password_salt TEXT, is_active INTEGER DEFAULT 1,
    force_password_change INTEGER DEFAULT 0, account_locked INTEGER DEFAULT 0,
    failed_login_attempts INTEGER DEFAULT 0, lockout_time TEXT);
CREATE TABLE audit_logs(user_id INTEGER, action TEXT, timestamp TEXT, details TEXT);
CREATE TABLE recovery_keys(user_id INTEGER, key_hash TEXT);
CREATE TABLE recovery_questions(user_id INTEGER, question TEXT, answer_hash TEXT);
""")

h, s = secret("Admin1234")
db.execute("INSERT INTO users(username, email, name, pin, password_hash, password_salt) "
           "VALUES ('demoadmin', 'admin@example.com', 'Demo Admin', 1234, ?, ?)", (h, s))

staff = [("Asha Demo", 1, 0), ("Ben Demo", 1, 1), ("Chitra Demo", 1, 0),
         ("Dev Demo", 0, 0), ("Esha Demo", 1, 1)]
for name, active, locked in staff:
    h, s = secret("Staff1234")
    db.execute("INSERT INTO employees(name, email, password_hash, password_salt, is_active, "
               "account_locked, failed_login_attempts) VALUES (?, ?, ?, ?, ?, ?, ?)",
               (name, name.split()[0].lower() + "@example.com", h, s, active, locked, 5 * locked))

db.execute("INSERT INTO recovery_questions VALUES (1, 'Demo question', 'demo')")
db.execute("INSERT INTO audit_logs VALUES (1, 'Demo', datetime('now'), 'Demo database created')")
db.commit()
print("Created", path)
