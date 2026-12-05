#ifndef IMS_MODULEPAGE_H
#define IMS_MODULEPAGE_H

#include <QWidget>
#include <QList>
#include <QString>

class QLabel;
class QVBoxLayout;
class LineAreaChart;
class DonutChart;
class DataGrid;

// Compact KPI tile. SQL returns one value.
struct ModuleTile {
    QString label;
    QString sql;
    char format = 'n';      // 'n' number, 'm' money, 'p' percent
    QString hint;           // small text under the value (optional)
};

// One chart card. Line: rows of (YYYY-MM-DD, value). Donut / Bars: rows of (label, value).
struct ModuleChart {
    enum Kind { Line, Donut, Bars };
    Kind kind = Bars;
    QString title;
    QString subtitle;
    QString sql;
    int days = 30;          // Line only
    char format = 'n';      // how values are shown
    int stretch = 1;
};

struct ModuleAction {
    QString text;
    QString key;            // emitted through actionRequested
    QString role;           // "primary", "danger" or empty
};

struct ModuleSpec {
    QString id;
    QString title;
    QString subtitle;
    QList<ModuleAction> actions;
    QList<ModuleTile> tiles;
    QList<ModuleChart> charts;
    QString gridId;         // id of the DataGrid shown as the records table
};

// Definitions for products, sales, orders, employees, promotions, adjustments, activity.
ModuleSpec moduleSpec(const QString &id);

/*
 * ModulePage - one consistent layout for every module:
 *   title + action buttons, compact KPI tiles, charts, and a searchable records table.
 */
class ModulePage : public QWidget
{
    Q_OBJECT
public:
    explicit ModulePage(const ModuleSpec &spec, QWidget *parent = nullptr);

public slots:
    void refresh();

signals:
    void actionRequested(const QString &key);

private:
    struct ChartRef {
        ModuleChart spec;
        LineAreaChart *line = nullptr;
        DonutChart *donut = nullptr;
        QVBoxLayout *list = nullptr;
    };

    ModuleSpec m_spec;
    QList<QLabel *> m_tileValues;
    QList<ChartRef> m_charts;
    DataGrid *m_grid = nullptr;
};

#endif // IMS_MODULEPAGE_H
