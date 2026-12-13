#ifndef IMS_TOOLS_H
#define IMS_TOOLS_H

#include <QWidget>

class QLabel;
class QCheckBox;

/*
 * ToolsPage - "Reports & Tools"
 *   - printable PDF and CSV reports (inventory valuation, reorder list, sales, orders, customers)
 *   - database backup and restore (admin only)
 *   - keyboard shortcut reference and About
 */
class ToolsPage : public QWidget
{
    Q_OBJECT
public:
    explicit ToolsPage(QWidget *parent = nullptr);

public slots:
    void refresh();         // updates the database size / path line

private:
    void backupDatabase();
    void restoreDatabase();
    QString databasePath() const;

    QLabel *m_dbInfo = nullptr;
    QLabel *m_recKey = nullptr;
    QLabel *m_recQ = nullptr;
    QLabel *m_lastBackup = nullptr;
    QCheckBox *m_autoBackup = nullptr;
};

#endif // IMS_TOOLS_H
