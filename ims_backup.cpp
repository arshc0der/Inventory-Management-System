#include "ims_backup.h"

#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QSettings>
#include <QDate>
#include <QStringList>

namespace Backup {

namespace {
QSettings &cfg()
{
    static QSettings s("IMS", "InventoryManagementSystem");
    return s;
}
constexpr int kKeep = 7;
} // namespace

QString databasePath()
{
    return QSqlDatabase::database().databaseName();
}

QString folder()
{
    return QFileInfo(databasePath()).absolutePath() + "/backups";
}

bool create(const QString &destination, QString *error)
{
    if (QFile::exists(destination))
        QFile::remove(destination);

    QString safe = destination;
    safe.replace("'", "''");
    QSqlQuery q;
    bool ok = q.exec("VACUUM INTO '" + safe + "'");
    if (!ok)
        ok = QFile::copy(databasePath(), destination);          // fallback for very old SQLite builds
    if (!ok && error)
        *error = q.lastError().text();
    return ok;
}

bool autoEnabled()
{
    return cfg().value("backup/auto", true).toBool();
}

void setAutoEnabled(bool on)
{
    cfg().setValue("backup/auto", on);
}

QDateTime lastBackup()
{
    const qint64 t = cfg().value("backup/last", 0).toLongLong();
    return t > 0 ? QDateTime::fromSecsSinceEpoch(t) : QDateTime();
}

void markBackup()
{
    cfg().setValue("backup/last", QDateTime::currentSecsSinceEpoch());
}

int daysSinceLastBackup()
{
    const QDateTime t = lastBackup();
    return t.isValid() ? int(t.daysTo(QDateTime::currentDateTime())) : -1;
}

QString autoIfDue()
{
    if (!autoEnabled())
        return QString();

    QDir dir(folder());
    if (!dir.exists())
        dir.mkpath(".");

    const QString today = QDate::currentDate().toString("yyyyMMdd");
    if (!dir.entryList(QStringList() << ("ims_auto_" + today + "*.db"), QDir::Files).isEmpty())
        return QString();                                        // already backed up today

    const QString path = dir.absoluteFilePath("ims_auto_" + today + "_" + QDateTime::currentDateTime().toString("HHmm") + ".db");
    if (!create(path))
        return QString();
    markBackup();

    // keep only the newest kKeep automatic backups
    const QStringList all = dir.entryList(QStringList() << "ims_auto_*.db", QDir::Files, QDir::Name | QDir::Reversed);
    for (int i = kKeep; i < all.size(); ++i)
        QFile::remove(dir.absoluteFilePath(all.at(i)));
    return path;
}

} // namespace Backup
