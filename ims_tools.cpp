#include "ims_tools.h"
#include "ims_theme.h"
#include "ims_toast.h"
#include "globalfunctions.h"

#include <QLabel>
#include <QFrame>
#include <QPushButton>
#include <QScrollArea>
#include <QGridLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFileDialog>
#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QDate>
#include <QDateTime>
#include <QLocale>
#include <QMessageBox>
#include <QDesktopServices>
#include <QUrl>
#include <QApplication>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QTextDocument>
#include <QTextStream>
#include <QPdfWriter>
#include <QPageSize>
#include <QPageLayout>
#include <QMarginsF>
#include <QFont>
#include <QList>
#include <QVector>
#include <QStringList>
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
#include <QStringConverter>
#endif

namespace {

struct ReportDef {
    QString id, title, description, permission, sql;
    QStringList headers;
    QString types;          // one char per column: t text, i integer, m money
    QList<int> sums;        // columns shown in the totals row
};

QList<ReportDef> reports()
{
    QList<ReportDef> r;
    r << ReportDef{"inventory", "Inventory valuation", "Every product with quantity, unit price and stock value, grouped by category.",
                   "advance_view_products",
                   "SELECT COALESCE(category,'-'), name, quantity, price, quantity*price FROM products ORDER BY category, name",
                   {"Category", "Product", "Qty", "Unit price", "Value"}, "ttimm", {2, 4}};
    r << ReportDef{"reorder", "Low stock and reorder list", "Products at or below their minimum level with a suggested reorder quantity.",
                   "advance_view_products",
                   "SELECT name, COALESCE(category,'-'), quantity, minimum_stock_level, MAX(0, minimum_stock_level*2 - quantity) "
                   "FROM products WHERE quantity <= minimum_stock_level ORDER BY quantity, name",
                   {"Product", "Category", "Qty", "Min level", "Suggested reorder"}, "ttiii", {4}};
    r << ReportDef{"sales30", "Sales, last 30 days", "Each sale in the last 30 days with discount and total.",
                   "advance_view_sales",
                   "SELECT substr(s.sale_date,1,10), COALESCE(p.name,'(deleted)'), s.quantity_sold, s.discount, s.total_price "
                   "FROM sales s LEFT JOIN products p ON p.product_id = s.product_id "
                   "WHERE date(s.sale_date) >= date('now','-29 days') ORDER BY s.sale_date DESC",
                   {"Date", "Product", "Qty", "Discount %", "Total"}, "ttiim", {2, 4}};
    r << ReportDef{"orders", "Orders register", "All orders with customer, status and value.",
                   "advance_view_orders",
                   "SELECT o.order_id, substr(o.order_date,1,10), COALESCE(c.name,'-'), o.status, o.total_price "
                   "FROM orders o LEFT JOIN customers c ON c.customer_id = o.customer_id ORDER BY o.order_date DESC",
                   {"Order", "Date", "Customer", "Status", "Total"}, "itttm", {4}};
    r << ReportDef{"customers", "Customer value", "Customers ranked by lifetime spend with loyalty points.",
                   "advance_view_sales",
                   "SELECT c.name, COUNT(s.sale_id), COALESCE(SUM(s.total_price),0), COALESCE(c.loyalty_points,0) "
                   "FROM customers c LEFT JOIN sales s ON s.customer_id = c.customer_id GROUP BY c.customer_id ORDER BY 3 DESC",
                   {"Customer", "Purchases", "Lifetime value", "Loyalty points"}, "timi", {1, 2, 3}};
    return r;
}

bool allowed(const QString &perm)
{
    return perm.isEmpty() || GlobalFunctions::is_admin() || GlobalFunctions::hasPermission(perm);
}

QString cellText(const QSqlQuery &q, int c, QChar type)
{
    const QLocale loc;
    if (type == 'i') return loc.toString(q.value(c).toLongLong());
    if (type == 'm' || type == 'M') return loc.toString(q.value(c).toDouble(), 'f', 2);
    return q.value(c).toString();
}

QString htmlEsc(const QString &s) { return s.toHtmlEscaped(); }

QString businessName()
{
    QSqlQuery q;
    if (q.exec("SELECT business_name FROM users WHERE business_name IS NOT NULL LIMIT 1") && q.next())
        return q.value(0).toString();
    return "IMS";
}

// Runs the report and writes it. Returns the number of rows, or -1 on failure.
int writeReport(const ReportDef &def, const QString &path, bool pdf, QString *error)
{
    QSqlQuery q;
    if (!q.exec(def.sql)) {
        *error = q.lastError().text();
        return -1;
    }
    const int cols = def.headers.size();
    // money type 'M' (capital) is treated like 'm' but exported as integer-valued money
    QVector<QStringList> rows;
    QVector<double> sums(cols, 0.0);
    QVector<QVector<QString>> raw;
    while (q.next()) {
        QStringList r;
        QVector<QString> rawRow;
        for (int c = 0; c < cols; ++c) {
            r << cellText(q, c, def.types.at(c));
            rawRow << q.value(c).toString();
            if (def.sums.contains(c))
                sums[c] += q.value(c).toDouble();
        }
        rows << r;
        raw << rawRow;
    }

    if (!pdf) {
        QFile f(path);
        if (!f.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
            *error = "Could not write the file.";
            return -1;
        }
        QTextStream out(&f);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
        out.setEncoding(QStringConverter::Utf8);
#endif
        out.setGenerateByteOrderMark(true);
        auto esc = [](QString s) { s.replace('"', "\"\""); return "\"" + s + "\""; };
        QStringList h;
        for (const QString &x : def.headers) h << esc(x);
        out << h.join(',') << "\n";
        for (const QVector<QString> &r : raw) {
            QStringList l;
            for (const QString &v : r) l << esc(v);
            out << l.join(',') << "\n";
        }
        return rows.size();
    }

    // ---- PDF ---------------------------------------------------------------
    const QColor accent = ThemeManager::instance().color("btnPrimary");
    QString html;
    html += QString("<h2 style='color:%1;margin-bottom:0'>%2</h2>").arg(accent.name(), htmlEsc(def.title));
    html += QString("<p style='color:#525252;margin-top:2px'>%1 &nbsp;|&nbsp; generated %2 &nbsp;|&nbsp; %3 rows</p>")
                .arg(htmlEsc(businessName()), QLocale().toString(QDateTime::currentDateTime(), "d MMM yyyy, hh:mm"))
                .arg(rows.size());
    html += "<table width='100%' cellspacing='0' cellpadding='5' border='0'>";
    html += QString("<tr bgcolor='%1'>").arg(accent.name());
    for (int c = 0; c < cols; ++c) {
        const bool right = def.types.at(c) != 't';
        html += QString("<td align='%1'><font color='#FFFFFF'><b>%2</b></font></td>")
                    .arg(QString(right ? "right" : "left"), htmlEsc(def.headers.at(c)));
    }
    html += "</tr>";
    for (int r = 0; r < rows.size(); ++r) {
        html += QString("<tr bgcolor='%1'>").arg(QString(r % 2 ? "#F4F4F4" : "#FFFFFF"));
        for (int c = 0; c < cols; ++c) {
            const bool right = def.types.at(c) != 't';
            html += QString("<td align='%1'>%2</td>").arg(QString(right ? "right" : "left"), htmlEsc(rows[r][c]));
        }
        html += "</tr>";
    }
    if (!def.sums.isEmpty()) {
        const QLocale loc;
        html += "<tr bgcolor='#E0E0E0'>";
        for (int c = 0; c < cols; ++c) {
            QString txt;
            if (c == 0) txt = "Total";
            else if (def.sums.contains(c))
                txt = (def.types.at(c) == 'm' || def.types.at(c) == 'M') ? loc.toString(sums[c], 'f', 2)
                                                                           : loc.toString(qRound64(sums[c]));
            html += QString("<td align='%1'><b>%2</b></td>").arg(QString(def.types.at(c) == 't' ? "left" : "right"), htmlEsc(txt));
        }
        html += "</tr>";
    }
    html += "</table>";

    QTextDocument doc;
    doc.setDefaultFont(QFont("Segoe UI", 9));
    doc.setHtml(html);
    QPdfWriter writer(path);
    writer.setPageSize(QPageSize(QPageSize::A4));
    writer.setPageMargins(QMarginsF(14, 14, 14, 14), QPageLayout::Millimeter);
    doc.print(&writer);
    return rows.size();
}

QFrame *card(QWidget *parent, const QString &title, const QString &sub, QVBoxLayout **body)
{
    auto *f = new QFrame(parent);
    f->setProperty("role", "card");
    auto *v = new QVBoxLayout(f);
    v->setContentsMargins(20, 16, 20, 18);
    v->setSpacing(8);
    auto *t = new QLabel(title, f);
    t->setProperty("role", "heading");
    v->addWidget(t);
    if (!sub.isEmpty()) {
        auto *s = new QLabel(sub, f);
        s->setProperty("role", "muted");
        s->setWordWrap(true);
        v->addWidget(s);
    }
    *body = v;
    return f;
}
} // namespace

