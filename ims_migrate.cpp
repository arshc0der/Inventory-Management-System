#include "ims_migrate.h"
#include "ims_version.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QVariant>

namespace Migrate {

namespace {
struct TableDef {
    const char *name;
    const char *sql;
};

// Everything added after the original schema lives here. Add new tables to the end of this list.
const TableDef kTables[] = {
    {"ims_meta",
     "CREATE TABLE ims_meta (key TEXT PRIMARY KEY, value TEXT)"},
    {"recovery_keys",
     "CREATE TABLE recovery_keys ("
     "id INTEGER PRIMARY KEY AUTOINCREMENT, user_id INTEGER NOT NULL, key_hash TEXT NOT NULL, key_salt TEXT NOT NULL, "
     "created_at TEXT DEFAULT CURRENT_TIMESTAMP, last_used_at TEXT)"},
    {"recovery_questions",
     "CREATE TABLE recovery_questions ("
     "id INTEGER PRIMARY KEY AUTOINCREMENT, user_id INTEGER NOT NULL, question TEXT NOT NULL, "
     "answer_hash TEXT NOT NULL, answer_salt TEXT NOT NULL)"},
};

bool g_checked = false;
} // namespace

bool tableExists(const QString &name)
{
    QSqlQuery q;
    q.prepare("SELECT 1 FROM sqlite_master WHERE type = 'table' AND name = ?");
    q.addBindValue(name);
    return q.exec() && q.next();
}

QString metaValue(const QString &key, const QString &fallback)
{
    if (!tableExists("ims_meta"))
        return fallback;
    QSqlQuery q;
    q.prepare("SELECT value FROM ims_meta WHERE key = ?");
    q.addBindValue(key);
    if (q.exec() && q.next())
        return q.value(0).toString();
    return fallback;
}

void setMetaValue(const QString &key, const QString &value)
{
    QSqlQuery q;
    q.prepare("INSERT OR REPLACE INTO ims_meta (key, value) VALUES (?, ?)");
    q.addBindValue(key);
    q.addBindValue(value);
    q.exec();
}

int schemaVersion()
{
    return metaValue("schema_version", "0").toInt();
}

Result run(bool force)
{
    Result r;
    if (g_checked && !force)
        return r;

    for (const TableDef &t : kTables) {
        const QString name = QString::fromLatin1(t.name);
        if (tableExists(name))
            continue;                               // already there: leave it alone
        QSqlQuery q;
        if (q.exec(QString::fromLatin1(t.sql))) {
            r.created << name;
        } else {
            r.ok = false;
            qDebug() << "Migration failed for" << name << ":" << q.lastError().text();
        }
    }

    if (r.ok) {
        setMetaValue("schema_version", QString::number(IMS_SCHEMA_VERSION));
        setMetaValue("app_version", QString::fromLatin1(IMS_VERSION));
        g_checked = true;
    }

    if (!r.created.isEmpty()) {
        // note it in the audit trail under the first administrator (if one exists yet)
        QSqlQuery adm;
        if (adm.exec("SELECT id FROM users ORDER BY id LIMIT 1") && adm.next()) {
            QSqlQuery a;
            a.prepare("INSERT INTO audit_logs (user_id, action, timestamp, details) VALUES (?, 'Database Update', datetime('now'), ?)");
            a.addBindValue(adm.value(0).toInt());
            a.addBindValue("Created missing tables: " + r.created.join(", "));
            a.exec();
        }
        qDebug() << "Database updated, created tables:" << r.created;
    }
    return r;
}

} // namespace Migrate
