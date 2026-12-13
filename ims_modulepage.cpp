#include "ims_modulepage.h"
#include "ims_charts.h"
#include "ims_datagrid.h"
#include "ims_datacenter.h"
#include "ims_theme.h"
#include "ims_responsive.h"
#include "ims_fx.h"
#include "globalfunctions.h"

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

namespace {

void clearLayout(QLayout *l)
{
    while (QLayoutItem *it = l->takeAt(0)) {
        if (it->widget())
            it->widget()->deleteLater();
        delete it;
    }
}

QString compact(double v)
{
    const double a = qAbs(v);
    if (a >= 1e7) return QString::number(v / 1e7, 'f', 1) + "Cr";
    if (a >= 1e5) return QString::number(v / 1e5, 'f', 1) + "L";
    if (a >= 1e3) return QString::number(v / 1e3, 'f', 1) + "k";
    return QString::number(v, 'f', 0);
}

QString fmt(double v, char f)
{
    const QLocale loc;
    if (f == 'm') return loc.toString(v, 'f', 2);
    if (f == 'p') return loc.toString(v, 'f', 1) + "%";
    return loc.toString(qRound64(v));
}

QString fmtShort(double v, char f)
{
    if (f == 'm') return compact(v);
    if (f == 'p') return QString::number(v, 'f', 0) + "%";
    return QLocale().toString(qRound64(v));
}

QWidget *barRow(const QString &name, double value, double best, const QString &valueText)
{
    auto *w = new QWidget;
    auto *h = new QHBoxLayout(w);
    h->setContentsMargins(0, 3, 0, 3);
    h->setSpacing(10);
    auto *n = new QLabel(name);
    n->setMinimumWidth(110);
    n->setMaximumWidth(180);
    auto *bar = new QProgressBar;
    bar->setRange(0, 100);
    bar->setValue(best > 0 ? int(100.0 * value / best) : 0);
    bar->setTextVisible(false);
    bar->setFixedHeight(6);
    auto *v = new QLabel(valueText);
    v->setMinimumWidth(56);
    v->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    h->addWidget(n);
    h->addWidget(bar, 1);
    h->addWidget(v);
    return w;
}

QFrame *chartCard(QWidget *parent, const ModuleChart &c, QVBoxLayout **bodyOut)
{
    auto *f = new QFrame(parent);
    f->setProperty("role", "card");
    auto *v = new QVBoxLayout(f);
    v->setContentsMargins(18, 14, 18, 14);
    v->setSpacing(6);
    auto *t = new QLabel(c.title, f);
    t->setProperty("role", "heading");
    v->addWidget(t);
    if (!c.subtitle.isEmpty()) {
        auto *s = new QLabel(c.subtitle, f);
        s->setProperty("role", "muted");
        v->addWidget(s);
    }
    *bodyOut = v;
    return f;
}

ModuleTile T(const QString &label, const QString &sql, char f = 'n', const QString &hint = QString())
{
    ModuleTile t; t.label = label; t.sql = sql; t.format = f; t.hint = hint; return t;
}
ModuleChart C(ModuleChart::Kind k, const QString &title, const QString &sub, const QString &sql,
              char f = 'n', int stretch = 1, int days = 30)
{
    ModuleChart c; c.kind = k; c.title = title; c.subtitle = sub; c.sql = sql; c.format = f;
    c.stretch = stretch; c.days = days; return c;
}
ModuleAction A(const QString &text, const QString &key, const QString &role = QString())
{
    ModuleAction a; a.text = text; a.key = key; a.role = role; return a;
}
} // namespace

