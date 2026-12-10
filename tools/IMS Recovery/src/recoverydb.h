#pragma once
#include <QList>
#include <QSqlDatabase>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <functional>

struct Account {
    qlonglong id = 0;
    bool isAdmin = false;
    QString name, username, email;
    bool locked = false;
    bool active = true;
};

struct AuditEntry {
    QString time, action, details;
};

struct CheckIn {
    QString person, reason, photoPath, photoNote;
};

struct ActionRecord {
    QString time, action, person, osUser, computer, system, ip, mac, machineId;
};

// All database work. Functions that return QString return an error message,
// or an empty string on success.
class RecoveryDb {
public:
    ~RecoveryDb() { close(); }

    static QStringList findDatabases();
    static QString mask(const QString &s);
    static bool isStrongPassword(const QString &pw);

    QString open(const QString &path);
    void close();
    QString path() const { return m_path; }

    QList<Account> admins() const;
    QList<Account> employees() const;
    QList<AuditEntry> auditLog(int limit = 300) const;

    void logReveal(qlonglong adminId);
    void logEvent(const QString &details) { audit(firstAdminId(), details); }
    QList<ActionRecord> actionRecords(int limit = 300) const;
    QString resetAdminPassword(qlonglong id, const QString &password);
    QString resetAdminPin(qlonglong id, const QString &pin);
    QString changeAdminIdentity(qlonglong id, const QString &username, const QString &email);
    QString unlock(const Account &account);
    QString unlockAll(int *adminCount, int *employeeCount);
    QString resetEmployeePassword(const Account &employee, QString *temporaryPassword);
    QString setEmployeeActive(const Account &employee, bool active);
    QString clearRecovery();

    // Records who opened the tool. Every later change is added to the same record.
    QString startSession(const CheckIn &checkIn);

    static QString defaultBackupFolder();
    void setBackupFolder(const QString &folder) { m_backupFolder = folder; }
    QString backupFolder() const;
    QString backup(QString *savedTo, const QString &folder = QString());
    QString restore(const QString &backupFile, QString *safetyCopy);
    QString healthCheck() const;

    QString lastBackup() const { return m_lastBackup; }

private:
    QString backupOnce();
    QString transaction(const std::function<QString()> &work);
    QString run(const QString &sql, const QVariantList &args, int *affected = nullptr);
    void audit(qlonglong adminId, const QString &details);
    qlonglong firstAdminId() const;

    QSqlDatabase m_db;
    QString m_path;
    QString m_lastBackup;
    QString m_backupFolder;
    QString m_sessionUid;
    QString m_person;
    bool m_backedUp = false;
};
