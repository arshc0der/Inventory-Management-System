#include "recoverydb.h"
#include "sysinfo.h"

#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QTextStream>
#include <QStandardPaths>
#include <QUuid>

static const char *kConnection = "ims_recovery";

static const char *kAuditTable =
    "CREATE TABLE IF NOT EXISTS recovery_audit (id TEXT PRIMARY KEY, session_uid TEXT, at TEXT, "
    "action TEXT, person TEXT, os_user TEXT, computer TEXT, system TEXT, ip TEXT, mac TEXT, "
    "machine_id TEXT)";

// Same scheme as the application: SHA-256 of (password + salt), hex.
static QString shaHex(const QString &password, const QString &salt)
{
    return QString::fromLatin1(
        QCryptographicHash::hash((password + salt).toUtf8(), QCryptographicHash::Sha256).toHex());
}

static QString newSalt()
{
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

static QString temporaryPasswordText()
{
    const QString chars = QStringLiteral("abcdefghjkmnpqrstuvwxyzABCDEFGHJKLMNPQRSTUVWXYZ23456789");
    QString out;
    do {
        out.clear();
        for (int i = 0; i < 10; ++i)
            out += chars.at(QRandomGenerator::system()->bounded(int(chars.size())));
    } while (!RecoveryDb::isStrongPassword(out));
    return out;
}

QStringList RecoveryDb::findDatabases()
{
    QStringList roots;
    for (const char *var : {"APPDATA", "LOCALAPPDATA"}) {
        const QString value = qEnvironmentVariable(var);
        if (!value.isEmpty())
            roots << value;
    }
    roots << QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)
          << QDir::homePath() + "/.local/share"
          << QDir::homePath() + "/Library/Application Support";

    const QString file = QStringLiteral("i_m_s.db");
    const auto subDirs = [](const QString &dir) {
        QStringList out;
        const auto list = QDir(dir).entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);
        for (const QFileInfo &info : list)
            out << info.absoluteFilePath();
        return out;
    };

    QStringList found;
    const auto check = [&](const QString &dir) {
        const QFileInfo info(QDir(dir).filePath(file));
        if (info.isFile() && !found.contains(info.canonicalFilePath()))
            found << info.canonicalFilePath();
    };
    for (const QString &root : roots) {
        if (root.isEmpty())
            continue;
        check(root);
        for (const QString &first : subDirs(root)) {
            check(first);
            for (const QString &second : subDirs(first))
                check(second);
        }
    }
    return found;
}

QString RecoveryDb::mask(const QString &s)
{
    if (s.isEmpty())
        return QString();
    const int at = s.indexOf('@');
    if (at >= 0)
        return mask(s.left(at)) + s.mid(at);
    if (s.size() <= 2)
        return s.left(1) + "*";
    return s.left(1) + QString(qMin(6, int(s.size()) - 2), '*') + s.right(1);
}

bool RecoveryDb::isStrongPassword(const QString &pw)
{
    return pw.size() >= 8
        && pw.contains(QRegularExpression("[A-Za-z]"))
        && pw.contains(QRegularExpression("[0-9]"));
}

QString RecoveryDb::open(const QString &path)
{
    close();
    if (!QFileInfo(path).isFile())
        return "The database file was not found.";

    m_db = QSqlDatabase::addDatabase("QSQLITE", kConnection);
    m_db.setDatabaseName(path);
    m_db.setConnectOptions("QSQLITE_BUSY_TIMEOUT=3000");
    if (!m_db.open()) {
        const QString error = m_db.lastError().text();
        close();
        return "Could not open the database: " + error;
    }

    QString error;
    {
        QSqlQuery q(m_db);
        if (!q.exec("SELECT 1 FROM users LIMIT 1"))
            error = "This does not look like an IMS database (no readable 'users' table).";
        q.finish();
        if (error.isEmpty()) {
            // Fails if another program is writing to the database right now.
            if (!q.exec("BEGIN IMMEDIATE"))
                error = "The database is in use. Close IMS and try again.";
            else
                q.exec("ROLLBACK");
        }
    }
    if (!error.isEmpty()) {
        close();
        return error;
    }
    m_path = path;
    return QString();
}