// ---------------------------------------------------------------------------
// Module definitions
// ---------------------------------------------------------------------------
ModuleSpec moduleSpec(const QString &id)
{
    const bool admin = GlobalFunctions::is_admin();
    ModuleSpec m;
    m.id = id;
    const QString since30 = "date(%1) >= date('now','-29 days')";

    if (id == "products") {
        m.title = "Products"; m.subtitle = "Catalogue, stock levels and what is selling."; m.gridId = "products";
        m.actions = {A("Add product", "add_product", "primary"), A("Update product", "update_product"),
                     A("Delete product", "delete_product", "danger"), A("New supplier", "new_supplier")};
        m.tiles = {T("Products", "SELECT COUNT(*) FROM products"),
                   T("Units in stock", "SELECT COALESCE(SUM(quantity),0) FROM products"),
                   T("Stock value", "SELECT COALESCE(SUM(quantity*price),0) FROM products", 'm'),
                   T("Out of stock", "SELECT COUNT(*) FROM products WHERE quantity <= 0"),
                   T("Low stock", "SELECT COUNT(*) FROM products WHERE quantity > 0 AND quantity <= minimum_stock_level"),
                   T("Categories", "SELECT COUNT(DISTINCT category) FROM products")};
        m.charts = {C(ModuleChart::Donut, "Stock value by category", "Where the money is tied up",
                      "SELECT COALESCE(category,'Other'), SUM(quantity*price) FROM products GROUP BY 1 ORDER BY 2 DESC", 'm', 3),
                    C(ModuleChart::Bars, "Top sellers", "Units sold, last 30 days",
                      "SELECT p.name, SUM(s.quantity_sold) u FROM sales s JOIN products p ON p.product_id = s.product_id "
                      "WHERE " + since30.arg(QStringLiteral("s.sale_date")) + " GROUP BY p.product_id ORDER BY u DESC LIMIT 6", 'n', 2),
                    C(ModuleChart::Bars, "Lowest stock", "Reorder candidates",
                      "SELECT name, quantity FROM products ORDER BY quantity ASC, name LIMIT 6", 'n', 2)};
    } else if (id == "sales") {
        m.title = "Sales"; m.subtitle = "Revenue, customers and what drives it."; m.gridId = "sales";
        m.actions = {A("Add sale", "add_sales", "primary"), A("Update sale", "update_sales"),
                     A("Delete sale", "delete_sales", "danger"), A("New customer", "new_customer")};
        m.tiles = {T("Sales", "SELECT COUNT(*) FROM sales"),
                   T("Revenue", "SELECT COALESCE(SUM(total_price),0) FROM sales", 'm'),
                   T("Today", "SELECT COALESCE(SUM(total_price),0) FROM sales WHERE date(sale_date) = date('now')", 'm'),
                   T("Units sold", "SELECT COALESCE(SUM(quantity_sold),0) FROM sales"),
                   T("Average sale", "SELECT COALESCE(AVG(total_price),0) FROM sales", 'm'),
                   T("Customers served", "SELECT COUNT(DISTINCT customer_id) FROM sales")};
        m.charts = {C(ModuleChart::Line, "Revenue trend", "Daily revenue, last 30 days",
                      "SELECT date(sale_date), SUM(total_price) FROM sales WHERE " + since30.arg(QStringLiteral("sale_date")) +
                      " GROUP BY date(sale_date)", 'm', 3),
                    C(ModuleChart::Donut, "Revenue by category", "Last 30 days",
                      "SELECT COALESCE(p.category,'Other'), SUM(s.total_price) FROM sales s JOIN products p ON p.product_id = s.product_id "
                      "WHERE " + since30.arg(QStringLiteral("s.sale_date")) + " GROUP BY 1 ORDER BY 2 DESC", 'm', 2),
                    C(ModuleChart::Bars, "Top customers", "By spend",
                      "SELECT c.name, SUM(s.total_price) t FROM sales s JOIN customers c ON c.customer_id = s.customer_id "
                      "GROUP BY c.customer_id ORDER BY t DESC LIMIT 6", 'm', 2)};
    } else if (id == "orders") {
        m.title = "Orders"; m.subtitle = "Pipeline, value and who is ordering what."; m.gridId = "orders";
        m.actions = {A("Add order", "add_order", "primary"), A("Update order", "update_orders"),
                     A("Delete order", "delete_orders", "danger"), A("New customer", "new_customer")};
        m.tiles = {T("Orders", "SELECT COUNT(*) FROM orders"),
                   T("Pending", "SELECT COUNT(*) FROM orders WHERE status = 'Pending'"),
                   T("Completed", "SELECT COUNT(*) FROM orders WHERE status = 'Completed'"),
                   T("Cancelled", "SELECT COUNT(*) FROM orders WHERE status = 'Cancelled'"),
                   T("Order value", "SELECT COALESCE(SUM(total_price),0) FROM orders WHERE status <> 'Cancelled'", 'm'),
                   T("Average order", "SELECT COALESCE(AVG(total_price),0) FROM orders WHERE status <> 'Cancelled'", 'm')};
        m.charts = {C(ModuleChart::Line, "Orders per day", "Last 30 days",
                      "SELECT date(order_date), COUNT(*) FROM orders WHERE " + since30.arg(QStringLiteral("order_date")) +
                      " GROUP BY date(order_date)", 'n', 3),
                    C(ModuleChart::Donut, "Order pipeline", "By status",
                      "SELECT status, COUNT(*) FROM orders GROUP BY status ORDER BY 2 DESC", 'n', 2),
                    C(ModuleChart::Bars, "Most ordered products", "Units on order lines",
                      "SELECT p.name, SUM(d.quantity) q FROM order_details d JOIN products p ON p.product_id = d.product_id "
                      "GROUP BY p.product_id ORDER BY q DESC LIMIT 6", 'n', 2)};
    } else if (id == "employees") {
        m.title = "Employees"; m.subtitle = "Team size, structure and access."; m.gridId = "employees";
        m.actions = {A("Add employee", "add_emp", "primary"), A("Update employee", "update_employee"),
                     A("Delete employee", "delete_employee", "danger"), A("Update permissions", "update_permission"),
                     A("Recovery centre", "recovery_center")};
        m.tiles = {T("Employees", "SELECT COUNT(*) FROM employees"),
                   T("Active", "SELECT COUNT(*) FROM employees WHERE is_active = 1"),
                   T("Inactive", "SELECT COUNT(*) FROM employees WHERE is_active = 0"),
                   T("Departments", "SELECT COUNT(DISTINCT department) FROM employees")};
        if (admin) {
            m.tiles << T("Average salary", "SELECT COALESCE(AVG(salary),0) FROM employees WHERE is_active = 1", 'm')
                    << T("Monthly payroll", "SELECT COALESCE(SUM(salary),0) FROM employees WHERE is_active = 1", 'm');
        } else {
            m.tiles << T("Full-time", "SELECT COUNT(*) FROM employees WHERE employee_type = 'full-time'")
                    << T("Joined this year", "SELECT COUNT(*) FROM employees WHERE strftime('%Y', hire_date) = strftime('%Y','now')");
        }
        m.charts = {C(ModuleChart::Donut, "By department", "Headcount",
                      "SELECT COALESCE(department,'Other'), COUNT(*) FROM employees GROUP BY 1 ORDER BY 2 DESC", 'n', 2),
                    C(ModuleChart::Donut, "By employment type", "Headcount",
                      "SELECT COALESCE(employee_type,'other'), COUNT(*) FROM employees GROUP BY 1 ORDER BY 2 DESC", 'n', 2),
                    admin ? C(ModuleChart::Bars, "Average salary by department", "Active staff",
                              "SELECT COALESCE(department,'Other'), AVG(salary) a FROM employees WHERE is_active = 1 GROUP BY 1 ORDER BY a DESC LIMIT 6", 'm', 3)
                          : C(ModuleChart::Bars, "Headcount by role", "Top roles",
                              "SELECT COALESCE(role,'Other'), COUNT(*) c FROM employees GROUP BY 1 ORDER BY c DESC LIMIT 6", 'n', 3)};
    } else if (id == "promotions") {
        m.title = "Promotions"; m.subtitle = "Campaigns, discounts and what is running now."; m.gridId = "promotions";
        m.actions = {A("Add promotion", "add_promotion", "primary"), A("Update promotion", "update_promotion"),
                     A("Delete promotion", "delete_promotion", "danger")};
        m.tiles = {T("Promotions", "SELECT COUNT(*) FROM promotions"),
                   T("Active now", "SELECT COUNT(*) FROM promotions WHERE date('now') BETWEEN date(start_date) AND date(end_date)"),
                   T("Upcoming", "SELECT COUNT(*) FROM promotions WHERE date('now') < date(start_date)"),
                   T("Expired", "SELECT COUNT(*) FROM promotions WHERE date('now') > date(end_date)"),
                   T("Average discount", "SELECT COALESCE(AVG(discount_percentage),0) FROM promotions", 'p'),
                   T("Best discount", "SELECT COALESCE(MAX(discount_percentage),0) FROM promotions", 'p')};
        m.charts = {C(ModuleChart::Donut, "Campaign status", "Right now",
                      "SELECT CASE WHEN date('now') < date(start_date) THEN 'Upcoming' WHEN date('now') > date(end_date) THEN 'Expired' "
                      "ELSE 'Active' END, COUNT(*) FROM promotions GROUP BY 1", 'n', 2),
                    C(ModuleChart::Bars, "Discount by promotion", "Highest first",
                      "SELECT name, discount_percentage FROM promotions ORDER BY discount_percentage DESC LIMIT 6", 'p', 3)};
    } else if (id == "adjustments") {
        m.title = "Stock adjustments"; m.subtitle = "Manual stock-ins and write-offs."; m.gridId = "adjustments";
        m.actions = {A("Add adjustment", "add_adjustment", "primary")};
        m.tiles = {T("Adjustments", "SELECT COUNT(*) FROM inventory_adjustments"),
                   T("Units added", "SELECT COALESCE(SUM(quantity),0) FROM inventory_adjustments WHERE adjustment_type = 'Add'"),
                   T("Units removed", "SELECT COALESCE(SUM(quantity),0) FROM inventory_adjustments WHERE adjustment_type = 'Remove'"),
                   T("Net change", "SELECT COALESCE(SUM(CASE WHEN adjustment_type = 'Add' THEN quantity ELSE -quantity END),0) FROM inventory_adjustments"),
                   T("Products touched", "SELECT COUNT(DISTINCT product_id) FROM inventory_adjustments"),
                   T("Today", "SELECT COUNT(*) FROM inventory_adjustments WHERE date(adjustment_date) = date('now')")};
        m.charts = {C(ModuleChart::Line, "Adjustments per day", "Last 30 days",
                      "SELECT date(adjustment_date), COUNT(*) FROM inventory_adjustments WHERE " + since30.arg(QStringLiteral("adjustment_date")) +
                      " GROUP BY date(adjustment_date)", 'n', 3),
                    C(ModuleChart::Donut, "Adds vs removals", "By count",
                      "SELECT adjustment_type, COUNT(*) FROM inventory_adjustments GROUP BY 1", 'n', 2),
                    C(ModuleChart::Bars, "Top reasons", "Most common",
                      "SELECT COALESCE(NULLIF(reason,''),'(none)'), COUNT(*) c FROM inventory_adjustments GROUP BY 1 ORDER BY c DESC LIMIT 6", 'n', 2)};
    } else if (id == "activity") {
        m.title = "Activity"; m.subtitle = "Audit trail of everything that happens in IMS."; m.gridId = "audit";
        m.actions = {A("Manage log entries", "manage_logs")};
        m.tiles = {T("Events", "SELECT COUNT(*) FROM audit_logs"),
                   T("Users", "SELECT COUNT(DISTINCT user_id) FROM audit_logs"),
                   T("Today", "SELECT COUNT(*) FROM audit_logs WHERE date(timestamp) = date('now')"),
                   T("Sign-ins", "SELECT COUNT(*) FROM audit_logs WHERE action = 'Login'"),
                   T("Exports", "SELECT COUNT(*) FROM audit_logs WHERE action LIKE 'Export%'")};
        m.charts = {C(ModuleChart::Line, "Events per day", "Last 30 days",
                      "SELECT date(timestamp), COUNT(*) FROM audit_logs WHERE " + since30.arg(QStringLiteral("timestamp")) +
                      " GROUP BY date(timestamp)", 'n', 3),
                    C(ModuleChart::Donut, "By action", "Most frequent",
                      "SELECT action, COUNT(*) c FROM audit_logs GROUP BY action ORDER BY c DESC LIMIT 7", 'n', 2),
                    C(ModuleChart::Bars, "By user", "Events",
                      "SELECT COALESCE(u.username, 'user ' || l.user_id), COUNT(*) c FROM audit_logs l "
                      "LEFT JOIN users u ON u.id = l.user_id GROUP BY l.user_id ORDER BY c DESC LIMIT 6", 'n', 2)};
    }
    return m;
}

