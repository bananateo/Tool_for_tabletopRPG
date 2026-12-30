#pragma once

#include <QWidget>

class QComboBox;
class QListWidget;
class QPushButton;
class TokenLibrary;

class TokenLibraryWidget : public QWidget
{
    Q_OBJECT

public:
    explicit TokenLibraryWidget(TokenLibrary *library, QWidget *parent = nullptr);

signals:
    void tokenTypeActivated(const QString &typeId);

private slots:
    void rebuildFilter();
    void rebuildList();
    void onNewToken();
    void onAddClicked();
    void onContextMenu(const QPoint &pos);

private:
    QString currentTypeId() const;
    void editToken(const QString &typeId);
    void duplicateToken(const QString &typeId);
    void deleteToken(const QString &typeId);
    void updateButtons();

    TokenLibrary *m_library;
    QComboBox *m_filter = nullptr;
    QListWidget *m_list = nullptr;
    QPushButton *m_addButton = nullptr;
};