void RecoveryDb::close()
{
    if (m_db.isValid()) {
        m_db.close();
        m_db = QSqlDatabase();
        QSqlDatabase::removeDatabase(kConnection);
    }
    m_path.clear();
    m_sessionUid.clear();
    m_backedUp = false;
}

QList<Account> RecoveryDb::admins() const
{
    QList<Account> out;
    QSqlQuery q(m_db);
    q.exec("SELECT id, username, email, name, account_locked FROM users ORDER BY id");
    while (q.next()) {
        Account a;
        a.isAdmin = true;
        a.id = q.value(0).toLongLong();
        a.username = q.value(1).toString();
        a.email = q.value(2).toString();
        a.name = q.value(3).toString();
        a.locked = q.value(4).toInt() != 0;
        out << a;
    }
    return out;
}

QList<Account> RecoveryDb::employees() const
{
    QList<Account> out;
    QSqlQuery q(m_db);
    q.exec("SELECT employee_id, name, email, is_active, account_locked FROM employees ORDER BY name");
    while (q.next()) {
        Account a;
        a.id = q.value(0).toLongLong();
        a.name = q.value(1).toString();
        a.email = q.value(2).toString();
        a.active = q.value(3).toInt() != 0;
        a.locked = q.value(4).toInt() != 0;
        out << a;
    }
    return out;
}

QList<AuditEntry> RecoveryDb::auditLog(int limit) const
{
    QList<AuditEntry> out;
    QSqlQuery q(m_db);
    q.prepare("SELECT timestamp, action, details FROM audit_logs ORDER BY rowid DESC LIMIT ?");
    q.addBindValue(limit);
    q.exec();
    while (q.next())
        out << AuditEntry{q.value(0).toString(), q.value(1).toString(), q.value(2).toString()};
    return out;
}

qlonglong RecoveryDb::firstAdminId() const
{
    const auto list = admins();
    return list.isEmpty() ? 0 : list.first().id;
}

void RecoveryDb::audit(qlonglong adminId, const QString &details)
{
    // A missing audit table must not block recovery, so errors are ignored.
    run("INSERT INTO audit_logs (user_id, action, timestamp, details) "
        "VALUES (?, 'Recovery Tool', datetime('now'), ?)",
        {adminId, details});
    if (m_sessionUid.isEmpty())
        return;
    run("UPDATE recovery_sessions SET actions = actions || ? || char(10), seen=0 WHERE uid=?",
        {details, m_sessionUid});
    const SystemInfo info = systemInfo();
    run("INSERT INTO recovery_audit (id, session_uid, at, action, person, os_user, computer, system, "
        "ip, mac, machine_id) VALUES (?,?,?,?,?,?,?,?,?,?,?)",
        {newSalt(), m_sessionUid,
         QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"), details, m_person,
         info.osUser, info.computer, info.system, info.ip, info.mac, info.machineId});
}

QList<ActionRecord> RecoveryDb::actionRecords(int limit) const
{
    QList<ActionRecord> out;
    QSqlQuery q(m_db);
    q.prepare("SELECT at, action, person, os_user, computer, system, ip, mac, machine_id "
              "FROM recovery_audit ORDER BY rowid DESC LIMIT ?");
    q.addBindValue(limit);
    q.exec();
    while (q.next())
        out << ActionRecord{q.value(0).toString(), q.value(1).toString(), q.value(2).toString(),
                            q.value(3).toString(), q.value(4).toString(), q.value(5).toString(),
                            q.value(6).toString(), q.value(7).toString(), q.value(8).toString()};
    return out;
}

