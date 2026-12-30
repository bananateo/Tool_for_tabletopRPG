#include "tokentype.hpp"

#include <QFont>
#include <QPainter>
#include <QPainterPath>
#include <QRadialGradient>
#include <QtGlobal>

TokenType::TokenType(QString id, QString name, QString category, const QColor &color,
                     int cells, QString glyph, bool builtin)
    : m_id(std::move(id)),
      m_name(std::move(name)),
      m_category(std::move(category)),
      m_color(color),
      m_glyph(std::move(glyph)),
      m_builtin(builtin)
{
    setCells(cells);
}

void TokenType::setCells(int cells)//колко клетки взема token-а
{
    m_cells = qBound(kMinCells, cells, kMaxCells);
}

void TokenType::setStats(const QList<StatDef> &stats)//списъкса със статистики на съответния token
{
    m_stats.clear();
    for (StatDef def : stats)
    {
        def.name = def.name.trimmed();
        if (def.name.isEmpty())
            continue;

        bool duplicate = false;
        for (const StatDef &have : std::as_const(m_stats))
            if (have.name.compare(def.name, Qt::CaseInsensitive) == 0)
                duplicate = true;
        if (duplicate)
            continue;

        def.value = def.hasMax ? qBound(1, def.value, kStatMax)
                               : qBound(kStatMin, def.value, kStatMax);
        m_stats.append(def);
    }
}

int TokenType::statIndex(const QString &name) const//връща позицията на дадена по име статистика
{
    for (int i = 0; i < m_stats.size(); ++i)
        if (m_stats.at(i).name == name)
            return i;
    return -1;
}

int TokenType::primaryPoolIndex() const// намира главната статистика, за да се промени лесно
{
    for (int i = 0; i < m_stats.size(); ++i)
        if (m_stats.at(i).hasMax)
            return i;
    return -1;
}

bool TokenType::setImagePath(const QString &path)//пази картинката на token
{
    m_image = QPixmap();
    m_imagePath.clear();

    if (path.isEmpty())
        return false;

    QPixmap pixmap(path);
    if (pixmap.isNull())
        return false;

    m_image = pixmap;
    m_imagePath = path;
    return true;
}

QString TokenType::displayGlyph() const// в случай че няма картинка какъв текст да има
{
    const QString g = m_glyph.trimmed();
    if (!g.isEmpty())
        return g;

    const QString n = m_name.trimmed();
    return n.isEmpty() ? QStringLiteral("?") : n.left(1).toUpper();
}

void TokenType::paintFace(QPainter *p, const QRectF &disc) const//рисува кръга на token-а и добавя картинка ако има такава
{
    p->save();
    p->setRenderHint(QPainter::Antialiasing, true);
    p->setRenderHint(QPainter::SmoothPixmapTransform, true);

    const qreal d = disc.width();
    const qreal ring = qMax(2.0, d * 0.055);

    QPainterPath circle;
    circle.addEllipse(disc);

    QColor ringColor;

    if (hasImage())
    {
        const qreal s = qMax(d / m_image.width(), d / m_image.height());
        const QSizeF size(m_image.width() * s, m_image.height() * s);
        const QRectF target(disc.center().x() - size.width() / 2.0,
                            disc.center().y() - size.height() / 2.0,
                            size.width(), size.height());

        p->setClipPath(circle);
        p->drawPixmap(target, m_image, QRectF(m_image.rect()));
        p->setClipping(false);

        ringColor = m_color;
    }
    else
    {
        QRadialGradient fill(disc.center() - QPointF(d * 0.15, d * 0.20), d * 0.85);
        fill.setColorAt(0.0, m_color.lighter(135));
        fill.setColorAt(1.0, m_color.darker(115));
        p->setPen(Qt::NoPen);
        p->setBrush(fill);
        p->drawEllipse(disc);

        const QString glyph = displayGlyph();
        const qreal factor = glyph.size() <= 1 ? 0.52 : (glyph.size() == 2 ? 0.40 : 0.30);

        QFont font = p->font();
        font.setBold(true);
        font.setPixelSize(qMax(6, int(d * factor)));
        p->setFont(font);

        const int luminance = (299 * m_color.red() + 587 * m_color.green() + 114 * m_color.blue()) / 1000;
        p->setPen(luminance > 150 ? QColor(30, 30, 30) : QColor(250, 250, 250));
        p->drawText(disc, Qt::AlignCenter, glyph);

        ringColor = m_color.darker(170);
    }

    p->setBrush(Qt::NoBrush);
    p->setPen(QPen(ringColor, ring));
    p->drawEllipse(disc.adjusted(ring / 2, ring / 2, -ring / 2, -ring / 2));

    p->restore();
}

QPixmap TokenType::icon(int pixels) const//иконата, с която се вижда token-а в панела
{
    QPixmap pm(pixels, pixels);
    pm.fill(Qt::transparent);

    QPainter painter(&pm);
    paintFace(&painter, QRectF(1, 1, pixels - 2, pixels - 2));
    painter.end();
    return pm;
}