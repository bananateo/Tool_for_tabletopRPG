#include "tokenlibrarywidget.hpp"

#include "tokeneditordialog.hpp"
#include "tokens/tokenlibrary.hpp"

#include <QComboBox>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QMessageBox>
#include <QMimeData>
#include <QPushButton>
#include <QVBoxLayout>

namespace
{
class TokenListWidget : public QListWidget
{
public:
    using QListWidget::QListWidget;

protected:
    QMimeData *mimeData(const QList<QListWidgetItem *> &items) const override
    {
        if (items.isEmpty())
            return nullptr;
        auto *mime = new QMimeData;
        mime->setData(kTokenMimeType, items.first()->data(Qt::UserRole).toString().toUtf8());
        return mime;
    }
};
}

TokenLibraryWidget::TokenLibraryWidget(TokenLibrary *library, QWidget *parent)
    : QWidget(parent), m_library(library)
{
    auto *title = new QLabel(tr("Tokens"), this);
    QFont f = title->font();
    f.setBold(true);
    title->setFont(f);

    m_filter = new QComboBox(this);

    m_list = new TokenListWidget(this);
    m_list->setViewMode(QListView::IconMode);
    m_list->setIconSize(QSize(56, 56));
    m_list->setResizeMode(QListView::Adjust);
    m_list->setMovement(QListView::Static);
    m_list->setSpacing(6);
    m_list->setWordWrap(true);
    m_list->setUniformItemSizes(true);
    m_list->setSelectionMode(QAbstractItemView::SingleSelection);
    m_list->setDragEnabled(true);
    m_list->setDragDropMode(QAbstractItemView::DragOnly);
    m_list->setDefaultDropAction(Qt::CopyAction);
    m_list->setContextMenuPolicy(Qt::CustomContextMenu);
    m_list->setMinimumHeight(160);

    m_addButton = new QPushButton(tr("Add to map"), this);
    auto *newButton = new QPushButton(tr("New token..."), this);

    auto *buttons = new QHBoxLayout;
    buttons->addWidget(m_addButton);
    buttons->addWidget(newButton);

    auto *hint = new QLabel(tr("Double-click or drag a token onto the map. Right-click for more."), this);
    hint->setWordWrap(true);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(title);
    layout->addWidget(m_filter);
    layout->addWidget(m_list, 1);
    layout->addLayout(buttons);
    layout->addWidget(hint);

    connect(m_filter, &QComboBox::currentIndexChanged, this, &TokenLibraryWidget::rebuildList);
    connect(m_list, &QListWidget::itemSelectionChanged, this, &TokenLibraryWidget::updateButtons);
    connect(m_list, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem *item) {
        emit tokenTypeActivated(item->data(Qt::UserRole).toString());
    });
    connect(m_list, &QWidget::customContextMenuRequested, this, &TokenLibraryWidget::onContextMenu);
    connect(m_addButton, &QPushButton::clicked, this, &TokenLibraryWidget::onAddClicked);
    connect(newButton, &QPushButton::clicked, this, &TokenLibraryWidget::onNewToken);

    connect(m_library, &TokenLibrary::typeAdded, this, &TokenLibraryWidget::rebuildFilter);
    connect(m_library, &TokenLibrary::typeRemoved, this, &TokenLibraryWidget::rebuildFilter);
    connect(m_library, &TokenLibrary::typeChanged, this, &TokenLibraryWidget::rebuildFilter);

    rebuildFilter();
}

void TokenLibraryWidget::rebuildFilter()//обновява категориите в менюто
{
    const QString keep = m_filter->currentData().toString();

    m_filter->blockSignals(true);
    m_filter->clear();
    m_filter->addItem(tr("All"), QString());
    for (const QString &cat : m_library->categories())
        m_filter->addItem(cat, cat);

    const int idx = m_filter->findData(keep);
    m_filter->setCurrentIndex(idx >= 0 ? idx : 0);
    m_filter->blockSignals(false);

    rebuildList();
}

void TokenLibraryWidget::rebuildList()//Прилага филтриране при панела с token-и
{
    const QString keepSelected = currentTypeId();
    const QString category = m_filter->currentData().toString();

    m_list->clear();
    for (const auto &t : m_library->types())
    {
        if (!category.isEmpty() && t->category() != category)
            continue;

        auto *item = new QListWidgetItem(QIcon(t->icon(64)), t->name(), m_list);
        item->setData(Qt::UserRole, t->id());
        item->setTextAlignment(Qt::AlignHCenter);
        item->setToolTip(tr("%1\n%2 - %3 x %3 cells%4")
                             .arg(t->name(), t->category())
                             .arg(t->cells())
                             .arg(t->isBuiltin() ? QString() : tr(" (custom)")));
        if (t->id() == keepSelected)
            item->setSelected(true);
    }
    updateButtons();
}

