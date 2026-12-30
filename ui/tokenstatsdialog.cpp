#include "tokenstatsdialog.hpp"

#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QScrollArea>
#include <QSpinBox>
#include <QVBoxLayout>

TokenStatsDialog::TokenStatsDialog(TokenItem *token, QWidget *parent)
    : QDialog(parent), m_token(token)
{
    const QString who = token->label().isEmpty()
                            ? token->tokenType()->name()
                            : QStringLiteral("%1 (%2)").arg(token->label(), token->tokenType()->name());
    setWindowTitle(tr("Stats - %1").arg(who));
    setMinimumWidth(300);

    //Редовете са отделни widget-и, за може да бъдат scroll-вани
    auto *rows = new QWidget;
    auto *form = new QFormLayout(rows);

    for (const TokenItem::StatValue &v : token->stats())
    {
        Row row;
        row.name = v.name;
        row.hasMax = v.hasMax;
        row.originalMax = v.max;

        row.current = new QSpinBox(this);
        row.current->setAlignment(Qt::AlignRight);

        if (v.hasMax)
        {
            row.max = new QSpinBox(this);
            row.max->setRange(1, TokenType::kStatMax);
            row.max->setValue(v.max);
            row.max->setAlignment(Qt::AlignRight);
            row.max->setToolTip(tr("Maximum for this token only"));

            row.current->setRange(0, v.max);
            connect(row.max, &QSpinBox::valueChanged, row.current, &QSpinBox::setMaximum);
        }
        else
        {
            row.current->setRange(TokenType::kStatMin, TokenType::kStatMax);
        }
        row.current->setValue(v.current);

        auto *line = new QHBoxLayout;
        line->addWidget(row.current, 1);
        if (row.max)
        {
            line->addWidget(new QLabel(QStringLiteral("/"), this));
            line->addWidget(row.max, 1);
        }
        form->addRow(v.name, line);
        m_rows.append(row);
    }

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto *scroll = new QScrollArea(this);
    scroll->setWidget(rows);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    // OK / Cancel stay outside the scroll area, so they are always visible.
    auto *layout = new QVBoxLayout(this);
    layout->addWidget(scroll);
    layout->addWidget(buttons);

    if (!m_rows.isEmpty())
        m_rows.first().current->setFocus();
}

void TokenStatsDialog::applyToToken() const//въвеежда въведените статистики вътре в token-а
{
    for (const Row &row : m_rows)
    {
        // максимум се променя, само ако е изрично пипан от потребителя
        if (row.max && row.max->value() != row.originalMax)
            m_token->setStatMax(row.name, row.max->value());
        m_token->setStatCurrent(row.name, row.current->value());
    }
}