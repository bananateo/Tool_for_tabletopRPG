#include "panel.hpp"
#include "tokenlibrarywidget.hpp"

#include <QFileDialog>
#include <QFrame>
#include <QPushButton>
#include <QVBoxLayout>

Panel::Panel(TokenLibrary *tokenLibrary, QWidget *parent) : QWidget(parent)
{
    setMinimumWidth(240);

    auto *layout = new QVBoxLayout(this);

    auto *addBackgroundButton = new QPushButton(tr("Add background"), this);
    connect(addBackgroundButton, &QPushButton::clicked, this, &Panel::onAddBackgroundClicked);
    layout->addWidget(addBackgroundButton);

    auto *line = new QFrame(this);
    line->setFrameShape(QFrame::HLine);
    line->setFrameShadow(QFrame::Sunken);
    layout->addWidget(line);

    auto *tokens = new TokenLibraryWidget(tokenLibrary, this);
    connect(tokens, &TokenLibraryWidget::tokenTypeActivated, this, &Panel::tokenTypeActivated);
    layout->addWidget(tokens, 1);
}

void Panel::onAddBackgroundClicked()
{
    const QStringList paths = QFileDialog::getOpenFileNames(
        this,
        tr("Choose background images"),
        QString(),
        tr("Images (*.png *.jpg *.jpeg *.bmp *.gif *.webp);;All files (*)"));

    for (const QString &path : paths)
        emit backgroundImageSelected(path);
}