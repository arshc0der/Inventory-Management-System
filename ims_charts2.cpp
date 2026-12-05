#include "ims_charts2.h"
#include "ims_charts.h"
#include "ims_theme.h"

#include <QPainter>
#include <QPainterPath>
#include <QLinearGradient>
#include <QMouseEvent>
#include <QToolTip>
#include <QVariantAnimation>
#include <QLocale>
#include <QFontMetrics>
#include <QtMath>
#include <cmath>

namespace {

QString compact(double v)
{
    const double a = qAbs(v);
    if (a >= 1e7) return QString::number(v / 1e7, 'f', 1) + "Cr";
    if (a >= 1e5) return QString::number(v / 1e5, 'f', 1) + "L";
    if (a >= 1e3) return QString::number(v / 1e3, 'f', a >= 1e4 ? 0 : 1) + "k";
    return QString::number(v, 'f', 0);
}

void animate(QWidget *w, double &progress, int ms = 800)
{
    if (!ThemeManager::instance().animationsEnabled()) {
        progress = 1.0;
        w->update();
        return;
    }
    progress = 0.0;
    auto *a = new QVariantAnimation(w);
    a->setDuration(ms);
    a->setStartValue(0.0);
    a->setEndValue(1.0);
    a->setEasingCurve(QEasingCurve::OutCubic);
    QObject::connect(a, &QVariantAnimation::valueChanged, w, [w, &progress](const QVariant &v) {
        progress = v.toDouble();
        w->update();
    });
    a->start(QAbstractAnimation::DeleteWhenStopped);
}

QFont smallFont(const QFont &base, double delta = -1.5)
{
    QFont f = base;
    f.setPointSizeF(qMax(7.0, base.pointSizeF() + delta));
    return f;
}

// "nice" axis maximum
double niceMax(double mx)
{
    if (mx <= 0) return 1;
    const double mag = qPow(10.0, qFloor(std::log10(mx)));
    double top = qCeil(mx / mag * 2.0) / 2.0 * mag;
    return top < mx ? mx : top;
}

QColor levelColor(double ratio)
{
    const ThemeManager &tm = ThemeManager::instance();
    if (ratio <= 0)
        return tm.color("border");
    QColor c = tm.color("btnPrimary");
    const int alpha = ratio < 0.25 ? 70 : ratio < 0.5 ? 130 : ratio < 0.75 ? 195 : 255;
    c.setAlpha(alpha);
    return c;
}
} // namespace

// ===========================================================================
// Sparkline
// ===========================================================================
Sparkline::Sparkline(QWidget *parent) : QWidget(parent) { setMinimumHeight(34); setMaximumHeight(40); }

void Sparkline::setData(const QVector<double> &v)
{
    m_values = v;
    animate(this, m_progress, 700);
}

