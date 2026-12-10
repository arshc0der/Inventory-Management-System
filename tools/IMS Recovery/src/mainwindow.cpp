#include "mainwindow.h"
#include "checkin.h"
#include "osauth.h"
#include "theme.h"

#include <QButtonGroup>
#include <QCheckBox>
#include <QClipboard>
#include <QComboBox>
#include <QDesktopServices>
#include <QDir>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPixmap>
#include <QPushButton>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QSettings>
#include <QStackedWidget>
#include <QTableWidget>
#include <QTabWidget>
#include <QTextBrowser>
#include <QUrl>
#include <QVBoxLayout>

static const char *kPhrase = "I OWN THIS INSTALLATION";

// ---------------------------------------------------------------- small builders
static QLabel *label(const QString &text, const char *name = nullptr)
{
    auto *l = new QLabel(text);
    if (name)
        l->setObjectName(name);
    l->setWordWrap(true);
    return l;
}

static QPushButton *button(const QString &text, const char *kind = nullptr)
{
    auto *b = new QPushButton(text);
    if (kind)
        b->setProperty("kind", kind);
    b->setCursor(Qt::PointingHandCursor);
    b->setAutoDefault(false);
    return b;
}

static QFrame *card(QVBoxLayout **layout)
{
    auto *frame = new QFrame;
    frame->setObjectName("card");
    *layout = new QVBoxLayout(frame);
    (*layout)->setContentsMargins(20, 16, 20, 18);
    (*layout)->setSpacing(10);
    return frame;
}

static QWidget *page(const QString &title, const QString &subtitle, QVBoxLayout **layout)
{
    auto *w = new QWidget;
    *layout = new QVBoxLayout(w);
    (*layout)->setContentsMargins(28, 22, 28, 22);
    (*layout)->setSpacing(14);
    (*layout)->addWidget(label(title, "title"));
    (*layout)->addWidget(label(subtitle, "muted"));
    return w;
}

static QTableWidget *makeTable(const QStringList &headers)
{
    auto *t = new QTableWidget(0, headers.size());
    t->setHorizontalHeaderLabels(headers);
    t->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    t->verticalHeader()->setVisible(false);
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setSelectionBehavior(QAbstractItemView::SelectRows);
    t->setSelectionMode(QAbstractItemView::SingleSelection);
    t->setAlternatingRowColors(true);
    return t;
}

static void addRow(QTableWidget *t, const QStringList &cells)
{
    const int row = t->rowCount();
    t->insertRow(row);
    for (int c = 0; c < cells.size(); ++c) {
        auto *item = new QTableWidgetItem(cells.at(c));
        item->setToolTip(cells.at(c));
        t->setItem(row, c, item);
    }
}

static QString status(const Account &a)
{
    if (a.locked)
        return "Locked";
    return a.active ? "Active" : "Inactive";
}

static QLineEdit *secretField(const QString &placeholder)
{
    auto *e = new QLineEdit;
    e->setEchoMode(QLineEdit::Password);
    e->setPlaceholderText(placeholder);
    return e;
}

static QLabel *logo(int size)
{
    auto *l = new QLabel;
    const qreal ratio = qApp->devicePixelRatio();
    QPixmap pix = QPixmap(":/logo.png").scaled(QSize(size, size) * ratio, Qt::KeepAspectRatio,
                                               Qt::SmoothTransformation);
    pix.setDevicePixelRatio(ratio);
    l->setPixmap(pix);
    l->setFixedSize(size, size);
    return l;
}

static void showPolicies(QWidget *parent)
{
    QDialog dialog(parent);
    dialog.setWindowTitle("Disclaimer and policies");
    dialog.resize(720, 520);
    auto *layout = new QVBoxLayout(&dialog);
    auto *tabs = new QTabWidget;
    const QList<QPair<QString, QString>> documents{
        {"Disclaimer", ":/disclaimer"}, {"Privacy", ":/privacy"}, {"Terms", ":/terms"},
        {"Acceptable use", ":/use"}, {"Retention", ":/retention"},
        {"Incidents", ":/incident"}, {"Security", ":/security"}};
    for (const auto &entry : documents) {
        QFile file(entry.second);
        const QString content = file.open(QIODevice::ReadOnly)
                                    ? QString::fromUtf8(file.readAll()) : QString();
        auto *view = new QTextBrowser;
        if (entry.second == ":/disclaimer")
            view->setPlainText(content);
        else
            view->setMarkdown(content);
        tabs->addTab(view, entry.first);
    }
    layout->addWidget(tabs);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(buttons);
    dialog.exec();
}

