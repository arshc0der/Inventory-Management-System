
#ifndef GLOBALFUNCTIONS_H
#define GLOBALFUNCTIONS_H

#include <QString>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QMap>

class GlobalFunctions
{
private:
    static QString username;
    static int user_ID;
    static QMap<QString, bool> permissions;
    static bool admin;

public:
    GlobalFunctions();

    static QString business_name;
    static QString business_logo_path;

    // Password hashing
    static QString hashPasswordWithSalt(
        const QString &password,
        const QString &salt
        );

    // Password verification
    static bool verifyPassword(
        const QString &enteredPassword,
        const QString &storedHash,
        const QString &storedSalt
        );

    static void set_user(const QString &name, const int &id);
    static QString get_username();
    static int get_user_id();
    static void audit_logs(const QString &action, const QString &details);
    static void set_admin();
    static bool is_admin();
    static void get_business_info(QString &business_name, QString &business_logo_path);

    static void log_user_login();
    static void log_user_logout();
    static void log_add_product();
    static void log_add_sale();
    static void log_update_record();
    static void log_delete_record();

    static bool loadPermissions();
    static bool hasPermission(const QString &permission);
};

#endif // GLOBALFUNCTIONS_H
