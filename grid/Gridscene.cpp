#include "gridscene.hpp"
#include "backgrounditem.hpp"

#include <QGraphicsItem>
#include <QGraphicsSceneContextMenuEvent>
#include <QMenu>
#include <QPainter>
#include <QPen>
#include <QPixmap>
#include <QStyleOptionGraphicsItem>
#include <QVector>
#include <QLineF>
#include <cmath>


constexpr qreal BackgroundZ = -1000;
constexpr qreal GridLinesZ  = -500;


class GridLinesItem : public QGraphicsItem
{
public:
    explicit GridLinesItem(GridScene *scene) : m_scene(scene)
    {
        setZValue(GridLinesZ);
        setFlag(QGraphicsItem::ItemUsesExtendedStyleOption, true);
        setAcceptedMouseButtons(Qt::NoButton);
    }

    QRectF boundingRect() const override { return m_scene->sceneRect(); }

    QPainterPath shape() const override { return QPainterPath(); }

    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *) override
    {
        const QRectF rect = option->exposedRect;
        const int gs = m_scene->gridSize();

        const qreal left = std::floor(rect.left() / gs) * gs;
        const qreal top  = std::floor(rect.top()  / gs) * gs;

        QVector<QLineF> lines;
        for (qreal x = left; x < rect.right(); x += gs)
            lines.append(QLineF(x, rect.top(), x, rect.bottom()));
        for (qreal y = top; y < rect.bottom(); y += gs)
            lines.append(QLineF(rect.left(), y, rect.right(), y));

        painter->setPen(QPen(QColor(55, 55, 55), 0));
        painter->drawLines(lines);
    }

private:
    GridScene *m_scene;
};

GridScene::GridScene(QObject *parent)
    : QGraphicsScene(parent),
      m_topZ(BackgroundZ),
      m_bottomZ(BackgroundZ)
{
    setSceneRect(-100000, -100000, 200000, 200000);
    addItem(new GridLinesItem(this));
}

void GridScene::setGridSize(int size)
{
    if (size < 1 || size == m_gridSize)
        return;
    m_gridSize = size;
    update();
}

void GridScene::bringToFront(BackgroundItem *item)
{
    if (item)
        item->setZValue(++m_topZ);
}

void GridScene::sendToBack(BackgroundItem *item)
{
    if (item)
        item->setZValue(--m_bottomZ);
}

bool GridScene::setBackgroundImage(const QString &filePath)
{
    QPixmap pixmap(filePath);
    if (pixmap.isNull())
        return false;

    auto *item = new BackgroundItem(pixmap);
    item->setZValue(++m_topZ); 

    const qreal maxSide = 1500;
    const qreal biggest = qMax(pixmap.width(), pixmap.height());
    if (biggest > maxSide)
        item->setScale(maxSide / biggest);

    const qreal offset = 40.0 * (m_backgroundCount % 10);
    item->setPos(-pixmap.width() / 2.0 + offset, -pixmap.height() / 2.0 + offset);
    ++m_backgroundCount;

    addItem(item);
    clearSelection();
    item->setSelected(true);
    return true;
}

void GridScene::contextMenuEvent(QGraphicsSceneContextMenuEvent *event)
{
    BackgroundItem *item = nullptr;
    const QList<QGraphicsItem *> hit = items(event->scenePos());
    for (QGraphicsItem *g : hit) 
    {
        if ((item = dynamic_cast<BackgroundItem *>(g)))
            break;
    }

    if (!item) 
    {
        QGraphicsScene::contextMenuEvent(event);
        return;
    }

    clearSelection();
    item->setSelected(true);

    QMenu menu;
    QAction *front = menu.addAction(tr("Bring to front"));
    QAction *back  = menu.addAction(tr("Send to back"));

    QAction *chosen = menu.exec(event->screenPos());
    if (chosen == front)
        bringToFront(item);
    else if (chosen == back)
        sendToBack(item);

    event->accept();
}

void GridScene::drawBackground(QPainter *painter, const QRectF &rect)
{
    painter->fillRect(rect, QColor(30, 30, 30));
}