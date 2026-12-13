#include "ims_recovery.h"
#include "ims_theme.h"
#include "ims_toast.h"
#include "ims_migrate.h"
#include "globalfunctions.h"

#include <QStackedWidget>
#include <QLineEdit>
#include <QComboBox>
#include <QLabel>
#include <QCheckBox>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QHeaderView>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFrame>
#include <QMessageBox>
#include <QFileDialog>
#include <QFile>
#include <QTextStream>
#include <QDir>
#include <QDate>
#include <QDateTime>
#include <QClipboard>
#include <QApplication>
#include <QSettings>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QUuid>
#include <QSqlQuery>
#include <QSqlError>
#include <QFont>
#include <QInputDialog>
#include <QSignalBlocker>
#include <QSet>
#include <QBrush>

// ===========================================================================
// Core
// ===========================================================================
namespace Recovery {

namespace {
QSettings &cfg()
{
    static QSettings s("IMS", "InventoryManagementSystem");
    return s;
}

QString normalizeKey(const QString &k)
{
    QString out;
    for (const QChar &c : k) {
        if (c.isLetterOrNumber())
            out += c.toUpper();
    }
    return out;
}

QString normalizeAnswer(const QString &a)
{
    return a.trimmed().toLower().simplified();
}

QString newSalt() { return QUuid::createUuid().toString(QUuid::WithoutBraces); }

QString randomPassword()
{
    const QString chars = "abcdefghjkmnpqrstuvwxyzABCDEFGHJKLMNPQRSTUVWXYZ23456789";
    QString p;
    for (int i = 0; i < 8; ++i)
        p += chars.at(int(QRandomGenerator::system()->bounded(chars.size())));
    return p;
}
} // namespace

void ensureTables()
{
    // Checks whether the recovery tables exist and creates any that are missing (cached after the first success).
    Migrate::run();
}

int currentAdminId()
{
    QSqlQuery q;
    q.prepare("SELECT id FROM users WHERE username = ?");
    q.addBindValue(GlobalFunctions::get_username());
    if (q.exec() && q.next())
        return q.value(0).toInt();
    return -1;
}

QList<AdminInfo> admins()
{
    QList<AdminInfo> list;
    QSqlQuery q;
    if (q.exec("SELECT id, username, email, name FROM users ORDER BY id")) {
        while (q.next()) {
            AdminInfo a;
            a.id = q.value(0).toInt();
            a.username = q.value(1).toString();
            a.email = q.value(2).toString();
            a.name = q.value(3).toString();
            list << a;
        }
    }
    return list;
}

AdminInfo adminInfo(int id)
{
    for (const AdminInfo &a : admins())
        if (a.id == id)
            return a;
    return AdminInfo();
}

QString maskUsername(const QString &s)
{
    if (s.size() <= 2)
        return s.left(1) + "*";
    return s.left(1) + QString(qMin(6, s.size() - 2), '*') + s.right(1);
}

QString maskEmail(const QString &s)
{
    const int at = s.indexOf('@');
    if (at <= 0)
        return maskUsername(s);
    return maskUsername(s.left(at)) + s.mid(at);
}

void audit(int userId, const QString &action, const QString &details)
{
    QSqlQuery q;
    q.prepare("INSERT INTO audit_logs (user_id, action, timestamp, details) VALUES (?, ?, datetime('now'), ?)");
    q.addBindValue(userId);
    q.addBindValue(action);
    q.addBindValue(details);
    q.exec();
}

// ---- recovery key ---------------------------------------------------------
QString generateKey(int userId)
{
    ensureTables();
    const QString alphabet = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";   // no 0/O/1/I
    QString raw;
    for (int i = 0; i < 20; ++i)
        raw += alphabet.at(int(QRandomGenerator::system()->bounded(alphabet.size())));

    const QString salt = newSalt();
    QSqlQuery del;
    del.prepare("DELETE FROM recovery_keys WHERE user_id = ?");
    del.addBindValue(userId);
    del.exec();

    QSqlQuery ins;
    ins.prepare("INSERT INTO recovery_keys (user_id, key_hash, key_salt) VALUES (?, ?, ?)");
    ins.addBindValue(userId);
    ins.addBindValue(GlobalFunctions::hashPasswordWithSalt(raw, salt));
    ins.addBindValue(salt);
    ins.exec();

    return raw.mid(0, 4) + "-" + raw.mid(4, 4) + "-" + raw.mid(8, 4) + "-" + raw.mid(12, 4) + "-" + raw.mid(16, 4);
}

bool hasKey(int userId, QString *createdAt)
{
    ensureTables();
    QSqlQuery q;
    q.prepare("SELECT created_at FROM recovery_keys WHERE user_id = ? ORDER BY id DESC LIMIT 1");
    q.addBindValue(userId);
    if (q.exec() && q.next()) {
        if (createdAt)
            *createdAt = q.value(0).toString().left(10);
        return true;
    }
    return false;
}

int adminForKey(const QString &key)
{
    ensureTables();
    const QString norm = normalizeKey(key);
    if (norm.size() != 20)
        return -1;
    QSqlQuery q;
    if (!q.exec("SELECT id, user_id, key_hash, key_salt FROM recovery_keys"))
        return -1;
    while (q.next()) {
        if (GlobalFunctions::hashPasswordWithSalt(norm, q.value(3).toString()) == q.value(2).toString()) {
            QSqlQuery upd;
            upd.prepare("UPDATE recovery_keys SET last_used_at = datetime('now') WHERE id = ?");
            upd.addBindValue(q.value(0).toInt());
            upd.exec();
            return q.value(1).toInt();
        }
    }
    return -1;
}

// ---- security questions -----------------------------------------------------
QStringList presetQuestions()
{
    return {QObject::tr("What was the name of your first pet?"),
            QObject::tr("In which city were you born?"),
            QObject::tr("What was the name of your first school?"),
            QObject::tr("What is your mother's maiden name?"),
            QObject::tr("What was your childhood nickname?"),
            QObject::tr("What was the make of your first vehicle?"),
            QObject::tr("What is the name of your favourite teacher?"),
            QObject::tr("What street did you grow up on?")};
}

bool saveQuestions(int userId, const QStringList &qs, const QStringList &as)
{
    ensureTables();
    if (qs.size() != as.size() || qs.isEmpty())
        return false;
    QSqlQuery del;
    del.prepare("DELETE FROM recovery_questions WHERE user_id = ?");
    del.addBindValue(userId);
    del.exec();
    for (int i = 0; i < qs.size(); ++i) {
        const QString salt = newSalt();
        QSqlQuery ins;
        ins.prepare("INSERT INTO recovery_questions (user_id, question, answer_hash, answer_salt) VALUES (?, ?, ?, ?)");
        ins.addBindValue(userId);
        ins.addBindValue(qs.at(i));
        ins.addBindValue(GlobalFunctions::hashPasswordWithSalt(normalizeAnswer(as.at(i)), salt));
        ins.addBindValue(salt);
        if (!ins.exec())
            return false;
    }
    return true;
}

QStringList questions(int userId)
{
    ensureTables();
    QStringList out;
    QSqlQuery q;
    q.prepare("SELECT question FROM recovery_questions WHERE user_id = ? ORDER BY id");
    q.addBindValue(userId);
    if (q.exec())
        while (q.next())
            out << q.value(0).toString();
    return out;
}

bool verifyAnswers(int userId, const QStringList &answers)
{
    ensureTables();
    QSqlQuery q;
    q.prepare("SELECT answer_hash, answer_salt FROM recovery_questions WHERE user_id = ? ORDER BY id");
    q.addBindValue(userId);
    if (!q.exec())
        return false;
    int i = 0;
    while (q.next()) {
        if (i >= answers.size())
            return false;
        if (GlobalFunctions::hashPasswordWithSalt(normalizeAnswer(answers.at(i)), q.value(1).toString()) != q.value(0).toString())
            return false;
        ++i;
    }
    return i > 0 && i == answers.size();
}

// ---- throttling ---------------------------------------------------------------
bool throttled(int *secondsLeft)
{
    const qint64 until = cfg().value("recovery/lockedUntil", 0).toLongLong();
    const qint64 now = QDateTime::currentSecsSinceEpoch();
    if (until > now) {
        if (secondsLeft)
            *secondsLeft = int(until - now);
        return true;
    }
    return false;
}

void recordFailure()
{
    const int fails = cfg().value("recovery/fails", 0).toInt() + 1;
    if (fails >= 5) {
        cfg().setValue("recovery/fails", 0);
        cfg().setValue("recovery/lockedUntil", QDateTime::currentSecsSinceEpoch() + 15 * 60);
    } else {
        cfg().setValue("recovery/fails", fails);
    }
}

void clearFailures()
{
    cfg().setValue("recovery/fails", 0);
    cfg().setValue("recovery/lockedUntil", 0);
}

// ---- changes -------------------------------------------------------------------
bool setAdminPassword(int userId, const QString &password)
{
    const QString salt = newSalt();
    QSqlQuery q;
    q.prepare("UPDATE users SET password_hash = ?, password_salt = ?, failed_login_attempts = 0, account_locked = 0, "
              "lockout_time = NULL, password_reset_token = NULL WHERE id = ?");
    q.addBindValue(GlobalFunctions::hashPasswordWithSalt(password, salt));
    q.addBindValue(salt);
    q.addBindValue(userId);
    return q.exec();
}

bool setAdminPin(int userId, int pin)
{
    QSqlQuery q;
    q.prepare("UPDATE users SET pin = ? WHERE id = ?");
    q.addBindValue(pin);
    q.addBindValue(userId);
    return q.exec();
}

bool unlockAdmin(int userId)
{
    QSqlQuery q;
    q.prepare("UPDATE users SET account_locked = 0, failed_login_attempts = 0, lockout_time = NULL WHERE id = ?");
    q.addBindValue(userId);
    return q.exec();
}

QString resetEmployeePassword(int employeeId, bool *ok)
{
    const QString temp = randomPassword();
    const QString salt = newSalt();
    QSqlQuery q;
    q.prepare("UPDATE employees SET password_hash = ?, password_salt = ?, force_password_change = 1, failed_login_attempts = 0, "
              "account_locked = 0, lockout_time = NULL, updated_at = CURRENT_TIMESTAMP WHERE employee_id = ?");
    q.addBindValue(GlobalFunctions::hashPasswordWithSalt(temp, salt));
    q.addBindValue(salt);
    q.addBindValue(employeeId);
    const bool done = q.exec();
    if (ok)
        *ok = done;
    return done ? temp : QString();
}

bool unlockEmployee(int employeeId)
{
    QSqlQuery q;
    q.prepare("UPDATE employees SET account_locked = 0, failed_login_attempts = 0, lockout_time = NULL WHERE employee_id = ?");
    q.addBindValue(employeeId);
    return q.exec();
}

// ---- UI helpers -------------------------------------------------------------------
void showKeyDialog(QWidget *parent, const QString &key)
{
    QDialog dlg(parent);
    dlg.setWindowTitle(QObject::tr("Your recovery key"));
    dlg.setProperty("ims_managed", true);
    dlg.setMinimumWidth(520);
    auto *v = new QVBoxLayout(&dlg);
    v->setContentsMargins(26, 22, 26, 20);
    v->setSpacing(10);

    auto *t = new QLabel(QObject::tr("Your recovery key"), &dlg);
    t->setProperty("role", "title");
    v->addWidget(t);
    auto *warn = new QLabel(QObject::tr("This key is shown <b>only once</b>. It lets you regain access if you forget your username, "
                                        "email, password or PIN. Store it somewhere safe and private (a password manager or a printed copy "
                                        "in a locked drawer). Anyone with this key can reset the administrator password."), &dlg);
    warn->setWordWrap(true);
    warn->setProperty("role", "muted");
    v->addWidget(warn);

    auto *box = new QFrame(&dlg);
    box->setProperty("role", "card");
    auto *bl = new QVBoxLayout(box);
    bl->setContentsMargins(18, 16, 18, 16);
    auto *k = new QLabel(key, box);
    QFont mono("Consolas");
    mono.setStyleHint(QFont::Monospace);
    mono.setPointSize(17);
    mono.setBold(true);
    k->setFont(mono);
    k->setAlignment(Qt::AlignCenter);
    k->setTextInteractionFlags(Qt::TextSelectableByMouse);
    bl->addWidget(k);
    v->addWidget(box);

    auto *row = new QHBoxLayout;
    auto *copy = new QPushButton(QObject::tr("Copy"), &dlg);
    auto *save = new QPushButton(QObject::tr("Save as file..."), &dlg);
    copy->setCursor(Qt::PointingHandCursor);
    save->setCursor(Qt::PointingHandCursor);
    row->addWidget(copy);
    row->addWidget(save);
    row->addStretch(1);
    v->addLayout(row);

    auto *ack = new QCheckBox(QObject::tr("I have stored this key somewhere safe"), &dlg);
    v->addWidget(ack);
    auto *done = new QPushButton(QObject::tr("Done"), &dlg);
    done->setProperty("role", "primary");
    done->setEnabled(false);
    done->setCursor(Qt::PointingHandCursor);
    auto *foot = new QHBoxLayout;
    foot->addStretch(1);
    foot->addWidget(done);
    v->addLayout(foot);

    QObject::connect(ack, &QCheckBox::toggled, done, &QWidget::setEnabled);
    QObject::connect(done, &QPushButton::clicked, &dlg, &QDialog::accept);
    QObject::connect(copy, &QPushButton::clicked, &dlg, [key]() { QApplication::clipboard()->setText(key); });
    QObject::connect(save, &QPushButton::clicked, &dlg, [&dlg, key]() {
        QString business, logo;
        GlobalFunctions::get_business_info(business, logo);
        const QString path = QFileDialog::getSaveFileName(&dlg, QObject::tr("Save recovery key"),
                                                          QDir::homePath() + "/IMS-Recovery-Key.txt", QObject::tr("Text files (*.txt)"));
        if (path.isEmpty())
            return;
        QFile f(path);
        if (f.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
            QTextStream out(&f);
            out << "IMS account recovery key\n"
                << "Company: " << business << "\n"
                << "Created: " << QDate::currentDate().toString("yyyy-MM-dd") << "\n\n"
                << "Key: " << key << "\n\n"
                << "Keep this file private. Anyone with this key can reset the administrator password.\n";
        }
    });
    dlg.exec();
}

void runKeyWizard(QWidget *parent, int userId)
{
    if (userId < 0)
        return;
    if (hasKey(userId)) {
        if (QMessageBox::question(parent, QObject::tr("Recovery key"),
                                  QObject::tr("A recovery key already exists. Creating a new one makes the old key stop working.\n\nContinue?"))
            != QMessageBox::Yes)
            return;
    }
    const QString key = generateKey(userId);
    audit(userId, "Recovery Key", "Recovery key generated");
    showKeyDialog(parent, key);
}

void runQuestionsWizard(QWidget *parent, int userId)
{
    if (userId < 0)
        return;
    QDialog dlg(parent);
    dlg.setWindowTitle(QObject::tr("Security questions"));
    dlg.setProperty("ims_managed", true);
    dlg.setMinimumWidth(540);
    auto *v = new QVBoxLayout(&dlg);
    v->setContentsMargins(26, 22, 26, 20);
    v->setSpacing(8);
    auto *t = new QLabel(QObject::tr("Security questions"), &dlg);
    t->setProperty("role", "title");
    v->addWidget(t);
    auto *sub = new QLabel(QObject::tr("Pick three questions only you can answer. Answers are not case-sensitive. "
                                       "Choose answers that cannot be found online."), &dlg);
    sub->setWordWrap(true);
    sub->setProperty("role", "muted");
    v->addWidget(sub);

    QList<QComboBox *> qbox;
    QList<QLineEdit *> abox;
    const QStringList presets = presetQuestions();
    for (int i = 0; i < 3; ++i) {
        auto *c = new QComboBox(&dlg);
        c->setEditable(true);
        c->addItems(presets);
        c->setCurrentIndex(i);
        auto *a = new QLineEdit(&dlg);
        a->setPlaceholderText(QObject::tr("Your answer"));
        auto *cap = new QLabel(QObject::tr("Question %1").arg(i + 1), &dlg);
        cap->setProperty("role", "muted");
        v->addSpacing(4);
        v->addWidget(cap);
        v->addWidget(c);
        v->addWidget(a);
        qbox << c;
        abox << a;
    }
    auto *status = new QLabel(&dlg);
    status->setProperty("role", "muted");
    v->addWidget(status);
    auto *foot = new QHBoxLayout;
    auto *cancel = new QPushButton(QObject::tr("Cancel"), &dlg);
    auto *save = new QPushButton(QObject::tr("Save questions"), &dlg);
    save->setProperty("role", "primary");
    foot->addStretch(1);
    foot->addWidget(cancel);
    foot->addWidget(save);
    v->addLayout(foot);

    QObject::connect(cancel, &QPushButton::clicked, &dlg, &QDialog::reject);
    QObject::connect(save, &QPushButton::clicked, &dlg, [&]() {
        QStringList qs, as;
        for (int i = 0; i < 3; ++i) {
            qs << qbox[i]->currentText().trimmed();
            as << abox[i]->text();
            if (qs.last().isEmpty() || normalizeAnswer(as.last()).size() < 2) {
                status->setText(QObject::tr("Please answer all three questions (at least 2 characters)."));
                return;
            }
        }
        if (QSet<QString>(qs.begin(), qs.end()).size() != 3) {
            status->setText(QObject::tr("Please choose three different questions."));
            return;
        }
        if (!saveQuestions(userId, qs, as)) {
            status->setText(QObject::tr("Could not save the questions."));
            return;
        }
        audit(userId, "Security Questions", "Security questions updated");
        dlg.accept();
    });
    dlg.exec();
}

bool setupComplete(int userId)
{
    return userId >= 0 && hasKey(userId) && !questions(userId).isEmpty();
}

void promptSetupIfNeeded(QWidget *parent)
{
    static bool shownThisSession = false;           // at most once per sign-in session, but on every sign-in until done
    if (shownThisSession || !GlobalFunctions::is_admin())
        return;
    const int id = currentAdminId();
    if (id < 0)
        return;
    const bool needKey = !hasKey(id);
    const bool needQuestions = questions(id).isEmpty();
    if (!needKey && !needQuestions)
        return;
    shownThisSession = true;

    QString status;
    status += needKey ? QObject::tr("&bull; Recovery key: <b>not created</b><br>") : QObject::tr("&bull; Recovery key: set<br>");
    status += needQuestions ? QObject::tr("&bull; Security questions: <b>not set</b><br>") : QObject::tr("&bull; Security questions: set<br>");

    QMessageBox box(parent);
    box.setWindowTitle(QObject::tr("Protect your account"));
    box.setTextFormat(Qt::RichText);
    box.setText(QObject::tr("<b>Your account is not fully protected yet</b>"));
    box.setInformativeText(status + QObject::tr("<br>If you ever forget your username, email, password or PIN, these are the safe way back in. "
                                                "Without them, recovery needs the separate IMS Recovery Tool on this computer.<br><br>"
                                                "It takes about a minute. You will be reminded each time you sign in until both are set."));
    QPushButton *setup = box.addButton(QObject::tr("Set up now"), QMessageBox::AcceptRole);
    box.addButton(QObject::tr("Not now"), QMessageBox::RejectRole);
    box.exec();
    if (box.clickedButton() != setup)
        return;
    if (needKey)
        runKeyWizard(parent, id);
    if (needQuestions)
        runQuestionsWizard(parent, id);
}

// Called right after a company is registered: guide the new administrator through the same two steps.
void onboardNewAdmin(QWidget *parent, int userId)
{
    if (userId < 0)
        return;
    ensureTables();
    QMessageBox box(parent);
    box.setWindowTitle(QObject::tr("One more step"));
    box.setText(QObject::tr("<b>Protect your new administrator account</b>"));
    box.setInformativeText(QObject::tr("Create a recovery key and security questions now, so you can always get back in if you forget "
                                       "your username, email, password or PIN. You can also do this later under Reports > Account recovery."));
    QPushButton *go = box.addButton(QObject::tr("Set up now"), QMessageBox::AcceptRole);
    box.addButton(QObject::tr("Later"), QMessageBox::RejectRole);
    box.exec();
    if (box.clickedButton() != go)
        return;
    runKeyWizard(parent, userId);
    runQuestionsWizard(parent, userId);
}

// Lets a signed-in administrator check that a stored key really works, without changing anything.
void verifyOwnKey(QWidget *parent)
{
    const int id = currentAdminId();
    if (id < 0)
        return;
    bool ok = false;
    const QString text = QInputDialog::getText(parent, QObject::tr("Check my recovery key"),
                                               QObject::tr("Type or paste your recovery key:"), QLineEdit::Normal, QString(), &ok);
    if (!ok || text.trimmed().isEmpty())
        return;
    if (adminForKey(text) == id)
        QMessageBox::information(parent, QObject::tr("Recovery key"), QObject::tr("This key is valid for your account."));
    else
        QMessageBox::warning(parent, QObject::tr("Recovery key"),
                             QObject::tr("This key was not recognised. If you lost it, create a new one."));
}

} // namespace Recovery

