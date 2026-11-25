#include "panel.hpp"

#include <QFileDialog>
#include <QPushButton>
#include <QVBoxLayout>

Panel::Panel(QWidget *parent) : QWidget(parent)
{
    setMinimumWidth(200);

    auto *layout = new QVBoxLayout(this);

    auto *addBackgroundButton = new QPushButton(tr("Add background"), this);
    connect(addBackgroundButton, &QPushButton::clicked, this, &Panel::onAddBackgroundClicked);
    layout->addWidget(addBackgroundButton);

    layout->addStretch();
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