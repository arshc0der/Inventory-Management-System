#include "ims_overview.h"
#include "ims_charts.h"
#include "ims_theme.h"
#include "ims_fx.h"
#include "ims_responsive.h"
#include "ims_avatar.h"
#include "globalfunctions.h"
#include "ims_recovery.h"
#include "ims_backup.h"

#include <QLabel>
#include <QFrame>
#include <QPushButton>
#include <QProgressBar>
#include <QScrollArea>
#include <QGridLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSqlQuery>
#include <QDate>
#include <QLocale>
#include <QMap>
#include <QVector>
#include <QStringList>
#include <QPair>
#include <QSettings>

namespace {

void clearLayout(QLayout *l)
{
    while (QLayoutItem *it = l->takeAt(0)) {
        if (it->widget())
            it->widget()->deleteLater();
        delete it;
    }
}

// A titled card. If listOut is given, a list area is added and returned through it.
QFrame *makeCard(QWidget *parent, const QString &title, const QString &sub, QVBoxLayout **listOut = nullptr)
{
    auto *f = new QFrame(parent);
    f->setProperty("role", "card");
    auto *v = new QVBoxLayout(f);
    v->setContentsMargins(18, 14, 18, 16);
    v->setSpacing(8);
    auto *t = new QLabel(title, f);
    t->setProperty("role", "heading");
    v->addWidget(t);
    if (!sub.isEmpty()) {
        auto *s = new QLabel(sub, f);
        s->setProperty("role", "muted");
        v->addWidget(s);
    }
    if (listOut) {
        auto *holder = new QWidget(f);
        auto *l = new QVBoxLayout(holder);
        l->setContentsMargins(0, 4, 0, 0);
        l->setSpacing(2);
        v->addWidget(holder, 1);
        *listOut = l;
    }
    return f;
}

QString money(double v) { return QLocale().toString(v, 'f', 2); }

QString compact(double v)
{
    const double a = qAbs(v);
    if (a >= 1e7) return QString::number(v / 1e7, 'f', 1) + "Cr";
    if (a >= 1e5) return QString::number(v / 1e5, 'f', 1) + "L";
    if (a >= 1e3) return QString::number(v / 1e3, 'f', 1) + "k";
    return QString::number(v, 'f', 0);
}

double scalar(const QString &sql, double def = 0.0)
{
    QSqlQuery q;
    if (q.exec(sql) && q.next())
        return q.value(0).toDouble();
    return def;
}

// "+12.4% vs previous 30 days"
QString delta(double now, double before)
{
    if (before <= 0)
        return QObject::tr("no earlier data to compare");
    const double pct = (now - before) / before * 100.0;
    const QChar arrow(pct >= 0 ? 0x25B2 : 0x25BC);
    return QString("%1 %2%3%  %4").arg(arrow).arg(pct >= 0 ? QStringLiteral("+") : QString()).arg(QString::number(pct, 'f', 1))
           .arg(QObject::tr("vs previous 30 days"));
}

QWidget *barRow(const QString &name, double value, double best, const QString &valueText, int nameMin = 130)
{
    auto *w = new QWidget;
    auto *h = new QHBoxLayout(w);
    h->setContentsMargins(0, 3, 0, 3);
    h->setSpacing(10);
    auto *n = new QLabel(name);
    n->setMinimumWidth(nameMin);
    n->setMaximumWidth(nameMin + 70);
    auto *bar = new QProgressBar;
    bar->setRange(0, 100);
    bar->setValue(best > 0 ? int(100.0 * value / best) : 0);
    bar->setTextVisible(false);
    bar->setFixedHeight(6);
    auto *v = new QLabel(valueText);
    v->setMinimumWidth(70);
    v->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    h->addWidget(n);
    h->addWidget(bar, 1);
    h->addWidget(v);
    return w;
}

QLabel *mutedLabel(const QString &t)
{
    auto *l = new QLabel(t);
    l->setProperty("role", "muted");
    l->setWordWrap(true);
    return l;
}
} // namespace