// ===========================================================================
// RecoveryDialog (login screen)
// ===========================================================================
namespace {
QPushButton *choiceButton(const QString &title, const QString &desc, QWidget *parent)
{
    auto *b = new QPushButton(title + "\n" + desc, parent);
    b->setCursor(Qt::PointingHandCursor);
    b->setStyleSheet("QPushButton { text-align: left; padding: 14px 18px; }");
    b->setMinimumHeight(64);
    return b;
}

QLabel *muted(const QString &t, QWidget *parent)
{
    auto *l = new QLabel(t, parent);
    l->setProperty("role", "muted");
    l->setWordWrap(true);
    return l;
}

QWidget *backRow(QStackedWidget *pages, QWidget *parent)
{
    auto *w = new QWidget(parent);
    auto *h = new QHBoxLayout(w);
    h->setContentsMargins(0, 0, 0, 0);
    auto *back = new QPushButton(QObject::tr("Back"), w);
    back->setProperty("role", "ghost");
    back->setCursor(Qt::PointingHandCursor);
    h->addWidget(back);
    h->addStretch(1);
    QObject::connect(back, &QPushButton::clicked, pages, [pages]() { pages->setCurrentIndex(0); });
    return w;
}
} // namespace

RecoveryDialog::RecoveryDialog(QWidget *parent)
    : QDialog(parent)
{
    Recovery::ensureTables();
    setWindowTitle(tr("Account recovery"));
    setProperty("ims_managed", true);
    setModal(true);
    setMinimumSize(560, 560);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(28, 24, 28, 22);
    root->setSpacing(10);
    auto *title = new QLabel(tr("Account recovery"), this);
    title->setProperty("role", "title");
    root->addWidget(title);

    m_pages = new QStackedWidget(this);
    m_pages->addWidget(buildChoose());
    m_pages->addWidget(buildKey());
    m_pages->addWidget(buildQuestions());
    m_pages->addWidget(buildInfo(tr("I'm an employee"),
        tr("Employees cannot reset their own accounts. Ask your <b>administrator</b>:<br><br>"
           "&bull; Forgot your <b>email</b>? Your administrator can look up your login email in <i>Users &gt; Recovery centre</i>.<br>"
           "&bull; Forgot your <b>password</b>? They can generate a temporary password for you.<br>"
           "&bull; <b>Locked</b> out? They can unlock your account in one click.<br><br>"
           "Your login is your <b>email address</b>. At your first sign-in with a temporary password you will be asked to choose a new one.")));
    m_pages->addWidget(buildInfo(tr("I have neither"),
        tr("Without the recovery key or the answers, the application cannot verify that you own this account.<br><br>"
           "If you have access to the <b>computer that stores the database</b>, use the separate <b>IMS Recovery Tool</b> "
           "(<code>tools/ims_recovery.py</code>). It makes a backup first and asks you to confirm that you own the installation.<br><br>"
           "Keep that tool on the administrator's computer only; do not install it on employee machines.")));
    m_pages->addWidget(buildReset());
    root->addWidget(m_pages, 1);

    auto *foot = new QHBoxLayout;
    foot->addStretch(1);
    auto *close = new QPushButton(tr("Close"), this);
    close->setCursor(Qt::PointingHandCursor);
    foot->addWidget(close);
    root->addLayout(foot);
    connect(close, &QPushButton::clicked, this, &QDialog::accept);
}