// ---------------------------------------------------------------- window
MainWindow::MainWindow(const QString &initialPath)
{
    setWindowTitle("IMS Recovery - Inventory Management System");
    resize(1120, 760);

    m_dark = QSettings().value("darkTheme", false).toBool();

    m_root = new QStackedWidget;
    m_root->addWidget(buildStartPage(initialPath));
    m_root->addWidget(buildWorkspace());
    setCentralWidget(m_root);

    applyTheme(m_dark);
    for (QPushButton *b : m_themeButtons)
        b->setText(m_dark ? "Light theme" : "Dark theme");
}

QPushButton *MainWindow::makeThemeButton()
{
    auto *b = button("Dark theme");
    connect(b, &QPushButton::clicked, this, [this] { toggleTheme(); });
    m_themeButtons << b;
    return b;
}

void MainWindow::toggleTheme()
{
    m_dark = !m_dark;
    QSettings().setValue("darkTheme", m_dark);
    applyTheme(m_dark);
    for (QPushButton *b : m_themeButtons)
        b->setText(m_dark ? "Light theme" : "Dark theme");
}

// ---------------------------------------------------------------- start page
QWidget *MainWindow::buildStartPage(const QString &initialPath)
{
    auto *w = new QWidget;
    auto *row = new QHBoxLayout(w);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(0);

    auto *hero = new QFrame;
    hero->setObjectName("hero");
    auto *h = new QVBoxLayout(hero);
    h->setContentsMargins(56, 48, 56, 40);
    h->setSpacing(14);
    h->addWidget(logo(72));
    h->addWidget(label("IMS  |  Account Recovery", "heroBrand"));
    h->addStretch();
    h->addWidget(label("Get back into your workspace.", "heroTitle"));
    h->addWidget(label("Last-resort account recovery for the owner of this computer."));
    h->addSpacing(10);
    h->addWidget(label(QString::fromUtf8("\u2713  Reset administrator password or PIN")));
    h->addWidget(label(QString::fromUtf8("\u2713  Unlock accounts and reset employee passwords")));
    h->addWidget(label(QString::fromUtf8("\u2713  Automatic backup before the first change")));
    h->addStretch();
    h->addWidget(label(QString::fromUtf8("\u00A9 IMS  \u00B7  Built for growing teams")));
    row->addWidget(hero, 1);

    auto *right = new QWidget;
    auto *r = new QVBoxLayout(right);
    r->setContentsMargins(40, 20, 40, 20);

    auto *top = new QHBoxLayout;
    top->addStretch();
    top->addWidget(makeThemeButton());
    r->addLayout(top);
    r->addStretch();

    QVBoxLayout *c = nullptr;
    auto *box = card(&c);
    c->addWidget(label("Recover your account", "title"));
    c->addWidget(label("Close IMS first. This tool edits its database directly.", "muted"));
    c->addSpacing(8);
    c->addWidget(label("Database (i_m_s.db)"));

    m_pathBox = new QComboBox;
    m_pathBox->setEditable(true);
    m_pathBox->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    m_pathBox->setMinimumContentsLength(24);
    if (!initialPath.isEmpty())
        m_pathBox->addItem(initialPath);
    for (const QString &found : RecoveryDb::findDatabases())
        if (found != initialPath)
            m_pathBox->addItem(found);

    auto *browse = button("Browse");
    auto *pathRow = new QHBoxLayout;
    pathRow->addWidget(m_pathBox, 1);
    pathRow->addWidget(browse);
    c->addLayout(pathRow);

    c->addWidget(label(QString("Type  %1  to continue").arg(QString::fromLatin1(kPhrase))));
    m_phrase = new QLineEdit;
    m_phrase->setPlaceholderText(kPhrase);
    c->addWidget(m_phrase);

    c->addWidget(label("Only the owner of this database, or someone the owner has authorised, "
                       "may use this tool. It is provided as is, without warranty.", "muted"));
    auto *read = button("Read the disclaimer and policies");
    c->addWidget(read, 0, Qt::AlignLeft);
    auto *accept = new QCheckBox("I am authorised and I accept these terms");
    c->addWidget(accept);

    m_continue = button("Continue", "primary");
    m_continue->setEnabled(false);
    c->addSpacing(6);
    c->addWidget(m_continue);
    r->addWidget(box);
    r->addStretch();
    row->addWidget(right, 1);

    const auto check = [this, accept] {
        m_continue->setEnabled(accept->isChecked()
                               && m_phrase->text().trimmed() == kPhrase
                               && QFileInfo(m_pathBox->currentText().trimmed()).isFile());
    };
    connect(m_phrase, &QLineEdit::textChanged, this, check);
    connect(accept, &QCheckBox::toggled, this, check);
    connect(read, &QPushButton::clicked, this, [this] { showPolicies(this); });
    // The phrase is cleared once a database opens; ask for acceptance again next time.
    connect(m_phrase, &QLineEdit::textChanged, accept, [accept](const QString &value) {
        if (value.isEmpty())
            accept->setChecked(false);
    });
    connect(m_pathBox, &QComboBox::currentTextChanged, this, check);
    connect(browse, &QPushButton::clicked, this, [this] {
        const QString file = QFileDialog::getOpenFileName(this, "Choose the IMS database", QString(),
                                                          "IMS database (*.db);;All files (*)");
        if (!file.isEmpty())
            m_pathBox->setEditText(file);
    });
    connect(m_continue, &QPushButton::clicked, this, [this] { openDatabase(); });
    connect(m_phrase, &QLineEdit::returnPressed, this, [this] {
        if (m_continue->isEnabled())
            openDatabase();
    });
    return w;
}

