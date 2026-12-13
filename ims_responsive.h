#ifndef IMS_RESPONSIVE_H
#define IMS_RESPONSIVE_H

#include <QLayout>
#include <QList>
#include <QPair>
#include <QRect>
#include <QSize>
#include <QWidget>

class QBoxLayout;
class QGridLayout;

/*
 * Small building blocks that let pages adapt to any window size, so nothing needs a horizontal scroll bar.
 *
 *   FlowLayout  - lays widgets out left to right and wraps to a new line when there is no room
 *                 (button rows, filter chips, toolbars)
 *   FlowRow     - a row of cards that sits side by side on wide windows and stacks vertically on narrow ones
 *   TileGrid    - a grid of tiles whose number of columns follows the available width
 */

class FlowLayout : public QLayout
{
public:
    explicit FlowLayout(QWidget *parent = nullptr, int margin = 0, int hSpacing = 8, int vSpacing = 8);
    ~FlowLayout() override;

    void addItem(QLayoutItem *item) override;
    int count() const override;
    QLayoutItem *itemAt(int index) const override;
    QLayoutItem *takeAt(int index) override;
    Qt::Orientations expandingDirections() const override;
    bool hasHeightForWidth() const override;
    int heightForWidth(int width) const override;
    void setGeometry(const QRect &rect) override;
    QSize sizeHint() const override;
    QSize minimumSize() const override;

private:
    int doLayout(const QRect &rect, bool testOnly) const;

    QList<QLayoutItem *> m_items;
    int m_h;
    int m_v;
};

class FlowRow : public QWidget
{
public:
    explicit FlowRow(QWidget *parent = nullptr, int breakWidth = 900, int spacing = 14);
    void addWidget(QWidget *w, int stretch = 0);
    void setBreakWidth(int w) { m_break = w; }

protected:
    void resizeEvent(QResizeEvent *e) override;

private:
    void apply();

    QBoxLayout *m_layout;
    QList<QPair<QWidget *, int>> m_items;
    int m_break;
    bool m_narrow = false;
};

class TileGrid : public QWidget
{
public:
    explicit TileGrid(QWidget *parent = nullptr, int minTileWidth = 200, int spacing = 12);
    void addWidget(QWidget *w);

protected:
    void resizeEvent(QResizeEvent *e) override;

private:
    void reflow(bool force = false);

    QGridLayout *m_grid;
    QList<QWidget *> m_tiles;
    int m_minTile;
    int m_cols = 0;
    int m_spacing;
};

#endif // IMS_RESPONSIVE_H
