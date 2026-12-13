#ifndef IMS_DATACENTER_H
#define IMS_DATACENTER_H

#include <QWidget>
#include <QMap>
#include <QString>
#include "ims_datagrid.h"

class QListWidget;
class QListWidgetItem;
class QStackedWidget;
class DataGrid;

// All data set definitions (used by the Data Center and by the module pages).
QList<GridSpec> allGridSpecs();
GridSpec gridSpecById(const QString &id);

/*
 * DataCenter - the "advanced view" hub. A list of data sets on the left
 * (Sales, Orders, Order lines, Suppliers, Customers, Employees, Promotions,
 * Stock adjustments, Notifications, Audit log) and a DataGrid on the right.
 * Data sets are hidden behind the same advance_view_* permissions as before.
 */
class DataCenter : public QWidget
{
    Q_OBJECT
public:
    explicit DataCenter(QWidget *parent = nullptr);

public slots:
    void showDataset(const QString &id, const QString &search = QString());   // e.g. "orders"
    void refreshCurrent();

protected:
    void resizeEvent(QResizeEvent *e) override;

private:
    void select(int row);
    QWidget *m_side = nullptr;

    QListWidget *m_list = nullptr;
    QStackedWidget *m_stack = nullptr;
    QMap<QString, int> m_pageOfId;         // id -> stack index (lazy)
};

#endif // IMS_DATACENTER_H
