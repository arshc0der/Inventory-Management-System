#ifndef IMS_CHARTS_H
#define IMS_CHARTS_H

#include <QWidget>
#include <QVector>
#include <QStringList>
#include <QColor>
#include <QString>

/*
 * Small, dependency-free, theme-aware chart widgets used by the Overview page.
 * They follow ThemeManager colours (including the accent colour) and animate in.
 */

// Smooth area/line chart with y-axis grid, hover guide and tooltips.
class LineAreaChart : public QWidget
{
public:
    explicit LineAreaChart(QWidget *parent = nullptr);
    void setData(const QVector<double> &values, const QStringList &xLabels, const QStringList &tips);

protected:
    void paintEvent(QPaintEvent *) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void leaveEvent(QEvent *) override;

private:
    QVector<double> m_values;
    QStringList m_labels, m_tips;
    double m_progress = 1.0;
    int m_hover = -1;
};

// Donut with centre total and a legend on the right.
class DonutChart : public QWidget
{
public:
    struct Slice {
        QString label;
        double value = 0;
        QColor color;
    };

    explicit DonutChart(QWidget *parent = nullptr);
    void setSlices(const QVector<Slice> &slices, const QString &centreTitle, const QString &centreValue);

    // Carbon categorical palette
    static QColor paletteColor(int i);

protected:
    void paintEvent(QPaintEvent *) override;

private:
    QVector<Slice> m_slices;
    QString m_title, m_value;
    double m_progress = 1.0;
};

// Horizontal segmented bar (e.g. in stock / low / out of stock).
class SegmentBar : public QWidget
{
public:
    explicit SegmentBar(QWidget *parent = nullptr);
    void setSegments(const QVector<DonutChart::Slice> &segments);

protected:
    void paintEvent(QPaintEvent *) override;

private:
    QVector<DonutChart::Slice> m_segments;
    double m_progress = 1.0;
};

#endif // IMS_CHARTS_H
