#include "RootNodesModel.h"
#include "Document.h"

RootNodesModel::RootNodesModel(Document *doc, QObject *parent)
    : QAbstractListModel(parent)
    , m_document(doc)
{
    if (m_document)
        connect(m_document, &Document::structureChanged, this, &RootNodesModel::refresh);
    refresh();
}

int RootNodesModel::rowCount(const QModelIndex &parent) const {
    if (!m_document || parent.isValid()) return 0;
    auto *root = m_document->node(m_document->rootId());
    return root ? root->children.size() : 0;
}

QVariant RootNodesModel::data(const QModelIndex &index, int role) const {
    if (!m_document) return {};
    auto *root = m_document->node(m_document->rootId());
    if (!root || index.row() < 0 || index.row() >= root->children.size()) return {};
    const QString &childId = root->children.at(index.row());
    auto *n = m_document->node(childId);
    if (!n) return {};
    switch (role) {
    case IdRole:           return n->id;
    case TypeRole:         return n->type;
    case DisplayNameRole:  return n->displayName;
    case IsCurrentRole:    return n->id == m_currentId;
    }
    return {};
}

QHash<int, QByteArray> RootNodesModel::roleNames() const {
    return {
        {IdRole,           "nodeId"},
        {TypeRole,         "nodeType"},
        {DisplayNameRole,  "displayName"},
        {IsCurrentRole,    "isCurrent"}
    };
}

void RootNodesModel::setCurrentId(const QString &id) {
    if (id == m_currentId) return;
    m_currentId = id;
    emit currentIdChanged();
    int n = rowCount();
    if (n > 0)
        emit dataChanged(index(0), index(n - 1), {IsCurrentRole});
}

void RootNodesModel::refresh() {
    beginResetModel();
    endResetModel();
}