// ---------------------------------------------------------------------------
// ModulePage
// ---------------------------------------------------------------------------
ModulePage::ModulePage(const ModuleSpec &spec, QWidget *parent)
    : QWidget(parent), m_spec(spec)
{
    setObjectName("ModulePage_" + spec.id);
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

    // ---- header: title + actions ----------------------------------------
    auto *head = new FlowRow(content, 820, 12);
    auto *titlesBox = new QWidget(content);
    auto *titles = new QVBoxLayout(titlesBox);
    titles->setContentsMargins(0, 0, 0, 0);
    titles->setSpacing(2);
    auto *title = new QLabel(m_spec.title, content);
    title->setProperty("role", "title");
    auto *sub = new QLabel(m_spec.subtitle, content);
    sub->setProperty("role", "muted");
    titles->addWidget(title);
    titles->addWidget(sub);
    head->addWidget(titlesBox, 1);
    auto *actionsBox = new QWidget(content);
    auto *actions = new FlowLayout(actionsBox, 0, 8, 8);
    for (const ModuleAction &a : m_spec.actions) {
        auto *b = new QPushButton(a.text, content);
        if (!a.role.isEmpty())
            b->setProperty("role", a.role);
        b->setCursor(Qt::PointingHandCursor);
        const QString key = a.key;
        connect(b, &QPushButton::clicked, this, [this, key]() { emit actionRequested(key); });
        actions->addWidget(b);
    }
    head->addWidget(actionsBox, 0);
    root->addWidget(head);

    // ---- KPI tiles -------------------------------------------------------
    auto *grid = new TileGrid(content, 190, 12);
    for (int i = 0; i < m_spec.tiles.size(); ++i) {
        const ModuleTile &t = m_spec.tiles.at(i);
        auto *f = new QFrame(content);
        f->setProperty("role", "card");
        f->setProperty("accent", QString::number(i % 4));
        auto *v = new QVBoxLayout(f);
        v->setContentsMargins(16, 10, 16, 10);
        v->setSpacing(0);
        auto *cap = new QLabel(t.label, f);
        cap->setProperty("role", "muted");
        auto *val = new QLabel("0", f);
        val->setProperty("role", "stat-sm");
        v->addWidget(cap);
        v->addWidget(val);
        if (!t.hint.isEmpty()) {
            auto *h = new QLabel(t.hint, f);
            h->setProperty("role", "muted");
            v->addWidget(h);
        }
        Fx::installHoverLift(f);
        m_tileValues << val;
        grid->addWidget(f);
    }
    root->addWidget(grid);

    // ---- charts ----------------------------------------------------------
    if (!m_spec.charts.isEmpty()) {
        auto *row = new FlowRow(content, 980, 14);
        for (const ModuleChart &c : m_spec.charts) {
            ChartRef ref;
            ref.spec = c;
            QVBoxLayout *body = nullptr;
            QFrame *card = chartCard(content, c, &body);
            if (c.kind == ModuleChart::Line) {
                ref.line = new LineAreaChart(card);
                ref.line->setMinimumHeight(190);
                body->addWidget(ref.line, 1);
            } else if (c.kind == ModuleChart::Donut) {
                ref.donut = new DonutChart(card);
                body->addWidget(ref.donut, 1);
            } else {
                auto *holder = new QWidget(card);
                ref.list = new QVBoxLayout(holder);
                ref.list->setContentsMargins(0, 4, 0, 0);
                ref.list->setSpacing(2);
                body->addWidget(holder, 1);
            }
            row->addWidget(card, c.stretch);
            m_charts << ref;
        }
        root->addWidget(row);
    }

    // ---- records table ---------------------------------------------------
    auto *recHead = new QLabel(tr("Records"), content);
    recHead->setProperty("role", "heading");
    root->addWidget(recHead);

    const GridSpec gs = gridSpecById(m_spec.gridId);
    const bool allowed = gs.permission.isEmpty() || GlobalFunctions::is_admin()
                         || GlobalFunctions::hasPermission(gs.permission);
    if (!gs.sql.isEmpty() && allowed) {
        m_grid = new DataGrid(gs, content, true);
        root->addWidget(m_grid);
    } else {
        auto *no = new QLabel(tr("You need the advanced-view permission to see the records table."), content);
        no->setProperty("role", "muted");
        root->addWidget(no);
    }
    root->addStretch(1);

    refresh();
}