// ---------------------------------------------------------------------------
OverviewPage::OverviewPage(QWidget *parent)
    : QWidget(parent)
{
    setObjectName("OverviewPage");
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
    root->setSpacing(16);

    // ---- header + quick actions -----------------------------------------
    auto *head = new FlowRow(content, 920, 14);
    auto *leftBox = new QWidget(content);
    auto *left = new QHBoxLayout(leftBox);
    left->setContentsMargins(0, 0, 0, 0);
    left->setSpacing(14);
    {
        const QString user = GlobalFunctions::get_username();
        auto *av = new QLabel(content);
        av->setFixedSize(52, 52);
        auto upd = [av, user]() { av->setPixmap(Avatar::pixmap(Avatar::load(user), 52, user)); };
        upd();
        connect(&AvatarNotifier::instance(), &AvatarNotifier::changed, av, upd);
        left->addWidget(av);
    }
    auto *titles = new QVBoxLayout;
    titles->setSpacing(2);
    auto *title = new QLabel(tr("Overview"), content);
    title->setProperty("role", "title");
    m_subtitle = new QLabel(content);
    m_subtitle->setProperty("role", "muted");
    titles->addWidget(title);
    titles->addWidget(m_subtitle);
    left->addLayout(titles, 1);
    head->addWidget(leftBox, 1);
    auto *actionsBox = new QWidget(content);
    auto *actions = new FlowLayout(actionsBox, 0, 8, 8);

    struct Act { const char *text; const char *key; bool primary; };
    const Act acts[] = {
        {"Add product", "add_product", true}, {"Record sale", "add_sale", false},
        {"New order", "add_order", false},    {"Adjust stock", "adjust_stock", false},
        {"Data Center", "datacenter", false}, {"Appearance", "appearance", false},
    };
    for (const Act &a : acts) {
        auto *b = new QPushButton(tr(a.text), content);
        if (a.primary)
            b->setProperty("role", "primary");
        b->setCursor(Qt::PointingHandCursor);
        const QString key = a.key;
        connect(b, &QPushButton::clicked, this, [this, key]() { emit actionRequested(key); });
        actions->addWidget(b);
    }
    head->addWidget(actionsBox, 0);
    root->addWidget(head);

    // ---- needs attention: account protection and backups (administrators) ---
    {
        m_secCard = makeCard(content, tr("Needs your attention"), tr("A few things that protect your business."), &m_secList);
        m_secCard->setProperty("accent", "4");
        root->addWidget(m_secCard);
    }

    // ---- getting-started checklist (hidden once complete or dismissed) ----
    {
        m_onboard = makeCard(content, tr("Getting started"), tr("A few steps to set up your workspace."), &m_onboardList);
        auto *hide = new QPushButton(tr("Hide this"), m_onboard);
        hide->setProperty("role", "ghost");
        hide->setCursor(Qt::PointingHandCursor);
        qobject_cast<QVBoxLayout *>(m_onboard->layout())->addWidget(hide, 0, Qt::AlignLeft);
        connect(hide, &QPushButton::clicked, this, [this]() {
            QSettings("IMS", "InventoryManagementSystem").setValue("ui/onboardingHidden", true);
            m_onboard->hide();
        });
        root->addWidget(m_onboard);
    }

    // ---- KPI cards -------------------------------------------------------
    auto *grid = new TileGrid(content, 230, 14);
    int idx = 0;
    auto kpi = [&](const QString &caption, const QString &hint, QLabel *&valueOut, QLabel **hintOut = nullptr) {
        auto *f = new QFrame(content);
        f->setProperty("role", "card");
        f->setProperty("accent", QString::number(idx % 4));
        auto *v = new QVBoxLayout(f);
        v->setContentsMargins(18, 14, 18, 14);
        v->setSpacing(2);
        auto *cap = new QLabel(caption, f);
        cap->setProperty("role", "muted");
        valueOut = new QLabel("0", f);
        valueOut->setProperty("role", "stat");
        auto *h = new QLabel(hint, f);
        h->setProperty("role", "muted");
        v->addWidget(cap);
        v->addWidget(valueOut);
        v->addWidget(h);
        if (hintOut)
            *hintOut = h;
        Fx::installHoverLift(f);
        grid->addWidget(f);
        ++idx;
    };
    kpi(tr("Revenue"),           tr("last 30 days"),        m_revenue, &m_revenueHint);
    kpi(tr("Sales"),             tr("last 30 days"),        m_sales, &m_salesHint);
    kpi(tr("Pending orders"),    tr("waiting for action"),  m_pending);
    kpi(tr("Need attention"),    tr("low or out of stock"), m_attention);
    kpi(tr("Active promotions"), tr("running today"),       m_promos);
    kpi(tr("Stock value"),       tr("at unit price"),       m_stockValue);
    root->addWidget(grid);

    // ---- trend + category ------------------------------------------------
    auto *r2 = new FlowRow(content, 940, 14);
    {
        QFrame *f = makeCard(content, tr("Revenue trend"), tr("Daily revenue, last 30 days"));
        auto *v = qobject_cast<QVBoxLayout *>(f->layout());
        m_trendTotal = new QLabel(f);
        m_trendTotal->setProperty("role", "muted");
        v->addWidget(m_trendTotal);
        m_trend = new LineAreaChart(f);
        v->addWidget(m_trend, 1);
        r2->addWidget(f, 3);
    }
    {
        QFrame *f = makeCard(content, tr("Sales by category"), tr("Share of revenue, last 30 days"));
        m_category = new DonutChart(f);
        qobject_cast<QVBoxLayout *>(f->layout())->addWidget(m_category, 1);
        r2->addWidget(f, 2);
    }
    root->addWidget(r2);

    // ---- orders + stock health + top products ----------------------------
    auto *r3 = new FlowRow(content, 1040, 14);
    {
        QFrame *f = makeCard(content, tr("Order pipeline"), tr("All orders by status"));
        m_orders = new DonutChart(f);
        qobject_cast<QVBoxLayout *>(f->layout())->addWidget(m_orders, 1);
        r3->addWidget(f, 2);
    }
    {
        QFrame *f = makeCard(content, tr("Top products"), tr("Units sold, last 30 days"), &m_topList);
        r3->addWidget(f, 2);
    }
    {
        QFrame *f = makeCard(content, tr("Top customers"), tr("By lifetime spend"), &m_customerList);
        r3->addWidget(f, 2);
    }
    root->addWidget(r3);

    // ---- stock health ----------------------------------------------------
    {
        QFrame *f = makeCard(content, tr("Stock health"), tr("How the catalogue is doing right now"));
        m_health = new SegmentBar(f);
        qobject_cast<QVBoxLayout *>(f->layout())->addWidget(m_health);
        root->addWidget(f);
    }

    // ---- alerts + activity ----------------------------------------------
    auto *r4 = new FlowRow(content, 860, 14);
    r4->addWidget(makeCard(content, tr("Stock alerts"), tr("Lowest stock first"), &m_alertList), 1);
    r4->addWidget(makeCard(content, tr("Recent activity"), tr("Latest audit-log entries"), &m_activityList), 1);
    root->addWidget(r4);
    root->addStretch(1);

    refresh();
}