// ---------------------------------------------------------------------------
ToolsPage::ToolsPage(QWidget *parent)
    : QWidget(parent)
{
    setObjectName("ToolsPage");
    setProperty("ims_managed", true);

    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    auto *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    outer->addWidget(scroll);

    auto *content = new QWidget(scroll);
    scroll->setWidget(content);
    auto *root = new QVBoxLayout(content);
    root->setContentsMargins(24, 22, 24, 22);
    root->setSpacing(16);

    auto *title = new QLabel(tr("Reports & Tools"), content);
    title->setProperty("role", "title");
    auto *sub = new QLabel(tr("Printable reports, backups and help."), content);
    sub->setProperty("role", "muted");
    root->addWidget(title);
    root->addWidget(sub);

    // ---- reports ---------------------------------------------------------
    QVBoxLayout *rb = nullptr;
    root->addWidget(card(content, tr("Reports"), tr("Export a report as a printable PDF or as a CSV file for Excel."), &rb));
    for (const ReportDef &def : reports()) {
        auto *row = new QWidget;
        auto *h = new QHBoxLayout(row);
        h->setContentsMargins(0, 6, 0, 6);
        h->setSpacing(10);
        auto *txt = new QVBoxLayout;
        txt->setSpacing(0);
        auto *t = new QLabel(def.title);
        t->setProperty("role", "heading");
        auto *d = new QLabel(def.description);
        d->setProperty("role", "muted");
        d->setWordWrap(true);
        txt->addWidget(t);
        txt->addWidget(d);
        h->addLayout(txt, 1);

        const bool ok = allowed(def.permission);
        auto *pdf = new QPushButton(tr("PDF"));
        auto *csv = new QPushButton(tr("CSV"));
        pdf->setProperty("role", "primary");
        for (QPushButton *b : {pdf, csv}) {
            b->setCursor(Qt::PointingHandCursor);
            b->setEnabled(ok);
            if (!ok)
                b->setToolTip(tr("You need the '%1' permission.").arg(def.permission));
            h->addWidget(b);
        }
        auto run = [this, def](bool asPdf) {
            const QString ext = asPdf ? "pdf" : "csv";
            const QString suggested = QDir::homePath() + "/" + def.id + "_" + QDate::currentDate().toString("yyyy-MM-dd") + "." + ext;
            const QString path = QFileDialog::getSaveFileName(this, tr("Save report"), suggested,
                                                              asPdf ? tr("PDF files (*.pdf)") : tr("CSV files (*.csv)"));
            if (path.isEmpty())
                return;
            QString err;
            const int n = writeReport(def, path, asPdf, &err);
            if (n < 0) {
                Toast::notify(this, tr("Report failed: %1").arg(err), Toast::Error);
                return;
            }
            GlobalFunctions::audit_logs("Export " + def.title, QString("Exported %1 rows (%2)").arg(n).arg(ext.toUpper()));
            Toast::notify(this, tr("%1 saved (%2 rows)").arg(def.title).arg(n), Toast::Success);
            QDesktopServices::openUrl(QUrl::fromLocalFile(path));
        };
        connect(pdf, &QPushButton::clicked, this, [run]() { run(true); });
        connect(csv, &QPushButton::clicked, this, [run]() { run(false); });
        rb->addWidget(row);
    }

    // ---- backup & restore ---------------------------------------------------
    QVBoxLayout *bb = nullptr;
    root->addWidget(card(content, tr("Data protection"),
                         tr("Back up the whole database to a single file, or restore a previous backup. Administrators only."), &bb));
    m_dbInfo = new QLabel(content);
    m_dbInfo->setProperty("role", "muted");
    m_dbInfo->setWordWrap(true);
    m_dbInfo->setTextInteractionFlags(Qt::TextSelectableByMouse);
    bb->addWidget(m_dbInfo);
    auto *brow = new QHBoxLayout;
    auto *backup = new QPushButton(tr("Back up now"));
    auto *restore = new QPushButton(tr("Restore from backup"));
    auto *openFolder = new QPushButton(tr("Open data folder"));
    backup->setProperty("role", "primary");
    restore->setProperty("role", "danger");
    for (QPushButton *b : {backup, restore, openFolder}) {
        b->setCursor(Qt::PointingHandCursor);
        brow->addWidget(b);
    }
    brow->addStretch(1);
    bb->addLayout(brow);
    const bool admin = GlobalFunctions::is_admin();
    backup->setEnabled(admin);
    restore->setEnabled(admin);
    if (!admin) {
        backup->setToolTip(tr("Administrators only"));
        restore->setToolTip(tr("Administrators only"));
    }
    connect(backup, &QPushButton::clicked, this, [this]() { backupDatabase(); });
    connect(restore, &QPushButton::clicked, this, [this]() { restoreDatabase(); });
    connect(openFolder, &QPushButton::clicked, this, [this]() {
        QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(databasePath()).absolutePath()));
    });

    // ---- shortcuts + about -----------------------------------------------
    auto *two = new QHBoxLayout;
    two->setSpacing(14);
    {
        QVBoxLayout *sb = nullptr;
        QFrame *f = card(content, tr("Keyboard shortcuts"), QString(), &sb);
        const char *const keys[][2] = {
            {"Ctrl + K", "Command palette: jump anywhere or run an action"},
            {"Ctrl + F", "Search inside Inventory and Data Center tables"},
            {"Ctrl + T", "Switch light / dark theme"},
            {"Ctrl + ,", "Appearance and preferences"},
            {"Ctrl + B", "Collapse or expand the sidebar"},
            {"Enter", "Sign in from the login screen"},
        };
        auto *g = new QGridLayout;
        g->setHorizontalSpacing(18);
        g->setVerticalSpacing(8);
        int r = 0;
        for (const auto &k : keys) {
            auto *kk = new QLabel(QString::fromLatin1(k[0]));
            kk->setProperty("role", "heading");
            auto *dd = new QLabel(QString::fromLatin1(k[1]));
            dd->setProperty("role", "muted");
            dd->setWordWrap(true);
            g->addWidget(kk, r, 0);
            g->addWidget(dd, r, 1);
            ++r;
        }
        g->setColumnStretch(1, 1);
        sb->addLayout(g);
        two->addWidget(f, 1);
    }
    {
        QVBoxLayout *ab = nullptr;
        QFrame *f = card(content, tr("About IMS"), QString(), &ab);
        auto *l1 = new QLabel(tr("Inventory Management System"));
        l1->setProperty("role", "heading");
        auto *l2 = new QLabel(tr("Qt %1  |  Widgets, SQL, Charts").arg(QString::fromLatin1(QT_VERSION_STR)));
        l2->setProperty("role", "muted");
        auto *l3 = new QLabel(tr("Role-based access, audit trail, analytics, reports, backup and restore."));
        l3->setProperty("role", "muted");
        l3->setWordWrap(true);
        ab->addWidget(l1);
        ab->addWidget(l2);
        ab->addWidget(l3);
        ab->addStretch(1);
        two->addWidget(f, 1);
    }
    root->addLayout(two);
    root->addStretch(1);

    refresh();
}

