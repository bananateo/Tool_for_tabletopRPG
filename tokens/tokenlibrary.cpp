#include "tokenlibrary.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>
#include <QUuid>

namespace
{
constexpr int kMaxImageSide = 256;   // картините се смаляват до това

struct Premade
{
    const char *id;
    const char *name;
    const char *category;
    QRgb color;
    int cells;
    const char *glyph;
    int hp;   // 0 = no HP stat
    int ac;   // 0 = no AC stat
};

//Предварително създадени token-и 
const Premade kPremade[] = {
    // Monsters
    {"builtin.rat",      "Giant Rat","Monsters", 0x8a6d4f, 1, "r", 4, 12},
    {"builtin.goblin",   "Goblin",   "Monsters", 0x5c9a3c, 1, "G", 10, 13},
    {"builtin.skeleton", "Skeleton", "Monsters", 0xd9d4c5, 1, "S", 13, 13},
    {"builtin.zombie",   "Zombie",   "Monsters", 0x7d8f69, 1, "Z", 22, 8},
    {"builtin.wolf",     "Wolf",     "Monsters", 0x7a7a85, 1, "Wf", 11, 13},
    {"builtin.slime",    "Slime",    "Monsters", 0x3fbf9f, 1, "Sl", 22, 8},
    {"builtin.orc",      "Orc",      "Monsters", 0x6b7f2a, 1, "O", 15, 13},
    {"builtin.ogre",     "Ogre",     "Monsters", 0xb0773e, 2, "Og", 59, 11},
    {"builtin.troll",    "Troll",    "Monsters", 0x3d7a6b, 2, "Tr", 84, 15},
    {"builtin.dragon",   "Dragon",   "Monsters", 0xc0392b, 3, "D", 200, 19},
    {"builtin.titan",    "Titan",    "Monsters", 0x7c8aa5, 4, "T", 250, 18},
    // NPCs
    {"builtin.villager", "Villager", "NPCs",     0xc9a27a, 1, "V", 4, 10},
    {"builtin.merchant", "Merchant", "NPCs",     0xd4a017, 1, "M", 6, 10},
    {"builtin.guard",    "Guard",    "NPCs",     0x607d8b, 1, "Gd", 11, 16},
    {"builtin.noble",    "Noble",    "NPCs",     0x9b59b6, 1, "N", 9, 11},
    // Markers
    {"builtin.treasure", "Treasure", "Markers",  0xf1c40f, 1, "$", 0, 0},
    {"builtin.trap",     "Trap",     "Markers",  0xe74c3c, 1, "!", 0, 0},
    {"builtin.clue",     "Clue",     "Markers",  0x3498db, 1, "?", 0, 0},
    {"builtin.goal",     "Objective","Markers",  0x2ecc71, 1, "X", 0, 0},
};
}

TokenLibrary::TokenLibrary(const QString &storageDir, QObject *parent)
    : QObject(parent),
      m_dir(storageDir.isEmpty()
                ? QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/tokens")
                : storageDir)
{
    addPremade();
}

void TokenLibrary::addPremade()// добавя изготвените toekns
{
    for (const Premade &p : kPremade)
    {
        auto type = std::make_shared<TokenType>(
            QString::fromLatin1(p.id), QString::fromLatin1(p.name),
            QString::fromLatin1(p.category), QColor::fromRgb(p.color),
            p.cells, QString::fromUtf8(p.glyph), /*builtin=*/true);

        QList<StatDef> stats;
        if (p.hp > 0)
            stats.append({QStringLiteral("HP"), p.hp, /*hasMax=*/true});
        if (p.ac > 0)
            stats.append({QStringLiteral("AC"), p.ac, /*hasMax=*/false});
        type->setStats(stats);

        m_types.append(type);
    }
}

std::shared_ptr<TokenType> TokenLibrary::find(const QString &id) const// намира конкретен token
{
    for (const auto &t : m_types)
        if (t->id() == id)
            return t;
    return nullptr;
}

QStringList TokenLibrary::categories() const
{
    QStringList result;
    for (const auto &t : m_types)
        if (!result.contains(t->category()))
            result.append(t->category());
    return result;
}

QString TokenLibrary::libraryFile() const { return m_dir + QStringLiteral("/library.json"); }
QString TokenLibrary::imagesDir() const { return m_dir + QStringLiteral("/images"); }

QString TokenLibrary::importImage(const QString &sourcePath, const QString &id) const
{
    if (sourcePath.isEmpty())
        return QString();

    QImage image(sourcePath);
    if (image.isNull())
        return QString();

    if (image.width() > kMaxImageSide || image.height() > kMaxImageSide)
        image = image.scaled(kMaxImageSide, kMaxImageSide, Qt::KeepAspectRatio, Qt::SmoothTransformation);

    QDir().mkpath(imagesDir());
    const QString dest = imagesDir() + QLatin1Char('/') + id + QStringLiteral(".png");
    return image.save(dest, "PNG") ? dest : QString();
}

