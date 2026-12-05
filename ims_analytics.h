#ifndef IMS_ANALYTICS_H
#define IMS_ANALYTICS_H

#include <QWidget>
#include <QList>

class QLabel;
class QComboBox;
class QVBoxLayout;
class Sparkline;
class GaugeChart;
class CalendarHeatmap;
class HourHeatmap;
class ParetoChart;
class StackedBars;
class ForecastChart;
class LineAreaChart;
class DonutChart;

/*
 * AnalyticsPage - the main "Dashboard": period selector, KPI tiles with sparklines,
 * revenue forecast, health gauges, sales calendar, ABC (Pareto) analysis,
 * weekly category mix, weekday x hour heatmap and more.
 */
class AnalyticsPage : public QWidget
{
    Q_OBJECT
public:
    explicit AnalyticsPage(QWidget *parent = nullptr);

public slots:
    void refresh();

private:
    int days() const;

    QComboBox *m_period = nullptr;
    struct Tile { QLabel *value = nullptr; QLabel *delta = nullptr; Sparkline *spark = nullptr; };
    QList<Tile> m_tiles;
    ForecastChart *m_forecast = nullptr;
    QLabel *m_forecastNote = nullptr;
    GaugeChart *m_gStock = nullptr, *m_gOrders = nullptr, *m_gRetention = nullptr;
    CalendarHeatmap *m_calendar = nullptr;
    ParetoChart *m_pareto = nullptr;
    StackedBars *m_stacked = nullptr;
    HourHeatmap *m_hours = nullptr;
    LineAreaChart *m_orderTrend = nullptr;
    QVBoxLayout *m_lowList = nullptr;
    QVBoxLayout *m_weekdayList = nullptr;
    DonutChart *m_customers = nullptr;
};

#endif // IMS_ANALYTICS_H