QString RecoveryDb::run(const QString &sql, const QVariantList &args, int *affected)
{
    QSqlQuery q(m_db);
    if (!q.prepare(sql))
        return q.lastError().text();
    for (const QVariant &value : args)
        q.addBindValue(value);
    if (!q.exec())
        return q.lastError().text();
    if (affected)
        *affected = q.numRowsAffected();
    return QString();
}

QString RecoveryDb::defaultBackupFolder()
{
    return QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation)
        + "/IMS Recovery Backups";
}

QString RecoveryDb::backupFolder() const
{
    return m_backupFolder.isEmpty() ? defaultBackupFolder() : m_backupFolder;
}

QString RecoveryDb::backup(QString *savedTo, const QString &folder)
{
    const QString dir = folder.isEmpty() ? backupFolder() : folder;
    if (!QDir().mkpath(dir))
        return "Cannot create the backup folder: " + dir;
    const QString dest = QDir(dir).filePath(
        "i_m_s-backup-" + QDateTime::currentDateTime().toString("yyyyMMdd-HHmmss-zzz") + ".db");
    // VACUUM INTO makes a consistent copy even if the database uses WAL mode.
    QString quoted = dest;
    quoted.replace("'", "''");
    QSqlQuery q(m_db);
    if (!q.exec("VACUUM INTO '" + quoted + "'"))
        return "Backup failed: " + q.lastError().text();
    m_lastBackup = dest;
    m_backedUp = true;
    if (savedTo)
        *savedTo = dest;
    return QString();
}

static const char *kSessionTable =
    "CREATE TABLE IF NOT EXISTS recovery_sessions (uid TEXT PRIMARY KEY, started_at TEXT, "
    "person TEXT, reason TEXT, os_user TEXT, computer TEXT, system TEXT, photo_path TEXT, "
    "photo_note TEXT, backup_path TEXT, actions TEXT NOT NULL DEFAULT '', "
    "seen INTEGER NOT NULL DEFAULT 0)";

QString RecoveryDb::startSession(const CheckIn &checkIn)
{
    const QString uid = newSalt();
    const QString now = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss");
    const SystemInfo info = systemInfo();

    const QString result = transaction([&] {
        QString error = run(kSessionTable, {});
        if (error.isEmpty())
            error = run(kAuditTable, {});
        if (!error.isEmpty())
            return error;
        error = run("INSERT INTO recovery_sessions (uid, started_at, person, reason, os_user, "
                    "computer, system, photo_path, photo_note, backup_path) "
                    "VALUES (?,?,?,?,?,?,?,?,?,?)",
                    {uid, now, checkIn.person, checkIn.reason, info.osUser, info.computer,
                     info.system, checkIn.photoPath, checkIn.photoNote,
                     m_lastBackup});
        if (error.isEmpty()) {
            m_sessionUid = uid;
            m_person = checkIn.person;
            audit(firstAdminId(), QString("Recovery tool opened by %1. %2 %3")
                                      .arg(checkIn.person, checkIn.photoNote, info.summary()));
        }
        return error;
    });
    if (!result.isEmpty()) {
        m_sessionUid.clear();
        return result;
    }

    // A second, plain-text record kept outside the database.
    QFile history(QDir(backupFolder()).filePath("recovery-history.txt"));
    if (history.open(QIODevice::Append | QIODevice::Text)) {
        QTextStream out(&history);
        out << now << " | " << checkIn.person << " | " << info.summary() << " | "
            << checkIn.reason << " | " << checkIn.photoNote << " " << checkIn.photoPath << "\n";
    }
    return QString();
}

QString RecoveryDb::backupOnce()
{
    return m_backedUp ? QString() : backup(nullptr);
}

// Backup first, then apply the change as one all-or-nothing transaction.
QString RecoveryDb::transaction(const std::function<QString()> &work)
{
    if (!m_db.isOpen())
        return "No database is open.";
    QString error = backupOnce();
    if (!error.isEmpty())
        return error;

    QSqlQuery q(m_db);
    if (!q.exec("BEGIN IMMEDIATE"))
        return "The database is in use. Close IMS and try again.";
    error = work();
    if (error.isEmpty() && !q.exec("COMMIT"))
        error = q.lastError().text();
    if (!error.isEmpty())
        q.exec("ROLLBACK");
    return error;
}

