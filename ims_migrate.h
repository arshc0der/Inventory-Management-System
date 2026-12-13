#ifndef IMS_MIGRATE_H
#define IMS_MIGRATE_H

#include <QString>
#include <QStringList>

/*
 * Migrate - keeps existing installations up to date.
 *
 * New features sometimes need extra tables. They are NOT part of the original schema, so a database
 * created by an older version does not have them. Migrate::run() checks, table by table, whether
 * each one exists and creates only what is missing. It never touches existing tables or data, is safe
 * to call repeatedly, and records what it did in the audit log.
 *
 * It runs at start-up and again every time an administrator signs in.
 */
namespace Migrate {

struct Result {
    QStringList created;        // tables that were missing and have just been created
    bool ok = true;
};

bool tableExists(const QString &name);
int schemaVersion();                    // value stored in ims_meta, 0 when there is none
QString metaValue(const QString &key, const QString &fallback = QString());
void setMetaValue(const QString &key, const QString &value);

// force = true re-checks even if a check already succeeded in this session.
Result run(bool force = false);

} // namespace Migrate

#endif // IMS_MIGRATE_H
