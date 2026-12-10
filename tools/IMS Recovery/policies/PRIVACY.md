# Privacy Policy - IMS Recovery

Effective: 10 December 2026 | IMS open-source project, MIT License


## Who is responsible
The business that runs IMS on its computer decides why and how this data is used, and is responsible for it.
IMS is open-source software maintained by arshc0der. The maintainer and does not receive the data the tool records.

## What is recorded
When someone opens a database: the name and reason they type, date and time, system user name, computer name,
operating system, the changes they make, and a photo if a camera works. It also records IP and MAC addresses and a hashed machine ID with each action.
Before sensitive actions it asks Windows to verify the account password. The password is not stored or logged. The tool also reads the account names
and email addresses already in the IMS database.

## Why
To show the administrator who used account recovery, and to investigate misuse.

## Where it is stored
- IMS database: recovery_sessions and recovery_audit tables, and the audit log
- Photos: the app's local data folder (on Windows, under %LOCALAPPDATA%)
- Backups and recovery-history.txt: Documents/IMS Recovery Backups, or a folder you choose

Each backup is a full copy of the IMS database. It can contain employee salary, bank account,
national ID, date of birth and other personal details. Treat backups as confidential.

## Sharing
The tool sends nothing over the internet. If a storage folder is synced or copied by other software
(for example OneDrive), that service receives the files.

## Security
Photos, backups and the history file are not encrypted by this tool. Protect the computer with a separate
Windows account for the owner and with disk encryption.

## Your choices and rights
You can cancel at the check-in screen; the database is then not opened. A backup made just before check-in
remains. To see, correct or delete your information, ask the business that owns the computer.
Depending on where you are, the law may give you further rights.

## Contact
open an issue at https://github.com/arshc0der/Inventory-Management-System/issues (never post personal data, passwords, photos or database files there)