// ---------------------------------------------------------------- workspace
QWidget *MainWindow::buildWorkspace()
{
    auto *w = new QWidget;
    auto *outer = new QVBoxLayout(w);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(0);

    auto *topbar = new QFrame;
    topbar->setObjectName("topbar");
    auto *t = new QHBoxLayout(topbar);
    t->addWidget(logo(32));
    t->addWidget(label("IMS Recovery", "section"));
    t->addSpacing(12);
    m_dbChip = new QLabel;
    m_dbChip->setObjectName("chip");
    t->addWidget(m_dbChip);
    t->addStretch();
    t->addWidget(makeThemeButton());
    auto *closeButton = button("Close database");
    connect(closeButton, &QPushButton::clicked, this, [this] { closeDatabase(); });
    t->addWidget(closeButton);
    outer->addWidget(topbar);

    auto *body = new QHBoxLayout;
    body->setSpacing(0);
    auto *sidebar = new QFrame;
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(220);
    auto *s = new QVBoxLayout(sidebar);
    s->setContentsMargins(0, 12, 0, 12);
    s->setSpacing(2);

    m_pages = new QStackedWidget;
    auto *group = new QButtonGroup(this);
    const QStringList names{"Overview", "Administrator", "Employees",
                            "Recovery setup", "Backups", "Activity log"};
    const QList<QWidget *> pages{buildOverviewPage(), buildAdminPage(), buildEmployeePage(),
                                 buildRecoveryPage(), buildBackupPage(), buildLogPage()};
    for (int i = 0; i < names.size(); ++i) {
        auto *nav = button(names.at(i), "nav");
        nav->setCheckable(true);
        nav->setChecked(i == 0);
        group->addButton(nav);
        s->addWidget(nav);
        m_pages->addWidget(pages.at(i));
        connect(nav, &QPushButton::clicked, this, [this, i] {
            m_pages->setCurrentIndex(i);
            refresh();
        });
    }
    s->addStretch();

    body->addWidget(sidebar);
    body->addWidget(m_pages, 1);
    outer->addLayout(body, 1);
    return w;
}

