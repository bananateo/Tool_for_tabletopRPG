#pragma once

#include <QColor>
#include <QList>
#include <QPixmap>
#include <QRectF>
#include <QString>

class QPainter;

inline constexpr const char *kTokenMimeType = "application/x-tabletoprpg-tokentype";

// One entry in a token type's stat template, e.g. "HP" (pool, 10) or "AC" (plain, 13).
//
//  - hasMax == true : a pool shown as current/max (HP, spell slots...).
//                     `value` is the default maximum; tokens start full.
//  - hasMax == false: a single number (AC, speed...). `value` is the default.
//
// This is only the template. The live, changing numbers belong to each
// TokenItem on the map (see tokenitem.hpp).
struct StatDef
{
    QString name;
    int value = 0;
    bool hasMax = false;

    bool operator==(const StatDef &o) const
    {
        return name == o.name && value == o.value && hasMax == o.hasMax;
    }
};

class TokenType
{
public:
    static constexpr int kMinCells = 1;
    static constexpr int kMaxCells = 4;

    static constexpr int kStatMin = -999;    // lowest value of a plain stat
    static constexpr int kStatMax = 9999;    // highest value / pool maximum

    TokenType() = default;
    TokenType(QString id, QString name, QString category, const QColor &color,
              int cells = 1, QString glyph = QString(), bool builtin = false);

    const QString &id() const { return m_id; }
    const QString &name() const { return m_name; }
    const QString &category() const { return m_category; }
    const QColor &color() const { return m_color; }
    int cells() const { return m_cells; }                
    const QString &glyph() const { return m_glyph; }
    const QString &imagePath() const { return m_imagePath; }
    const QPixmap &image() const { return m_image; }
    bool hasImage() const { return !m_image.isNull(); }
    bool isBuiltin() const { return m_builtin; }

    const QList<StatDef> &stats() const { return m_stats; }
    int statIndex(const QString &name) const;          // -1 if there is no such stat
    int primaryPoolIndex() const;                      // first stat with a max (the "HP bar"), or -1

    void setId(const QString &id) { m_id = id; }
    void setName(const QString &name) { m_name = name; }
    void setCategory(const QString &category) { m_category = category; }
    void setColor(const QColor &color) { m_color = color; }
    void setCells(int cells);
    void setGlyph(const QString &glyph) { m_glyph = glyph; }
    void setBuiltin(bool builtin) { m_builtin = builtin; }

    // Trims names, drops blanks and duplicates (case-insensitive) and clamps values.
    void setStats(const QList<StatDef> &stats);
 
    bool setImagePath(const QString &path);

    QString displayGlyph() const;

    void paintFace(QPainter *painter, const QRectF &disc) const;

    QPixmap icon(int pixels) const;

private:
    QString m_id;
    QString m_name;
    QString m_category;
    QColor m_color = QColor(70, 130, 200);
    int m_cells = 1;
    QString m_glyph;
    QString m_imagePath;
    QPixmap m_image;
    bool m_builtin = false;
    QList<StatDef> m_stats;
};