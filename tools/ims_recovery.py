#!/usr/bin/env python3
"""
IMS Recovery Tool - last-resort account recovery (no dependencies, Python 3.8+)

WHEN TO USE
    Only when the built-in recovery (recovery key / security questions) is not available, for example
    the administrator forgot the username, email, password AND PIN and never created a recovery key.

WHO SHOULD HAVE IT
    The person who owns the computer that stores the IMS database. Do NOT install it on employee
    computers. It works on the database file directly, so it needs file access to that computer.

WHAT IT DOES
    * lists accounts, reveals the administrator username / email
    * resets the administrator password or PIN
    * unlocks locked accounts, resets an employee password (temporary, must be changed at next sign-in)
    * clears the recovery key / security questions so new ones can be created
    Every change makes a backup copy of the database first and is written to the audit log.

USAGE
    python ims_recovery.py                 # finds the database automatically
    python ims_recovery.py --db "C:\\path\\to\\i_m_s.db"
Close IMS before running it.
"""
import argparse
import getpass
import glob
import hashlib
import os
import random
import re
import shutil
import sqlite3
import string
import sys
import uuid
from datetime import datetime

CONFIRM_PHRASE = "I OWN THIS INSTALLATION"


# ----------------------------------------------------------------------------- helpers
def sha(password, salt):
    # same scheme as the application: SHA-256 of (password + salt), hex
    return hashlib.sha256((password + salt).encode("utf-8")).hexdigest()


def new_salt():
    return str(uuid.uuid4())


def temp_password():
    chars = "abcdefghjkmnpqrstuvwxyzABCDEFGHJKLMNPQRSTUVWXYZ23456789"
    rnd = random.SystemRandom()
    return "".join(rnd.choice(chars) for _ in range(8))


def mask(s):
    if not s:
        return ""
    if "@" in s:
        local, _, dom = s.partition("@")
        return mask(local) + "@" + dom
    if len(s) <= 2:
        return s[:1] + "*"
    return s[0] + "*" * min(6, len(s) - 2) + s[-1]


def find_databases():
    roots = []
    for var in ("APPDATA", "LOCALAPPDATA"):
        if os.environ.get(var):
            roots.append(os.environ[var])
    home = os.path.expanduser("~")
    roots += [os.path.join(home, ".local", "share"), os.path.join(home, "Library", "Application Support")]
    found = []
    for r in roots:
        for pattern in ("*/i_m_s.db", "*/*/i_m_s.db", "i_m_s.db"):
            found += glob.glob(os.path.join(r, pattern))
    return sorted(set(found))


def ask(prompt, default=None):
    try:
        v = input(prompt).strip()
    except EOFError:
        v = ""
    return v or (default or "")


def strong(pw):
    return len(pw) >= 8 and re.search(r"[A-Za-z]", pw) and re.search(r"\d", pw)


def read_secret(prompt):
    try:
        return getpass.getpass(prompt)
    except (EOFError, KeyboardInterrupt):
        return ""