QWidget *MainWindow::buildOverviewPage()
{
    QVBoxLayout *l = nullptr;
    QWidget *w = page("Accounts", "Administrator names and emails are masked here.", &l);
    m_overview = makeTable({"Type", "Name", "Username", "Email", "Status"});
    l->addWidget(m_overview, 1);

    auto *row = new QHBoxLayout;
    auto *one = button("Unlock selected");
    auto *all = button("Unlock all locked accounts", "primary");
    row->addStretch();
    row->addWidget(one);
    row->addWidget(all);
    l->addLayout(row);

    connect(one, &QPushButton::clicked, this, [this] {
        Account a;
        if (!selectedRow(m_overview, m_all, &a))
            return;
        if (!verifyOwner("unlock an account"))
            return;
        report(m_db.unlock(a), "The account was unlocked.");
    });
    connect(all, &QPushButton::clicked, this, [this] {
        int admins = 0, employees = 0;
        if (!verifyOwner("unlock all accounts"))
            return;
        const QString error = m_db.unlockAll(&admins, &employees);
        report(error, QString("Unlocked %1 administrator and %2 employee account(s).")
                          .arg(admins).arg(employees));
    });
    return w;
}

QWidget *MainWindow::buildAdminPage()
{
    QVBoxLayout *l = nullptr;
    QWidget *w = page("Administrator", "Find the sign-in details or set new ones.", &l);

    QVBoxLayout *c = nullptr;
    auto *who = card(&c);
    auto *row = new QHBoxLayout;
    m_adminBox = new QComboBox;
    auto *reveal = button("Reveal username and email");
    row->addWidget(m_adminBox, 1);
    row->addWidget(reveal);
    c->addLayout(row);
    m_adminDetails = label("", "muted");
    m_adminDetails->setTextInteractionFlags(Qt::TextSelectableByMouse);
    c->addWidget(m_adminDetails);
    l->addWidget(who);

    auto *grid = new QHBoxLayout;

    QVBoxLayout *pc = nullptr;
    auto *passCard = card(&pc);
    pc->addWidget(label("New password", "section"));
    m_pass1 = secretField("8+ characters, letters and numbers");
    m_pass2 = secretField("Repeat the password");
    auto *savePass = button("Reset password", "primary");
    pc->addWidget(m_pass1);
    pc->addWidget(m_pass2);
    pc->addWidget(savePass);
    pc->addStretch();
    grid->addWidget(passCard);

    QVBoxLayout *nc = nullptr;
    auto *pinCard = card(&nc);
    nc->addWidget(label("New PIN", "section"));
    m_pin = secretField("4 digits");
    m_pin->setMaxLength(4);
    m_pin->setValidator(new QRegularExpressionValidator(QRegularExpression("[0-9]{0,4}"), m_pin));
    auto *savePin = button("Reset PIN", "primary");
    nc->addWidget(m_pin);
    nc->addWidget(savePin);
    nc->addStretch();
    grid->addWidget(pinCard);
    l->addLayout(grid);

    QVBoxLayout *ic = nullptr;
    auto *idCard = card(&ic);
    ic->addWidget(label("Change username or email", "section"));
    auto *idRow = new QHBoxLayout;
    m_username = new QLineEdit;
    m_username->setPlaceholderText("New username");
    m_email = new QLineEdit;
    m_email->setPlaceholderText("New email");
    auto *saveId = button("Save");
    idRow->addWidget(m_username);
    idRow->addWidget(m_email);
    idRow->addWidget(saveId);
    ic->addLayout(idRow);
    l->addWidget(idCard);
    l->addStretch();

    connect(m_adminBox, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) {
        m_adminDetails->clear();
        m_username->clear();
        m_email->clear();
    });
    connect(reveal, &QPushButton::clicked, this, [this] {
        Account a;
        if (!currentAdmin(&a))
            return;
        if (!verifyOwner("reveal the administrator details"))
            return;
        m_db.logReveal(a.id);
        m_adminDetails->setText(QString("Name: %1\nUsername: %2\nEmail: %3")
                                    .arg(a.name, a.username, a.email));
        m_username->setText(a.username);
        m_email->setText(a.email);
    });
    connect(savePass, &QPushButton::clicked, this, [this] {
        Account a;
        if (!currentAdmin(&a))
            return;
        if (m_pass1->text() != m_pass2->text()) {
            report("The passwords do not match.", QString());
            return;
        }
        if (!verifyOwner("reset the administrator password"))
            return;
        if (report(m_db.resetAdminPassword(a.id, m_pass1->text()),
                   "The administrator can now sign in with the new password.")) {
            m_pass1->clear();
            m_pass2->clear();
        }
    });
    connect(savePin, &QPushButton::clicked, this, [this] {
        Account a;
        if (!currentAdmin(&a))
            return;
        if (!verifyOwner("reset the administrator PIN"))
            return;
        if (report(m_db.resetAdminPin(a.id, m_pin->text()), "The PIN was changed."))
            m_pin->clear();
    });
    connect(saveId, &QPushButton::clicked, this, [this] {
        Account a;
        if (!currentAdmin(&a) || !confirm("Change the administrator's username and email?"))
            return;
        if (!verifyOwner("change the administrator username and email"))
            return;
        report(m_db.changeAdminIdentity(a.id, m_username->text(), m_email->text()),
               "The username and email were saved.");
    });
    return w;
}

