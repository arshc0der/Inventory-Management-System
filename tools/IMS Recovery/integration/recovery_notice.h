#pragma once
// Add this file to the IMS app (needs the Qt Sql and Widgets modules) and call it
// right after an administrator signs in:
//
//     showRecoveryNotice(database, this);   // database = your open QSqlDatabase
//
#include <QDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QPixmap>
#include <QPushButton>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QStringList>
#include <QVBoxLayout>

inline void showRecoveryNotice(const QSqlDatabase &db, QWidget *parent = nullptr)
{
    if (!db.tables().contains("recovery_sessions"))
        return;

    struct Session { QString uid, time, person, reason, user, computer, photo, note, actions; };
    QList<Session> list;
    {
        QSqlQuery q(db);
        q.exec("SELECT uid, started_at, person, reason, os_user, computer, photo_path, photo_note, "
               "actions FROM recovery_sessions WHERE seen=0 ORDER BY started_at");
        while (q.next())
            list << Session{q.value(0).toString(), q.value(1).toString(), q.value(2).toString(),
                            q.value(3).toString(), q.value(4).toString(), q.value(5).toString(),
                            q.value(6).toString(), q.value(7).toString(), q.value(8).toString()};
    }

    for (const Session &s : list) {
        QDialog dialog(parent);
        dialog.setWindowTitle("Account recovery was used");
        auto *layout = new QVBoxLayout(&dialog);

        QPixmap photo(s.photo);
        if (!photo.isNull()) {
            auto *picture = new QLabel;
            picture->setPixmap(photo.scaledToWidth(360, Qt::SmoothTransformation));
            layout->addWidget(picture);
        }
        auto *text = new QLabel;
        text->setTextFormat(Qt::PlainText);   // names are typed by the user
        text->setWordWrap(true);
        text->setText(QString("When: %1\nName given: %2\nReason: %3\nSystem user: %4\nComputer: %5\n"
                              "Photo: %6\n\nWhat was done:\n%7")
                          .arg(s.time, s.person, s.reason, s.user, s.computer, s.note, s.actions));
        layout->addWidget(text);

        auto *buttons = new QHBoxLayout;
        auto *later = new QPushButton("Remind me again");
        auto *ok = new QPushButton("I have reviewed this");
        buttons->addStretch();
        buttons->addWidget(later);
        buttons->addWidget(ok);
        layout->addLayout(buttons);
        QObject::connect(later, &QPushButton::clicked, &dialog, &QDialog::reject);
        QObject::connect(ok, &QPushButton::clicked, &dialog, &QDialog::accept);

        if (dialog.exec() == QDialog::Accepted) {
            QSqlQuery q(db);
            q.prepare("UPDATE recovery_sessions SET seen=1 WHERE uid=?");
            q.addBindValue(s.uid);
            q.exec();
        }
    }
}