# ----------------------------------------------------------------------------- tool
class Tool:
    def __init__(self, path):
        self.path = path
        self.db = sqlite3.connect(path, timeout=3)
        self.db.row_factory = sqlite3.Row
        self.backed_up = False
        try:
            self.db.execute("SELECT 1 FROM users LIMIT 1")
        except sqlite3.Error:
            sys.exit("This does not look like an IMS database (no 'users' table).")

    def backup_once(self):
        if self.backed_up:
            return
        dest = "%s.recovery-backup-%s" % (self.path, datetime.now().strftime("%Y%m%d-%H%M%S"))
        shutil.copy2(self.path, dest)
        self.backed_up = True
        print("  A backup was saved to: %s" % dest)

    def audit(self, admin_id, details):
        try:
            self.db.execute("INSERT INTO audit_logs (user_id, action, timestamp, details) VALUES (?, 'Recovery Tool', datetime('now'), ?)",
                            (admin_id, details))
        except sqlite3.Error:
            pass

    def admins(self):
        return self.db.execute("SELECT id, username, email, name, account_locked FROM users ORDER BY id").fetchall()

    def pick_admin(self):
        rows = self.admins()
        if not rows:
            print("  No administrator account exists.")
            return None
        if len(rows) == 1:
            return rows[0]
        for i, r in enumerate(rows, 1):
            print("  %d) %s  (%s)" % (i, mask(r["username"]), mask(r["email"])))
        n = ask("  Which administrator? [1-%d]: " % len(rows))
        if n.isdigit() and 1 <= int(n) <= len(rows):
            return rows[int(n) - 1]
        return None

    # ---- actions
    def list_accounts(self):
        print("\nAdministrators")
        for r in self.admins():
            print("  - %s  <%s>  %s" % (mask(r["username"]), mask(r["email"]), "LOCKED" if r["account_locked"] else "ok"))
        print("\nEmployees")
        rows = self.db.execute("SELECT name, email, is_active, account_locked FROM employees ORDER BY name").fetchall()
        for r in rows:
            state = "LOCKED" if r["account_locked"] else ("active" if r["is_active"] else "inactive")
            print("  - %-24s %-32s %s" % (r["name"], r["email"], state))
        if not rows:
            print("  (none)")

    def reveal_admin(self):
        a = self.pick_admin()
        if a:
            print("\n  Name:      %s\n  Username:  %s\n  Email:     %s" % (a["name"], a["username"], a["email"]))
            self.audit(a["id"], "Administrator username/email revealed")
            self.db.commit()

    def reset_admin_password(self):
        a = self.pick_admin()
        if not a:
            return
        p1 = read_secret("  New password (8+ chars, letters and numbers): ")
        if not strong(p1):
            print("  Too weak. Nothing changed.")
            return
        if read_secret("  Repeat the password: ") != p1:
            print("  The passwords do not match. Nothing changed.")
            return
        self.backup_once()
        salt = new_salt()
        self.db.execute("UPDATE users SET password_hash=?, password_salt=?, failed_login_attempts=0, account_locked=0, "
                        "lockout_time=NULL, password_reset_token=NULL WHERE id=?", (sha(p1, salt), salt, a["id"]))
        self.audit(a["id"], "Administrator password reset")
        self.db.commit()
        print("  Done. The administrator can now sign in with the new password.")

    def reset_admin_pin(self):
        a = self.pick_admin()
        if not a:
            return
        pin = read_secret("  New 4-digit PIN: ")
        if not re.fullmatch(r"\d{4}", pin):
            print("  The PIN must be exactly 4 digits. Nothing changed.")
            return
        self.backup_once()
        self.db.execute("UPDATE users SET pin=? WHERE id=?", (int(pin), a["id"]))
        self.audit(a["id"], "Administrator PIN reset")
        self.db.commit()
        print("  Done. The PIN was changed.")

    def unlock(self):
        self.backup_once()
        n1 = self.db.execute("UPDATE users SET account_locked=0, failed_login_attempts=0, lockout_time=NULL "
                             "WHERE account_locked=1 OR failed_login_attempts>0").rowcount
        n2 = self.db.execute("UPDATE employees SET account_locked=0, failed_login_attempts=0, lockout_time=NULL "
                             "WHERE account_locked=1 OR failed_login_attempts>0").rowcount
        first = self.admins()
        if first:
            self.audit(first[0]["id"], "Unlocked %d administrator and %d employee account(s)" % (n1, n2))
        self.db.commit()
        print("  Unlocked %d administrator and %d employee account(s)." % (n1, n2))

    def reset_employee(self):
        key = ask("  Employee email or part of the name: ")
        if not key:
            return
        like = "%" + key + "%"
        rows = self.db.execute("SELECT employee_id, name, email FROM employees WHERE email LIKE ? OR name LIKE ? ORDER BY name LIMIT 10",
                               (like, like)).fetchall()
        if not rows:
            print("  No employee matches.")
            return
        for i, r in enumerate(rows, 1):
            print("  %d) %s  <%s>" % (i, r["name"], r["email"]))
        n = ask("  Which one? [1-%d]: " % len(rows))
        if not (n.isdigit() and 1 <= int(n) <= len(rows)):
            return
        emp = rows[int(n) - 1]
        self.backup_once()
        pw, salt = temp_password(), new_salt()
        self.db.execute("UPDATE employees SET password_hash=?, password_salt=?, force_password_change=1, failed_login_attempts=0, "
                        "account_locked=0, lockout_time=NULL WHERE employee_id=?", (sha(pw, salt), salt, emp["employee_id"]))
        first = self.admins()
        if first:
            self.audit(first[0]["id"], "Employee password reset for %s" % emp["name"])
        self.db.commit()
        print("  Temporary password for %s:  %s" % (emp["name"], pw))
        print("  They must choose a new password at the next sign-in.")

    def clear_recovery(self):
        self.backup_once()
        for t in ("recovery_keys", "recovery_questions"):
            try:
                self.db.execute("DELETE FROM %s" % t)
            except sqlite3.Error:
                pass
        first = self.admins()
        if first:
            self.audit(first[0]["id"], "Recovery key and security questions cleared")
        self.db.commit()
        print("  Cleared. Sign in and create a new recovery key under Reports > Account recovery.")