QWidget *MainWindow::buildEmployeePage()
{
    QVBoxLayout *l = nullptr;
    QWidget *w = page("Employees", "Select an employee, then choose an action.", &l);
    m_empSearch = new QLineEdit;
    m_empSearch->setPlaceholderText("Search by name or email");
    l->addWidget(m_empSearch);
    m_empTable = makeTable({"Name", "Email", "Status"});
    l->addWidget(m_empTable, 1);

    auto *row = new QHBoxLayout;
    auto *toggle = button("Activate / deactivate");
    auto *reset = button("Reset password", "primary");
    row->addStretch();
    row->addWidget(toggle);
    row->addWidget(reset);
    l->addLayout(row);

    connect(m_empSearch, &QLineEdit::textChanged, this, [this] { filterEmployees(); });
    connect(reset, &QPushButton::clicked, this, [this] {
        Account a;
        if (!selectedRow(m_empTable, m_employees, &a)
            || !confirm(QString("Reset the password for %1?").arg(a.name)))
            return;
        if (!verifyOwner("reset an employee password"))
            return;
        QString password;
        const QString error = m_db.resetEmployeePassword(a, &password);
        if (!error.isEmpty()) {
            report(error, QString());
            return;
        }
        refresh();
        showTemporaryPassword(a.name, password);
    });
    connect(toggle, &QPushButton::clicked, this, [this] {
        Account a;
        if (!selectedRow(m_empTable, m_employees, &a))
            return;
        const QString verb = a.active ? "Deactivate" : "Activate";
        if (!confirm(QString("%1 %2?").arg(verb, a.name)))
            return;
        if (!verifyOwner("activate or deactivate an employee"))
            return;
        report(m_db.setEmployeeActive(a, !a.active), "The employee was updated.");
    });
    return w;
}

QWidget *MainWindow::buildRecoveryPage()
{
    QVBoxLayout *l = nullptr;
    QWidget *w = page("Recovery setup", "Remove an old recovery key and security questions.", &l);
    QVBoxLayout *c = nullptr;
    auto *box = card(&c);
    c->addWidget(label("After clearing, sign in to IMS and create a new recovery key under "
                       "Reports > Account recovery."));
    auto *clear = button("Clear recovery key and questions", "danger");
    c->addWidget(clear, 0, Qt::AlignLeft);
    l->addWidget(box);
    l->addStretch();

    connect(clear, &QPushButton::clicked, this, [this] {
        if (confirm("Clear the recovery key and all security questions?")
            && verifyOwner("clear the recovery settings"))
            report(m_db.clearRecovery(), "Cleared. Create a new recovery key after you sign in.");
    });
    return w;
}

