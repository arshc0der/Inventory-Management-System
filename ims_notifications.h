#ifndef IMS_NOTIFICATIONS_H
#define IMS_NOTIFICATIONS_H

#include <QWidget>
#include <QString>

class QLabel;
class QVBoxLayout;
class QPushButton;

/*
 * NotificationsPage - modern notification centre.
 *   - cards with colour-coded type, relative time, Dismiss / Restore per item
 *   - "Dismiss all", filter chips (All / Unread / Risk / Info) with live counts
 *   - dismissing marks a notification as read (history is kept)
 */
class NotificationsPage : public QWidget
{
    Q_OBJECT
public:
    explicit NotificationsPage(QWidget *parent = nullptr);

public slots:
    void refresh();

signals:
    void unreadChanged(int unread);

private:
    void setFilter(const QString &filter);
    void markAll();
    void setRead(int id, bool read);

    QString m_filter = "unread";
    QLabel *m_summary = nullptr;
    QVBoxLayout *m_list = nullptr;
    QPushButton *m_chipAll = nullptr;
    QPushButton *m_chipUnread = nullptr;
    QPushButton *m_chipRisk = nullptr;
    QPushButton *m_chipInfo = nullptr;
    QPushButton *m_dismissAll = nullptr;
};

#endif // IMS_NOTIFICATIONS_H