void Sparkline::paintEvent(QPaintEvent *)
{
    if (m_values.size() < 2)
        return;
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const QRectF r = QRectF(rect()).adjusted(2, 4, -4, -4);
    double mn = m_values[0], mx = m_values[0];
    for (double v : m_values) { mn = qMin(mn, v); mx = qMax(mx, v); }
    if (mx - mn < 1e-9) { mx = mn + 1; }
    const double step = r.width() / (m_values.size() - 1);
    auto pt = [&](int i) { return QPointF(r.left() + i * step, r.bottom() - r.height() * (m_values[i] - mn) / (mx - mn)); };

    p.setClipRect(QRectF(0, 0, width() * m_progress + 2, height()));
    QPainterPath line;
    line.moveTo(pt(0));
    for (int i = 1; i < m_values.size(); ++i)
        line.lineTo(pt(i));
    QPainterPath area = line;
    area.lineTo(QPointF(pt(m_values.size() - 1).x(), r.bottom()));
    area.lineTo(QPointF(pt(0).x(), r.bottom()));
    area.closeSubpath();

    const QColor acc = ThemeManager::instance().color("btnPrimary");
    QColor fill = acc; fill.setAlpha(36);
    p.fillPath(area, fill);
    p.setPen(QPen(acc, 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawPath(line);
    p.setBrush(acc);
    p.setPen(Qt::NoPen);
    p.drawEllipse(pt(m_values.size() - 1), 3, 3);
}

// ===========================================================================
// GaugeChart
// ===========================================================================
GaugeChart::GaugeChart(QWidget *parent) : QWidget(parent) { setMinimumSize(150, 130); }

void GaugeChart::setValue(double percent, const QString &title)
{
    m_value = qBound(0.0, percent, 100.0);
    m_title = title;
    animate(this, m_progress, 900);
}

void GaugeChart::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const ThemeManager &tm = ThemeManager::instance();

    const int d = qMin(width() - 16, int((height() - 28) * 1.15));
    const QRectF box((width() - d) / 2.0, 6, d, d);
    const double pen = d * 0.11;
    const QRectF arc = box.adjusted(pen / 2, pen / 2, -pen / 2, -pen / 2);

    const int startAngle = 210 * 16;                 // 240-degree sweep, open at the bottom
    p.setPen(QPen(tm.color("border"), pen, Qt::SolidLine, Qt::RoundCap));
    p.drawArc(arc, startAngle, -240 * 16);

    const QColor c = m_value < 50 ? QColor("#DA1E28") : m_value < 80 ? QColor("#F1C21B") : QColor("#24A148");
    p.setPen(QPen(c, pen, Qt::SolidLine, Qt::RoundCap));
    p.drawArc(arc, startAngle, int(-240.0 * 16 * (m_value / 100.0) * m_progress));

    QFont big = font();
    big.setPointSizeF(font().pointSizeF() + 8);
    big.setWeight(QFont::DemiBold);
    p.setFont(big);
    p.setPen(tm.color("text"));
    p.drawText(box.adjusted(0, 0, 0, -4), Qt::AlignCenter, QString::number(int(m_value * m_progress + 0.5)) + "%");

    p.setFont(smallFont(font(), -1));
    p.setPen(tm.color("text2"));
    p.drawText(QRectF(0, height() - 24, width(), 20), Qt::AlignCenter, m_title);
}

// ===========================================================================
// CalendarHeatmap
// ===========================================================================
CalendarHeatmap::CalendarHeatmap(QWidget *parent) : QWidget(parent)
{
    setMouseTracking(true);
    setMinimumHeight(150);
}

void CalendarHeatmap::setData(const QMap<QDate, double> &values, int weeks)
{
    m_values = values;
    m_weeks = qMax(4, weeks);
    m_max = 0;
    for (double v : m_values) m_max = qMax(m_max, v);
    // start on the Monday of the first week
    const QDate today = QDate::currentDate();
    m_start = today.addDays(-(m_weeks - 1) * 7 - (today.dayOfWeek() - 1));
    animate(this, m_progress, 700);
}

QRectF CalendarHeatmap::cellRect(int week, int day) const
{
    const double left = 34, top = 20, bottom = 8;
    const double gap = 3;
    const double cw = (width() - left - 6 - gap * (m_weeks - 1)) / m_weeks;
    const double ch = (height() - top - bottom - gap * 6) / 7.0;
    const double s = qMin(cw, ch);
    return QRectF(left + week * (s + gap), top + day * (s + gap), s, s);
}

void CalendarHeatmap::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const ThemeManager &tm = ThemeManager::instance();
    p.setFont(smallFont(font(), -2));
    const QLocale loc;

    p.setPen(tm.color("text3"));
    const char *days[] = {"Mon", "", "Wed", "", "Fri", "", "Sun"};
    for (int d = 0; d < 7; ++d) {
        const QRectF r = cellRect(0, d);
        p.drawText(QRectF(0, r.top(), 30, r.height()), Qt::AlignVCenter | Qt::AlignRight, days[d]);
    }

    int lastMonth = -1;
    const QDate today = QDate::currentDate();
    for (int w = 0; w < m_weeks; ++w) {
        const QDate weekStart = m_start.addDays(w * 7);
        if (weekStart.month() != lastMonth) {
            lastMonth = weekStart.month();
            p.setPen(tm.color("text3"));
            p.drawText(QPointF(cellRect(w, 0).left(), 12), loc.toString(weekStart, "MMM"));
        }
        for (int d = 0; d < 7; ++d) {
            const QDate date = weekStart.addDays(d);
            if (date > today)
                continue;
            const double v = m_values.value(date, 0.0);
            QColor c = levelColor(m_max > 0 ? v / m_max : 0.0);
            c.setAlphaF(c.alphaF() * m_progress);
            p.setPen(Qt::NoPen);
            p.setBrush(c);
            p.drawRoundedRect(cellRect(w, d), 3, 3);
        }
    }
}

