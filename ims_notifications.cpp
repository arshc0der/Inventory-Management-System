#include "ims_notifications.h"
#include "ims_theme.h"
#include "ims_toast.h"
#include "ims_fx.h"
#include "ims_responsive.h"
#include "globalfunctions.h"

#include <QLabel>
#include <QFrame>
#include <QPushButton>
#include <QButtonGroup>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSqlQuery>
#include <QDateTime>
#include <QTimeZone>
#include <QLocale>
#include <QStyle>

namespace {

void clearLayout(QLayout *l)
{
    while (QLayoutItem *it = l->takeAt(0)) {
        if (it->widget())
            it->widget()->deleteLater();
        delete it;
    }
}

QString ago(const QString &createdAt)
{
    QDateTime t = QDateTime::fromString(createdAt, "yyyy-MM-dd HH:mm:ss");
    if (!t.isValid())
        return createdAt;
    t.setTimeZone(QTimeZone::utc());              // CURRENT_TIMESTAMP is UTC
    const qint64 secs = t.secsTo(QDateTime::currentDateTimeUtc());
    if (secs < 60)        return QObject::tr("just now");
    if (secs < 3600)      return QObject::tr("%1 min ago").arg(secs / 60);
    if (secs < 86400)     return QObject::tr("%1 h ago").arg(secs / 3600);
    if (secs < 86400 * 7) return QObject::tr("%1 d ago").arg(secs / 86400);
    return QLocale().toString(t.toLocalTime().date(), "d MMM yyyy");
}

QPushButton *chip(const QString &text, QWidget *parent)
{
    auto *b = new QPushButton(text, parent);
    b->setCheckable(true);
    b->setCursor(Qt::PointingHandCursor);
    return b;
}
} // namespace

// ---------------------------------------------------------------------------
NotificationsPage::NotificationsPage(QWidget *parent)
    : QWidget(parent)
{
    setObjectName("NotificationsPage");
    setProperty("ims_managed", true);

    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    auto *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    outer->addWidget(scroll);

    auto *content = new QWidget(scroll);
    scroll->setWidget(content);
    auto *root = new QVBoxLayout(content);
    root->setContentsMargins(24, 22, 24, 22);
    root->setSpacing(14);

    // ---- header ----------------------------------------------------------
    auto *head = new FlowRow(content, 640, 10);
    auto *titlesBox = new QWidget(content);
    auto *titles = new QVBoxLayout(titlesBox);
    titles->setContentsMargins(0, 0, 0, 0);
    titles->setSpacing(2);
    auto *title = new QLabel(tr("Notifications"), content);
    title->setProperty("role", "title");
    m_summary = new QLabel(content);
    m_summary->setProperty("role", "muted");
    titles->addWidget(title);
    titles->addWidget(m_summary);
    head->addWidget(titlesBox, 1);
    auto *headBtnBox = new QWidget(content);
    auto *headBtns = new FlowLayout(headBtnBox, 0, 8, 8);

    auto *refreshBtn = new QPushButton(tr("Refresh"), content);
    m_dismissAll = new QPushButton(tr("Dismiss all"), content);
    m_dismissAll->setProperty("role", "primary");
    refreshBtn->setCursor(Qt::PointingHandCursor);
    m_dismissAll->setCursor(Qt::PointingHandCursor);
    headBtns->addWidget(refreshBtn);
    headBtns->addWidget(m_dismissAll);
    head->addWidget(headBtnBox, 0);
    root->addWidget(head);

    // ---- filter chips ----------------------------------------------------
    auto *chipsBox = new QWidget(content);
    auto *chips = new FlowLayout(chipsBox, 0, 8, 8);
    m_chipUnread = chip(tr("Unread"), content);
    m_chipAll    = chip(tr("All"), content);
    m_chipRisk   = chip(tr("Risk"), content);
    m_chipInfo   = chip(tr("Info"), content);
    auto *group = new QButtonGroup(this);
    for (QPushButton *b : {m_chipUnread, m_chipAll, m_chipRisk, m_chipInfo}) {
        group->addButton(b);
        chips->addWidget(b);
    }
    m_chipUnread->setChecked(true);
    root->addWidget(chipsBox);

    // ---- list ------------------------------------------------------------
    auto *holder = new QWidget(content);
    m_list = new QVBoxLayout(holder);
    m_list->setContentsMargins(0, 0, 0, 0);
    m_list->setSpacing(10);
    root->addWidget(holder);
    root->addStretch(1);

    connect(refreshBtn, &QPushButton::clicked, this, [this]() { refresh(); });
    connect(m_dismissAll, &QPushButton::clicked, this, [this]() { markAll(); });
    connect(m_chipUnread, &QPushButton::clicked, this, [this]() { setFilter("unread"); });
    connect(m_chipAll,    &QPushButton::clicked, this, [this]() { setFilter("all"); });
    connect(m_chipRisk,   &QPushButton::clicked, this, [this]() { setFilter("risk"); });
    connect(m_chipInfo,   &QPushButton::clicked, this, [this]() { setFilter("info"); });

    refresh();
}

void NotificationsPage::setFilter(const QString &filter)
{
    m_filter = filter;
    refresh();
}