QString ToolsPage::databasePath() const
{
    return QSqlDatabase::database().databaseName();
}

void ToolsPage::refresh()
{
    const QFileInfo fi(databasePath());
    m_dbInfo->setText(tr("Database: %1   (%2 MB)").arg(QDir::toNativeSeparators(fi.absoluteFilePath()))
                          .arg(QString::number(fi.size() / 1048576.0, 'f', 2)));
}

void ToolsPage::backupDatabase()
{
    const QString suggested = QDir::homePath() + "/ims_backup_" + QDateTime::currentDateTime().toString("yyyyMMdd_HHmm") + ".db";
    const QString dest = QFileDialog::getSaveFileName(this, tr("Back up database"), suggested, tr("SQLite database (*.db)"));
    if (dest.isEmpty())
        return;
    if (QFile::exists(dest))
        QFile::remove(dest);

    bool ok = false;
    QString safe = dest;
    safe.replace("'", "''");
    QSqlQuery q;
    ok = q.exec("VACUUM INTO '" + safe + "'");       // consistent snapshot even while IMS is open
    if (!ok)
        ok = QFile::copy(databasePath(), dest);      // fallback for very old SQLite builds

    if (!ok) {
        Toast::notify(this, tr("Backup failed: %1").arg(q.lastError().text()), Toast::Error);
        return;
    }
    GlobalFunctions::audit_logs("Backup", "Database backed up to " + QFileInfo(dest).fileName());
    Toast::notify(this, tr("Backup saved: %1").arg(QFileInfo(dest).fileName()), Toast::Success, 4500);
}