QWidget *RecoveryDialog::buildChoose()
{
    auto *w = new QWidget;
    auto *v = new QVBoxLayout(w);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(10);
    v->addWidget(muted(tr("Can't remember your username, email, password or PIN? Prove it's you and set things right."), w));
    v->addSpacing(4);

    auto *a = choiceButton(tr("I have my recovery key"), tr("Fastest way back in. Also shows your username and email."), w);
    auto *b = choiceButton(tr("I'll answer my security questions"), tr("Answer the three questions you set up."), w);
    auto *c = choiceButton(tr("I'm an employee"), tr("Your administrator can reset your access."), w);
    auto *d = choiceButton(tr("I have neither"), tr("What to do when no recovery option is available."), w);
    for (QPushButton *x : {a, b, c, d})
        v->addWidget(x);
    v->addStretch(1);

    connect(a, &QPushButton::clicked, this, [this]() { m_pages->setCurrentIndex(KeyPage); m_key->setFocus(); });
    connect(b, &QPushButton::clicked, this, [this]() { loadQuestions(); m_pages->setCurrentIndex(QuestionsPage); });
    connect(c, &QPushButton::clicked, this, [this]() { m_pages->setCurrentIndex(EmployeePage); });
    connect(d, &QPushButton::clicked, this, [this]() { m_pages->setCurrentIndex(NoMethodPage); });
    return w;
}