bool TokenLibrary::save() const
{
    QJsonArray array;
    for (const auto &t : m_types)
    {
        if (t->isBuiltin())
            continue;

        QJsonObject o;
        o[QStringLiteral("id")] = t->id();
        o[QStringLiteral("name")] = t->name();
        o[QStringLiteral("category")] = t->category();
        o[QStringLiteral("color")] = t->color().name();
        o[QStringLiteral("cells")] = t->cells();
        o[QStringLiteral("glyph")] = t->glyph();
        if (t->hasImage())
            o[QStringLiteral("image")] = QFileInfo(t->imagePath()).fileName();

        QJsonArray stats;
        for (const StatDef &def : t->stats())
        {
            QJsonObject so;
            so[QStringLiteral("name")] = def.name;
            so[QStringLiteral("value")] = def.value;
            so[QStringLiteral("hasMax")] = def.hasMax;
            stats.append(so);
        }
        if (!stats.isEmpty())
            o[QStringLiteral("stats")] = stats;

        array.append(o);
    }

    QJsonObject root;
    root[QStringLiteral("version")] = 1;
    root[QStringLiteral("tokens")] = array;

    QDir().mkpath(m_dir);
    QSaveFile file(libraryFile());
    if (!file.open(QIODevice::WriteOnly))
        return false;
    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    return file.commit();
}

bool TokenLibrary::loadCustom()
{
    QFile file(libraryFile());
    if (!file.open(QIODevice::ReadOnly))
        return false;

    QJsonParseError error;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &error);
    if (error.error != QJsonParseError::NoError || !doc.isObject())
        return false;

    const QJsonArray array = doc.object().value(QStringLiteral("tokens")).toArray();
    for (const QJsonValue &v : array)
    {
        const QJsonObject o = v.toObject();
        const QString id = o.value(QStringLiteral("id")).toString();
        if (id.isEmpty() || find(id))
            continue;

        auto type = std::make_shared<TokenType>(
            id,
            o.value(QStringLiteral("name")).toString(),
            o.value(QStringLiteral("category")).toString(QStringLiteral("Custom")),
            QColor(o.value(QStringLiteral("color")).toString()),
            o.value(QStringLiteral("cells")).toInt(1),
            o.value(QStringLiteral("glyph")).toString(),
            /*builtin=*/false);

        // Files saved before stats existed simply have no "stats" key.
        QList<StatDef> stats;
        const QJsonArray statArray = o.value(QStringLiteral("stats")).toArray();
        for (const QJsonValue &sv : statArray)
        {
            const QJsonObject so = sv.toObject();
            StatDef def;
            def.name = so.value(QStringLiteral("name")).toString();
            def.value = so.value(QStringLiteral("value")).toInt();
            def.hasMax = so.value(QStringLiteral("hasMax")).toBool();
            stats.append(def);
        }
        type->setStats(stats);

        const QString imageName = o.value(QStringLiteral("image")).toString();
        if (!imageName.isEmpty())
            type->setImagePath(imagesDir() + QLatin1Char('/') + imageName);

        m_types.append(type);
        emit typeAdded(id);
    }
    return true;
}

std::shared_ptr<TokenType> TokenLibrary::addCustom(const TokenType &draft)
{
    auto type = std::make_shared<TokenType>(draft);
    type->setId(QUuid::createUuid().toString(QUuid::WithoutBraces));
    type->setBuiltin(false);
    if (type->category().trimmed().isEmpty())
        type->setCategory(QStringLiteral("Custom"));

    type->setImagePath(importImage(draft.imagePath(), type->id()));

    m_types.append(type);
    save();
    emit typeAdded(type->id());
    return type;
}

bool TokenLibrary::updateCustom(const QString &id, const TokenType &draft)
{
    const auto type = find(id);
    if (!type || type->isBuiltin())
        return false;

    const QString oldImage = type->imagePath();

    TokenType updated = draft;
    updated.setId(id);
    updated.setBuiltin(false);
    if (updated.category().trimmed().isEmpty())
        updated.setCategory(QStringLiteral("Custom"));
    updated.setImagePath(importImage(draft.imagePath(), id));

    if (!oldImage.isEmpty() && !updated.hasImage())
        QFile::remove(oldImage);

    *type = updated;
    save();
    emit typeChanged(id);
    return true;
}

bool TokenLibrary::removeCustom(const QString &id)
{
    for (int i = 0; i < m_types.size(); ++i)
    {
        const auto &t = m_types.at(i);
        if (t->id() != id)
            continue;
        if (t->isBuiltin())
            return false;

        if (t->hasImage())
            QFile::remove(t->imagePath());

        m_types.removeAt(i);  
        save();
        emit typeRemoved(id);
        return true;
    }
    return false;
}