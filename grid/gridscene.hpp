#pragma once

#include <QGraphicsScene>

class BackgroundItem;

class GridScene : public QGraphicsScene
{
    Q_OBJECT

public:
    explicit GridScene(QObject *parent = nullptr);

    int gridSize() const { return m_gridSize; }
    void setGridSize(int size);

    void bringToFront(BackgroundItem *item);
    void sendToBack(BackgroundItem *item);

    bool setBackgroundImage(const QString &filePath);

private:
    void drawBackground(QPainter *painter, const QRectF &rect) override;
    void contextMenuEvent(QGraphicsSceneContextMenuEvent *event) override;

    int m_gridSize = 50;
    int m_backgroundCount = 0;   
    qreal m_topZ;                
    qreal m_bottomZ;            
};