QWidget *RecoveryDialog::buildKey()
{
    auto *w = new QWidget;
    auto *v = new QVBoxLayout(w);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(8);
    v->addWidget(backRow(m_pages, w));
    auto *h = new QLabel(tr("Enter your recovery key"), w);
    h->setProperty("role", "heading");
    v->addWidget(h);
    v->addWidget(muted(tr("It looks like XXXX-XXXX-XXXX-XXXX-XXXX. Dashes and spaces are optional."), w));
    m_key = new QLineEdit(w);
    m_key->setPlaceholderText("XXXX-XXXX-XXXX-XXXX-XXXX");
    m_key->setMinimumHeight(44);
    QFont f("Consolas");
    f.setStyleHint(QFont::Monospace);
    f.setPointSize(13);
    m_key->setFont(f);
    v->addWidget(m_key);
    m_keyStatus = muted(QString(), w);
    v->addWidget(m_keyStatus);
    auto *go = new QPushButton(tr("Verify key"), w);
    go->setProperty("role", "primary");
    go->setCursor(Qt::PointingHandCursor);
    v->addWidget(go, 0, Qt::AlignLeft);
    v->addStretch(1);
    connect(go, &QPushButton::clicked, this, [this]() { verifyKey(); });
    connect(m_key, &QLineEdit::returnPressed, this, [this]() { verifyKey(); });
    return w;
}

