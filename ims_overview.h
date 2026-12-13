#ifndef IMS_OVERVIEW_H
#define IMS_OVERVIEW_H

#include <QWidget>

class QLabel;
class QFrame;
class QVBoxLayout;
class LineAreaChart;
class DonutChart;
class SegmentBar;

/*
 * OverviewPage - executive analytics dashboard:
 *   KPI cards with period-over-period change, 30-day revenue trend,
 *   sales by category, order pipeline, stock health, top products,
 *   top customers, stock alerts, recent activity and quick actions.
 */
class OverviewPage : public QWidget
{
    Q_OBJECT
public:
    explicit OverviewPage(QWidget *parent = nullptr);

public slots:
    void refresh();

signals:
    // keys: add_product, add_sale, add_order, adjust_stock, inventory, datacenter, appearance,
    //       recovery_key, recovery_questions, backup_now
    void actionRequested(const QString &key);

private:
    QFrame *m_secCard = nullptr;              // "Needs your attention" card (recovery / backup)
    QVBoxLayout *m_secList = nullptr;
    QFrame *m_onboard = nullptr;
    QVBoxLayout *m_onboardList = nullptr;
    QLabel *m_subtitle = nullptr;
    QLabel *m_revenue = nullptr, *m_revenueHint = nullptr;
    QLabel *m_sales = nullptr, *m_salesHint = nullptr;
    QLabel *m_pending = nullptr;
    QLabel *m_attention = nullptr;
    QLabel *m_promos = nullptr;
    QLabel *m_stockValue = nullptr;
    QLabel *m_trendTotal = nullptr;
    LineAreaChart *m_trend = nullptr;
    DonutChart *m_category = nullptr;
    DonutChart *m_orders = nullptr;
    SegmentBar *m_health = nullptr;
    QVBoxLayout *m_topList = nullptr;
    QVBoxLayout *m_customerList = nullptr;
    QVBoxLayout *m_alertList = nullptr;
    QVBoxLayout *m_activityList = nullptr;
};

#endif // IMS_OVERVIEW_H
