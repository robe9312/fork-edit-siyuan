#include "PageListModel.h"
#include "DocumentStore.h"

PageListModel::PageListModel(DocumentStore *store, QObject *parent)
    : QAbstractListModel(parent)
    , m_store(store)
{
    connect(m_store, &DocumentStore::pagesChanged, this, &PageListModel::rebuild);
    connect(m_store, &DocumentStore::currentPageChanged, this, [this]() {
        if (!m_filteredIds.isEmpty())
            emit dataChanged(index(0), index(m_filteredIds.size() - 1), {IsCurrentRole});
    });
    rebuild();
}

int PageListModel::rowCount(const QModelIndex &parent) const {
    if (parent.isValid()) return 0;
    return m_filteredIds.size();
}

QVariant PageListModel::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || index.row() >= m_filteredIds.size())
        return {};

    const QString &pageId = m_filteredIds[index.row()];
    const auto &pages = m_store->pages();

    for (const auto &p : pages) {
        if (p.id == pageId) {
            switch (role) {
            case PageIdRole:    return p.id;
            case NameRole:      return p.name;
            case IsCurrentRole: return p.id == m_store->currentPageId();
            }
            break;
        }
    }
    return {};
}

QVariantMap PageListModel::get(int row) {
    if (row < 0 || row >= m_filteredIds.size())
        return {};
    const QString &pageId = m_filteredIds[row];
    const auto &pages = m_store->pages();
    for (const auto &p : pages) {
        if (p.id == pageId) {
            QVariantMap m;
            m["pageId"] = p.id;
            m["pageName"] = p.name;
            m["isCurrent"] = (p.id == m_store->currentPageId());
            return m;
        }
    }
    return {};
}

QHash<int, QByteArray> PageListModel::roleNames() const {
    return {
        {PageIdRole,    "pageId"},
        {NameRole,      "pageName"},
        {IsCurrentRole, "isCurrent"}
    };
}

QString PageListModel::searchQuery() const {
    return m_searchQuery;
}

void PageListModel::setSearchQuery(const QString &query) {
    if (m_searchQuery != query) {
        m_searchQuery = query;
        emit searchQueryChanged();
        rebuild();
    }
}

void PageListModel::rebuild() {
    beginResetModel();
    m_filteredIds = m_store->searchPages(m_searchQuery);
    endResetModel();
}