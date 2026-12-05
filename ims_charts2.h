#ifndef IMS_CHARTS2_H
#define IMS_CHARTS2_H

#include <QWidget>
#include <QVector>
#include <QStringList>
#include <QDate>
#include <QMap>

/* Advanced, theme-aware analytics widgets (all painted with QPainter, no extra modules). */

// Tiny trend line for KPI tiles.
class Sparkline : public QWidget
{
public:
    explicit Sparkline(QWidget *parent = nullptr);
    void setData(const QVector<double> &values);
protected:
    void paintEvent(QPaintEvent *) override;
private:
    QVector<double> m_values;
    double m_progress = 1.0;
};

// 240-degree gauge with colour thresholds (red / amber / green).
class GaugeChart : public QWidget
{
public:
    explicit GaugeChart(QWidget *parent = nullptr);
    void setValue(double percent, const QString &title);
protected:
    void paintEvent(QPaintEvent *) override;
private:
    double m_value = 0;
    QString m_title;
    double m_progress = 1.0;
};

// GitHub-style calendar of daily values.
class CalendarHeatmap : public QWidget
{
public:
    explicit CalendarHeatmap(QWidget *parent = nullptr);
    void setData(const QMap<QDate, double> &values, int weeks);
protected:
    void paintEvent(QPaintEvent *) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void leaveEvent(QEvent *) override;
private:
    QRectF cellRect(int week, int day) const;
    QMap<QDate, double> m_values;
    int m_weeks = 20;
    QDate m_start;
    double m_max = 0;
    double m_progress = 1.0;
};

// 7 weekdays x 24 hours intensity grid.
class HourHeatmap : public QWidget
{
public:
    explicit HourHeatmap(QWidget *parent = nullptr);
    void setGrid(const QVector<QVector<double>> &grid);   // [7 rows Mon..Sun][24 hours]
protected:
    void paintEvent(QPaintEvent *) override;
    void mouseMoveEvent(QMouseEvent *e) override;
private:
    QVector<QVector<double>> m_grid;
    double m_max = 0;
    double m_progress = 1.0;
};

// ABC / Pareto: bars + cumulative share line with the 80% mark.
class ParetoChart : public QWidget
{
public:
    explicit ParetoChart(QWidget *parent = nullptr);
    void setData(const QStringList &names, const QVector<double> &values, double grandTotal);
protected:
    void paintEvent(QPaintEvent *) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void leaveEvent(QEvent *) override;
private:
    QStringList m_names;
    QVector<double> m_values;
    double m_total = 1;
    int m_hover = -1;
    double m_progress = 1.0;
};

// Stacked columns (e.g. weekly revenue by category).
class StackedBars : public QWidget
{
public:
    explicit StackedBars(QWidget *parent = nullptr);
    void setData(const QStringList &xLabels, const QStringList &series, const QVector<QVector<double>> &values);
protected:
    void paintEvent(QPaintEvent *) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void leaveEvent(QEvent *) override;
private:
    QStringList m_x, m_series;
    QVector<QVector<double>> m_values;      // [series][x]
    int m_hover = -1;
    double m_progress = 1.0;
};

// History plus a dashed linear-trend projection.
class ForecastChart : public QWidget
{
public:
    explicit ForecastChart(QWidget *parent = nullptr);
    void setData(const QVector<double> &history, const QVector<double> &projection,
                 const QStringList &labels, const QStringList &tips);
protected:
    void paintEvent(QPaintEvent *) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void leaveEvent(QEvent *) override;
private:
    QVector<double> m_hist, m_proj;
    QStringList m_labels, m_tips;
    int m_hover = -1;
    double m_progress = 1.0;
};

#endif // IMS_CHARTS2_H
