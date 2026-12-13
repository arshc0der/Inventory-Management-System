# 🔐 IMS v6.1.0 — Account Recovery

**Released:** 10 December 2026  |  **Previous release:** v6.0.0  |  **Type:** Minor release (new feature, no breaking changes)

v6.1.0 makes sure nobody gets permanently locked out. Administrators who forget their username, email, password or PIN can now
recover access safely, and administrators can help employees in one place.

## ✨ What's new

### Recover your account (login screen)
A new **Can't sign in? Recover your account** option. Choose how to prove it's you:
- 🔑 **Recovery key** — a one-time 20-character key created in advance
- ❓ **Security questions** — answer the three questions you chose
- 👤 **I'm an employee** — tells employees exactly what their administrator can do for them
- 🆘 **I have neither** — explains the last-resort tool

Once verified you can see your **username and email** ("forgot username / email"), set a **new password**, set a **new 4-digit PIN**,
**unlock** the account, and create a **fresh recovery key**. Five wrong attempts lock recovery for 15 minutes.

### Account recovery setup (Reports page, administrators)
- **Create recovery key** — shown once, with **Copy** and **Save as file**; only a salted hash is stored
- **Set security questions** — three questions, answers stored as salted hashes
- Status badges show what is set up, and a **first-sign-in reminder** nudges administrators who haven't created a key

### Recovery centre (administrators)
Open it from **Users**, from Reports, or with `Ctrl+K`:
- employee list with **Active / Inactive / Locked** status and failed sign-ins
- **Copy login email** (an employee's login is their email)
- **Reset password** (temporary password, must be changed at next sign-in)
- **Unlock account** / **Unlock all locked**
- every action is written to the **audit log**

### IMS Recovery Tool (separate last-resort tool)
`tools/ims_recovery.py` — standalone, Python 3.8+, no extra packages. For when there is **no recovery key and no answers**.
It finds the database, asks you to type a confirmation phrase, **backs up the database before any change**, and can show accounts,
reveal the administrator username/email, reset the administrator password or PIN, unlock accounts, reset an employee password and
clear recovery data. Keep it on the administrator's computer only.

## 🧱 Under the hood
- New: `ims_recovery.h/.cpp`, `tools/ims_recovery.py`, `docs/Account_Recovery.md`
- Two tables, `recovery_keys` and `recovery_questions`, are created automatically on first use. **No existing table was changed.**
- Passwords, keys and answers use the same salted SHA-256 scheme as the rest of the application.

## ⬆️ Upgrading from v6.0.0
1. Back up your database.
2. Replace the project files, run **qmake**, rebuild.
3. Sign in as administrator and follow the reminder to create your **recovery key** — do this now, while you can still sign in.

## 📝 Notes
- Employees cannot reset their own accounts; this is intentional, so resets stay under the administrator's control.
- The recovery tool edits the database file directly, so it requires access to the computer that stores it.