void CalendarHeatmap::mouseMoveEvent(QMouseEvent *e)
{
    for (int w = 0; w < m_weeks; ++w) {
        for (int d = 0; d < 7; ++d) {
            if (cellRect(w, d).contains(e->position())) {
                const QDate date = m_start.addDays(w * 7 + d);
                if (date <= QDate::currentDate()) {
                    QToolTip::showText(e->globalPosition().toPoint(),
                                       QString("%1: %2").arg(QLocale().toString(date, "ddd d MMM yyyy"),
                                                              QLocale().toString(m_values.value(date, 0.0), 'f', 2)), this);
                    return;
                }
            }
        }
    }
    QToolTip::hideText();
}

void CalendarHeatmap::leaveEvent(QEvent *) { QToolTip::hideText(); }

// ===========================================================================
// HourHeatmap
// ===========================================================================
HourHeatmap::HourHeatmap(QWidget *parent) : QWidget(parent)
{
    setMouseTracking(true);
    setMinimumHeight(190);
}

void HourHeatmap::setGrid(const QVector<QVector<double>> &grid)
{
    m_grid = grid;
    m_max = 0;
    for (const auto &row : m_grid)
        for (double v : row) m_max = qMax(m_max, v);
    animate(this, m_progress, 700);
}

void HourHeatmap::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const ThemeManager &tm = ThemeManager::instance();
    p.setFont(smallFont(font(), -2));

    const double left = 34, top = 4, bottom = 18, gap = 2;
    const double cw = (width() - left - 4 - gap * 23) / 24.0;
    const double ch = (height() - top - bottom - gap * 6) / 7.0;
    const char *days[] = {"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};

    for (int d = 0; d < 7; ++d) {
        p.setPen(tm.color("text3"));
        p.drawText(QRectF(0, top + d * (ch + gap), 30, ch), Qt::AlignVCenter | Qt::AlignRight, days[d]);
        for (int h = 0; h < 24; ++h) {
            const double v = (d < m_grid.size() && h < m_grid[d].size()) ? m_grid[d][h] : 0.0;
            QColor c = levelColor(m_max > 0 ? v / m_max : 0.0);
            c.setAlphaF(c.alphaF() * m_progress);
            p.setPen(Qt::NoPen);
            p.setBrush(c);
            p.drawRoundedRect(QRectF(left + h * (cw + gap), top + d * (ch + gap), cw, ch), 2, 2);
        }
    }
    p.setPen(tm.color("text3"));
    for (int h = 0; h < 24; h += 3)
        p.drawText(QRectF(left + h * (cw + gap) - 10, height() - bottom + 2, cw + 20, 14), Qt::AlignHCenter, QString::number(h) + "h");
}