QWidget *MainWindow::buildBackupPage()
{
    QVBoxLayout *l = nullptr;
    QWidget *w = page("Backups", "A backup is made automatically each time you open a database.", &l);
    QVBoxLayout *c = nullptr;
    auto *box = card(&c);
    auto *make = button("Back up now", "primary");
    auto *restore = button("Restore from a backup");
    auto *health = button("Check database health");
    auto *copy = button("Save a copy to another place");
    auto *change = button("Change backup folder");
    auto *openFolder = button("Open backup folder");
    c->addWidget(make, 0, Qt::AlignLeft);
    c->addWidget(copy, 0, Qt::AlignLeft);
    c->addWidget(change, 0, Qt::AlignLeft);
    c->addWidget(openFolder, 0, Qt::AlignLeft);
    c->addWidget(restore, 0, Qt::AlignLeft);
    c->addWidget(health, 0, Qt::AlignLeft);
    l->addWidget(box);
    l->addStretch();

    connect(make, &QPushButton::clicked, this, [this] {
        if (!requireAdmin("make a backup"))
            return;
        QString saved;
        const QString error = m_db.backup(&saved);
        report(error, "Backup saved to:\n" + saved);
    });
    connect(copy, &QPushButton::clicked, this, [this] {
        const QString dir = QFileDialog::getExistingDirectory(this, "Save a copy to");
        if (dir.isEmpty() || !verifyOwner("copy the database to another place"))
            return;
        QString saved;
        const QString error = m_db.backup(&saved, dir);
        report(error, "Copy saved to:\n" + saved);
    });
    connect(change, &QPushButton::clicked, this, [this] {
        const QString dir = QFileDialog::getExistingDirectory(this, "Choose the backup folder",
                                                              m_db.backupFolder());
        if (dir.isEmpty() || !verifyOwner("change the backup folder"))
            return;
        QSettings().setValue("backupFolder", dir);
        m_db.setBackupFolder(dir);
        report(QString(), "Future backups will be saved in:\n" + dir);
    });
    connect(openFolder, &QPushButton::clicked, this, [this] {
        QDir().mkpath(m_db.backupFolder());
        QDesktopServices::openUrl(QUrl::fromLocalFile(m_db.backupFolder()));
    });
    connect(restore, &QPushButton::clicked, this, [this] {
        const QString file = QFileDialog::getOpenFileName(
            this, "Choose a backup", m_db.backupFolder(), "All files (*)");
        if (file.isEmpty()
            || !confirm("Replace the current database with this backup? Changes made since "
                        "the backup will be lost. A safety copy is made first."))
            return;
        if (!verifyOwner("restore a backup"))
            return;
        QString safety;
        const QString error = m_db.restore(file, &safety);
        report(error, "Restored. The previous data was saved to:\n" + safety);
        if (m_db.path().isEmpty())
            closeDatabase();
    });
    connect(health, &QPushButton::clicked, this, [this] {
        const QString result = m_db.healthCheck();
        report(result == "ok" ? QString() : result, "The database is healthy.");
    });
    return w;
}

QWidget *MainWindow::buildLogPage()
{
    QVBoxLayout *l = nullptr;
    QWidget *w = page("Activity log", "Stored on this computer. Hover a cell to see all of its text.", &l);
    auto *tabs = new QTabWidget;
    m_actionTable = makeTable({"Time", "Action", "Person", "System user", "Computer",
                               "System", "IP", "MAC", "Machine ID"});
    m_actionTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    m_actionTable->horizontalHeader()->setDefaultSectionSize(150);
    m_logTable = makeTable({"Time (UTC)", "Action", "Details"});
    m_logTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_logTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    tabs->addTab(m_actionTable, "Recovery actions");
    tabs->addTab(m_logTable, "IMS audit log");
    l->addWidget(tabs, 1);
    return w;
}

// ---------------------------------------------------------------- actions
void MainWindow::openDatabase()
{
    const QString error = m_db.open(m_pathBox->currentText().trimmed());
    if (!error.isEmpty()) {
        QMessageBox::warning(this, "Cannot open", error);
        return;
    }
    // Back up first, before anything is written to the database.
    m_db.setBackupFolder(QSettings().value("backupFolder").toString());
    QString saved;
    QString backupError = m_db.backup(&saved);
    if (!backupError.isEmpty() && m_db.backupFolder() != RecoveryDb::defaultBackupFolder()) {
        // For example, the chosen USB drive is not plugged in.
        m_db.setBackupFolder(QString());
        backupError = m_db.backup(&saved);
    }
    if (!backupError.isEmpty()) {
        QMessageBox::warning(this, "Backup needed", backupError);
        m_db.close();
        return;
    }

    if (!requireAdmin("open this database")) {
        m_db.close();
        return;
    }

    // Tell the person what is recorded before any of it is collected.
    CheckIn checkIn;
    if (!acceptRecordingNotice() || !runCheckIn(this, &checkIn)) {
        m_db.close();
        return;
    }
    const QString sessionError = m_db.startSession(checkIn);
    if (!sessionError.isEmpty()) {
        QMessageBox::warning(this, "Cannot open", sessionError);
        m_db.close();
        return;
    }
    QMessageBox::information(this, "Backup saved", "A backup was saved to:\n" + saved);

    m_phrase->clear();
    m_dbChip->setText("Database: " + QFileInfo(m_db.path()).fileName());
    m_dbChip->setToolTip(m_db.path());
    m_root->setCurrentIndex(1);
    refresh();
}

