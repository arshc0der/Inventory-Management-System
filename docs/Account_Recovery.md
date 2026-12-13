# Account recovery

IMS has three layers, from easiest to last resort. All of them can be used without being signed in.

## 1. Built in: recovery key and security questions (administrator)

Set these up **once**, while you can still sign in: **Reports > Account recovery** (administrators only). IMS also reminds you
the first time you sign in without a key.

| Option | What it is | Notes |
|---|---|---|
| **Recovery key** | A 20-character key like `K7M2-QX9D-...`, shown **once**. Only a salted hash is stored. | Copy it, or save it as a text file. Keep it in a password manager or a locked drawer. |
| **Security questions** | Three questions you choose; answers are stored as salted hashes. | Answers are not case-sensitive. Pick answers that cannot be found online. |

### Using them
On the login screen choose **Can't sign in? Recover your account**:

* **I have my recovery key** or **I'll answer my security questions** confirms who you are.
* IMS then shows your **username and email** (so "forgot username / email" is solved), and lets you set a **new password**,
  a **new 4-digit PIN**, and **unlock** the account.
* Afterwards IMS offers to create a **new recovery key** so the account stays protected.

Five wrong attempts lock the recovery window for 15 minutes.

## 2. Built in: Recovery centre (administrator helps employees)

**Users > Recovery centre** (or `Ctrl+K` > "Account recovery centre", or Reports > Account recovery):

* see every employee with status (Active / Inactive / **Locked**) and failed sign-ins
* **Copy login email** (an employee's login is their email address, so "forgot email" is answered here)
* **Reset password** (temporary password; the employee must choose a new one at the next sign-in)
* **Unlock account** or **Unlock all locked**

Employees cannot recover themselves on purpose: this keeps all resets under the administrator's control.
Every action is written to the audit log.

## 3. Last resort: IMS Recovery Tool (separate, not built in)

`tools/ims_recovery.py` is a standalone script (Python 3.8+, no extra packages) for the case where the administrator has
**no recovery key and no answers** and has forgotten the username, email, password and PIN.

```
python tools/ims_recovery.py
```

* Close IMS first. It finds `i_m_s.db` automatically (or use `--db "path\to\i_m_s.db"`).
* You must type `I OWN THIS INSTALLATION` to continue.
* It can show accounts (masked), reveal the administrator username and email, reset the administrator password or PIN,
  unlock accounts, reset an employee password, and clear the recovery key / questions.
* It makes a **backup copy of the database before the first change** and writes every action to the audit log.

### Why it is a separate tool
A recovery path inside the application would have to trust whoever is sitting at the login screen. The separate tool
requires **access to the computer and the database file**, which is exactly what proves ownership. Keep it on the
administrator's computer only; do not install it on employee machines.

> The database is a normal SQLite file. Anyone who can read and write that file can already change it, so protect the
> computer (user accounts, disk encryption) as you would for any business data.

## Quick answers

| I forgot... | Do this |
|---|---|
| my username or email (administrator) | Login > Recover your account > recovery key or questions. Both are displayed. |
| my password | Same as above, then set a new password. |
| my PIN | Same as above, then set a new PIN. |
| everything and have no key | Run the IMS Recovery Tool on the administrator's computer. |
| an employee's email | Users > Recovery centre > Copy login email. |
| an employee's password | Users > Recovery centre > Reset password. |
| an employee is locked out | Users > Recovery centre > Unlock account. |

---

## Existing installations and new companies (v6.2.0)

**Existing installations.** The recovery tables did not exist in older databases. IMS now checks for them, one table at a time,
when it starts and again every time an administrator signs in, and creates only what is missing (existing tables and data are
never touched; the audit log records "Created missing tables"). Nothing for you to do.

**Reminders.** An administrator who has not set a recovery key **and** security questions is asked to on **every sign-in until
both are set** (choose *Not now* to dismiss it for that session), and a "Needs your attention" card stays on the Overview.

**New companies.** Right after a company is registered, IMS walks the new administrator through creating the recovery key and
security questions.

**Check my key.** Reports > Account recovery > *Check my key* confirms a stored key still works, without changing anything.
