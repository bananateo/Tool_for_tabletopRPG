#pragma once

#include <QGraphicsScene>

#include <memory>

class BackgroundItem;
class TokenItem;
class TokenType;
class QWidget;

class GridScene : public QGraphicsScene
{
    Q_OBJECT

public:
    explicit GridScene(QObject *parent = nullptr);

    int gridSize() const { return m_gridSize; }

    void bringToFront(BackgroundItem *item);
    void sendToBack(BackgroundItem *item);

    bool setBackgroundImage(const QString &filePath);

    TokenItem *addToken(std::shared_ptr<const TokenType> type, const QPointF &scenePos,
                        bool avoidOverlap = false);

public slots:
    void refreshTokensOfType(const QString &typeId);

private:
    void keyPressEvent(QKeyEvent *event) override;
    void editStats(TokenItem *token, QWidget *parent);
    void hitToken(TokenItem *token, QWidget *parent, bool heal);
    void showTokenMenu(TokenItem *token, QGraphicsSceneContextMenuEvent *event);
    void showBackgroundMenu(BackgroundItem *item, QGraphicsSceneContextMenuEvent *event);
    bool isTokenAt(const QPointF &center, const TokenItem *except) const;

    void drawBackground(QPainter *painter, const QRectF &rect) override;
    void contextMenuEvent(QGraphicsSceneContextMenuEvent *event) override;
    void mouseDoubleClickEvent(QGraphicsSceneMouseEvent *event) override;

    int m_gridSize = 50;
    int m_backgroundCount = 0;   
    qreal m_topZ;                
    qreal m_bottomZ;            
};