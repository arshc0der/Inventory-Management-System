# IMS Recovery - User Guide

Locked out of **IMS (Inventory Management System)**? IMS Recovery is the last-resort tool for the
**owner or administrator** of the computer that stores the IMS database.

> Try the recovery options inside IMS first. Do not install this tool on employee computers.

## Find your problem

| Problem | Go to |
|---|---|
| I forgot the administrator username or email | [Forgot username or email](#forgot-username-or-email) |
| I forgot the administrator password | [Forgot password](#forgot-password) |
| I forgot the administrator PIN | [Forgot PIN](#forgot-pin) |
| An account is locked | [Locked account](#locked-account) |
| An employee cannot sign in | [Employee cannot sign in](#employee-cannot-sign-in) |
| My old recovery key or questions are lost | [Reset recovery setup](#reset-recovery-setup) |
| I need to back up or restore | [Backups](#backups) |
| Something does not work | [Troubleshooting](#troubleshooting) |

In the screenshots, follow the orange numbers. Personal details are blurred, and the camera
picture is an illustration. The names and emails shown are sample data.

## Before you start

- Windows 10 or 11, 64-bit
- A Windows administrator account (or an administrator who can approve for you)
- The PIN or password you use to sign in to Windows
- IMS closed

## 1. Install

Download the installer only from the project's
[Releases page](https://github.com/arshc0der/Inventory-Management-System/releases).

The installer is not code-signed yet, so Windows may show a warning. Continue **only if you
downloaded the file from the page above**.

![SmartScreen: choose More info](images/01-smartscreen-more-info.png)

![SmartScreen: choose Run anyway](images/02-smartscreen-run-anyway.png)

## 2. Open the database

Start IMS Recovery normally. Do **not** use "Run as administrator".

![Start screen](images/03-start-screen.png)

1. Check the database path, or click **Browse**. It is usually `%APPDATA%\IMS\i_m_s.db`.
2. Type `I OWN THIS INSTALLATION`.
3. Tick the box to accept the terms.
4. Click **Continue**.

A backup is saved before anything is changed.

![Backup saved message](images/05-backup-saved.png)

Windows then asks for administrator permission. Click **Yes**, or let an administrator sign in.

![Windows administrator permission](images/07-administrator-permission.png)

Read what will be recorded, then continue.

![Recording notice](images/04-recording-notice.png)

## 3. Check in

![Check-in window](images/06-check-in.png)

1. Enter your full name.
2. Enter why you are recovering the account.
3. Click **Take photo and continue**. If there is no working camera, use
   **Continue without photo**.

## What you will be asked on each action

| Step | When |
|---|---|
| Windows administrator permission | Every action that changes or reveals data |
| Windows PIN, fingerprint or password, then name and photo | Sensitive actions. A pass lasts 3 minutes |

**Back up now** asks only for administrator permission.

## Forgot username or email

![Administrator page](images/09-administrator.png)

1. Open **Administrator** and click **Reveal username and email**.
2. Approve the prompts. The name, username and email appear below the list.

## Forgot password

![Administrator details and reset](images/10-administrator-details.png)

2. Type a new password: at least 8 characters, with letters and numbers.
3. Repeat it and click **Reset password**.

Then sign in to IMS with the new password.

## Forgot PIN

On the same screen, type 4 digits under **New PIN** (**4**) and click **Reset PIN**.

To change the username or email, edit the two fields at the bottom and click **Save** (**5**).

## Locked account

![Accounts overview](images/08-accounts.png)

Open **Overview**, then either:

1. Select the account and click **Unlock selected**, or
2. Click **Unlock all locked accounts**.

## Employee cannot sign in

![Employees page](images/11-employees.png)

1. Search by name or email.
2. Select the employee.
3. Click **Reset password** and confirm.

Give the temporary password to that employee privately. They must change it at the next sign-in.
If the status is **Inactive**, use **Activate / deactivate**.

## Reset recovery setup

![Recovery setup page](images/12-recovery-setup.png)

Click **Clear recovery key and questions**, then sign in to IMS and create a new recovery key.

## Backups

![Backups page](images/13-backups.png)

1. **Back up now** makes a new copy.
2. **Save a copy to another place**, for example a USB drive.
3. **Restore from a backup** replaces the current database. Changes made after that backup are lost.

Backups are saved in `Documents\IMS Recovery Backups` unless you choose another folder.

> **Keep backups private.** They are not encrypted and hold your business and employee data.
> If OneDrive syncs your Documents folder, backups are uploaded too. Use
> **Change backup folder** to keep them only on this computer.

## Activity log

![Activity log](images/14-activity-log.png)

Every session records the time, person, Windows user, computer, system, IP and MAC address,
machine ID and the changes made. If you see activity you do not recognise, keep the records,
change the administrator password and PIN, and check employee accounts.

## Troubleshooting

| Problem | What to do |
|---|---|
| Database not found | Click **Browse** and choose `i_m_s.db` |
| "The database is in use" | Close IMS completely and try again |
| **Continue** is greyed out | Check the phrase, the tick box and the database path |
| Windows does not accept your PIN | Use the PIN of the Windows account you are signed in to, not the IMS PIN |
| "Locked" after wrong attempts | Wait 15 minutes |
| No administrator prompt | Close the tool and start it normally, not as administrator |
| Camera view is black | Open the camera cover and close other apps that use the camera |

## Reporting a problem

Open an [issue](https://github.com/arshc0der/Inventory-Management-System/issues) with your
Windows version, the tool version, the steps and the error text.

**Issues are public. Never attach** your database or backup files, passwords, PINs, recovery keys,
photos or screenshots that show personal details.