// ---------------------------------------------------------------------------
void ModulePage::refresh()
{
    // tiles
    for (int i = 0; i < m_spec.tiles.size() && i < m_tileValues.size(); ++i) {
        const ModuleTile &t = m_spec.tiles.at(i);
        QSqlQuery q;
        QString shown = "-";
        if (q.exec(t.sql) && q.next())
            shown = fmt(q.value(0).toDouble(), t.format);
        m_tileValues.at(i)->setText(shown);
        Fx::countUp(m_tileValues.at(i), 700);
    }

    // charts
    const QLocale loc;
    for (ChartRef &ref : m_charts) {
        const ModuleChart &c = ref.spec;
        QSqlQuery q;
        const bool ok = q.exec(c.sql);

        if (c.kind == ModuleChart::Line) {
            QMap<QString, double> perDay;
            while (ok && q.next())
                perDay.insert(q.value(0).toString(), q.value(1).toDouble());
            QVector<double> values;
            QStringList labels, tips;
            for (int i = c.days - 1; i >= 0; --i) {
                const QDate day = QDate::currentDate().addDays(-i);
                const double v = perDay.value(day.toString("yyyy-MM-dd"), 0.0);
                values << v;
                labels << loc.toString(day, "d MMM");
                tips << QString("%1: %2").arg(loc.toString(day, "ddd d MMM"), fmt(v, c.format));
            }
            ref.line->setData(values, labels, tips);

        } else if (c.kind == ModuleChart::Donut) {
            QVector<DonutChart::Slice> slices;
            double total = 0;
            int i = 0;
            while (ok && q.next()) {
                DonutChart::Slice s;
                s.label = q.value(0).toString();
                s.value = q.value(1).toDouble();
                const QString k = s.label.toLower();
                s.color = k.contains("complete") || k == "active" || k == "add" ? QColor("#24A148")
                        : k.contains("pending") || k == "upcoming"               ? QColor("#F1C21B")
                        : k.contains("cancel") || k == "expired" || k == "remove" ? QColor("#DA1E28")
                                                                                   : DonutChart::paletteColor(i);
                ++i;
                total += s.value;
                slices << s;
            }
            ref.donut->setSlices(slices, tr("total"), fmtShort(total, c.format));

        } else {
            clearLayout(ref.list);
            QVector<QPair<QString, double>> rows;
            while (ok && q.next())
                rows.append(qMakePair(q.value(0).toString(), q.value(1).toDouble()));
            if (rows.isEmpty()) {
                auto *none = new QLabel(tr("No data yet."));
                none->setProperty("role", "muted");
                ref.list->addWidget(none);
            }
            const double best = rows.isEmpty() ? 1.0 : rows.first().second;
            for (const auto &r : rows)
                ref.list->addWidget(barRow(r.first, r.second, best, fmtShort(r.second, c.format)));
            ref.list->addStretch(1);
        }
    }

    if (m_grid)
        m_grid->refresh();
}
