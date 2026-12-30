#include <QApplication>
#include <QMainWindow>
#include <QDockWidget>

#include "grid/gridview.hpp"
#include "grid/gridscene.hpp"

#include "tokens/tokenlibrary.hpp"
#include "ui/panel.hpp"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setOrganizationName("TabletopTool");
    app.setApplicationName("Tool_for_tabletopRPG");

    TokenLibrary library;
    library.loadCustom();

    GridScene scene;

    QMainWindow window;

    auto *view = new GridView(&scene);
    window.setCentralWidget(view);

    auto *panel = new Panel(&library);
    auto *dock = new QDockWidget("Tools", &window);
    dock->setWidget(panel);
    window.addDockWidget(Qt::LeftDockWidgetArea, dock);

    QObject::connect(panel, &Panel::backgroundImageSelected, &scene, &GridScene::setBackgroundImage);

    QObject::connect(panel, &Panel::tokenTypeActivated, &scene, [&](const QString &typeId) {
        const QPointF center = view->mapToScene(view->viewport()->rect().center());
        scene.addToken(library.find(typeId), center, /*avoidOverlap=*/true);
    });

    QObject::connect(view, &GridView::tokenTypeDropped, &scene, [&](const QString &typeId, const QPointF &pos) {
        scene.addToken(library.find(typeId), pos);
    });

    QObject::connect(&library, &TokenLibrary::typeChanged, &scene, &GridScene::refreshTokensOfType);

    window.resize(1100, 600);
    window.show();

    return app.exec();
}