QWidget *RecoveryDialog::buildQuestions()
{
    auto *w = new QWidget;
    auto *v = new QVBoxLayout(w);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(8);
    v->addWidget(backRow(m_pages, w));
    auto *h = new QLabel(tr("Answer your security questions"), w);
    h->setProperty("role", "heading");
    v->addWidget(h);

    m_adminPick = new QComboBox(w);
    m_adminPick->setVisible(false);
    v->addWidget(m_adminPick);
    m_qHint = muted(QString(), w);
    v->addWidget(m_qHint);

    for (int i = 0; i < 3; ++i) {
        auto *q = new QLabel(w);
        q->setWordWrap(true);
        auto *a = new QLineEdit(w);
        a->setPlaceholderText(tr("Your answer"));
        m_questionLabels << q;
        m_answers << a;
        v->addWidget(q);
        v->addWidget(a);
    }
    m_qStatus = muted(QString(), w);
    v->addWidget(m_qStatus);
    auto *go = new QPushButton(tr("Verify answers"), w);
    go->setProperty("role", "primary");
    go->setCursor(Qt::PointingHandCursor);
    v->addWidget(go, 0, Qt::AlignLeft);
    v->addStretch(1);

    connect(m_adminPick, &QComboBox::currentIndexChanged, this, [this]() { loadQuestions(); });
    connect(go, &QPushButton::clicked, this, [this]() { verifyAnswers(); });
    return w;
}

