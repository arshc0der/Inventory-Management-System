# 🛡️ IMS v6.2.0 — Secure and Self-Updating

**Released:** 12 December 2026  |  **Previous release:** v6.1.0  |  **Type:** Minor release (no breaking changes)

v6.2.0 makes upgrades painless for existing users, makes sure every administrator has a way back in, and adds everyday protection:
auto-lock and automatic backups.

## ✨ What's new

### 🧱 Existing installations update themselves
Features added after v1.0.0 need extra tables that older databases do not have. IMS now checks, **table by table**, whether each one exists
— when it starts and **every time an administrator signs in** — and creates only what is missing.
- Existing tables and data are never touched; running it twice does nothing the second time
- A note ("Created missing tables: …") is written to the audit log
- A schema version is stored in a small `ims_meta` table so future updates can build on it

### 🔑 Recovery reminders for everyone
- **Existing users:** an administrator without a **recovery key** and **security questions** is asked to set them up **on every sign-in until both are done**
  ("Not now" dismisses it for that session). A **Needs your attention** card also stays on the Overview.
- **New companies:** right after a company is registered, IMS walks the new administrator through creating the key and questions.
- **Check my key:** confirm a stored recovery key still works, without changing anything (Reports > Account recovery).

### 🔒 Auto-lock
The screen locks after a period of inactivity (**Appearance > Security**, default 30 minutes; choose 5 / 10 / 15 / 30 / 60 or never) or instantly with **Ctrl+L**.
A full-window lock screen needs the current user's password; five wrong passwords close IMS. Lock and unlock are written to the audit log.

### 💾 Automatic daily backups
A backup is saved **once a day** to a `backups` folder next to the database; the **newest seven are kept**. Turn it off, see the last backup time, or open the
folder under **Reports > Data protection**. The Overview reminds administrators when there has been no backup for a week.

### Also
- **What's new** dialog after each update (also under Reports > About)
- Version number in the status bar and About
- Command palette: **Lock screen**

## 🧱 Under the hood
- New: `ims_migrate`, `ims_backup`, `ims_autolock`, `ims_whatsnew`, `ims_version.h`
- Changed: `ims_recovery`, `ims_overview`, `ims_tools`, `ims_appearance`, `dashboard`, `register`, `main`, `IMS.pro`
- New tables (created automatically only if missing): `ims_meta`, `recovery_keys`, `recovery_questions`. **No existing table was changed.**

## ⬆️ Upgrading from v6.1.0 (or earlier)
1. Back up your database.
2. Replace the project files, run **qmake**, rebuild.
3. Start IMS. Missing tables are created automatically. Sign in as administrator and follow the reminder to set the recovery key and security questions.

## ⚠️ Things to know
- **Auto-lock is on by default (30 minutes).** Change it in Appearance > Security.
- **Daily backups are on by default** and use disk space for up to seven copies; switch them off in Reports > Data protection if needed.
- Backups contain all business data. Keep the `backups` folder as protected as the database itself.
