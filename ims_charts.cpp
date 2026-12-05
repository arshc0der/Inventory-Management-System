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

void animateProgress(QWidget *w, double &progress)
{
    if (!ThemeManager::instance().animationsEnabled()) {
        progress = 1.0;
        w->update();
        return;
    }
    progress = 0.0;
    auto *a = new QVariantAnimation(w);
    a->setDuration(800);
    a->setStartValue(0.0);
    a->setEndValue(1.0);
    a->setEasingCurve(QEasingCurve::OutCubic);
    QObject::connect(a, &QVariantAnimation::valueChanged, w, [w, &progress](const QVariant &v) {
        progress = v.toDouble();
        w->update();
    });
    a->start(QAbstractAnimation::DeleteWhenStopped);
}
} // namespace

// ===========================================================================
// LineAreaChart
// ===========================================================================
LineAreaChart::LineAreaChart(QWidget *parent) : QWidget(parent)
{
    setMouseTracking(true);
    setMinimumHeight(200);
}

void LineAreaChart::setData(const QVector<double> &values, const QStringList &xLabels, const QStringList &tips)
{
    m_values = values;
    m_labels = xLabels;
    m_tips = tips;
    animateProgress(this, m_progress);
}

void LineAreaChart::leaveEvent(QEvent *)
{
    m_hover = -1;
    update();
}

void LineAreaChart::mouseMoveEvent(QMouseEvent *e)
{
    const int n = m_values.size();
    if (n < 2)
        return;
    const QRectF r = QRectF(rect()).adjusted(46, 12, -12, -26);
    const double step = r.width() / (n - 1);
    int i = qRound((e->position().x() - r.left()) / step);
    i = qBound(0, i, n - 1);
    if (i != m_hover) {
        m_hover = i;
        update();
    }
    if (i < m_tips.size())
        QToolTip::showText(e->globalPosition().toPoint(), m_tips.at(i), this);
}