QWidget *RecoveryDialog::buildInfo(const QString &title, const QString &text)
{
    auto *w = new QWidget;
    auto *v = new QVBoxLayout(w);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(10);
    v->addWidget(backRow(m_pages, w));
    auto *h = new QLabel(title, w);
    h->setProperty("role", "heading");
    v->addWidget(h);
    auto *t = new QLabel(text, w);
    t->setWordWrap(true);
    t->setTextFormat(Qt::RichText);
    v->addWidget(t);
    v->addStretch(1);
    return w;
}

QWidget *RecoveryDialog::buildReset()
{
    auto *w = new QWidget;
    auto *v = new QVBoxLayout(w);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(8);

    auto *ok = new QLabel(tr("Identity confirmed"), w);
    ok->setProperty("role", "chip-ok");
    v->addWidget(ok, 0, Qt::AlignLeft);

    auto *card = new QFrame(w);
    card->setProperty("role", "card");
    auto *cl = new QVBoxLayout(card);
    cl->setContentsMargins(16, 12, 16, 12);
    cl->setSpacing(6);
    m_who = new QLabel(card);
    m_who->setProperty("role", "heading");
    cl->addWidget(m_who);

    auto addRow = [&](const QString &caption, QLabel *&valueLabel) {
        auto *row = new QHBoxLayout;
        auto *c = new QLabel(caption, card);
        c->setProperty("role", "muted");
        c->setMinimumWidth(80);
        valueLabel = new QLabel(card);
        valueLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
        auto *copy = new QPushButton(tr("Copy"), card);
        copy->setProperty("role", "ghost");
        copy->setCursor(Qt::PointingHandCursor);
        QLabel *lbl = valueLabel;
        connect(copy, &QPushButton::clicked, this, [lbl]() { QApplication::clipboard()->setText(lbl->text()); });
        row->addWidget(c);
        row->addWidget(valueLabel, 1);
        row->addWidget(copy);
        cl->addLayout(row);
    };
    addRow(tr("Username"), m_userLabel);
    addRow(tr("Email"), m_emailLabel);
    v->addWidget(card);

    auto *h = new QLabel(tr("Set new sign-in details"), w);
    h->setProperty("role", "heading");
    v->addSpacing(4);
    v->addWidget(h);
    v->addWidget(muted(tr("Leave a field empty to keep it as it is."), w));
    m_pw1 = new QLineEdit(w);
    m_pw1->setEchoMode(QLineEdit::Password);
    m_pw1->setPlaceholderText(tr("New password (8+ characters, letters and numbers)"));
    m_pw2 = new QLineEdit(w);
    m_pw2->setEchoMode(QLineEdit::Password);
    m_pw2->setPlaceholderText(tr("Repeat the new password"));
    m_pin = new QLineEdit(w);
    m_pin->setEchoMode(QLineEdit::Password);
    m_pin->setMaxLength(4);
    m_pin->setPlaceholderText(tr("New 4-digit PIN"));
    v->addWidget(m_pw1);
    v->addWidget(m_pw2);
    v->addWidget(m_pin);
    m_unlock = new QCheckBox(tr("Unlock the account"), w);
    m_unlock->setChecked(true);
    v->addWidget(m_unlock);
    m_resetStatus = muted(QString(), w);
    v->addWidget(m_resetStatus);
    auto *apply = new QPushButton(tr("Apply changes"), w);
    apply->setProperty("role", "primary");
    apply->setCursor(Qt::PointingHandCursor);
    v->addWidget(apply, 0, Qt::AlignLeft);
    v->addStretch(1);
    connect(apply, &QPushButton::clicked, this, [this]() { applyReset(); });
    return w;
}

bool RecoveryDialog::checkThrottle(QLabel *status)
{
    int secs = 0;
    if (Recovery::throttled(&secs)) {
        status->setText(tr("Too many wrong attempts. Try again in %1 minute(s).").arg((secs + 59) / 60));
        return true;
    }
    return false;
}

void RecoveryDialog::verifyKey()
{
    if (checkThrottle(m_keyStatus))
        return;
    const int id = Recovery::adminForKey(m_key->text());
    if (id < 0) {
        Recovery::recordFailure();
        m_keyStatus->setText(tr("That key was not recognised. Check it and try again."));
        return;
    }
    Recovery::clearFailures();
    showReset(id);
}

