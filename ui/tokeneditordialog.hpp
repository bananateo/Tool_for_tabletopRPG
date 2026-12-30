#pragma once

#include <QDialog>
#include <QStringList>

#include "tokens/tokentype.hpp"

class QComboBox;
class QDialogButtonBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QTableWidget;

class TokenEditorDialog : public QDialog
{
    Q_OBJECT

public:
    TokenEditorDialog(const TokenType &initial, const QStringList &categories,
                      const QString &title, QWidget *parent = nullptr);

    TokenType result() const { return m_draft; }

private slots:
    void chooseColor();
    void chooseImage();
    void clearImage();
    void syncFromFields();
    void addStatRow(const QString &name = QString(), int value = 10, bool hasMax = false);
    void removeStatRow();

private:
    void updatePreview();

    TokenType m_draft;

    QLineEdit *m_name = nullptr;
    QComboBox *m_category = nullptr;
    QComboBox *m_size = nullptr;
    QLineEdit *m_glyph = nullptr;
    QPushButton *m_colorButton = nullptr;
    QLabel *m_imageName = nullptr;
    QPushButton *m_clearImage = nullptr;
    QLabel *m_preview = nullptr;
    QTableWidget *m_stats = nullptr;
    QPushButton *m_removeStat = nullptr;
    QDialogButtonBox *m_buttons = nullptr;
};