void RecoveryDb::logReveal(qlonglong adminId)
{
    audit(adminId, "Administrator username/email revealed");
}

QString RecoveryDb::resetAdminPassword(qlonglong id, const QString &password)
{
    if (!isStrongPassword(password))
        return "Use at least 8 characters with letters and numbers.";
    return transaction([&] {
        const QString salt = newSalt();
        const QString error = run(
            "UPDATE users SET password_hash=?, password_salt=?, failed_login_attempts=0, "
            "account_locked=0, lockout_time=NULL, password_reset_token=NULL WHERE id=?",
            {shaHex(password, salt), salt, id});
        if (error.isEmpty())
            audit(id, "Administrator password reset");
        return error;
    });
}

QString RecoveryDb::resetAdminPin(qlonglong id, const QString &pin)
{
    if (!QRegularExpression("^[0-9]{4}$").match(pin).hasMatch())
        return "The PIN must be exactly 4 digits.";
    return transaction([&] {
        const QString error = run("UPDATE users SET pin=? WHERE id=?", {pin.toInt(), id});
        if (error.isEmpty())
            audit(id, "Administrator PIN reset");
        return error;
    });
}

QString RecoveryDb::changeAdminIdentity(qlonglong id, const QString &username, const QString &email)
{
    if (username.trimmed().isEmpty() || !email.contains('@'))
        return "Enter a username and a valid email address.";
    return transaction([&] {
        const QString error = run("UPDATE users SET username=?, email=? WHERE id=?",
                                  {username.trimmed(), email.trimmed(), id});
        if (error.isEmpty())
            audit(id, "Administrator username/email changed");
        return error;
    });
}

QString RecoveryDb::unlock(const Account &account)
{
    return transaction([&] {
        const QString sql = account.isAdmin
            ? "UPDATE users SET account_locked=0, failed_login_attempts=0, lockout_time=NULL WHERE id=?"
            : "UPDATE employees SET account_locked=0, failed_login_attempts=0, lockout_time=NULL WHERE employee_id=?";
        const QString error = run(sql, {account.id});
        if (error.isEmpty())
            audit(account.isAdmin ? account.id : firstAdminId(),
                  QString("Unlocked account of %1").arg(account.name));
        return error;
    });
}

QString RecoveryDb::unlockAll(int *adminCount, int *employeeCount)
{
    return transaction([&] {
        QString error = run("UPDATE users SET account_locked=0, failed_login_attempts=0, lockout_time=NULL "
                            "WHERE account_locked=1 OR failed_login_attempts>0", {}, adminCount);
        if (!error.isEmpty())
            return error;
        error = run("UPDATE employees SET account_locked=0, failed_login_attempts=0, lockout_time=NULL "
                    "WHERE account_locked=1 OR failed_login_attempts>0", {}, employeeCount);
        if (error.isEmpty())
            audit(firstAdminId(), QString("Unlocked %1 administrator and %2 employee account(s)")
                                      .arg(*adminCount).arg(*employeeCount));
        return error;
    });
}

QString RecoveryDb::resetEmployeePassword(const Account &employee, QString *temporaryPassword)
{
    const QString password = temporaryPasswordText();
    const QString result = transaction([&] {
        const QString salt = newSalt();
        const QString error = run(
            "UPDATE employees SET password_hash=?, password_salt=?, force_password_change=1, "
            "failed_login_attempts=0, account_locked=0, lockout_time=NULL WHERE employee_id=?",
            {shaHex(password, salt), salt, employee.id});
        if (error.isEmpty())
            audit(firstAdminId(), QString("Employee password reset for %1").arg(employee.name));
        return error;
    });
    if (result.isEmpty())
        *temporaryPassword = password;
    return result;
}