def main():
    ap = argparse.ArgumentParser(description="IMS last-resort recovery tool")
    ap.add_argument("--db", help="path to i_m_s.db (found automatically when omitted)")
    args = ap.parse_args()

    print("=" * 66)
    print(" IMS Recovery Tool - last resort")
    print("=" * 66)
    print(" This edits the IMS database directly. Close IMS first, and use it only")
    print(" on the computer you own that stores the database.\n")

    path = args.db
    if not path:
        found = find_databases()
        if len(found) == 1:
            path = found[0]
        elif found:
            for i, f in enumerate(found, 1):
                print("  %d) %s" % (i, f))
            n = ask("Which database? [1-%d]: " % len(found))
            if n.isdigit() and 1 <= int(n) <= len(found):
                path = found[int(n) - 1]
    if not path or not os.path.isfile(path):
        sys.exit("Could not find i_m_s.db. Run again with:  --db \"full\\path\\to\\i_m_s.db\"")
    print("Database: %s\n" % path)

    if ask("Type  %s  to continue: " % CONFIRM_PHRASE) != CONFIRM_PHRASE:
        sys.exit("Confirmation phrase not typed. Nothing was changed.")

    try:
        tool = Tool(path)
        tool.db.execute("BEGIN IMMEDIATE")      # fails fast if IMS still has the database open for writing
        tool.db.rollback()
    except sqlite3.OperationalError as e:
        sys.exit("The database is in use (%s). Close IMS and try again." % e)

    actions = {
        "1": ("Show accounts (masked)", tool.list_accounts),
        "2": ("Reveal administrator username and email", tool.reveal_admin),
        "3": ("Reset administrator password", tool.reset_admin_password),
        "4": ("Reset administrator PIN", tool.reset_admin_pin),
        "5": ("Unlock all locked accounts", tool.unlock),
        "6": ("Reset an employee password", tool.reset_employee),
        "7": ("Clear recovery key and security questions", tool.clear_recovery),
    }
    while True:
        print("\nWhat do you need?")
        for k, (label, _) in actions.items():
            print("  %s) %s" % (k, label))
        print("  0) Exit")
        choice = ask("> ")
        if choice == "0" or choice == "":
            break
        if choice in actions:
            actions[choice][1]()
        else:
            print("  Please choose one of the numbers above.")
    print("Goodbye.")


if __name__ == "__main__":
    main()
