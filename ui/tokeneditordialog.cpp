#include "tokeneditordialog.hpp"

#include <QColorDialog>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QHeaderView>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QTableWidget>
#include <QVBoxLayout>

TokenEditorDialog::TokenEditorDialog(const TokenType &initial, const QStringList &categories,
                                     const QString &title, QWidget *parent)
    : QDialog(parent), m_draft(initial)
{
    setWindowTitle(title);
    setMinimumWidth(460);

    m_name = new QLineEdit(m_draft.name(), this);
    m_name->setPlaceholderText(tr("e.g. Goblin Archer"));

    m_category = new QComboBox(this);
    m_category->setEditable(true);
    QStringList cats = categories;
    if (!cats.contains(QStringLiteral("Custom")))
        cats.append(QStringLiteral("Custom"));
    m_category->addItems(cats);
    m_category->setCurrentText(m_draft.category().isEmpty() ? QStringLiteral("Custom") : m_draft.category());

    m_size = new QComboBox(this);
    m_size->addItem(tr("Small / Medium  (1 x 1 cells)"), 1);
    m_size->addItem(tr("Large  (2 x 2 cells)"), 2);
    m_size->addItem(tr("Huge  (3 x 3 cells)"), 3);
    m_size->addItem(tr("Gargantuan  (4 x 4 cells)"), 4);
    m_size->setCurrentIndex(qBound(0, m_draft.cells() - 1, m_size->count() - 1));

    m_glyph = new QLineEdit(m_draft.glyph(), this);
    m_glyph->setMaxLength(3);
    m_glyph->setPlaceholderText(tr("Up to 3 characters"));

    m_colorButton = new QPushButton(this);

    auto *chooseImageButton = new QPushButton(tr("Choose image..."), this);
    m_clearImage = new QPushButton(tr("Clear"), this);
    m_imageName = new QLabel(this);
    m_imageName->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);

    auto *imageRow = new QHBoxLayout;
    imageRow->addWidget(chooseImageButton);
    imageRow->addWidget(m_clearImage);
    imageRow->addWidget(m_imageName, 1);

    m_preview = new QLabel(this);
    m_preview->setFixedSize(112, 112);
    m_preview->setAlignment(Qt::AlignCenter);
    m_preview->setStyleSheet(QStringLiteral("background:#1e1e1e; border:1px solid #444;"));

    auto *form = new QFormLayout;
    form->addRow(tr("Name"), m_name);
    form->addRow(tr("Category"), m_category);
    form->addRow(tr("Size"), m_size);
    form->addRow(tr("Colour"), m_colorButton);
    form->addRow(tr("Text on token"), m_glyph);
    form->addRow(tr("Picture"), imageRow);

    auto *top = new QHBoxLayout;
    top->addLayout(form, 1);
    top->addWidget(m_preview, 0, Qt::AlignTop);

    // --- stat template -------------------------------------------------
    auto *statsTitle = new QLabel(tr("Stats (starting values for every token of this type)"), this);

    m_stats = new QTableWidget(0, 3, this);
    m_stats->setHorizontalHeaderLabels({tr("Stat"), tr("Value / max"), tr("Current / max")});
    m_stats->horizontalHeader()->setStretchLastSection(false);
    m_stats->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_stats->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_stats->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_stats->verticalHeader()->setVisible(false);
    m_stats->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_stats->setSelectionMode(QAbstractItemView::SingleSelection);
    m_stats->setMinimumHeight(110);
    m_stats->setToolTip(tr("Tick \"Current / max\" for things like HP that go up and down "
                           "(shown as a bar on the token). Leave it off for fixed numbers like AC."));

    auto *addStat = new QPushButton(tr("Add stat"), this);
    m_removeStat = new QPushButton(tr("Remove stat"), this);
    auto *statButtons = new QHBoxLayout;
    statButtons->addWidget(addStat);
    statButtons->addWidget(m_removeStat);
    statButtons->addStretch(1);

    for (const StatDef &def : m_draft.stats())
        addStatRow(def.name, def.value, def.hasMax);

    m_buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);

    auto *layout = new QVBoxLayout(this);
    layout->addLayout(top);
    layout->addWidget(statsTitle);
    layout->addWidget(m_stats);
    layout->addLayout(statButtons);
    layout->addWidget(m_buttons);

    connect(m_buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(m_buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(m_colorButton, &QPushButton::clicked, this, &TokenEditorDialog::chooseColor);
    connect(chooseImageButton, &QPushButton::clicked, this, &TokenEditorDialog::chooseImage);
    connect(m_clearImage, &QPushButton::clicked, this, &TokenEditorDialog::clearImage);
    connect(addStat, &QPushButton::clicked, this, [this] {
        addStatRow(m_stats->rowCount() == 0 ? QStringLiteral("HP") : QString(),
                   10, m_stats->rowCount() == 0);
        syncFromFields();
        m_stats->editItem(m_stats->item(m_stats->rowCount() - 1, 0));
    });
    connect(m_removeStat, &QPushButton::clicked, this, &TokenEditorDialog::removeStatRow);
    connect(m_stats, &QTableWidget::itemChanged, this, &TokenEditorDialog::syncFromFields);
    connect(m_name, &QLineEdit::textChanged, this, &TokenEditorDialog::syncFromFields);
    connect(m_glyph, &QLineEdit::textChanged, this, &TokenEditorDialog::syncFromFields);
    connect(m_category, &QComboBox::currentTextChanged, this, &TokenEditorDialog::syncFromFields);
    connect(m_size, &QComboBox::currentIndexChanged, this, &TokenEditorDialog::syncFromFields);

    syncFromFields();
}

void TokenEditorDialog::syncFromFields()//взима стойностите от черновата и опреснява изгледа
{
    if (!m_buttons || !m_preview)
        return;   // widgets are still being built

    m_draft.setName(m_name->text().trimmed());
    m_draft.setCategory(m_category->currentText().trimmed());
    m_draft.setCells(m_size->currentData().toInt());
    m_draft.setGlyph(m_glyph->text().trimmed());

    QList<StatDef> stats;
    for (int r = 0; r < m_stats->rowCount(); ++r)
    {
        StatDef def;
        def.name = m_stats->item(r, 0)->text();
        def.value = static_cast<QSpinBox *>(m_stats->cellWidget(r, 1))->value();
        def.hasMax = m_stats->item(r, 2)->checkState() == Qt::Checked;
        stats.append(def);
    }
    m_draft.setStats(stats);

    updatePreview();
}

void TokenEditorDialog::addStatRow(const QString &name, int value, bool hasMax)//добавя още една статистика към вида token
{
    const QSignalBlocker block(m_stats);   

    const int r = m_stats->rowCount();
    m_stats->insertRow(r);

    auto *nameItem = new QTableWidgetItem(name);
    m_stats->setItem(r, 0, nameItem);

    auto *spin = new QSpinBox(m_stats);
    spin->setRange(TokenType::kStatMin, TokenType::kStatMax);
    spin->setValue(value);
    m_stats->setCellWidget(r, 1, spin);
    connect(spin, &QSpinBox::valueChanged, this, &TokenEditorDialog::syncFromFields);

    auto *check = new QTableWidgetItem;
    check->setFlags(Qt::ItemIsUserCheckable | Qt::ItemIsEnabled);
    check->setCheckState(hasMax ? Qt::Checked : Qt::Unchecked);
    check->setTextAlignment(Qt::AlignCenter);
    m_stats->setItem(r, 2, check);

    m_stats->setCurrentCell(r, 0);
}

void TokenEditorDialog::removeStatRow()//премахва статистика от вида token
{
    const int r = m_stats->currentRow();
    if (r < 0)
        return;
    m_stats->removeRow(r);
    syncFromFields();
}

void TokenEditorDialog::chooseColor()//позволява промяна на цвета на вид token
{
    const QColor c = QColorDialog::getColor(m_draft.color(), this, tr("Token colour"));
    if (!c.isValid())
        return;
    m_draft.setColor(c);
    updatePreview();
}

void TokenEditorDialog::chooseImage()//избира картинка за custom token
{
    const QString path = QFileDialog::getOpenFileName(
        this, tr("Choose token picture"), QString(),
        tr("Images (*.png *.jpg *.jpeg *.bmp *.gif *.webp);;All files (*)"));
    if (path.isEmpty())
        return;
    m_draft.setImagePath(path);
    updatePreview();
}

void TokenEditorDialog::clearImage()//премахва картинката на вида
{
    m_draft.setImagePath(QString());
    updatePreview();
}

void TokenEditorDialog::updatePreview()//нанася промените върху вид token
{
    if (!m_buttons)
        return;   // still being built

    m_colorButton->setText(m_draft.color().name().toUpper());
    const QColor c = m_draft.color();
    const bool light = (299 * c.red() + 587 * c.green() + 114 * c.blue()) / 1000 > 150;
    m_colorButton->setStyleSheet(QStringLiteral("background:%1; color:%2;")
                                     .arg(c.name(), light ? QStringLiteral("#111") : QStringLiteral("#fff")));

    m_preview->setPixmap(m_draft.icon(96));
    m_removeStat->setEnabled(m_stats->rowCount() > 0);

    m_imageName->setText(m_draft.hasImage() ? QFileInfo(m_draft.imagePath()).fileName() : tr("(none)"));
    m_clearImage->setEnabled(m_draft.hasImage());

    m_buttons->button(QDialogButtonBox::Ok)->setEnabled(!m_draft.name().isEmpty());
}