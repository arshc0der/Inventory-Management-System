#ifndef IMS_BACKUP_H
#define IMS_BACKUP_H

#include <QString>
#include <QDateTime>

/*
 * Backup - consistent database snapshots.
 *   - manual backups (Reports > Back up now) and automatic daily backups
 *   - automatic backups go to a "backups" folder next to the database and the newest 7 are kept
 *   - uses SQLite "VACUUM INTO", which is safe while IMS is open
 */
namespace Backup {

QString databasePath();
QString folder();                                   // <database folder>/backups
bool create(const QString &destination, QString *error = nullptr);

bool autoEnabled();
void setAutoEnabled(bool on);
QDateTime lastBackup();                             // newest backup made by IMS (manual or automatic), invalid if none
void markBackup();                                  // remember "a backup was just made"
int daysSinceLastBackup();                          // -1 when there has never been one

// Creates today's automatic backup if it is enabled and none exists yet today.
// Returns the file path when a backup was made, otherwise an empty string.
QString autoIfDue();

} // namespace Backup

#endif // IMS_BACKUP_H