void RecoveryDialog::loadQuestions()
{
    // which administrator? (usually just one)
    if (m_adminPick->count() == 0) {
        const QSignalBlocker block(m_adminPick);
        const auto list = Recovery::admins();
        for (const auto &a : list)
            m_adminPick->addItem(Recovery::maskUsername(a.username) + "  (" + Recovery::maskEmail(a.email) + ")", a.id);
        m_adminPick->setVisible(list.size() > 1);
    }
    const int id = m_adminPick->currentData().toInt();
    const QStringList qs = Recovery::questions(id);
    for (int i = 0; i < 3; ++i) {
        const bool has = i < qs.size();
        m_questionLabels[i]->setVisible(has);
        m_answers[i]->setVisible(has);
        m_questionLabels[i]->setText(has ? qs.at(i) : QString());
        m_answers[i]->clear();
    }
    m_qHint->setText(qs.isEmpty() ? tr("No security questions have been set up for this account. Use the recovery key instead.")
                                  : tr("Answers are not case-sensitive."));
    m_qStatus->clear();
}

void RecoveryDialog::verifyAnswers()
{
    if (checkThrottle(m_qStatus))
        return;
    const int id = m_adminPick->currentData().toInt();
    const QStringList qs = Recovery::questions(id);
    if (qs.isEmpty())
        return;
    QStringList answers;
    for (int i = 0; i < qs.size(); ++i)
        answers << m_answers[i]->text();
    if (!Recovery::verifyAnswers(id, answers)) {
        Recovery::recordFailure();
        m_qStatus->setText(tr("One or more answers are wrong."));
        return;
    }
    Recovery::clearFailures();
    showReset(id);
}

void RecoveryDialog::showReset(int userId)
{
    m_userId = userId;
    const auto info = Recovery::adminInfo(userId);
    m_who->setText(info.name.isEmpty() ? tr("Administrator") : info.name);
    m_userLabel->setText(info.username);
    m_emailLabel->setText(info.email);
    m_pw1->clear();
    m_pw2->clear();
    m_pin->clear();
    m_resetStatus->clear();
    Recovery::audit(userId, "Account Recovery", "Identity verified in the recovery window");
    m_pages->setCurrentIndex(ResetPage);
}

void RecoveryDialog::applyReset()
{
    if (m_userId < 0)
        return;
    const QString p1 = m_pw1->text(), p2 = m_pw2->text(), pin = m_pin->text();
    static const QRegularExpression hasLetter("[A-Za-z]"), hasDigit("\\d"), fourDigits("^\\d{4}$");

    if (!p1.isEmpty() || !p2.isEmpty()) {
        if (p1 != p2)                         { m_resetStatus->setText(tr("The two passwords do not match.")); return; }
        if (p1.size() < 8 || !hasLetter.match(p1).hasMatch() || !hasDigit.match(p1).hasMatch()) {
            m_resetStatus->setText(tr("Use at least 8 characters with letters and numbers."));
            return;
        }
    }
    if (!pin.isEmpty() && !fourDigits.match(pin).hasMatch()) {
        m_resetStatus->setText(tr("The PIN must be exactly 4 digits."));
        return;
    }

    QStringList done;
    if (!p1.isEmpty() && Recovery::setAdminPassword(m_userId, p1))  done << tr("password");
    if (!pin.isEmpty() && Recovery::setAdminPin(m_userId, pin.toInt())) done << tr("PIN");
    if (m_unlock->isChecked() && Recovery::unlockAdmin(m_userId))   done << tr("account unlocked");
    if (done.isEmpty()) {
        m_resetStatus->setText(tr("Nothing to change."));
        return;
    }
    Recovery::audit(m_userId, "Account Recovery", "Updated: " + done.join(", "));

    // the key may have been used: offer a fresh one so the account stays protected
    if (QMessageBox::question(this, tr("Recovery complete"),
                              tr("Updated: %1.\n\nCreate a new recovery key now? (recommended)").arg(done.join(", "))) == QMessageBox::Yes) {
        Recovery::runKeyWizard(this, m_userId);
    }
    accept();
}