void LineAreaChart::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const ThemeManager &tm = ThemeManager::instance();
    const QRectF r = QRectF(rect()).adjusted(46, 12, -12, -26);
    const int n = m_values.size();

    double mx = 0;
    for (double v : m_values) mx = qMax(mx, v);
    if (mx <= 0) mx = 1;
    // round the axis maximum up to a "nice" number
    const double mag = qPow(10.0, qFloor(std::log10(mx)));
    double top = qCeil(mx / mag * 2.0) / 2.0 * mag;
    if (top < mx) top = mx;

    QFont small = font();
    small.setPointSizeF(qMax(7.0, font().pointSizeF() - 1.5));
    p.setFont(small);

    // y grid + labels
    for (int g = 0; g <= 4; ++g) {
        const double y = r.bottom() - r.height() * g / 4.0;
        p.setPen(QPen(tm.color("border"), 1, g == 0 ? Qt::SolidLine : Qt::DotLine));
        p.drawLine(QPointF(r.left(), y), QPointF(r.right(), y));
        p.setPen(tm.color("text3"));
        p.drawText(QRectF(0, y - 8, 42, 16), Qt::AlignRight | Qt::AlignVCenter, compact(top * g / 4.0));
    }
    if (n < 2)
        return;

    const double step = r.width() / (n - 1);
    auto pt = [&](int i) {
        return QPointF(r.left() + i * step, r.bottom() - r.height() * (m_values[i] / top));
    };

    // x labels
    const int every = qMax(1, n / 8);
    p.setPen(tm.color("text3"));
    for (int i = 0; i < n; i += every) {
        if (i < m_labels.size())
            p.drawText(QRectF(r.left() + i * step - 30, r.bottom() + 6, 60, 16), Qt::AlignCenter, m_labels.at(i));
    }

    // reveal animation
    p.save();
    p.setClipRect(QRectF(r.left() - 2, 0, (r.width() + 4) * m_progress, height()));

    QPainterPath line;
    line.moveTo(pt(0));
    for (int i = 1; i < n; ++i) {
        const QPointF a = pt(i - 1), b = pt(i);
        const double cx = (a.x() + b.x()) / 2;
        line.cubicTo(QPointF(cx, a.y()), QPointF(cx, b.y()), b);   // smooth curve
    }
    QPainterPath area = line;
    area.lineTo(QPointF(pt(n - 1).x(), r.bottom()));
    area.lineTo(QPointF(pt(0).x(), r.bottom()));
    area.closeSubpath();

    QColor acc = tm.color("btnPrimary");
    QLinearGradient g(0, r.top(), 0, r.bottom());
    QColor c1 = acc; c1.setAlpha(90);
    QColor c2 = acc; c2.setAlpha(6);
    g.setColorAt(0, c1);
    g.setColorAt(1, c2);
    p.fillPath(area, g);
    p.setPen(QPen(acc, 2.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(Qt::NoBrush);
    p.drawPath(line);
    p.restore();

    // hover guide
    if (m_hover >= 0 && m_hover < n) {
        const QPointF h = pt(m_hover);
        p.setPen(QPen(tm.color("borderStrong"), 1, Qt::DashLine));
        p.drawLine(QPointF(h.x(), r.top()), QPointF(h.x(), r.bottom()));
        p.setPen(QPen(tm.color("surface"), 2));
        p.setBrush(acc);
        p.drawEllipse(h, 5, 5);
    }
}

// ===========================================================================
// DonutChart
// ===========================================================================
DonutChart::DonutChart(QWidget *parent) : QWidget(parent)
{
    setMinimumHeight(190);
}

QColor DonutChart::paletteColor(int i)
{
    static const char *c[] = {"#6929C4", "#1192E8", "#005D5D", "#9F1853", "#FA4D56",
                              "#198038", "#002D9C", "#EE538B", "#B28600", "#009D9A"};
    return QColor(c[i % 10]);
}

void DonutChart::setSlices(const QVector<Slice> &slices, const QString &centreTitle, const QString &centreValue)
{
    m_slices = slices;
    m_title = centreTitle;
    m_value = centreValue;
    animateProgress(this, m_progress);
}

void DonutChart::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const ThemeManager &tm = ThemeManager::instance();

    double total = 0;
    for (const Slice &s : m_slices) total += s.value;

    const int d = qMin(height() - 16, int(width() * 0.46));
    const QRectF ring(8, (height() - d) / 2.0, d, d);
    const double pen = d * 0.17;
    const QRectF arc = ring.adjusted(pen / 2, pen / 2, -pen / 2, -pen / 2);

    if (total <= 0) {
        p.setPen(QPen(tm.color("border"), pen));
        p.drawEllipse(arc);
    } else {
        double start = 90.0;                         // 12 o'clock
        for (const Slice &s : m_slices) {
            const double span = -360.0 * (s.value / total) * m_progress;
            QPen pn(s.color, pen, Qt::SolidLine, Qt::FlatCap);
            p.setPen(pn);
            const double gap = (m_slices.size() > 1 && span < -3) ? 1.2 : 0.0;
            p.drawArc(arc, int((start) * 16), int((span + gap) * 16));
            start += span;
        }
    }

    // centre text
    p.setPen(tm.color("text"));
    QFont big = font();
    big.setPointSizeF(font().pointSizeF() + 6);
    big.setWeight(QFont::DemiBold);
    p.setFont(big);
    p.drawText(ring.adjusted(0, -8, 0, -8), Qt::AlignCenter, m_value);
    QFont sm = font();
    sm.setPointSizeF(qMax(7.0, font().pointSizeF() - 1.5));
    p.setFont(sm);
    p.setPen(tm.color("text2"));
    p.drawText(ring.adjusted(0, 24, 0, 24), Qt::AlignCenter, m_title);

    // legend
    const double lx = ring.right() + 22;
    const int rows = qMin(m_slices.size(), 8);
    const double rowH = qMin(26.0, (height() - 8.0) / qMax(1, rows));
    double y = (height() - rowH * rows) / 2.0;
    QFontMetrics fm(font());
    for (int i = 0; i < rows; ++i) {
        const Slice &s = m_slices[i];
        p.setPen(Qt::NoPen);
        p.setBrush(s.color);
        p.drawRoundedRect(QRectF(lx, y + rowH / 2 - 5, 10, 10), 2, 2);

        const QString pct = total > 0 ? QString::number(100.0 * s.value / total, 'f', 0) + "%" : "-";
        const double rightW = 44;
        p.setFont(font());
        p.setPen(tm.color("text"));
        const QString txt = fm.elidedText(s.label, Qt::ElideRight, int(width() - lx - 22 - rightW));
        p.drawText(QRectF(lx + 18, y, width() - lx - 22 - rightW, rowH), Qt::AlignVCenter | Qt::AlignLeft, txt);
        p.setPen(tm.color("text2"));
        p.drawText(QRectF(width() - rightW - 6, y, rightW, rowH), Qt::AlignVCenter | Qt::AlignRight, pct);
        y += rowH;
    }
}

// ===========================================================================
// SegmentBar
// ===========================================================================
SegmentBar::SegmentBar(QWidget *parent) : QWidget(parent)
{
    setMinimumHeight(54);
}

void SegmentBar::setSegments(const QVector<DonutChart::Slice> &segments)
{
    m_segments = segments;
    animateProgress(this, m_progress);
}

void SegmentBar::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const ThemeManager &tm = ThemeManager::instance();

    double total = 0;
    for (const auto &s : m_segments) total += s.value;

    const QRectF bar(0, 4, width(), 14);
    QPainterPath clip;
    clip.addRoundedRect(bar, 7, 7);
    p.setClipPath(clip);
    p.fillRect(bar, tm.color("border"));
    if (total > 0) {
        double x = 0;
        for (const auto &s : m_segments) {
            const double w = bar.width() * (s.value / total) * m_progress;
            p.fillRect(QRectF(x, bar.top(), w, bar.height()), s.color);
            x += w;
        }
    }
    p.setClipping(false);

    // legend under the bar
    QFont sm = font();
    sm.setPointSizeF(qMax(7.5, font().pointSizeF() - 1));
    p.setFont(sm);
    QFontMetrics fm(sm);
    double x = 0;
    for (const auto &s : m_segments) {
        p.setPen(Qt::NoPen);
        p.setBrush(s.color);
        p.drawEllipse(QRectF(x, 30, 9, 9));
        const QString t = QString("%1  %2").arg(s.label).arg(qRound(s.value));
        p.setPen(tm.color("text2"));
        p.drawText(QPointF(x + 14, 39), t);
        x += 14 + fm.horizontalAdvance(t) + 20;
    }
}
