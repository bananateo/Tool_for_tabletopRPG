#pragma once
#include <QWidget>

class TokenLibrary;

class Panel: public QWidget
{
    Q_OBJECT

public:
    explicit Panel(TokenLibrary *tokenLibrary, QWidget *parent = nullptr);

signals:
    // Emitted after the user picks an image file.
    void backgroundImageSelected(const QString &filePath);

    // Emitted when the user asks to put a token of this type on the map.
    void tokenTypeActivated(const QString &typeId);

private slots:
    void onAddBackgroundClicked();
};