// ===========================================================================
// RecoveryCenterDialog (administrator)
// ===========================================================================
RecoveryCenterDialog::RecoveryCenterDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Recovery centre"));
    setProperty("ims_managed", true);
    setModal(true);
    resize(960, 620);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 18);
    root->setSpacing(10);
    auto *t = new QLabel(tr("Recovery centre"), this);
    t->setProperty("role", "title");
    root->addWidget(t);
    root->addWidget(muted(tr("Help employees who cannot sign in: look up their login email, issue a temporary password, or unlock their account."), this));

    auto *bar = new QHBoxLayout;
    m_search = new QLineEdit(this);
    m_search->setPlaceholderText(tr("Search name, email or role"));
    m_search->setClearButtonEnabled(true);
    bar->addWidget(m_search, 1);
    m_summary = new QLabel(this);
    m_summary->setProperty("role", "muted");
    bar->addWidget(m_summary);
    root->addLayout(bar);

    m_table = new QTableWidget(0, 6, this);
    m_table->setHorizontalHeaderLabels({tr("Name"), tr("Login email"), tr("Role"), tr("Status"), tr("Failed sign-ins"), tr("Last sign-in")});
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    m_table->setShowGrid(false);
    m_table->verticalHeader()->setVisible(false);
    m_table->verticalHeader()->setDefaultSectionSize(ThemeManager::instance().rowHeight());
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    root->addWidget(m_table, 1);

    auto *row = new QHBoxLayout;
    auto *copy = new QPushButton(tr("Copy login email"), this);
    auto *reset = new QPushButton(tr("Reset password"), this);
    auto *unlock = new QPushButton(tr("Unlock account"), this);
    auto *unlockAll = new QPushButton(tr("Unlock all locked"), this);
    auto *close = new QPushButton(tr("Close"), this);
    reset->setProperty("role", "primary");
    for (QPushButton *b : {copy, reset, unlock, unlockAll, close})
        b->setCursor(Qt::PointingHandCursor);
    row->addWidget(copy);
    row->addWidget(reset);
    row->addWidget(unlock);
    row->addWidget(unlockAll);
    row->addStretch(1);
    row->addWidget(close);
    root->addLayout(row);

    connect(m_search, &QLineEdit::textChanged, this, [this]() { reload(); });
    connect(close, &QPushButton::clicked, this, &QDialog::accept);
    connect(copy, &QPushButton::clicked, this, [this]() {
        const int r = m_table->currentRow();
        if (r >= 0) {
            QApplication::clipboard()->setText(m_table->item(r, 1)->text());
            Toast::notify(this, tr("Login email copied"), Toast::Success, 1500);
        }
    });
    connect(reset, &QPushButton::clicked, this, [this]() {
        const int id = selectedEmployee();
        if (id < 0)
            return;
        const QString who = m_table->item(m_table->currentRow(), 0)->text();
        if (QMessageBox::question(this, tr("Reset password"),
                                  tr("Generate a temporary password for %1? Their old password stops working immediately.").arg(who)) != QMessageBox::Yes)
            return;
        bool ok = false;
        const QString temp = Recovery::resetEmployeePassword(id, &ok);
        if (!ok) {
            Toast::notify(this, tr("Could not reset the password."), Toast::Error);
            return;
        }
        GlobalFunctions::audit_logs("Reset Password", "Password reset for " + who);
        QMessageBox box(this);
        box.setWindowTitle(tr("Temporary password"));
        box.setText(tr("Temporary password for %1:  %2").arg(who, temp));
        box.setInformativeText(tr("Share it securely. They must choose a new password at the next sign-in."));
        QPushButton *c = box.addButton(tr("Copy"), QMessageBox::ActionRole);
        box.addButton(QMessageBox::Ok);
        box.exec();
        if (box.clickedButton() == c)
            QApplication::clipboard()->setText(temp);
        reload();
    });
    connect(unlock, &QPushButton::clicked, this, [this]() {
        const int id = selectedEmployee();
        if (id >= 0 && Recovery::unlockEmployee(id)) {
            GlobalFunctions::audit_logs("Unlock Account", "Account unlocked for employee id " + QString::number(id));
            Toast::notify(this, tr("Account unlocked"), Toast::Success, 1600);
            reload();
        }
    });
    connect(unlockAll, &QPushButton::clicked, this, [this]() {
        QSqlQuery q;
        if (q.exec("UPDATE employees SET account_locked = 0, failed_login_attempts = 0, lockout_time = NULL WHERE account_locked = 1")) {
            GlobalFunctions::audit_logs("Unlock Account", "All locked employee accounts unlocked");
            Toast::notify(this, tr("All locked accounts unlocked"), Toast::Success, 1600);
            reload();
        }
    });

    reload();
}

int RecoveryCenterDialog::selectedEmployee() const
{
    const int r = m_table->currentRow();
    if (r < 0) {
        Toast::notify(const_cast<RecoveryCenterDialog *>(this), tr("Select an employee first."), Toast::Warning, 1800);
        return -1;
    }
    return m_table->item(r, 0)->data(Qt::UserRole).toInt();
}

void RecoveryCenterDialog::reload()
{
    const QString like = "%" + m_search->text().trimmed() + "%";
    QSqlQuery q;
    q.prepare("SELECT employee_id, name, email, COALESCE(role,''), is_active, account_locked, failed_login_attempts, "
              "COALESCE(last_login,'') FROM employees WHERE name LIKE ? OR email LIKE ? OR role LIKE ? ORDER BY account_locked DESC, name");
    q.addBindValue(like);
    q.addBindValue(like);
    q.addBindValue(like);
    m_table->setRowCount(0);
    int locked = 0;
    if (q.exec()) {
        while (q.next()) {
            const int r = m_table->rowCount();
            m_table->insertRow(r);
            auto *name = new QTableWidgetItem(q.value(1).toString());
            name->setData(Qt::UserRole, q.value(0).toInt());
            const bool isLocked = q.value(5).toInt() == 1;
            const bool active = q.value(4).toInt() == 1;
            if (isLocked) ++locked;
            const QString status = isLocked ? tr("Locked") : (active ? tr("Active") : tr("Inactive"));
            auto *st = new QTableWidgetItem(status);
            const ThemeManager &tm = ThemeManager::instance();
            const QString tone = isLocked ? "bad" : (active ? "ok" : "warn");
            st->setForeground(QBrush(tm.color(tone)));
            st->setBackground(QBrush(tm.color(tone + "Bg")));
            m_table->setItem(r, 0, name);
            m_table->setItem(r, 1, new QTableWidgetItem(q.value(2).toString()));
            m_table->setItem(r, 2, new QTableWidgetItem(q.value(3).toString()));
            m_table->setItem(r, 3, st);
            m_table->setItem(r, 4, new QTableWidgetItem(QString::number(q.value(6).toInt())));
            m_table->setItem(r, 5, new QTableWidgetItem(q.value(7).toString().left(16)));
        }
    }
    m_summary->setText(tr("%1 employees   |   %2 locked").arg(m_table->rowCount()).arg(locked));
}
