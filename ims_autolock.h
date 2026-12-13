#ifndef IMS_AUTOLOCK_H
#define IMS_AUTOLOCK_H

#include <QObject>
#include <QDialog>
#include <QTimer>
#include <QElapsedTimer>

class QLineEdit;
class QLabel;

/*
 * AutoLock - locks the session after a period of inactivity (or on demand with Ctrl+L).
 * Unlocking needs the current user's password. The lock screen covers the whole window so nothing
 * stays visible. Five wrong passwords close IMS.
 */
class AutoLock : public QObject
{
    Q_OBJECT
public:
    explicit AutoLock(QWidget *window);

    static int minutes();                 // 0 = never
    static void setMinutes(int minutes);  // saved in settings, applies immediately

public slots:
    void lockNow();

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;

private:
    void tick();

    QWidget *m_window;
    QTimer m_timer;
    QElapsedTimer m_idle;
    bool m_locked = false;
};

class LockDialog : public QDialog
{
    Q_OBJECT
public:
    explicit LockDialog(QWidget *window);

protected:
    void reject() override {}             // Esc must not bypass the lock
    void closeEvent(QCloseEvent *e) override;

private:
    bool verify(const QString &password) const;
    void tryUnlock();

    QLineEdit *m_password = nullptr;
    QLabel *m_status = nullptr;
    int m_failures = 0;
};

#endif // IMS_AUTOLOCK_H
