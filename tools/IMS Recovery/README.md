# IMS Recovery (Qt C++)

Last-resort account recovery for IMS. Use it only on the computer you own that
stores the database. Close IMS before running it. Do not install it on employee
computers.

## Build

Needs Qt 6 (or Qt 5.15) with the Widgets and Sql modules.

**Qt Creator:** open `CMakeLists.txt` (or `ims_recovery.pro`), pick a kit, press Run.

**Command line:**

    cmake -S . -B build -DCMAKE_PREFIX_PATH=C:/Qt/6.x.x/mingw_64
    cmake --build build

To share the .exe on Windows, run `windeployqt` on it so the Qt DLLs and the
SQLite driver (`sqldrivers/qsqlite.dll`) are copied next to it.

## Run

    IMSRecovery                      # finds i_m_s.db automatically
    IMSRecovery --db "C:\path\to\i_m_s.db"

## Features

- Accounts overview, unlock one or all
- Administrator: reveal username/email, reset password or PIN, change username/email
- Employees: search, temporary password, activate/deactivate
- Clear recovery key and security questions
- Back up, restore, database health check
- Activity log, light and dark IBM themes
- Automatic backup before the first change

## Permissions

Every button that changes or reveals data asks for administrator permission first.
Run the tool normally, not "as administrator", so that Windows shows the prompt each time.

## Records and backups

- Each session is saved in the `recovery_sessions` table and the audit log.
- Photos are kept in the app's local data folder, under `photos`.
- Backups go to `Documents/IMS Recovery Backups` unless you choose another folder.
  If Documents is synced (for example by OneDrive), the backups are synced too.
- Camera check-in needs Qt 6 Multimedia.
- To show the administrator a notice inside IMS, see `integration/recovery_notice.h`.

## Disclaimer

See [DISCLAIMER.txt](DISCLAIMER.txt). It is for the owner or administrator only.
Do not bundle it into the employee installation.

## Policies

See the [policies](policies/) folder. Fill in the placeholders before release.
