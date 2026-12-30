#include "tokenitem.hpp"

#include <QApplication>
#include <QFont>
#include <QFontMetricsF>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QStringList>
#include <cmath>

namespace
{
constexpr qreal kLabelPixelSize = 12.0;
constexpr qreal kLabelMaxWidth  = 160.0;
constexpr qreal kSelectionPad   = 6.0;

QFont labelFont()
{
    QFont f = QApplication::font();
    f.setPixelSize(int(kLabelPixelSize));
    return f;
}
}

TokenItem::TokenItem(std::shared_ptr<const TokenType> type, int cellSize, QGraphicsItem *parent)
    : QGraphicsItem(parent), m_type(std::move(type)), m_cellSize(qMax(1, cellSize))
{
    setFlag(QGraphicsItem::ItemIsSelectable, true);
    setFlag(QGraphicsItem::ItemIsMovable, true);
    setFlag(QGraphicsItem::ItemSendsGeometryChanges, true);
    setCursor(Qt::SizeAllCursor);

    initStats();
    updateToolTip();
}

qreal TokenItem::extent() const//колко голям е token-a
{
    return m_type->cells() * qreal(m_cellSize);
}

QRectF TokenItem::discRect() const
{
    // A small gap so neighbouring tokens do not touch and the circle stays
    // inside its cell(s).
    const qreal gap = m_cellSize * 0.04;
    const qreal d = extent() - 2 * gap;
    return QRectF(-d / 2.0, -d / 2.0, d, d);
}

QString TokenItem::shownLabel() const//името на token-а, което ще се появи под него на картата
{
    return QFontMetricsF(labelFont()).elidedText(m_label, Qt::ElideRight, kLabelMaxWidth);
}

QRectF TokenItem::labelRect() const//мястото на името
{
    if (m_label.isEmpty())
        return QRectF();

    const QFontMetricsF fm(labelFont());
    const qreal w = fm.horizontalAdvance(shownLabel()) + 12.0;
    const qreal h = fm.height() + 4.0;
    return QRectF(-w / 2.0, extent() / 2.0 + 2.0, w, h);
}

QRectF TokenItem::boundingRect() const//цялата граница на token-а
{
    QRectF r = discRect().adjusted(-kSelectionPad, -kSelectionPad, kSelectionPad, kSelectionPad);
    if (!m_label.isEmpty())
        r = r.united(labelRect().adjusted(-1, -1, 1, 1));
    return r;
}

QPainterPath TokenItem::shape() const//определя как мишката може да хване token-а
{
    QPainterPath path;
    path.addEllipse(discRect());   // clicks in the corners fall through to what is below
    return path;
}

void TokenItem::paint(QPainter *painter, const QStyleOptionGraphicsItem *, QWidget *)//рисува се самият token
{
    const QRectF disc = discRect();
    m_type->paintFace(painter, disc);

    painter->setRenderHint(QPainter::Antialiasing, true);
    paintStatus(painter, disc);

    if (isSelected())
    {
        painter->setBrush(Qt::NoBrush);
        painter->setPen(QPen(QColor(80, 160, 255), 3.0));
        painter->drawEllipse(disc.adjusted(-3, -3, 3, 3));
    }

    if (!m_label.isEmpty())
    {
        const QRectF box = labelRect();
        painter->setPen(Qt::NoPen);
        painter->setBrush(QColor(0, 0, 0, 170));
        painter->drawRoundedRect(box, 4, 4);

        painter->setFont(labelFont());
        painter->setPen(Qt::white);
        painter->drawText(box, Qt::AlignCenter, shownLabel());
    }
}

QPointF TokenItem::snapped(const QPointF &center) const//къде token-а да се снапва при местене
{
    // Snap the top-left corner of the occupied square to a grid line. For a
    // 1-cell token that puts the centre in the middle of a cell; for a 2-cell
    // token the centre lands on a grid intersection, and so on.
    const qreal cell = m_cellSize;
    const qreal half = extent() / 2.0;
    const qreal x = std::round((center.x() - half) / cell) * cell + half;
    const qreal y = std::round((center.y() - half) / cell) * cell + half;
    return QPointF(x, y);
}

QVariant TokenItem::itemChange(GraphicsItemChange change, const QVariant &value)//показва промяна в позицията на token-а
{
    if (change == ItemPositionChange && scene())
        return snapped(value.toPointF());
    return QGraphicsItem::itemChange(change, value);
}

void TokenItem::setLabel(const QString &label)//промяна при името на token-а
{
    if (label == m_label)
        return;
    prepareGeometryChange();
    m_label = label;
    updateToolTip();
    update();
}


void TokenItem::refresh()//отразява промени при вида на token-ите
{
    prepareGeometryChange();
    setPos(snapped(pos()));   // the type's size may have changed
    syncStats();              // ...and so may its stat template
    updateToolTip();
    update();
}

// ---------------------------------------------------------------- stats

int TokenItem::resolvedMax(const StatDef &def, const StatState &state) const//смята колко е максималната стойност за дадена статистика
{
    return state.maxOverride >= 1 ? state.maxOverride : def.value;
}

int TokenItem::clampCurrent(const StatDef &def, const StatState &state, int value) const//държи статистика в допустимите й граници
{
    if (def.hasMax)
        return qBound(0, value, resolvedMax(def, state));
    return qBound(TokenType::kStatMin, value, TokenType::kStatMax);
}

