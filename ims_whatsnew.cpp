#include "ims_whatsnew.h"
#include "ims_version.h"

#include <QDialog>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSettings>
#include <QStringList>

namespace WhatsNew {

void show(QWidget *parent)
{
    QDialog dlg(parent);
    dlg.setWindowTitle(QObject::tr("What's new"));
    dlg.setProperty("ims_managed", true);
    dlg.setMinimumWidth(540);
    auto *v = new QVBoxLayout(&dlg);
    v->setContentsMargins(28, 24, 28, 20);
    v->setSpacing(8);

    auto *chip = new QLabel(QObject::tr("Version %1").arg(QString::fromLatin1(IMS_VERSION)), &dlg);
    chip->setProperty("role", "chip-ok");
    v->addWidget(chip, 0, Qt::AlignLeft);
    auto *title = new QLabel(QObject::tr("What's new"), &dlg);
    title->setProperty("role", "title");
    v->addWidget(title);

    const QStringList items = {
        QObject::tr("<b>Works on small screens.</b> The sidebar collapses to an icon rail on small windows (and scrolls when the window is short), "
                    "cards and toolbars wrap instead of forcing sideways scrolling, and wide tables keep their own scroll bar."),
        QObject::tr("<b>Automatic updates for older databases.</b> IMS now checks for the tables new features need and creates any that are missing, every time it starts and every time an administrator signs in."),
        QObject::tr("<b>Recovery reminders.</b> Administrators who have not set a recovery key and security questions are asked to, on every sign-in until both are set, and right after a company is registered."),
        QObject::tr("<b>Auto-lock.</b> The screen locks after a period of inactivity (set it in Appearance) or on demand with <b>Ctrl+L</b>."),
        QObject::tr("<b>Automatic daily backups.</b> A backup is saved next to the database once a day and the newest seven are kept (Reports &gt; Data protection)."),
        QObject::tr("<b>Check my recovery key</b> and a security status card on the Overview."),
    };
    for (const QString &t : items) {
        auto *l = new QLabel(QString::fromUtf8("\xE2\x80\xA2  ") + t, &dlg);
        l->setWordWrap(true);
        l->setTextFormat(Qt::RichText);
        v->addWidget(l);
    }
    v->addSpacing(8);
    auto *foot = new QHBoxLayout;
    foot->addStretch(1);
    auto *ok = new QPushButton(QObject::tr("Got it"), &dlg);
    ok->setProperty("role", "primary");
    ok->setCursor(Qt::PointingHandCursor);
    foot->addWidget(ok);
    v->addLayout(foot);
    QObject::connect(ok, &QPushButton::clicked, &dlg, &QDialog::accept);
    dlg.exec();
}

void showIfNew(QWidget *parent)
{
    QSettings s("IMS", "InventoryManagementSystem");
    const QString seen = s.value("app/lastSeenVersion").toString();
    const QString now = QString::fromLatin1(IMS_VERSION);
    if (seen == now)
        return;
    s.setValue("app/lastSeenVersion", now);
    if (!seen.isEmpty())            // a brand-new installation has nothing "new" to show
        show(parent);
}

} // namespace WhatsNew