void HourHeatmap::mouseMoveEvent(QMouseEvent *e)
{
    const double left = 34, top = 4, bottom = 18, gap = 2;
    const double cw = (width() - left - 4 - gap * 23) / 24.0;
    const double ch = (height() - top - bottom - gap * 6) / 7.0;
    const int h = int((e->position().x() - left) / (cw + gap));
    const int d = int((e->position().y() - top) / (ch + gap));
    const char *days[] = {"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};
    if (h >= 0 && h < 24 && d >= 0 && d < 7 && d < m_grid.size() && h < m_grid[d].size()) {
        QToolTip::showText(e->globalPosition().toPoint(),
                           QString("%1 %2:00  -  %3").arg(QString::fromLatin1(days[d])).arg(h).arg(QLocale().toString(m_grid[d][h], 'f', 2)), this);
    } else {
        QToolTip::hideText();
    }
}

// ===========================================================================
// ParetoChart
// ===========================================================================
ParetoChart::ParetoChart(QWidget *parent) : QWidget(parent)
{
    setMouseTracking(true);
    setMinimumHeight(230);
}

void ParetoChart::setData(const QStringList &names, const QVector<double> &values, double grandTotal)
{
    m_names = names;
    m_values = values;
    m_total = grandTotal > 0 ? grandTotal : 1;
    animate(this, m_progress, 900);
}

void ParetoChart::leaveEvent(QEvent *) { m_hover = -1; update(); }

void ParetoChart::mouseMoveEvent(QMouseEvent *e)
{
    const int n = m_values.size();
    if (n == 0) return;
    const QRectF r = QRectF(rect()).adjusted(46, 14, -40, -30);
    const int i = int((e->position().x() - r.left()) / (r.width() / n));
    const int h = (i >= 0 && i < n) ? i : -1;
    if (h != m_hover) { m_hover = h; update(); }
    if (h >= 0) {
        double cum = 0;
        for (int k = 0; k <= h; ++k) cum += m_values[k];
        QToolTip::showText(e->globalPosition().toPoint(),
                           QString("%1\n%2   |   cumulative %3%").arg(m_names.value(h), QLocale().toString(m_values[h], 'f', 2),
                                                                      QString::number(100.0 * cum / m_total, 'f', 0)), this);
    }
}

void ParetoChart::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const ThemeManager &tm = ThemeManager::instance();
    const int n = m_values.size();
    const QRectF r = QRectF(rect()).adjusted(46, 14, -40, -30);

    double mx = 0;
    for (double v : m_values) mx = qMax(mx, v);
    const double top = niceMax(mx);

    p.setFont(smallFont(font()));
    for (int g = 0; g <= 4; ++g) {
        const double y = r.bottom() - r.height() * g / 4.0;
        p.setPen(QPen(tm.color("border"), 1, g == 0 ? Qt::SolidLine : Qt::DotLine));
        p.drawLine(QPointF(r.left(), y), QPointF(r.right(), y));
        p.setPen(tm.color("text3"));
        p.drawText(QRectF(0, y - 8, 42, 16), Qt::AlignRight | Qt::AlignVCenter, compact(top * g / 4.0));
        p.drawText(QRectF(r.right() + 4, y - 8, 36, 16), Qt::AlignLeft | Qt::AlignVCenter, QString::number(25 * g) + "%");
    }
    if (n == 0) return;

    // 80% marker
    const double y80 = r.bottom() - r.height() * 0.8;
    p.setPen(QPen(tm.color("text3"), 1, Qt::DashLine));
    p.drawLine(QPointF(r.left(), y80), QPointF(r.right(), y80));

    const double step = r.width() / n;
    const double bw = step * 0.66;
    double cum = 0;
    QPainterPath cumLine;
    int aCount = 0, bCount = 0;
    for (int i = 0; i < n; ++i) {
        const double before = cum / m_total;
        cum += m_values[i];
        const double share = cum / m_total;
        // class by the point where the bar starts: A up to 80%, B up to 95%, C the rest
        QColor c = before < 0.8 ? tm.color("btnPrimary") : before < 0.95 ? QColor("#F1C21B") : QColor("#8D8D8D");
        if (before < 0.8) ++aCount; else if (before < 0.95) ++bCount;
        if (i != m_hover) c.setAlpha(215);

        const double h = (r.height()) * (m_values[i] / top) * m_progress;
        QPainterPath bar;
        bar.addRoundedRect(QRectF(r.left() + i * step + (step - bw) / 2, r.bottom() - h, bw, h), 2, 2);
        p.fillPath(bar, c);

        const QPointF pt(r.left() + i * step + step / 2, r.bottom() - r.height() * share * m_progress);
        if (i == 0) cumLine.moveTo(pt); else cumLine.lineTo(pt);

        p.setPen(tm.color("text3"));
        if (n <= 20)
            p.drawText(QRectF(r.left() + i * step, r.bottom() + 4, step, 14), Qt::AlignCenter, QString::number(i + 1));
    }
    p.setPen(QPen(QColor("#FF832B"), 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(Qt::NoBrush);
    p.drawPath(cumLine);

    // legend
    p.setFont(smallFont(font(), -1.5));
    p.setPen(tm.color("text2"));
    p.drawText(QRectF(r.left(), height() - 14, r.width(), 14), Qt::AlignLeft | Qt::AlignVCenter,
               QString("A: %1 products drive 80% of revenue   |   B: %2   |   dashed line = 80%").arg(aCount).arg(bCount));
}

// ===========================================================================
// StackedBars
// ===========================================================================
StackedBars::StackedBars(QWidget *parent) : QWidget(parent)
{
    setMouseTracking(true);
    setMinimumHeight(220);
}

void StackedBars::setData(const QStringList &xLabels, const QStringList &series, const QVector<QVector<double>> &values)
{
    m_x = xLabels;
    m_series = series;
    m_values = values;
    animate(this, m_progress, 800);
}

void StackedBars::leaveEvent(QEvent *) { m_hover = -1; update(); }

void StackedBars::mouseMoveEvent(QMouseEvent *e)
{
    const int n = m_x.size();
    if (n == 0) return;
    const QRectF r = QRectF(rect()).adjusted(44, 10, -8, -44);
    const int i = int((e->position().x() - r.left()) / (r.width() / n));
    const int h = (i >= 0 && i < n) ? i : -1;
    if (h != m_hover) { m_hover = h; update(); }
    if (h >= 0) {
        QString t = m_x[h];
        double tot = 0;
        for (int s = 0; s < m_series.size(); ++s) {
            const double v = m_values[s].value(h);
            tot += v;
            t += QString("\n%1: %2").arg(m_series[s], QLocale().toString(v, 'f', 2));
        }
        t += QString("\nTotal: %1").arg(QLocale().toString(tot, 'f', 2));
        QToolTip::showText(e->globalPosition().toPoint(), t, this);
    }
}

void StackedBars::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const ThemeManager &tm = ThemeManager::instance();
    const int n = m_x.size();
    const QRectF r = QRectF(rect()).adjusted(44, 10, -8, -44);

    double mx = 0;
    for (int i = 0; i < n; ++i) {
        double t = 0;
        for (int s = 0; s < m_series.size(); ++s) t += m_values[s].value(i);
        mx = qMax(mx, t);
    }
    const double top = niceMax(mx);

    p.setFont(smallFont(font()));
    for (int g = 0; g <= 4; ++g) {
        const double y = r.bottom() - r.height() * g / 4.0;
        p.setPen(QPen(tm.color("border"), 1, g == 0 ? Qt::SolidLine : Qt::DotLine));
        p.drawLine(QPointF(r.left(), y), QPointF(r.right(), y));
        p.setPen(tm.color("text3"));
        p.drawText(QRectF(0, y - 8, 40, 16), Qt::AlignRight | Qt::AlignVCenter, compact(top * g / 4.0));
    }
    if (n == 0) return;

    const double step = r.width() / n;
    const double bw = step * 0.62;
    for (int i = 0; i < n; ++i) {
        double y = r.bottom();
        for (int s = 0; s < m_series.size(); ++s) {
            const double h = r.height() * (m_values[s].value(i) / top) * m_progress;
            if (h <= 0) continue;
            QColor c = DonutChart::paletteColor(s);
            if (m_hover >= 0 && i != m_hover) c.setAlpha(140);
            p.setPen(Qt::NoPen);
            p.setBrush(c);
            p.drawRect(QRectF(r.left() + i * step + (step - bw) / 2, y - h, bw, h));
            y -= h;
        }
        p.setPen(tm.color("text3"));
        p.drawText(QRectF(r.left() + i * step, r.bottom() + 4, step, 14), Qt::AlignCenter, m_x[i]);
    }

    // legend
    p.setFont(smallFont(font(), -1.5));
    QFontMetrics fm(p.font());
    double x = r.left();
    for (int s = 0; s < m_series.size(); ++s) {
        p.setPen(Qt::NoPen);
        p.setBrush(DonutChart::paletteColor(s));
        p.drawEllipse(QRectF(x, height() - 16, 9, 9));
        p.setPen(tm.color("text2"));
        p.drawText(QPointF(x + 14, height() - 7), m_series[s]);
        x += 14 + fm.horizontalAdvance(m_series[s]) + 16;
    }
}

// ===========================================================================
// ForecastChart
// ===========================================================================
ForecastChart::ForecastChart(QWidget *parent) : QWidget(parent)
{
    setMouseTracking(true);
    setMinimumHeight(220);
}

void ForecastChart::setData(const QVector<double> &history, const QVector<double> &projection,
                            const QStringList &labels, const QStringList &tips)
{
    m_hist = history;
    m_proj = projection;
    m_labels = labels;
    m_tips = tips;
    animate(this, m_progress, 1000);
}

void ForecastChart::leaveEvent(QEvent *) { m_hover = -1; update(); }

void ForecastChart::mouseMoveEvent(QMouseEvent *e)
{
    const int n = m_hist.size() + m_proj.size();
    if (n < 2) return;
    const QRectF r = QRectF(rect()).adjusted(46, 12, -12, -26);
    int i = qRound((e->position().x() - r.left()) / (r.width() / (n - 1)));
    i = qBound(0, i, n - 1);
    if (i != m_hover) { m_hover = i; update(); }
    if (i < m_tips.size())
        QToolTip::showText(e->globalPosition().toPoint(), m_tips.at(i), this);
}

void ForecastChart::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const ThemeManager &tm = ThemeManager::instance();
    const int nh = m_hist.size(), np = m_proj.size(), n = nh + np;
    const QRectF r = QRectF(rect()).adjusted(46, 12, -12, -26);

    double mx = 0;
    for (double v : m_hist) mx = qMax(mx, v);
    for (double v : m_proj) mx = qMax(mx, v);
    const double top = niceMax(mx);

    p.setFont(smallFont(font()));
    for (int g = 0; g <= 4; ++g) {
        const double y = r.bottom() - r.height() * g / 4.0;
        p.setPen(QPen(tm.color("border"), 1, g == 0 ? Qt::SolidLine : Qt::DotLine));
        p.drawLine(QPointF(r.left(), y), QPointF(r.right(), y));
        p.setPen(tm.color("text3"));
        p.drawText(QRectF(0, y - 8, 42, 16), Qt::AlignRight | Qt::AlignVCenter, compact(top * g / 4.0));
    }
    if (n < 2) return;

    const double step = r.width() / (n - 1);
    auto val = [&](int i) { return i < nh ? m_hist[i] : m_proj[i - nh]; };
    auto pt = [&](int i) { return QPointF(r.left() + i * step, r.bottom() - r.height() * (val(i) / top)); };

    const int every = qMax(1, n / 9);
    p.setPen(tm.color("text3"));
    for (int i = 0; i < n; i += every)
        if (i < m_labels.size())
            p.drawText(QRectF(r.left() + i * step - 30, r.bottom() + 6, 60, 16), Qt::AlignCenter, m_labels.at(i));

    const QColor acc = tm.color("btnPrimary");
    p.save();
    p.setClipRect(QRectF(r.left() - 2, 0, (r.width() + 4) * m_progress, height()));

    // history: area + line
    QPainterPath line;
    line.moveTo(pt(0));
    for (int i = 1; i < nh; ++i) line.lineTo(pt(i));
    QPainterPath area = line;
    area.lineTo(QPointF(pt(nh - 1).x(), r.bottom()));
    area.lineTo(QPointF(pt(0).x(), r.bottom()));
    area.closeSubpath();
    QLinearGradient g(0, r.top(), 0, r.bottom());
    QColor c1 = acc; c1.setAlpha(80);
    QColor c2 = acc; c2.setAlpha(6);
    g.setColorAt(0, c1); g.setColorAt(1, c2);
    p.fillPath(area, g);
    p.setPen(QPen(acc, 2.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(Qt::NoBrush);
    p.drawPath(line);

    // projection: shaded zone + dashed line
    if (np > 0 && nh > 0) {
        QColor zone = tm.color("selection");
        zone.setAlpha(120);
        p.fillRect(QRectF(pt(nh - 1).x(), r.top(), r.right() - pt(nh - 1).x(), r.height()), zone);
        QPainterPath proj;
        proj.moveTo(pt(nh - 1));
        for (int i = nh; i < n; ++i) proj.lineTo(pt(i));
        p.setPen(QPen(QColor("#FF832B"), 2.4, Qt::DashLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPath(proj);
    }
    p.restore();

    // "today" marker + labels
    if (np > 0 && nh > 0) {
        p.setPen(QPen(tm.color("borderStrong"), 1, Qt::DashLine));
        p.drawLine(QPointF(pt(nh - 1).x(), r.top()), QPointF(pt(nh - 1).x(), r.bottom()));
        p.setFont(smallFont(font(), -2));
        p.setPen(tm.color("text2"));
        p.drawText(QRectF(pt(nh - 1).x() + 6, r.top() + 2, 90, 14), Qt::AlignLeft, QObject::tr("forecast"));
    }
    if (m_hover >= 0 && m_hover < n) {
        const QPointF h = pt(m_hover);
        p.setPen(QPen(tm.color("surface"), 2));
        p.setBrush(m_hover < nh ? acc : QColor("#FF832B"));
        p.drawEllipse(h, 5, 5);
    }
}
