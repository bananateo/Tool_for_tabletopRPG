#pragma once

#include <QGraphicsItem>
#include <QHash>
#include <QList>
#include <QString>

#include <memory>

#include "tokentype.hpp"

// One token on the map. It stores only what is specific to this instance
// (position, label) and points to a shared TokenType for everything else.
//
// Stats (HP, AC, ...): the *template* lives in the TokenType (names, default
// values, which ones are current/max pools). This item only keeps what changes
// during play: the current value of each stat, plus an optional per-token
// maximum override (e.g. one goblin with 12 HP while the type says 10).
//
// The item's origin is the centre of the token. The token is a circle whose
// diameter is `type->cells()` grid cells, and it always snaps so that the
// square it occupies lines up with the grid.
class TokenItem : public QGraphicsItem
{
public:
    enum { Type = UserType + 1 };

    // A stat as it currently stands on this token (already resolved against its type).
    struct StatValue
    {
        QString name;
        int current = 0;
        int max = 0;          // only meaningful when hasMax
        bool hasMax = false;
    };

    TokenItem(std::shared_ptr<const TokenType> type, int cellSize, QGraphicsItem *parent = nullptr);

    int type() const override { return Type; }

    const std::shared_ptr<const TokenType> &tokenType() const { return m_type; }

    const QString &label() const { return m_label; }
    void setLabel(const QString &label);

    int cellSize() const { return m_cellSize; }
    void setCellSize(int cellSize);

    // ---- stats ---------------------------------------------------------
    QList<StatValue> stats() const;                 // in the type's order
    bool hasStats() const { return !m_type->stats().isEmpty(); }
    bool hasPrimaryPool() const { return m_type->primaryPoolIndex() >= 0; }

    // Set a stat's current value (clamped: 0..max for pools). False if unknown.
    bool setStatCurrent(const QString &name, int current);
    // Override the maximum of a pool for this token only. Setting it back to
    // the type's value makes the token follow the type again.
    bool setStatMax(const QString &name, int max);

    // Hit the first pool (usually HP): positive = damage, negative = healing.
    // Returns false if the type has no pool.
    bool applyDamage(int amount);

    // Call after the shared TokenType was edited (size, colour, image...).
    void refresh();

    QRectF boundingRect() const override;
    QPainterPath shape() const override;
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget = nullptr) override;

protected:
    QVariant itemChange(GraphicsItemChange change, const QVariant &value) override;

private:
    qreal extent() const;               // side of the square the token occupies
    QRectF discRect() const;            // the visible circle (slightly inside the cells)
    QRectF labelRect() const;
    QString shownLabel() const;
    QPointF snapped(const QPointF &center) const;

    struct StatState
    {
        int current = 0;
        int maxOverride = -1;   // -1 = use the type's value
    };

    void initStats();           // fresh token: every stat at its default
    void syncStats();           // type was edited: add/remove/clamp
    int resolvedMax(const StatDef &def, const StatState &state) const;
    int clampCurrent(const StatDef &def, const StatState &state, int value) const;
    void paintStatus(QPainter *painter, const QRectF &disc) const;
    void updateToolTip();

    std::shared_ptr<const TokenType> m_type;
    QString m_label;
    int m_cellSize;
    QHash<QString, StatState> m_stats;   // keyed by stat name
};