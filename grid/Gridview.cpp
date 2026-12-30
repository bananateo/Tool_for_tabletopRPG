#include "gridview.hpp"
#include <QDragEnterEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QMimeData>
#include <QWheelEvent>
#include "tokens/tokentype.hpp"
#include <QtGlobal>

GridView::GridView(QGraphicsScene *scene, QWidget *parent)
    : QGraphicsView(scene, parent)
{
    setRenderHint(QPainter::Antialiasing);
    setDragMode(QGraphicsView::ScrollHandDrag);
    setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
    setResizeAnchor(QGraphicsView::AnchorViewCenter);
    setAcceptDrops(true);
}

void GridView::applyZoom(qreal factor)
{
    const qreal newZoom = qBound(kMinZoom, m_zoom * factor, kMaxZoom);
    factor = newZoom / m_zoom;
    if (qFuzzyCompare(factor, 1.0)) return;
    m_zoom = newZoom;
    scale(factor, factor);
}

void GridView::wheelEvent(QWheelEvent *event)
{
    const int dy = event->angleDelta().y();
    if (dy == 0) { event->ignore(); return; }
    applyZoom(dy > 0 ? kStep : 1.0 / kStep);
    event->accept();
}

void GridView::zoomIn()  { applyZoom(kStep); }
void GridView::zoomOut() { applyZoom(1.0 / kStep); }
void GridView::resetZoom()
{
    resetTransform();
    m_zoom = 1.0;
}
void GridView::dragEnterEvent(QDragEnterEvent *event)
{
    if (event->mimeData()->hasFormat(kTokenMimeType))
        event->acceptProposedAction();
    else
        QGraphicsView::dragEnterEvent(event);
}

void GridView::dragMoveEvent(QDragMoveEvent *event)
{
    if (event->mimeData()->hasFormat(kTokenMimeType))
        event->acceptProposedAction();
    else
        QGraphicsView::dragMoveEvent(event);
}

void GridView::dropEvent(QDropEvent *event)
{
    if (!event->mimeData()->hasFormat(kTokenMimeType))
    {
        QGraphicsView::dropEvent(event);
        return;
    }

    const QString typeId = QString::fromUtf8(event->mimeData()->data(kTokenMimeType));
    emit tokenTypeDropped(typeId, mapToScene(event->position().toPoint()));
    event->setDropAction(Qt::CopyAction);
    event->accept();
}