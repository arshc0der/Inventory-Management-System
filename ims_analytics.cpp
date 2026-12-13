#include "ims_analytics.h"
#include "ims_charts.h"
#include "ims_charts2.h"
#include "ims_theme.h"
#include "ims_fx.h"
#include "ims_responsive.h"

#include <QLabel>
#include <QFrame>
#include <QComboBox>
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
#include <algorithm>

namespace {

void clearLayout(QLayout *l)
{
    while (QLayoutItem *it = l->takeAt(0)) {
        if (it->widget())
            it->widget()->deleteLater();
        delete it;
    }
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

QString delta(double now, double before)
{
    if (before <= 0)
        return QObject::tr("no earlier data");
    const double pct = (now - before) / before * 100.0;
    return QString("%1 %2%3%").arg(QChar(pct >= 0 ? 0x25B2 : 0x25BC))
                              .arg(pct >= 0 ? QStringLiteral("+") : QString())
                              .arg(QString::number(pct, 'f', 1));
}

// Per-day totals for the last `days` days (index 0 = oldest).
QVector<double> daily(const QString &valueExpr, const QString &table, const QString &dateCol, int days,
                      const QString &extraWhere = QString())
{
    QMap<QString, double> m;
    QSqlQuery q;
    const QString sql = QString("SELECT date(%1), %2 FROM %3 WHERE date(%1) >= date('now','-%4 days') %5 GROUP BY date(%1)")
                            .arg(dateCol, valueExpr, table).arg(days - 1).arg(extraWhere);
    if (q.exec(sql)) {
        while (q.next())
            m.insert(q.value(0).toString(), q.value(1).toDouble());
    }
    QVector<double> out;
    for (int i = days - 1; i >= 0; --i)
        out << m.value(QDate::currentDate().addDays(-i).toString("yyyy-MM-dd"), 0.0);
    return out;
}

QFrame *card(QWidget *parent, const QString &title, const QString &sub, QVBoxLayout **bodyOut)
{
    auto *f = new QFrame(parent);
    f->setProperty("role", "card");
    auto *v = new QVBoxLayout(f);
    v->setContentsMargins(18, 14, 18, 14);
    v->setSpacing(6);
    auto *t = new QLabel(title, f);
    t->setProperty("role", "heading");
    v->addWidget(t);
    if (!sub.isEmpty()) {
        auto *s = new QLabel(sub, f);
        s->setProperty("role", "muted");
        s->setWordWrap(true);
        v->addWidget(s);
    }
    *bodyOut = v;
    return f;
}

QWidget *barRow(const QString &name, double value, double best, const QString &text)
{
    auto *w = new QWidget;
    auto *h = new QHBoxLayout(w);
    h->setContentsMargins(0, 3, 0, 3);
    h->setSpacing(10);
    auto *n = new QLabel(name);
    n->setMinimumWidth(100);
    n->setMaximumWidth(170);
    auto *bar = new QProgressBar;
    bar->setRange(0, 100);
    bar->setValue(best > 0 ? int(100.0 * value / best) : 0);
    bar->setTextVisible(false);
    bar->setFixedHeight(6);
    auto *v = new QLabel(text);
    v->setMinimumWidth(58);
    v->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    h->addWidget(n);
    h->addWidget(bar, 1);
    h->addWidget(v);
    return w;
}
} // namespace

// ---------------------------------------------------------------------------
AnalyticsPage::AnalyticsPage(QWidget *parent)
    : QWidget(parent)
{
    setObjectName("AnalyticsPage");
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

    // ---- header ----------------------------------------------------------
    auto *head = new FlowRow(content, 760, 10);
    auto *titlesBox = new QWidget(content);
    auto *titles = new QVBoxLayout(titlesBox);
    titles->setContentsMargins(0, 0, 0, 0);
    titles->setSpacing(2);
    auto *title = new QLabel(tr("Dashboard"), content);
    title->setProperty("role", "title");
    auto *sub = new QLabel(tr("Live analytics: trends, forecast, health and what drives your revenue."), content);
    sub->setProperty("role", "muted");
    titles->addWidget(title);
    titles->addWidget(sub);
    head->addWidget(titlesBox, 1);
    auto *controlsBox = new QWidget(content);
    auto *controls = new FlowLayout(controlsBox, 0, 8, 8);
    m_period = new QComboBox(content);
    m_period->addItem(tr("Last 7 days"), 7);
    m_period->addItem(tr("Last 30 days"), 30);
    m_period->addItem(tr("Last 90 days"), 90);
    m_period->setCurrentIndex(1);
    m_period->setMinimumWidth(150);
    auto *refreshBtn = new QPushButton(tr("Refresh"), content);
    refreshBtn->setCursor(Qt::PointingHandCursor);
    controls->addWidget(m_period);
    controls->addWidget(refreshBtn);
    head->addWidget(controlsBox, 0);
    root->addWidget(head);

    // ---- KPI tiles with sparklines --------------------------------------
    auto *tiles = new TileGrid(content, 200, 12);
    const QString names[] = {tr("Revenue"), tr("Orders"), tr("Units sold"), tr("Average sale")};
    for (int i = 0; i < 4; ++i) {
        auto *f = new QFrame(content);
        f->setProperty("role", "card");
        f->setProperty("accent", QString::number(i));
        auto *v = new QVBoxLayout(f);
        v->setContentsMargins(16, 10, 16, 8);
        v->setSpacing(0);
        auto *cap = new QLabel(names[i], f);
        cap->setProperty("role", "muted");
        Tile t;
        t.value = new QLabel("0", f);
        t.value->setProperty("role", "stat-sm");
        t.delta = new QLabel(f);
        t.delta->setProperty("role", "muted");
        t.spark = new Sparkline(f);
        v->addWidget(cap);
        v->addWidget(t.value);
        v->addWidget(t.delta);
        v->addWidget(t.spark);
        Fx::installHoverLift(f);
        tiles->addWidget(f);
        m_tiles << t;
    }
    root->addWidget(tiles);

    // ---- forecast + gauges ----------------------------------------------
    auto *r2 = new FlowRow(content, 940, 14);
    {
        QVBoxLayout *b = nullptr;
        QFrame *f = card(content, tr("Revenue forecast"), tr("Last 30 days plus a 7-day trend projection"), &b);
        m_forecastNote = new QLabel(f);
        m_forecastNote->setProperty("role", "muted");
        b->addWidget(m_forecastNote);
        m_forecast = new ForecastChart(f);
        b->addWidget(m_forecast, 1);
        r2->addWidget(f, 3);
    }
    {
        QVBoxLayout *b = nullptr;
        QFrame *f = card(content, tr("Business health"), tr("Three numbers worth watching"), &b);
        auto *row = new QHBoxLayout;
        m_gStock = new GaugeChart(f);
        m_gOrders = new GaugeChart(f);
        m_gRetention = new GaugeChart(f);
        row->addWidget(m_gStock);
        row->addWidget(m_gOrders);
        row->addWidget(m_gRetention);
        b->addLayout(row, 1);
        r2->addWidget(f, 2);
    }
    root->addWidget(r2);

    // ---- sales calendar --------------------------------------------------
    {
        QVBoxLayout *b = nullptr;
        QFrame *f = card(content, tr("Sales calendar"), tr("Daily revenue for the last 20 weeks. Darker is busier."), &b);
        m_calendar = new CalendarHeatmap(f);
        b->addWidget(m_calendar);
        root->addWidget(f);
    }

    // ---- pareto + stacked -----------------------------------------------
    auto *r4 = new FlowRow(content, 980, 14);
    {
        QVBoxLayout *b = nullptr;
        QFrame *f = card(content, tr("ABC analysis (Pareto)"), tr("Top 20 products by revenue and their cumulative share"), &b);
        m_pareto = new ParetoChart(f);
        b->addWidget(m_pareto, 1);
        r4->addWidget(f, 3);
    }
    {
        QVBoxLayout *b = nullptr;
        QFrame *f = card(content, tr("Weekly revenue by category"), tr("Last 8 weeks"), &b);
        m_stacked = new StackedBars(f);
        b->addWidget(m_stacked, 1);
        r4->addWidget(f, 2);
    }
    root->addWidget(r4);

    // ---- hour heatmap + order trend --------------------------------------
    auto *r5 = new FlowRow(content, 900, 14);
    {
        QVBoxLayout *b = nullptr;
        QFrame *f = card(content, tr("When customers buy"), tr("Revenue by weekday and hour of day"), &b);
        m_hours = new HourHeatmap(f);
        b->addWidget(m_hours, 1);
        r5->addWidget(f, 3);
    }
    {
        QVBoxLayout *b = nullptr;
        QFrame *f = card(content, tr("Order volume"), tr("Orders placed per day, last 30 days"), &b);
        m_orderTrend = new LineAreaChart(f);
        b->addWidget(m_orderTrend, 1);
        r5->addWidget(f, 2);
    }
    root->addWidget(r5);

    // ---- three small cards -------------------------------------------------
    auto *r6 = new FlowRow(content, 1000, 14);
    {
        QVBoxLayout *b = nullptr;
        QFrame *f = card(content, tr("Running low"), tr("Stock against the minimum level"), &b);
        auto *holder = new QWidget(f);
        m_lowList = new QVBoxLayout(holder);
        m_lowList->setContentsMargins(0, 4, 0, 0);
        m_lowList->setSpacing(2);
        b->addWidget(holder, 1);
        r6->addWidget(f, 1);
    }
    {
        QVBoxLayout *b = nullptr;
        QFrame *f = card(content, tr("Revenue by weekday"), tr("All time"), &b);
        auto *holder = new QWidget(f);
        m_weekdayList = new QVBoxLayout(holder);
        m_weekdayList->setContentsMargins(0, 4, 0, 0);
        m_weekdayList->setSpacing(2);
        b->addWidget(holder, 1);
        r6->addWidget(f, 1);
    }
    {
        QVBoxLayout *b = nullptr;
        QFrame *f = card(content, tr("Customer mix"), tr("How often customers come back"), &b);
        m_customers = new DonutChart(f);
        b->addWidget(m_customers, 1);
        r6->addWidget(f, 1);
    }
    root->addWidget(r6);
    root->addStretch(1);

    connect(m_period, &QComboBox::currentIndexChanged, this, [this]() { refresh(); });
    connect(refreshBtn, &QPushButton::clicked, this, [this]() { refresh(); });
    refresh();
}

int AnalyticsPage::days() const
{
    return m_period->currentData().toInt();
}

// ---------------------------------------------------------------------------
void AnalyticsPage::refresh()
{
    const QLocale loc;
    const int n = days();
    const QString cur  = QString("date(sale_date) >= date('now','-%1 days')").arg(n - 1);
    const QString prev = QString("date(sale_date) BETWEEN date('now','-%1 days') AND date('now','-%2 days')").arg(2 * n - 1).arg(n);

    // ---- KPI tiles -------------------------------------------------------
    const double rev  = scalar("SELECT COALESCE(SUM(total_price),0) FROM sales WHERE " + cur);
    const double revP = scalar("SELECT COALESCE(SUM(total_price),0) FROM sales WHERE " + prev);
    const double ord  = scalar(QString("SELECT COUNT(*) FROM orders WHERE date(order_date) >= date('now','-%1 days')").arg(n - 1));
    const double ordP = scalar(QString("SELECT COUNT(*) FROM orders WHERE date(order_date) BETWEEN date('now','-%1 days') AND date('now','-%2 days')").arg(2 * n - 1).arg(n));
    const double un   = scalar("SELECT COALESCE(SUM(quantity_sold),0) FROM sales WHERE " + cur);
    const double unP  = scalar("SELECT COALESCE(SUM(quantity_sold),0) FROM sales WHERE " + prev);
    const double cnt  = scalar("SELECT COUNT(*) FROM sales WHERE " + cur);
    const double cntP = scalar("SELECT COUNT(*) FROM sales WHERE " + prev);
    const double avg  = cnt > 0 ? rev / cnt : 0;
    const double avgP = cntP > 0 ? revP / cntP : 0;

    const int spark = qMin(n, 30);
    const QVector<double> sRev = daily("SUM(total_price)", "sales", "sale_date", spark);
    const QVector<double> sOrd = daily("COUNT(*)", "orders", "order_date", spark);
    const QVector<double> sUn  = daily("SUM(quantity_sold)", "sales", "sale_date", spark);
    QVector<double> sAvg;
    {
        const QVector<double> c = daily("COUNT(*)", "sales", "sale_date", spark);
        for (int i = 0; i < sRev.size(); ++i)
            sAvg << (c[i] > 0 ? sRev[i] / c[i] : 0.0);
    }

    const QString texts[] = {money(rev), loc.toString(qRound64(ord)), loc.toString(qRound64(un)), money(avg)};
    const QString deltas[] = {delta(rev, revP), delta(ord, ordP), delta(un, unP), delta(avg, avgP)};
    const QVector<double> series[] = {sRev, sOrd, sUn, sAvg};
    for (int i = 0; i < m_tiles.size() && i < 4; ++i) {
        m_tiles[i].value->setText(texts[i]);
        m_tiles[i].delta->setText(deltas[i] + "  " + tr("vs previous %1 days").arg(n));
        m_tiles[i].spark->setData(series[i]);
        Fx::countUp(m_tiles[i].value, 700);
    }

    // ---- forecast --------------------------------------------------------
    {
        const QVector<double> hist = daily("SUM(total_price)", "sales", "sale_date", 30);
        const int h = hist.size();
        double sx = 0, sy = 0, sxy = 0, sxx = 0;
        for (int i = 0; i < h; ++i) { sx += i; sy += hist[i]; sxy += i * hist[i]; sxx += double(i) * i; }
        const double denom = h * sxx - sx * sx;
        const double slope = denom != 0 ? (h * sxy - sx * sy) / denom : 0.0;
        const double icpt = (sy - slope * sx) / h;
        QVector<double> proj;
        double projSum = 0;
        for (int j = 0; j < 7; ++j) {
            const double v = qMax(0.0, icpt + slope * (h + j));
            proj << v;
            projSum += v;
        }
        double last7 = 0;
        for (int i = h - 7; i < h; ++i) last7 += hist[i];

        QStringList labels, tips;
        for (int i = 29; i >= 0; --i) {
            const QDate d = QDate::currentDate().addDays(-i);
            labels << loc.toString(d, "d MMM");
            tips << QString("%1: %2").arg(loc.toString(d, "ddd d MMM"), money(hist[29 - i]));
        }
        for (int j = 0; j < 7; ++j) {
            const QDate d = QDate::currentDate().addDays(j + 1);
            labels << loc.toString(d, "d MMM");
            tips << QString("%1 (forecast): %2").arg(loc.toString(d, "ddd d MMM"), money(proj[j]));
        }
        m_forecast->setData(hist, proj, labels, tips);
        m_forecastNote->setText(tr("Expected next 7 days: %1   |   %2 than the last 7 days")
                                    .arg(money(projSum), last7 > 0 ? delta(projSum, last7) : tr("no baseline")));
    }

    // ---- gauges ------------------------------------------------------------
    {
        const double total = scalar("SELECT COUNT(*) FROM products");
        const double ok = scalar("SELECT COUNT(*) FROM products WHERE quantity > minimum_stock_level");
        m_gStock->setValue(total > 0 ? 100.0 * ok / total : 0, tr("Stock health"));
        const double orders = scalar("SELECT COUNT(*) FROM orders");
        const double done = scalar("SELECT COUNT(*) FROM orders WHERE status = 'Completed'");
        m_gOrders->setValue(orders > 0 ? 100.0 * done / orders : 0, tr("Orders completed"));
        const double buyers = scalar("SELECT COUNT(DISTINCT customer_id) FROM sales WHERE customer_id IS NOT NULL");
        const double repeat = scalar("SELECT COUNT(*) FROM (SELECT customer_id FROM sales WHERE customer_id IS NOT NULL "
                                     "GROUP BY customer_id HAVING COUNT(*) >= 2)");
        m_gRetention->setValue(buyers > 0 ? 100.0 * repeat / buyers : 0, tr("Repeat customers"));
    }

    // ---- sales calendar --------------------------------------------------
    {
        QMap<QDate, double> m;
        QSqlQuery q;
        if (q.exec("SELECT date(sale_date), SUM(total_price) FROM sales WHERE date(sale_date) >= date('now','-146 days') GROUP BY date(sale_date)")) {
            while (q.next())
                m.insert(QDate::fromString(q.value(0).toString(), "yyyy-MM-dd"), q.value(1).toDouble());
        }
        m_calendar->setData(m, 20);
    }

    // ---- pareto ------------------------------------------------------------
    {
        QStringList names;
        QVector<double> vals;
        QSqlQuery q;
        if (q.exec("SELECT COALESCE(p.name,'(deleted)'), SUM(s.total_price) t FROM sales s LEFT JOIN products p ON p.product_id = s.product_id "
                   "GROUP BY s.product_id ORDER BY t DESC LIMIT 20")) {
            while (q.next()) {
                names << q.value(0).toString();
                vals << q.value(1).toDouble();
            }
        }
        m_pareto->setData(names, vals, scalar("SELECT COALESCE(SUM(total_price),0) FROM sales"));
    }

    // ---- weekly stacked ----------------------------------------------------
    {
        QMap<QString, QMap<QString, double>> weeks;
        QMap<QString, double> catTotal;
        QSqlQuery q;
        if (q.exec("SELECT strftime('%Y-%W', s.sale_date), COALESCE(p.category,'Other'), SUM(s.total_price) FROM sales s "
                   "LEFT JOIN products p ON p.product_id = s.product_id WHERE date(s.sale_date) >= date('now','-55 days') "
                   "GROUP BY 1, 2")) {
            while (q.next()) {
                weeks[q.value(0).toString()][q.value(1).toString()] += q.value(2).toDouble();
                catTotal[q.value(1).toString()] += q.value(2).toDouble();
            }
        }
        QList<QPair<double, QString>> ranked;
        for (auto it = catTotal.constBegin(); it != catTotal.constEnd(); ++it)
            ranked.append(qMakePair(it.value(), it.key()));
        std::sort(ranked.begin(), ranked.end(), [](const QPair<double, QString> &a, const QPair<double, QString> &b) { return a.first > b.first; });
        QStringList top;
        for (int i = 0; i < ranked.size() && i < 5; ++i)
            top << ranked[i].second;
        const bool hasOther = ranked.size() > 5;
        QStringList series = top;
        if (hasOther) series << tr("Other");

        QStringList xl;
        QVector<QVector<double>> vals(series.size());
        for (auto it = weeks.constBegin(); it != weeks.constEnd(); ++it) {
            xl << "W" + it.key().right(2);
            for (int s = 0; s < series.size(); ++s) {
                double v = 0;
                if (hasOther && s == series.size() - 1) {
                    for (auto c = it.value().constBegin(); c != it.value().constEnd(); ++c)
                        if (!top.contains(c.key())) v += c.value();
                } else {
                    v = it.value().value(series[s], 0.0);
                }
                vals[s] << v;
            }
        }
        m_stacked->setData(xl, series, vals);
    }

    // ---- weekday x hour ------------------------------------------------------
    {
        QVector<QVector<double>> grid(7, QVector<double>(24, 0.0));
        QSqlQuery q;
        if (q.exec("SELECT CAST(strftime('%w', sale_date) AS INTEGER), CAST(strftime('%H', sale_date) AS INTEGER), SUM(total_price) "
                   "FROM sales GROUP BY 1, 2")) {
            while (q.next()) {
                const int d = (q.value(0).toInt() + 6) % 7;      // Monday first
                const int h = q.value(1).toInt();
                if (h >= 0 && h < 24)
                    grid[d][h] += q.value(2).toDouble();
            }
        }
        m_hours->setGrid(grid);
    }

    // ---- order volume ----------------------------------------------------------
    {
        const QVector<double> v = daily("COUNT(*)", "orders", "order_date", 30);
        QStringList labels, tips;
        for (int i = 29; i >= 0; --i) {
            const QDate d = QDate::currentDate().addDays(-i);
            labels << loc.toString(d, "d MMM");
            tips << QString("%1: %2").arg(loc.toString(d, "ddd d MMM")).arg(qRound64(v[29 - i]));
        }
        m_orderTrend->setData(v, labels, tips);
    }

    // ---- running low -----------------------------------------------------------
    clearLayout(m_lowList);
    {
        QSqlQuery q;
        int rows = 0;
        if (q.exec("SELECT name, quantity, minimum_stock_level FROM products WHERE quantity <= minimum_stock_level "
                   "ORDER BY quantity * 1.0 / MAX(minimum_stock_level, 1), name LIMIT 6")) {
            while (q.next()) {
                ++rows;
                const double qty = q.value(1).toDouble();
                const double min = q.value(2).toDouble();
                m_lowList->addWidget(barRow(q.value(0).toString(), qty, qMax(1.0, min),
                                            QString("%1 / %2").arg(qRound64(qty)).arg(qRound64(min))));
            }
        }
        if (rows == 0) {
            auto *l = new QLabel(tr("Everything is above its minimum level."));
            l->setProperty("role", "muted");
            m_lowList->addWidget(l);
        }
        m_lowList->addStretch(1);
    }

    // ---- weekday revenue ---------------------------------------------------------
    clearLayout(m_weekdayList);
    {
        double perDay[7] = {0, 0, 0, 0, 0, 0, 0};
        QSqlQuery q;
        if (q.exec("SELECT CAST(strftime('%w', sale_date) AS INTEGER), SUM(total_price) FROM sales GROUP BY 1")) {
            while (q.next())
                perDay[(q.value(0).toInt() + 6) % 7] = q.value(1).toDouble();
        }
        double best = 0;
        for (double v : perDay) best = qMax(best, v);
        const char *names[] = {"Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday"};
        for (int d = 0; d < 7; ++d)
            m_weekdayList->addWidget(barRow(QString::fromLatin1(names[d]), perDay[d], best, compact(perDay[d])));
        m_weekdayList->addStretch(1);
    }

    // ---- customer mix ------------------------------------------------------------
    {
        QVector<DonutChart::Slice> slices;
        QSqlQuery q;
        double total = 0;
        if (q.exec("SELECT CASE WHEN n = 0 THEN 'No purchase yet' WHEN n = 1 THEN 'One-time' ELSE 'Returning' END, COUNT(*) FROM "
                   "(SELECT c.customer_id, COUNT(s.sale_id) n FROM customers c LEFT JOIN sales s ON s.customer_id = c.customer_id "
                   "GROUP BY c.customer_id) GROUP BY 1 ORDER BY 2 DESC")) {
            int i = 0;
            while (q.next()) {
                DonutChart::Slice s;
                s.label = q.value(0).toString();
                s.value = q.value(1).toDouble();
                s.color = s.label == "Returning" ? QColor("#24A148") : s.label == "One-time" ? QColor("#1192E8") : QColor("#8D8D8D");
                ++i;
                total += s.value;
                slices << s;
            }
        }
        m_customers->setSlices(slices, tr("customers"), loc.toString(qRound64(total)));
    }
}
