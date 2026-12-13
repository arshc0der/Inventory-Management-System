#include "ims_autolock.h"
#include "ims_theme.h"
#include "ims_avatar.h"
#include "globalfunctions.h"

#include <QApplication>
#include <QEvent>
#include <QCloseEvent>
#include <QLineEdit>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFrame>
#include <QSettings>
#include <QSqlQuery>
#include <QMessageBox>
#include <QShowEvent>

// ===========================================================================
// AutoLock
// ===========================================================================
int AutoLock::minutes()
{
    return QSettings("IMS", "InventoryManagementSystem").value("security/autoLockMinutes", 30).toInt();
}

void AutoLock::setMinutes(int m)
{
    QSettings("IMS", "InventoryManagementSystem").setValue("security/autoLockMinutes", m);
}

AutoLock::AutoLock(QWidget *window)
    : QObject(window), m_window(window)
{
    m_idle.start();
    qApp->installEventFilter(this);
    m_timer.setInterval(15000);
    connect(&m_timer, &QTimer::timeout, this, [this]() { tick(); });
    m_timer.start();
}

bool AutoLock::eventFilter(QObject *obj, QEvent *event)
{
    switch (event->type()) {
    case QEvent::MouseMove:
    case QEvent::MouseButtonPress:
    case QEvent::KeyPress:
    case QEvent::Wheel:
    case QEvent::TouchBegin:
        if (!m_locked)
            m_idle.restart();
        break;
    default:
        break;
    }
    return QObject::eventFilter(obj, event);
}

void AutoLock::tick()
{
    const int m = minutes();
    if (m > 0 && !m_locked && m_idle.elapsed() >= qint64(m) * 60 * 1000)
        lockNow();
}

void AutoLock::lockNow()
{
    if (m_locked || !m_window)
        return;
    m_locked = true;
    GlobalFunctions::audit_logs("Session Locked", "Screen locked");
    LockDialog dlg(m_window);
    dlg.exec();
    GlobalFunctions::audit_logs("Session Unlocked", "Screen unlocked");
    m_locked = false;
    m_idle.restart();
}

// ===========================================================================
// LockDialog
// ===========================================================================
LockDialog::LockDialog(QWidget *window)
    : QDialog(window, Qt::Dialog | Qt::FramelessWindowHint)
{
    setProperty("ims_managed", true);
    setModal(true);
    if (window)
        setGeometry(window->frameGeometry());          // cover the whole window

    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(24, 24, 24, 24);
    outer->addStretch(1);

    auto *card = new QFrame(this);
    card->setProperty("role", "sheet");
    card->setFixedWidth(400);
    auto *v = new QVBoxLayout(card);
    v->setContentsMargins(32, 28, 32, 26);
    v->setSpacing(10);

    const QString user = GlobalFunctions::get_username();
    auto *avatar = new QLabel(card);
    avatar->setFixedSize(84, 84);
    avatar->setPixmap(Avatar::pixmap(Avatar::load(user), 84, user));
    v->addWidget(avatar, 0, Qt::AlignHCenter);

    auto *title = new QLabel(tr("Session locked"), card);
    title->setProperty("role", "title");
    title->setAlignment(Qt::AlignCenter);
    v->addWidget(title);
    auto *sub = new QLabel(tr("Signed in as %1. Enter your password to continue.").arg(user), card);
    sub->setProperty("role", "muted");
    sub->setWordWrap(true);
    sub->setAlignment(Qt::AlignCenter);
    v->addWidget(sub);

    m_password = new QLineEdit(card);
    m_password->setEchoMode(QLineEdit::Password);
    m_password->setPlaceholderText(tr("Password"));
    m_password->setMinimumHeight(42);
    v->addSpacing(6);
    v->addWidget(m_password);
    m_status = new QLabel(card);
    m_status->setProperty("role", "muted");
    v->addWidget(m_status);

    auto *unlock = new QPushButton(tr("Unlock"), card);
    unlock->setProperty("role", "primary");
    unlock->setMinimumHeight(44);
    unlock->setCursor(Qt::PointingHandCursor);
    v->addWidget(unlock);
    auto *quit = new QPushButton(tr("Sign out and close IMS"), card);
    quit->setProperty("role", "ghost");
    quit->setCursor(Qt::PointingHandCursor);
    v->addWidget(quit);

    outer->addWidget(card, 0, Qt::AlignHCenter);
    outer->addStretch(1);

    connect(unlock, &QPushButton::clicked, this, [this]() { tryUnlock(); });
    connect(m_password, &QLineEdit::returnPressed, this, [this]() { tryUnlock(); });
    connect(quit, &QPushButton::clicked, this, []() { qApp->quit(); });
    m_password->setFocus();
}

void LockDialog::closeEvent(QCloseEvent *e)
{
    e->ignore();                                       // cannot be closed without unlocking
}

bool LockDialog::verify(const QString &password) const
{
    const QString user = GlobalFunctions::get_username();
    QSqlQuery q;
    q.prepare("SELECT password_hash, password_salt FROM users WHERE username = ?");
    q.addBindValue(user);
    if (!(q.exec() && q.next())) {
        q.prepare("SELECT password_hash, password_salt FROM employees WHERE email = ?");
        q.addBindValue(user);
        if (!(q.exec() && q.next()))
            return false;
    }
    return GlobalFunctions::verifyPassword(password, q.value(0).toString(), q.value(1).toString());
}

void LockDialog::tryUnlock()
{
    if (verify(m_password->text())) {
        accept();
        return;
    }
    ++m_failures;
    m_password->clear();
    if (m_failures >= 5) {
        QMessageBox::warning(this, tr("Too many attempts"), tr("Too many wrong passwords. IMS will close."));
        qApp->quit();
        return;
    }
    m_status->setText(tr("Wrong password. %1 attempt(s) left.").arg(5 - m_failures));
}