void MainWindow::closeDatabase()
{
    m_db.close();
    m_verifiedUntil = QDateTime();
    m_adminDetails->clear();
    m_pass1->clear();
    m_pass2->clear();
    m_pin->clear();
    m_username->clear();
    m_email->clear();
    m_root->setCurrentIndex(0);
}

void MainWindow::refresh()
{
    if (m_db.path().isEmpty())
        return;
    m_admins = m_db.admins();
    m_employees = m_db.employees();
    m_all = m_admins + m_employees;

    m_overview->setRowCount(0);
    for (const Account &a : m_all) {
        addRow(m_overview, {a.isAdmin ? "Administrator" : "Employee",
                            a.isAdmin ? RecoveryDb::mask(a.name) : a.name,
                            a.isAdmin ? RecoveryDb::mask(a.username) : QString(),
                            a.isAdmin ? RecoveryDb::mask(a.email) : a.email,
                            status(a)});
    }

    const int previous = qMax(0, m_adminBox->currentIndex());
    m_adminBox->clear();
    for (const Account &a : m_admins)
        m_adminBox->addItem(RecoveryDb::mask(a.username) + "  (" + RecoveryDb::mask(a.email) + ")");
    if (previous < m_adminBox->count())
        m_adminBox->setCurrentIndex(previous);

    m_empTable->setRowCount(0);
    for (const Account &a : m_employees)
        addRow(m_empTable, {a.name, a.email, status(a)});
    filterEmployees();

    m_logTable->setRowCount(0);
    for (const AuditEntry &e : m_db.auditLog())
        addRow(m_logTable, {e.time, e.action, e.details});

    m_actionTable->setRowCount(0);
    for (const ActionRecord &r : m_db.actionRecords())
        addRow(m_actionTable, {r.time, r.action, r.person, r.osUser, r.computer,
                               r.system, r.ip, r.mac, r.machineId});
}

void MainWindow::filterEmployees()
{
    const QString key = m_empSearch->text().trimmed();
    for (int i = 0; i < m_empTable->rowCount() && i < m_employees.size(); ++i) {
        const Account &a = m_employees.at(i);
        const bool match = key.isEmpty() || a.name.contains(key, Qt::CaseInsensitive)
                           || a.email.contains(key, Qt::CaseInsensitive);
        m_empTable->setRowHidden(i, !match);
    }
    const int row = m_empTable->currentRow();
    if (row >= 0 && m_empTable->isRowHidden(row))
        m_empTable->setCurrentCell(-1, -1);
}

bool MainWindow::report(const QString &error, const QString &success)
{
    if (!error.isEmpty()) {
        QMessageBox::warning(this, "Nothing changed", error);
        return false;
    }
    QMessageBox::information(this, "Done", success
                             + "\n\nRecords of this session are stored on this computer.");
    refresh();
    return true;
}

bool MainWindow::confirm(const QString &question)
{
    return QMessageBox::question(this, "Please confirm", question,
                                 QMessageBox::Yes | QMessageBox::No,
                                 QMessageBox::No) == QMessageBox::Yes;
}

bool MainWindow::acceptRecordingNotice()
{
    QMessageBox box(this);
    box.setIcon(QMessageBox::Information);
    box.setWindowTitle("Everything is recorded on this system");
    box.setText("Your actions in this tool are recorded and stored on this computer.");
    box.setInformativeText(
        "Recorded: your name and reason, photo (if a camera works), date and time, system user, "
        "computer name, operating system, IP and MAC address, a machine ID and every change.\n\n"
        "Stored in: the IMS database and the backup and photo folders. "
        "The tool sends nothing over the internet. The administrator can see these records.");
    QPushButton *agree = box.addButton("I understand, continue", QMessageBox::AcceptRole);
    box.addButton(QMessageBox::Cancel);
    box.exec();
    return box.clickedButton() == agree;
}