void TokenItem::initStats()//инициализира статистиките
{
    m_stats.clear();
    for (const StatDef &def : m_type->stats())
    {
        StatState st;
        st.current = def.value;      // pools start full, plain stats at their default
        m_stats.insert(def.name, st);
    }
}

void TokenItem::syncStats()//променя статистиките спрямо вида token ако вида бъде редактиран
{
    const QList<StatDef> &defs = m_type->stats();

    for (auto it = m_stats.begin(); it != m_stats.end();)//премахваме старите, които вече ги няма
    {
        if (m_type->statIndex(it.key()) < 0)
            it = m_stats.erase(it);
        else
            ++it;
    }


    for (const StatDef &def : defs)//добавяме новите 
    {
        auto it = m_stats.find(def.name);
        if (it == m_stats.end())
        {
            StatState st;
            st.current = def.value;
            m_stats.insert(def.name, st);
            continue;
        }
        if (!def.hasMax)
            it->maxOverride = -1;
        it->current = clampCurrent(def, *it, it->current);
    }
}

QList<TokenItem::StatValue> TokenItem::stats() const//връща статистиките на този token
{
    QList<StatValue> result;
    for (const StatDef &def : m_type->stats())
    {
        const auto it = m_stats.constFind(def.name);
        const StatState st = it != m_stats.constEnd() ? *it : StatState{def.value, -1};

        StatValue v;
        v.name = def.name;
        v.hasMax = def.hasMax;
        v.max = def.hasMax ? resolvedMax(def, st) : 0;
        v.current = st.current;
        result.append(v);
    }
    return result;
}

bool TokenItem::setStatCurrent(const QString &name, int current)//задава статистика
{
    const int idx = m_type->statIndex(name);
    auto it = m_stats.find(name);
    if (idx < 0 || it == m_stats.end())
        return false;

    it->current = clampCurrent(m_type->stats().at(idx), *it, current);
    updateToolTip();
    update();
    return true;
}

bool TokenItem::setStatMax(const QString &name, int max)//задава максимум на даден стат
{
    const int idx = m_type->statIndex(name);
    auto it = m_stats.find(name);
    if (idx < 0 || it == m_stats.end())
        return false;

    const StatDef &def = m_type->stats().at(idx);
    if (!def.hasMax)
        return false;

    max = qBound(1, max, TokenType::kStatMax);
    it->maxOverride = (max == def.value) ? -1 : max;
    it->current = clampCurrent(def, *it, it->current);
    updateToolTip();
    update();
    return true;
}

bool TokenItem::applyDamage(int amount)//премахва съответното количество health
{
    const int idx = m_type->primaryPoolIndex();
    if (idx < 0)
        return false;

    const QString &name = m_type->stats().at(idx).name;
    return setStatCurrent(name, m_stats.value(name).current - amount);
}

void TokenItem::paintStatus(QPainter *painter, const QRectF &disc) const//прилага ефектите за здравето на token-a
{
    const int idx = m_type->primaryPoolIndex();
    if (idx < 0)
        return;

    const StatDef &def = m_type->stats().at(idx);
    const auto it = m_stats.constFind(def.name);
    if (it == m_stats.constEnd())
        return;

    const int max = resolvedMax(def, *it);
    const int cur = it->current;
    const qreal d = disc.width();

    //Ако helath е 0, token-а се зачерква и потъмнява
    if (cur <= 0)
    {
        painter->setPen(Qt::NoPen);
        painter->setBrush(QColor(0, 0, 0, 150));
        painter->drawEllipse(disc);

        const qreal r = d * 0.5 * 0.6;
        painter->setPen(QPen(QColor(220, 60, 60), qMax(2.0, d * 0.06), Qt::SolidLine, Qt::RoundCap));
        painter->drawLine(disc.center() + QPointF(-r, -r), disc.center() + QPointF(r, r));
        painter->drawLine(disc.center() + QPointF(-r, r), disc.center() + QPointF(r, -r));
    }

    // линия, която показва здравето
    const qreal barW = d * 0.70;
    const qreal barH = qMax(4.0, d * 0.10);
    const QRectF bar(disc.center().x() - barW / 2.0, disc.bottom() - barH - d * 0.09, barW, barH);

    const qreal frac = max > 0 ? qBound(0.0, qreal(cur) / max, 1.0) : 0.0;
    const QColor fill = frac > 0.5 ? QColor(70, 190, 90)
                      : frac > 0.25 ? QColor(235, 170, 40)
                                    : QColor(220, 60, 60);

    painter->setPen(QPen(QColor(0, 0, 0, 200), 1.0));
    painter->setBrush(QColor(20, 20, 20, 210));
    painter->drawRoundedRect(bar, barH / 2.0, barH / 2.0);

    if (frac > 0.0)
    {
        painter->setPen(Qt::NoPen);
        painter->setBrush(fill);
        painter->drawRoundedRect(QRectF(bar.left(), bar.top(), qMax(barH, bar.width() * frac), bar.height()),
                                 barH / 2.0, barH / 2.0);
    }
}

void TokenItem::updateToolTip()//текстът при hover над token
{
    QStringList lines;
    lines << (m_label.isEmpty() ? m_type->name() : QStringLiteral("%1 (%2)").arg(m_label, m_type->name()));
    for (const StatValue &v : stats())
        lines << (v.hasMax ? QStringLiteral("%1: %2 / %3").arg(v.name).arg(v.current).arg(v.max)
                           : QStringLiteral("%1: %2").arg(v.name).arg(v.current));
    setToolTip(lines.join(QLatin1Char('\n')));
}