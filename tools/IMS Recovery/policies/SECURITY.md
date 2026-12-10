# Security Policy

Effective: 10 December 2026 | IMS open-source project, MIT License


## Reporting a vulnerability
Please do not open a public issue. Use GitHub's private vulnerability reporting on the repository,
or open an issue at https://github.com/arshc0der/Inventory-Management-System/issues asking for a private contact, without details. Include the version and the steps to reproduce.

## Known limits
- Anyone who can write to the database file can change accounts, with or without this tool.
- The check-in and notice can be bypassed by someone with that access. They are a deterrent, not proof.
- Photos and backups are not encrypted.
- IMS password hashing is a single round of salted SHA-256, and the PIN is stored without hashing.