QString RecoveryDb::setEmployeeActive(const Account &employee, bool active)
{
    return transaction([&] {
        const QString error = run("UPDATE employees SET is_active=? WHERE employee_id=?",
                                  {active ? 1 : 0, employee.id});
        if (error.isEmpty())
            audit(firstAdminId(), QString("Employee %1 %2")
                                      .arg(employee.name, QString(active ? "activated" : "deactivated")));
        return error;
    });
}

QString RecoveryDb::clearRecovery()
{
    return transaction([&] {
        for (const QString &table : {QString("recovery_keys"), QString("recovery_questions")}) {
            if (!m_db.tables().contains(table))
                continue;
            const QString error = run("DELETE FROM " + table, {});
            if (!error.isEmpty())
                return error;
        }
        audit(firstAdminId(), "Recovery key and security questions cleared");
        return QString();
    });
}

QString RecoveryDb::healthCheck() const
{
    QSqlQuery q(m_db);
    if (!q.exec("PRAGMA integrity_check"))
        return q.lastError().text();
    QStringList lines;
    while (q.next())
        lines << q.value(0).toString();
    return lines.join('\n');
}

static bool isImsDatabase(const QString &file)
{
    const QString name = "ims_recovery_check";
    bool ok = false;
    {
        QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE", name);
        db.setDatabaseName(file);
        db.setConnectOptions("QSQLITE_OPEN_READONLY");
        if (db.open()) {
            QSqlQuery q(db);
            ok = q.exec("SELECT 1 FROM users LIMIT 1");
            q.finish();
            ok = ok && q.exec("PRAGMA quick_check") && q.next() && q.value(0).toString() == "ok";
        }
        db.close();
    }
    QSqlDatabase::removeDatabase(name);
    return ok;
}

QString RecoveryDb::restore(const QString &backupFile, QString *safetyCopy)
{
    if (QFileInfo(backupFile).canonicalFilePath() == QFileInfo(m_path).canonicalFilePath())
        return "That is the database that is already open.";
    if (!isImsDatabase(backupFile))
        return "That file is not a healthy IMS database.";

    QString error = backup(safetyCopy);
    if (!error.isEmpty())
        return error;

    // Keep both histories, so restoring an old backup cannot erase them.
    const auto readAll = [this](const QString &table) {
        QList<QVariantList> rows;
        QSqlQuery q(m_db);
        if (q.exec("SELECT * FROM " + table)) {
            while (q.next()) {
                QVariantList row;
                for (int i = 0; i < q.record().count(); ++i)
                    row << q.value(i);
                rows << row;
            }
        }
        return rows;
    };
    const QList<QVariantList> history = readAll("recovery_sessions");
    const QList<QVariantList> actions = readAll("recovery_audit");
    const QString sessionUid = m_sessionUid;

    const QString target = m_path;
    const QString temp = target + ".restore-tmp";
    QFile::remove(temp);
    if (!QFile::copy(backupFile, temp))
        return "Could not copy the backup file.";

    close();
    if (!QFile::remove(target)) {
        QFile::remove(temp);
        open(target);
        m_sessionUid = sessionUid;
        return "Could not replace the database. Close IMS and try again.";
    }
    for (const char *suffix : {"-wal", "-shm", "-journal"})
        QFile::remove(target + suffix);
    if (!QFile::rename(temp, target))
        return "Restore failed. Your previous data is in: " + *safetyCopy;

    error = open(target);
    if (error.isEmpty()) {
        m_backedUp = true;
        run(kSessionTable, {});
        run(kAuditTable, {});
        for (const QVariantList &row : history)
            run("INSERT OR REPLACE INTO recovery_sessions VALUES (?,?,?,?,?,?,?,?,?,?,?,?)", row);
        for (const QVariantList &row : actions)
            run("INSERT OR REPLACE INTO recovery_audit VALUES (?,?,?,?,?,?,?,?,?,?,?)", row);
        m_sessionUid = sessionUid;
        audit(firstAdminId(), "Database restored from backup");
    }
    return error;
}
