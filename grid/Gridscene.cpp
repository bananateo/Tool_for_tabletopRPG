#include "gridscene.hpp"
#include "backgrounditem.hpp"
#include "tokens/tokenitem.hpp"
#include "tokens/tokentype.hpp"
#include "ui/tokenstatsdialog.hpp"

#include <QGraphicsItem>
#include <QGraphicsSceneContextMenuEvent>
#include <QGraphicsSceneMouseEvent>
#include <QInputDialog>
#include <QKeyEvent>
#include <QLineEdit>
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
constexpr qreal TokenZ      = 100; 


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
    // items() is ordered top-most first, so whatever is visible wins.
    const QList<QGraphicsItem *> hit = items(event->scenePos());
    for (QGraphicsItem *g : hit)
    {
        if (g->type() == TokenItem::Type)
        {
            showTokenMenu(static_cast<TokenItem *>(g), event);
            return;
        }
        if (auto *bg = dynamic_cast<BackgroundItem *>(g))
        {
            showBackgroundMenu(bg, event);
            return;
        }
    }

    QGraphicsScene::contextMenuEvent(event);
}

void GridScene::showBackgroundMenu(BackgroundItem *item, QGraphicsSceneContextMenuEvent *event)
{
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

void GridScene::showTokenMenu(TokenItem *token, QGraphicsSceneContextMenuEvent *event)
{
    if (!token->isSelected())
    {
        clearSelection();
        token->setSelected(true);
    }

    QMenu menu;
    QAction *stats  = nullptr;
    QAction *damage = nullptr;
    QAction *heal   = nullptr;
    if (token->hasStats())
        stats = menu.addAction(tr("Stats..."));
    if (token->hasPrimaryPool())
    {
        damage = menu.addAction(tr("Damage..."));
        heal   = menu.addAction(tr("Heal..."));
    }
    if (!menu.isEmpty())
        menu.addSeparator();

    QAction *rename    = menu.addAction(tr("Set label..."));
    QAction *duplicate = menu.addAction(tr("Duplicate"));
    menu.addSeparator();
    QAction *remove    = menu.addAction(tr("Remove token"));

    QAction *chosen = menu.exec(event->screenPos());
    if (chosen && chosen == stats)
        editStats(token, event->widget());
    else if (chosen && chosen == damage)
        hitToken(token, event->widget(), /*heal=*/false);
    else if (chosen && chosen == heal)
        hitToken(token, event->widget(), /*heal=*/true);
    else if (chosen == rename)
    {
        bool ok = false;
        const QString text = QInputDialog::getText(event->widget(), tr("Token label"), tr("Label:"),
                                                   QLineEdit::Normal, token->label(), &ok);
        if (ok)
            token->setLabel(text.trimmed());
    }
    else if (chosen == duplicate)
    {
        TokenItem *copy = addToken(token->tokenType(), token->pos(), /*avoidOverlap=*/true);
        if (copy)
            copy->setLabel(token->label());
    }
    else if (chosen == remove)
    {
        removeItem(token);
        delete token;
    }

    event->accept();
}

void GridScene::editStats(TokenItem *token, QWidget *parent)
{
    if (!token || !token->hasStats())
        return;

    TokenStatsDialog dialog(token, parent);
    if (dialog.exec() == QDialog::Accepted)
        dialog.applyToToken();
}

void GridScene::hitToken(TokenItem *token, QWidget *parent, bool heal)
{
    const QList<TokenItem::StatValue> all = token->stats();
    const int idx = token->tokenType()->primaryPoolIndex();
    if (idx < 0)
        return;

    const TokenItem::StatValue &pool = all.at(idx);
    bool ok = false;
    const int amount = QInputDialog::getInt(
        parent, heal ? tr("Heal") : tr("Damage"),
        tr("%1 now %2 / %3. %4 by:").arg(pool.name).arg(pool.current).arg(pool.max)
            .arg(heal ? tr("Heal") : tr("Damage")),
        1, 1, TokenType::kStatMax, 1, &ok);
    if (ok)
        token->applyDamage(heal ? -amount : amount);
}

void GridScene::mouseDoubleClickEvent(QGraphicsSceneMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)
    {
        for (QGraphicsItem *g : items(event->scenePos()))
        {
            if (g->type() == TokenItem::Type)
            {
                editStats(static_cast<TokenItem *>(g), event->widget());
                event->accept();
                return;
            }
            if (dynamic_cast<BackgroundItem *>(g))
                break;   // a map image is on top here, leave it alone
        }
    }
    QGraphicsScene::mouseDoubleClickEvent(event);
}

bool GridScene::isTokenAt(const QPointF &center, const TokenItem *except) const
{
    for (QGraphicsItem *g : items())
    {
        if (g == except || g->type() != TokenItem::Type)
            continue;
        if (QLineF(g->pos(), center).length() < 1.0)
            return true;
    }
    return false;
}

TokenItem *GridScene::addToken(std::shared_ptr<const TokenType> type, const QPointF &scenePos,
                               bool avoidOverlap)
{
    if (!type)
        return nullptr;

    auto *token = new TokenItem(std::move(type), m_gridSize);
    token->setZValue(TokenZ);
    addItem(token);
    token->setPos(scenePos);   

    if (avoidOverlap)
    {
        for (int i = 0; i < 64 && isTokenAt(token->pos(), token); ++i)
            token->setPos(token->pos() + QPointF(m_gridSize, m_gridSize));
    }

    clearSelection();
    token->setSelected(true);
    return token;
}

void GridScene::refreshTokensOfType(const QString &typeId)
{
    for (QGraphicsItem *g : items())
    {
        if (g->type() != TokenItem::Type)
            continue;
        auto *token = static_cast<TokenItem *>(g);
        if (token->tokenType()->id() == typeId)
            token->refresh();
    }
}

void GridScene::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Delete || event->key() == Qt::Key_Backspace)
    {
        const QList<QGraphicsItem *> selected = selectedItems();
        bool removedAny = false;
        for (QGraphicsItem *g : selected)
        {
            if (g->type() != TokenItem::Type)
                continue;
            removeItem(g);
            delete g;
            removedAny = true;
        }
        if (removedAny)
        {
            event->accept();
            return;
        }
    }
    QGraphicsScene::keyPressEvent(event);
}

void GridScene::drawBackground(QPainter *painter, const QRectF &rect)
{
    painter->fillRect(rect, QColor(30, 30, 30));
}