// ---------------------------------------------------------------------------
void OverviewPage::refresh()
{
    const QLocale loc;

    // header
    QSqlQuery biz;
    QString business;
    if (biz.exec("SELECT business_name FROM users WHERE business_name IS NOT NULL LIMIT 1") && biz.next())
        business = biz.value(0).toString();
    m_subtitle->setText(loc.toString(QDate::currentDate(), "dddd, d MMMM yyyy")
                        + (business.isEmpty() ? QString() : QString("   |   ") + business));

    // attention card
    {
        clearLayout(m_secList);
        int items = 0;
        if (GlobalFunctions::is_admin()) {
            auto addItem = [&](const QString &text, const QString &button, const QString &key) {
                auto *w = new QWidget;
                auto *h = new QHBoxLayout(w);
                h->setContentsMargins(0, 3, 0, 3);
                h->setSpacing(10);
                auto *mark = new QLabel(QString(QChar(0x26A0)));
                mark->setProperty("role", "chip-warn");
                mark->setMinimumWidth(24);
                mark->setAlignment(Qt::AlignCenter);
                h->addWidget(mark);
                h->addWidget(new QLabel(text), 1);
                auto *b = new QPushButton(button);
                b->setProperty("role", "primary");
                b->setCursor(Qt::PointingHandCursor);
                connect(b, &QPushButton::clicked, this, [this, key]() { emit actionRequested(key); });
                h->addWidget(b);
                m_secList->addWidget(w);
                ++items;
            };
            const int adminId = Recovery::currentAdminId();
            if (adminId >= 0) {
                if (!Recovery::hasKey(adminId))
                    addItem(tr("No recovery key yet. If you forget your username, email, password or PIN you could be locked out."),
                            tr("Create recovery key"), "recovery_key");
                if (Recovery::questions(adminId).isEmpty())
                    addItem(tr("Security questions are not set. They are a second way to recover your account."),
                            tr("Set questions"), "recovery_questions");
            }
            const int days = Backup::daysSinceLastBackup();
            if (days < 0)
                addItem(tr("There is no backup of your data yet."), tr("Back up now"), "backup_now");
            else if (days >= 7)
                addItem(tr("Your last backup was %1 days ago.").arg(days), tr("Back up now"), "backup_now");
        }
        m_secCard->setVisible(items > 0);
    }

    // getting-started checklist
    {
        const bool hidden = QSettings("IMS", "InventoryManagementSystem").value("ui/onboardingHidden", false).toBool();
        struct Step { const char *text; const char *sql; const char *key; };
        const Step steps[] = {
            {"Register a supplier",      "SELECT COUNT(*) FROM suppliers", "new_supplier"},
            {"Add your first product",   "SELECT COUNT(*) FROM products",  "add_product"},
            {"Register a customer",      "SELECT COUNT(*) FROM customers", "new_customer"},
            {"Record a sale",            "SELECT COUNT(*) FROM sales",     "add_sale"},
            {"Add a team member",        "SELECT COUNT(*) FROM employees", "add_emp"},
        };
        clearLayout(m_onboardList);
        int done = 0;
        for (const Step &st : steps) {
            const bool ok = scalar(st.sql) > 0;
            if (ok) ++done;
            auto *w = new QWidget;
            auto *h = new QHBoxLayout(w);
            h->setContentsMargins(0, 2, 0, 2);
            h->setSpacing(10);
            auto *mark = new QLabel(QString(QChar(ok ? 0x2713 : 0x25CB)));
            mark->setProperty("role", ok ? "chip-ok" : "muted");
            mark->setMinimumWidth(22);
            mark->setAlignment(Qt::AlignCenter);
            auto *txt = new QLabel(tr(st.text));
            h->addWidget(mark);
            h->addWidget(txt, 1);
            if (!ok) {
                auto *go = new QPushButton(tr("Do it now"));
                go->setProperty("role", "ghost");
                go->setCursor(Qt::PointingHandCursor);
                const QString key = st.key;
                connect(go, &QPushButton::clicked, this, [this, key]() { emit actionRequested(key); });
                h->addWidget(go);
            }
            m_onboardList->addWidget(w);
        }
        m_onboard->setVisible(!hidden && done < 5);
    }

    // KPI cards + period-over-period
    const double rev  = scalar("SELECT COALESCE(SUM(total_price),0) FROM sales WHERE date(sale_date) >= date('now','-29 days')");
    const double revP = scalar("SELECT COALESCE(SUM(total_price),0) FROM sales WHERE date(sale_date) BETWEEN date('now','-59 days') AND date('now','-30 days')");
    const double cnt  = scalar("SELECT COUNT(*) FROM sales WHERE date(sale_date) >= date('now','-29 days')");
    const double cntP = scalar("SELECT COUNT(*) FROM sales WHERE date(sale_date) BETWEEN date('now','-59 days') AND date('now','-30 days')");
    m_revenue->setText(money(rev));
    m_sales->setText(loc.toString(qRound64(cnt)));
    m_revenueHint->setText(delta(rev, revP));
    m_salesHint->setText(delta(cnt, cntP));
    m_pending->setText(loc.toString(qRound64(scalar("SELECT COUNT(*) FROM orders WHERE status = 'Pending'"))));
    m_attention->setText(loc.toString(qRound64(scalar("SELECT COUNT(*) FROM products WHERE quantity <= minimum_stock_level"))));
    m_promos->setText(loc.toString(qRound64(scalar(
        "SELECT COUNT(*) FROM promotions WHERE date('now') BETWEEN date(start_date) AND date(end_date)"))));
    m_stockValue->setText(money(scalar("SELECT COALESCE(SUM(quantity * price),0) FROM products")));
    for (QLabel *l : {m_revenue, m_sales, m_pending, m_attention, m_promos, m_stockValue})
        Fx::countUp(l, 800);

    // 30-day trend
    QMap<QString, double> perDay;
    QSqlQuery dq;
    if (dq.exec("SELECT date(sale_date), SUM(total_price) FROM sales "
                "WHERE date(sale_date) >= date('now','-29 days') GROUP BY date(sale_date)")) {
        while (dq.next())
            perDay.insert(dq.value(0).toString(), dq.value(1).toDouble());
    }
    QVector<double> values;
    QStringList labels, tips;
    double total30 = 0, best = 0;
    for (int i = 29; i >= 0; --i) {
        const QDate day = QDate::currentDate().addDays(-i);
        const double v = perDay.value(day.toString("yyyy-MM-dd"), 0.0);
        values << v;
        labels << loc.toString(day, "d MMM");
        tips << QString("%1: %2").arg(loc.toString(day, "ddd d MMM"), money(v));
        total30 += v;
        best = qMax(best, v);
    }
    m_trend->setData(values, labels, tips);
    m_trendTotal->setText(tr("Total %1   |   best day %2   |   daily average %3")
                              .arg(money(total30), money(best), money(total30 / 30.0)));

    // sales by category
    {
        QVector<DonutChart::Slice> slices;
        QSqlQuery q;
        double total = 0;
        if (q.exec("SELECT COALESCE(p.category,'Other'), SUM(s.total_price) FROM sales s "
                   "JOIN products p ON p.product_id = s.product_id "
                   "WHERE date(s.sale_date) >= date('now','-29 days') GROUP BY p.category ORDER BY 2 DESC")) {
            int i = 0;
            while (q.next()) {
                DonutChart::Slice s;
                s.label = q.value(0).toString();
                s.value = q.value(1).toDouble();
                s.color = DonutChart::paletteColor(i++);
                total += s.value;
                slices << s;
            }
        }
        m_category->setSlices(slices, tr("revenue"), compact(total));
    }

    // order pipeline
    {
        QVector<DonutChart::Slice> slices;
        QSqlQuery q;
        double total = 0;
        if (q.exec("SELECT status, COUNT(*) FROM orders GROUP BY status ORDER BY 2 DESC")) {
            int i = 3;
            while (q.next()) {
                DonutChart::Slice s;
                s.label = q.value(0).toString();
                s.value = q.value(1).toDouble();
                const QString k = s.label.toLower();
                s.color = k.contains("complete") ? QColor("#24A148")
                        : k.contains("pending")  ? QColor("#F1C21B")
                        : k.contains("cancel")   ? QColor("#DA1E28")
                                                 : DonutChart::paletteColor(i++);
                total += s.value;
                slices << s;
            }
        }
        m_orders->setSlices(slices, tr("orders"), loc.toString(qRound64(total)));
    }

    // stock health
    {
        const double out = scalar("SELECT COUNT(*) FROM products WHERE quantity <= 0");
        const double low = scalar("SELECT COUNT(*) FROM products WHERE quantity > 0 AND quantity <= minimum_stock_level");
        const double ok  = scalar("SELECT COUNT(*) FROM products WHERE quantity > minimum_stock_level");
        QVector<DonutChart::Slice> seg;
        seg << DonutChart::Slice{tr("In stock"), ok, QColor("#24A148")}
            << DonutChart::Slice{tr("Low stock"), low, QColor("#F1C21B")}
            << DonutChart::Slice{tr("Out of stock"), out, QColor("#DA1E28")};
        m_health->setSegments(seg);
    }

    // top products
    clearLayout(m_topList);
    {
        QSqlQuery q;
        QVector<QPair<QString, qlonglong>> top;
        if (q.exec("SELECT p.name, SUM(s.quantity_sold) AS u FROM sales s JOIN products p ON p.product_id = s.product_id "
                   "WHERE date(s.sale_date) >= date('now','-29 days') GROUP BY p.product_id ORDER BY u DESC LIMIT 6")) {
            while (q.next())
                top.append(qMakePair(q.value(0).toString(), q.value(1).toLongLong()));
        }
        if (top.isEmpty())
            m_topList->addWidget(mutedLabel(tr("No sales in the last 30 days.")));
        const double mx = top.isEmpty() ? 1.0 : double(top.first().second);
        for (const auto &r : top)
            m_topList->addWidget(barRow(r.first, double(r.second), mx, loc.toString(r.second), 120));
        m_topList->addStretch(1);
    }

    // top customers
    clearLayout(m_customerList);
    {
        QSqlQuery q;
        QVector<QPair<QString, double>> rows;
        if (q.exec("SELECT c.name, SUM(s.total_price) AS t FROM sales s JOIN customers c ON c.customer_id = s.customer_id "
                   "GROUP BY c.customer_id ORDER BY t DESC LIMIT 6")) {
            while (q.next())
                rows.append(qMakePair(q.value(0).toString(), q.value(1).toDouble()));
        }
        if (rows.isEmpty())
            m_customerList->addWidget(mutedLabel(tr("No customer purchases yet.")));
        const double mx = rows.isEmpty() ? 1.0 : rows.first().second;
        for (const auto &r : rows)
            m_customerList->addWidget(barRow(r.first, r.second, mx, compact(r.second), 120));
        m_customerList->addStretch(1);
    }

    // stock alerts
    clearLayout(m_alertList);
    {
        QSqlQuery q;
        int n = 0;
        if (q.exec("SELECT name, quantity, minimum_stock_level FROM products WHERE quantity <= minimum_stock_level "
                   "ORDER BY quantity ASC, name LIMIT 7")) {
            while (q.next()) {
                ++n;
                const int qty = q.value(1).toInt();
                auto *w = new QWidget;
                auto *h = new QHBoxLayout(w);
                h->setContentsMargins(0, 3, 0, 3);
                h->setSpacing(10);
                auto *name = new QLabel(q.value(0).toString());
                auto *lvl = new QLabel(QString("%1 / %2").arg(qty).arg(q.value(2).toInt()));
                lvl->setProperty("role", "muted");
                auto *chip = new QLabel(qty <= 0 ? tr("Out") : tr("Low"));
                chip->setProperty("role", qty <= 0 ? "chip-bad" : "chip-warn");
                h->addWidget(name, 1);
                h->addWidget(lvl);
                h->addWidget(chip);
                m_alertList->addWidget(w);
            }
        }
        if (n == 0)
            m_alertList->addWidget(mutedLabel(tr("All products are above their minimum level.")));
        auto *viewAll = new QPushButton(tr("Open Inventory Explorer"));
        viewAll->setProperty("role", "ghost");
        viewAll->setCursor(Qt::PointingHandCursor);
        connect(viewAll, &QPushButton::clicked, this, [this]() { emit actionRequested("inventory"); });
        m_alertList->addWidget(viewAll, 0, Qt::AlignLeft);
        m_alertList->addStretch(1);
    }

    // recent activity
    clearLayout(m_activityList);
    {
        QSqlQuery q;
        int n = 0;
        if (q.exec("SELECT timestamp, action, COALESCE(details,'') FROM audit_logs ORDER BY timestamp DESC LIMIT 8")) {
            while (q.next()) {
                ++n;
                auto *w = new QWidget;
                auto *h = new QHBoxLayout(w);
                h->setContentsMargins(0, 3, 0, 3);
                h->setSpacing(10);
                auto *when = new QLabel(q.value(0).toString().mid(5, 11));
                when->setProperty("role", "muted");
                when->setMinimumWidth(90);
                auto *what = new QLabel(q.value(1).toString());
                what->setProperty("role", "heading");
                auto *det = new QLabel(q.value(2).toString());
                det->setProperty("role", "muted");
                h->addWidget(when);
                h->addWidget(what);
                h->addWidget(det, 1);
                m_activityList->addWidget(w);
            }
        }
        if (n == 0)
            m_activityList->addWidget(mutedLabel(tr("No activity recorded yet.")));
        m_activityList->addStretch(1);
    }
}