QString TokenLibraryWidget::currentTypeId() const//връща id-то на избрания в списъка token, или празен низ, ако няма избран
{
    const auto selected = m_list->selectedItems();
    return selected.isEmpty() ? QString() : selected.first()->data(Qt::UserRole).toString();
}

void TokenLibraryWidget::updateButtons()//включва или изключва add to map бутона спрямо това дали е избран token
{
    m_addButton->setEnabled(!currentTypeId().isEmpty());
}

void TokenLibraryWidget::onAddClicked()//дава сигнал за кой token е извикан на картата
{
    const QString id = currentTypeId();
    if (!id.isEmpty())
        emit tokenTypeActivated(id);
}

void TokenLibraryWidget::onNewToken()//добавя нов вид token
{
    TokenType draft;
    draft.setCategory(QStringLiteral("Custom"));

    TokenEditorDialog dlg(draft, m_library->categories(), tr("New token"), this);
    if (dlg.exec() != QDialog::Accepted)
        return;

    const auto created = m_library->addCustom(dlg.result());

    const int idx = m_filter->findData(created->category());
    if (idx >= 0)
        m_filter->setCurrentIndex(idx);
    for (int i = 0; i < m_list->count(); ++i)
    {
        if (m_list->item(i)->data(Qt::UserRole).toString() == created->id())
        {
            m_list->setCurrentRow(i);
            m_list->scrollToItem(m_list->item(i));
            break;
        }
    }
}

void TokenLibraryWidget::onContextMenu(const QPoint &pos)//менюто, което излиза като token бъде избран с десен клик в панела
{
    QListWidgetItem *item = m_list->itemAt(pos);
    if (!item)
        return;
    item->setSelected(true);

    const QString id = item->data(Qt::UserRole).toString();
    const auto type = m_library->find(id);
    if (!type)
        return;

    QMenu menu(this);
    QAction *add = menu.addAction(tr("Add to map"));
    menu.addSeparator();
    QAction *edit = menu.addAction(tr("Edit..."));
    QAction *dup = menu.addAction(tr("Duplicate as custom..."));
    QAction *del = menu.addAction(tr("Delete from library"));
    edit->setEnabled(!type->isBuiltin());
    del->setEnabled(!type->isBuiltin());

    QAction *chosen = menu.exec(m_list->viewport()->mapToGlobal(pos));
    if (chosen == add)
        emit tokenTypeActivated(id);
    else if (chosen == edit)
        editToken(id);
    else if (chosen == dup)
        duplicateToken(id);
    else if (chosen == del)
        deleteToken(id);
}

void TokenLibraryWidget::editToken(const QString &typeId)//за нанасяне на промени на вида token
{
    const auto type = m_library->find(typeId);
    if (!type || type->isBuiltin())
        return;

    TokenEditorDialog dlg(*type, m_library->categories(), tr("Edit token"), this);
    if (dlg.exec() == QDialog::Accepted)
        m_library->updateCustom(typeId, dlg.result());
}

void TokenLibraryWidget::duplicateToken(const QString &typeId)//създаваме повторение на вид token
{
    const auto type = m_library->find(typeId);
    if (!type)
        return;

    TokenType draft = *type;
    draft.setName(tr("%1 copy").arg(type->name()));
    if (type->isBuiltin())
        draft.setCategory(QStringLiteral("Custom"));

    TokenEditorDialog dlg(draft, m_library->categories(), tr("New token"), this);
    if (dlg.exec() == QDialog::Accepted)
        m_library->addCustom(dlg.result());
}

void TokenLibraryWidget::deleteToken(const QString &typeId)//изтрива вид token
{
    const auto type = m_library->find(typeId);
    if (!type || type->isBuiltin())
        return;

    const auto answer = QMessageBox::question(
        this, tr("Delete token"),
        tr("Delete \"%1\" from your library?\nTokens already on the map stay where they are.").arg(type->name()));
    if (answer == QMessageBox::Yes)
        m_library->removeCustom(typeId);
}