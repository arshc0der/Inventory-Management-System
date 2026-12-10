#pragma once
#include <QString>

class QWidget;

enum class OsAuth { Passed, Failed, Cancelled, Unavailable };

// Shows the operating system's administrator prompt. A standard user must enter an
// administrator's password. Unavailable means no prompt could be shown, for example
// because the tool is already running as administrator.
OsAuth requestAdminPermission(QWidget *parent);

// Asks Windows to show its own sign-in prompt and checks that the password belongs to the
// signed-in Windows account. The password is never saved or logged.
OsAuth checkWindowsPassword(QWidget *parent, const QString &purpose);