void NotificationsPage::setRead(int id, bool read)
{
    QSqlQuery q;
    q.prepare("UPDATE notifications SET is_read = ? WHERE notification_id = ?");
    q.addBindValue(read ? 1 : 0);
    q.addBindValue(id);
    q.exec();
    refresh();
}

void NotificationsPage::markAll()
{
    QSqlQuery q;
    if (m_filter == "risk")
        q.exec("UPDATE notifications SET is_read = 1 WHERE type = 'risk'");
    else if (m_filter == "info")
        q.exec("UPDATE notifications SET is_read = 1 WHERE type = 'info'");
    else
        q.exec("UPDATE notifications SET is_read = 1");
    GlobalFunctions::audit_logs("Dismiss Notifications", "Dismissed notifications (" + m_filter + ")");
    Toast::notify(this, tr("All dismissed"), Toast::Success, 1800);
    refresh();
}

void NotificationsPage::refresh()
{
    auto count = [](const QString &where) {
        QSqlQuery q;
        if (q.exec("SELECT COUNT(*) FROM notifications " + where) && q.next())
            return q.value(0).toInt();
        return 0;
    };
    const int total  = count("");
    const int unread = count("WHERE is_read = 0");
    const int risk   = count("WHERE type = 'risk' AND is_read = 0");
    const int info   = count("WHERE type = 'info' AND is_read = 0");

    m_chipUnread->setText(tr("Unread  %1").arg(unread));
    m_chipAll->setText(tr("All  %1").arg(total));
    m_chipRisk->setText(tr("Risk  %1").arg(risk));
    m_chipInfo->setText(tr("Info  %1").arg(info));
    m_chipUnread->setChecked(m_filter == "unread");
    m_chipAll->setChecked(m_filter == "all");
    m_chipRisk->setChecked(m_filter == "risk");
    m_chipInfo->setChecked(m_filter == "info");
    m_summary->setText(unread == 0 ? tr("You are all caught up.")
                                   : tr("%1 unread  |  %2 need attention").arg(unread).arg(risk));
    m_dismissAll->setEnabled(unread > 0);

    QString where;
    if (m_filter == "unread") where = "WHERE is_read = 0";
    else if (m_filter == "risk") where = "WHERE type = 'risk' AND is_read = 0";
    else if (m_filter == "info") where = "WHERE type = 'info' AND is_read = 0";

    clearLayout(m_list);
    QSqlQuery q;
    int shown = 0;
    if (q.exec("SELECT notification_id, message, created_at, COALESCE(type,'info'), is_read FROM notifications " + where +
               " ORDER BY (type = 'risk') DESC, created_at DESC LIMIT 200")) {
        while (q.next()) {
            ++shown;
            const int id = q.value(0).toInt();
            const QString msg = q.value(1).toString();
            const QString when = ago(q.value(2).toString());
            const bool isRisk = q.value(3).toString() == "risk";
            const bool read = q.value(4).toInt() == 1;

            auto *card = new QFrame;
            card->setProperty("role", "card");
            card->setProperty("accent", isRisk ? "4" : "0");          // coloured stripe (see theme)
            auto *h = new QHBoxLayout(card);
            h->setContentsMargins(16, 12, 14, 12);
            h->setSpacing(14);

            auto *glyph = new QLabel(QString(QChar(isRisk ? 0x26A0 : 0x2139)));
            glyph->setProperty("role", isRisk ? "chip-bad" : "chip-ok");
            glyph->setFixedSize(34, 34);
            glyph->setAlignment(Qt::AlignCenter);
            h->addWidget(glyph, 0, Qt::AlignTop);

            auto *col = new QVBoxLayout;
            col->setSpacing(2);
            auto *text = new QLabel(msg);
            text->setWordWrap(true);
            text->setProperty("role", read ? "muted" : "heading");
            auto *meta = new QLabel(QString("%1   |   %2").arg(isRisk ? tr("Risk") : tr("Info"), when));
            meta->setProperty("role", "muted");
            col->addWidget(text);
            col->addWidget(meta);
            h->addLayout(col, 1);

            auto *btn = new QPushButton(read ? tr("Restore") : tr("Dismiss"));
            btn->setProperty("role", read ? "ghost" : "");
            btn->setCursor(Qt::PointingHandCursor);
            connect(btn, &QPushButton::clicked, this, [this, id, read]() { setRead(id, !read); });
            h->addWidget(btn, 0, Qt::AlignVCenter);

            m_list->addWidget(card);
        }
    }

    if (shown == 0) {
        auto *empty = new QFrame;
        empty->setProperty("role", "card");
        auto *v = new QVBoxLayout(empty);
        v->setContentsMargins(24, 36, 24, 36);
        auto *a = new QLabel(QString(QChar(0x2713)));
        a->setProperty("role", "chip-ok");
        a->setFixedSize(44, 44);
        a->setAlignment(Qt::AlignCenter);
        auto *b = new QLabel(tr("Nothing here"));
        b->setProperty("role", "heading");
        auto *c = new QLabel(m_filter == "unread" ? tr("No unread notifications. Nice work.")
                                                 : tr("No notifications match this view."));
        c->setProperty("role", "muted");
        v->addWidget(a, 0, Qt::AlignHCenter);
        v->addWidget(b, 0, Qt::AlignHCenter);
        v->addWidget(c, 0, Qt::AlignHCenter);
        m_list->addWidget(empty);
    }

    emit unreadChanged(unread);
}