// Asked before every action. Nothing is remembered between actions.
bool MainWindow::requireAdmin(const QString &purpose)
{
    const OsAuth result = requestAdminPermission(this);
    if (result == OsAuth::Passed) {
        m_db.logEvent("Administrator permission given to " + purpose);
        return true;
    }
    if (result == OsAuth::Unavailable) {
        const bool yes = confirm(QString("No separate administrator prompt can be shown (the tool may "
                                         "already be running as administrator). Do you want to %1?")
                                     .arg(purpose));
        if (yes)
            m_db.logEvent("Confirmed without a separate administrator prompt: " + purpose);
        return yes;
    }
    m_db.logEvent("Administrator permission REFUSED, trying to " + purpose);
    QMessageBox::warning(this, "Administrator permission needed",
                         QString("You need administrator permission to %1. Nothing was changed. "
                                 "Ask the administrator of this computer.").arg(purpose));
    return false;
}

// Admin permission every time, then the Windows password, name and photo.
bool MainWindow::verifyOwner(const QString &purpose)
{
    if (!requireAdmin(purpose))
        return false;

    const QDateTime now = QDateTime::currentDateTime();
    if (m_verifiedUntil.isValid() && now < m_verifiedUntil)
        return true;

    const QDateTime lockedUntil = QSettings().value("lockedUntil").toDateTime();
    if (lockedUntil.isValid() && now < lockedUntil) {
        QMessageBox::warning(this, "Locked", "Too many wrong passwords. Try again after "
                                                 + lockedUntil.toString("HH:mm") + ".");
        return false;
    }

    const OsAuth auth = checkWindowsPassword(this, purpose);
    if (auth == OsAuth::Cancelled)
        return false;
    if (auth == OsAuth::Failed) {
        m_db.logEvent("Identity check FAILED: Windows sign-in not verified, trying to " + purpose);
        if (++m_failedChecks >= 3) {
            m_failedChecks = 0;
            QSettings().setValue("lockedUntil", now.addSecs(15 * 60));
        }
        QMessageBox::warning(this, "Not verified",
                             "Windows could not verify you. Use the PIN, fingerprint or password of "
                             "the signed-in Windows account. This attempt was recorded.");
        refresh();
        return false;
    }

    CheckIn again;
    if (!runCheckIn(this, &again))
        return false;
    m_failedChecks = 0;
    m_db.logEvent(QString("Identity check passed for %1 to %2. Windows sign-in: %3. %4 %5")
                      .arg(again.person, purpose,
                           QString(auth == OsAuth::Passed ? "verified" : "not available on this system"),
                           again.photoNote, again.photoPath));
    m_verifiedUntil = QDateTime::currentDateTime().addSecs(3 * 60);
    return true;
}

bool MainWindow::currentAdmin(Account *out) const
{
    const int i = m_adminBox->currentIndex();
    if (i < 0 || i >= m_admins.size())
        return false;
    *out = m_admins.at(i);
    return true;
}

bool MainWindow::selectedRow(QTableWidget *table, const QList<Account> &list, Account *out)
{
    const int row = table->currentRow();
    if (row < 0 || row >= list.size() || table->selectedItems().isEmpty()) {
        QMessageBox::information(this, "Select a row", "Select an account in the list first.");
        return false;
    }
    *out = list.at(row);
    return true;
}

void MainWindow::showTemporaryPassword(const QString &name, const QString &password)
{
    QMessageBox box(this);
    box.setWindowTitle("Temporary password");
    box.setText(QString("Temporary password for %1:\n\n%2\n\n"
                        "They must choose a new password at the next sign-in.")
                    .arg(name, password));
    box.setTextInteractionFlags(Qt::TextSelectableByMouse);
    QPushButton *copy = box.addButton("Copy password", QMessageBox::ActionRole);
    box.addButton(QMessageBox::Close);
    box.exec();
    if (box.clickedButton() == copy)
        QGuiApplication::clipboard()->setText(password);
}
