#pragma once

#include <QDialog>
#include <QList>

#include "tokens/tokenitem.hpp"

class QSpinBox;

// Edit the live stats of one token on the map (current HP, AC, ...).
// Shown on double-click or via the token's right-click menu.
class TokenStatsDialog : public QDialog
{
    Q_OBJECT

public:
    TokenStatsDialog(TokenItem *token, QWidget *parent = nullptr);

    // Writes the values from the dialog back into the token.
    void applyToToken() const;

private:
    struct Row
    {
        QString name;
        bool hasMax = false;
        int originalMax = 0;
        QSpinBox *current = nullptr;
        QSpinBox *max = nullptr;      // only for pools
    };

    TokenItem *m_token;
    QList<Row> m_rows;
};