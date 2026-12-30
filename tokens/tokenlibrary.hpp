#pragma once

#include <QList>
#include <QObject>
#include <QStringList>

#include <memory>

#include "tokentype.hpp"

class TokenLibrary : public QObject
{
    Q_OBJECT

public:
    explicit TokenLibrary(const QString &storageDir = QString(), QObject *parent = nullptr);

    const QList<std::shared_ptr<TokenType>> &types() const { return m_types; }
    std::shared_ptr<TokenType> find(const QString &id) const;
    QStringList categories() const;

    bool loadCustom();

    std::shared_ptr<TokenType> addCustom(const TokenType &draft);

    bool updateCustom(const QString &id, const TokenType &draft);

    bool removeCustom(const QString &id);

    QString storageDir() const { return m_dir; }

signals:
    void typeAdded(const QString &typeId);
    void typeChanged(const QString &typeId);
    void typeRemoved(const QString &typeId);

private:
    void addPremade();
    bool save() const;
    QString libraryFile() const;
    QString imagesDir() const;
    QString importImage(const QString &sourcePath, const QString &id) const;

    QString m_dir;
    QList<std::shared_ptr<TokenType>> m_types;
};