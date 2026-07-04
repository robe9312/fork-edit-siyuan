#include "ChildrenModel.h"
#include "Document.h"
#include "BlockEngine.h"
#include "IBlock.h"

ChildrenModel::ChildrenModel(Document *doc, BlockEngine *engine, QObject *parent)
    : QAbstractListModel(parent)
    , m_document(doc)
    , m_blockEngine(engine)
{
    if (m_document)
        connect(m_document, &Document::structureChanged, this, &ChildrenModel::refresh);
    refresh();
}

int ChildrenModel::rowCount(const QModelIndex &parent) const {
    if (!m_document || parent.isValid()) return 0;
    auto *p = m_document->node(m_parentId);
    return p ? p->children.size() : 0;
}

QVariant ChildrenModel::data(const QModelIndex &index, int role) const {
    if (!m_document) return {};
    auto *p = m_document->node(m_parentId);
    if (!p || index.row() < 0 || index.row() >= p->children.size()) return {};
    const QString &childId = p->children.at(index.row());
    auto *n = m_document->node(childId);
    if (!n) return {};
    switch (role) {
    case IdRole:           return n->id;
    case TypeRole:         return n->type;
    case DisplayNameRole:  return n->displayName;
    case ContentRole: {
        if (m_blockEngine) {
            IBlockData *idata = m_blockEngine->blockData(childId);
            if (idata) return idata->rawContent();
        }
        return QString();
    }
    }
    return {};;
}

QHash<int, QByteArray> ChildrenModel::roleNames() const {
    return {
        {IdRole,           "nodeId"},
        {TypeRole,         "nodeType"},
        {DisplayNameRole,  "displayName"},
        {ContentRole,      "content"}
    };
}

void ChildrenModel::setParentId(const QString &id) {
    if (id == m_parentId) return;
    m_parentId = id;
    emit parentIdChanged();
    refresh();
}

int ChildrenModel::rowOf(const QString &nodeId) const {
    auto *p = m_document ? m_document->node(m_parentId) : nullptr;
    if (!p) return -1;
    return p->children.indexOf(nodeId);
}

void ChildrenModel::refresh() {
    beginResetModel();
    endResetModel();
}
