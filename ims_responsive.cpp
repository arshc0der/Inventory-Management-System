#include "ims_responsive.h"

#include <QBoxLayout>
#include <QGridLayout>
#include <QResizeEvent>
#include <QPair>
#include <QSizePolicy>
#include <QtGlobal>

// ===========================================================================
// FlowLayout (adapted from the Qt "Flow Layout" example)
// ===========================================================================
FlowLayout::FlowLayout(QWidget *parent, int margin, int hSpacing, int vSpacing)
    : QLayout(parent), m_h(hSpacing), m_v(vSpacing)
{
    setContentsMargins(margin, margin, margin, margin);
}

FlowLayout::~FlowLayout()
{
    QLayoutItem *item;
    while ((item = takeAt(0)))
        delete item;
}

void FlowLayout::addItem(QLayoutItem *item) { m_items.append(item); }
int FlowLayout::count() const { return m_items.size(); }

QLayoutItem *FlowLayout::itemAt(int index) const
{
    return (index >= 0 && index < m_items.size()) ? m_items.at(index) : nullptr;
}

QLayoutItem *FlowLayout::takeAt(int index)
{
    return (index >= 0 && index < m_items.size()) ? m_items.takeAt(index) : nullptr;
}

Qt::Orientations FlowLayout::expandingDirections() const { return {}; }
bool FlowLayout::hasHeightForWidth() const { return true; }

int FlowLayout::heightForWidth(int width) const
{
    return doLayout(QRect(0, 0, width, 0), true);
}

void FlowLayout::setGeometry(const QRect &rect)
{
    QLayout::setGeometry(rect);
    doLayout(rect, false);
}

QSize FlowLayout::sizeHint() const
{
    // preferred: everything on one line, so a wide header keeps its buttons beside the title
    int w = 0, h = 0;
    for (QLayoutItem *item : m_items) {
        w += item->sizeHint().width() + m_h;
        h = qMax(h, item->sizeHint().height());
    }
    const QMargins m = contentsMargins();
    return QSize(qMax(0, w - m_h) + m.left() + m.right(), h + m.top() + m.bottom());
}

QSize FlowLayout::minimumSize() const
{
    QSize size;
    for (QLayoutItem *item : m_items)
        size = size.expandedTo(item->minimumSize());
    const QMargins m = contentsMargins();
    return size + QSize(m.left() + m.right(), m.top() + m.bottom());
}

int FlowLayout::doLayout(const QRect &rect, bool testOnly) const
{
    const QMargins m = contentsMargins();
    const QRect eff = rect.adjusted(m.left(), m.top(), -m.right(), -m.bottom());
    int x = eff.x();
    int y = eff.y();
    int lineHeight = 0;

    for (QLayoutItem *item : m_items) {
        const QSize sz = item->sizeHint();
        int nextX = x + sz.width() + m_h;
        if (nextX - m_h > eff.right() + 1 && lineHeight > 0) {
            x = eff.x();
            y += lineHeight + m_v;
            nextX = x + sz.width() + m_h;
            lineHeight = 0;
        }
        if (!testOnly)
            item->setGeometry(QRect(QPoint(x, y), sz));
        x = nextX;
        lineHeight = qMax(lineHeight, sz.height());
    }
    return y + lineHeight - rect.y() + m.bottom();
}

// ===========================================================================
// FlowRow
// ===========================================================================
FlowRow::FlowRow(QWidget *parent, int breakWidth, int spacing)
    : QWidget(parent), m_break(breakWidth)
{
    m_layout = new QBoxLayout(QBoxLayout::LeftToRight, this);
    m_layout->setContentsMargins(0, 0, 0, 0);
    m_layout->setSpacing(spacing);
}

void FlowRow::addWidget(QWidget *w, int stretch)
{
    m_items.append(qMakePair(w, stretch));
    m_layout->addWidget(w, m_narrow ? 0 : stretch);
}

void FlowRow::apply()
{
    m_layout->setDirection(m_narrow ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight);
    for (const auto &it : m_items)
        m_layout->setStretchFactor(it.first, m_narrow ? 0 : it.second);
    m_layout->invalidate();
}

void FlowRow::resizeEvent(QResizeEvent *e)
{
    QWidget::resizeEvent(e);
    const bool narrow = e->size().width() < m_break;
    if (narrow != m_narrow) {
        m_narrow = narrow;
        apply();
    }
}

// ===========================================================================
// TileGrid
// ===========================================================================
TileGrid::TileGrid(QWidget *parent, int minTileWidth, int spacing)
    : QWidget(parent), m_minTile(minTileWidth), m_spacing(spacing)
{
    m_grid = new QGridLayout(this);
    m_grid->setContentsMargins(0, 0, 0, 0);
    m_grid->setHorizontalSpacing(spacing);
    m_grid->setVerticalSpacing(spacing);
}

void TileGrid::addWidget(QWidget *w)
{
    m_tiles.append(w);
    reflow(true);
}

void TileGrid::resizeEvent(QResizeEvent *e)
{
    QWidget::resizeEvent(e);
    reflow();
}

void TileGrid::reflow(bool force)
{
    if (m_tiles.isEmpty())
        return;
    const int avail = qMax(width(), 1);
    int cols = (avail + m_spacing) / (m_minTile + m_spacing);
    cols = qBound(1, cols, m_tiles.size());
    if (!force && cols == m_cols)
        return;
    m_cols = cols;

    while (m_grid->count() > 0)
        delete m_grid->takeAt(0);                       // removes the layout items, not the widgets
    for (int i = 0; i < m_tiles.size(); ++i)
        m_grid->addWidget(m_tiles.at(i), i / cols, i % cols);
    for (int c = 0; c < 12; ++c)
        m_grid->setColumnStretch(c, c < cols ? 1 : 0);
    updateGeometry();
}