void ToolsPage::restoreDatabase()
{
    const QString src = QFileDialog::getOpenFileName(this, tr("Choose a backup to restore"), QDir::homePath(),
                                                     tr("SQLite database (*.db *.sqlite)"));
    if (src.isEmpty())
        return;

    // sanity check: is it an IMS database?
    bool looksRight = false;
    {
        const QString conn = "ims_restore_check";
        {
            QSqlDatabase test = QSqlDatabase::addDatabase("QSQLITE", conn);
            test.setDatabaseName(src);
            if (test.open()) {
                QSqlQuery q(test);
                looksRight = q.exec("SELECT name FROM sqlite_master WHERE type='table' AND name='products'") && q.next();
            }
            test.close();
        }
        QSqlDatabase::removeDatabase(conn);
    }
    if (!looksRight) {
        QMessageBox::warning(this, tr("Restore"), tr("That file is not an IMS database."));
        return;
    }

    if (QMessageBox::question(this, tr("Restore backup"),
            tr("This replaces ALL current data with the backup.\n\nA safety copy of the current database is made first, "
               "and IMS will close so you can reopen it.\n\nContinue?")) != QMessageBox::Yes)
        return;

    const QString dbPath = databasePath();
    GlobalFunctions::audit_logs("Restore", "Database restore started from " + QFileInfo(src).fileName());

    const QString safety = dbPath + ".before-restore-" + QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss");
    QSqlDatabase::database().close();
    QFile::copy(dbPath, safety);
    QFile::remove(dbPath + "-wal");
    QFile::remove(dbPath + "-shm");
    QFile::remove(dbPath);
    if (!QFile::copy(src, dbPath)) {
        QFile::copy(safety, dbPath);   // put the old data back
        QMessageBox::critical(this, tr("Restore"), tr("Restore failed. Your previous data was kept."));
        return;
    }
    QMessageBox::information(this, tr("Restore"), tr("Restore complete. IMS will now close; please start it again."));
    qApp->quit();
}
