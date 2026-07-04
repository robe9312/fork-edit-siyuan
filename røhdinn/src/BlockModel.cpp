#include "BlockModel.h"
#include "DocumentStore.h"

BlockModel::BlockModel(DocumentStore *store, QObject *parent)
    : QAbstractListModel(parent)
    , m_store(store)
{
    m_currentPageId = m_store->currentPageId();
    syncFromStore(m_currentPageId);
    connect(m_store, &DocumentStore::currentPageChanged,
            this, &BlockModel::onCurrentPageChanged);
}

int BlockModel::rowCount(const QModelIndex &parent) const {
    if (parent.isValid()) return 0;
    return m_blocks.size();
}

int BlockModel::blockCount() const {
    return m_blocks.size();
}

QVariant BlockModel::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || index.row() >= m_blocks.size()) return {};
    const auto &b = m_blocks[index.row()];
    switch (role) {
    case BlockIdRole:  return b.id;
    case TypeRole:     return b.type;
    case ContentRole:  return b.content;
    case IsFirstRole:  return index.row() == 0;
    }
    return {};
}

QHash<int, QByteArray> BlockModel::roleNames() const {
    return {
        {BlockIdRole,  "blockId"},
        {TypeRole,     "type"},
        {ContentRole,  "content"},
        {IsFirstRole,  "isFirst"}
    };
}

QString BlockModel::blockIdAt(int row) const {
    if (row < 0 || row >= m_blocks.size()) return {};
    return m_blocks[row].id;
}

int BlockModel::blockRow(const QString &blockId) const {
    for (int i = 0; i < m_blocks.size(); ++i)
        if (m_blocks[i].id == blockId) return i;
    return -1;
}

QString BlockModel::addBlock(const QString &currentPageId, const QString &afterBlockId) {
    int row = -1;
    for (int i = 0; i < m_blocks.size(); ++i)
        if (m_blocks[i].id == afterBlockId) { row = i; break; }

    QString newId = m_store->addBlock(currentPageId, afterBlockId);
    if (newId.isEmpty()) return {};

    QList<BlockData> pageBlocks = m_store->blocksForPage(currentPageId);
    QString newType = QStringLiteral("paragraph");
    for (const auto &b : pageBlocks)
        if (b.id == newId) { newType = b.type; break; }

    int insertRow = (row >= 0) ? row + 1 : m_blocks.size();
    beginInsertRows({}, insertRow, insertRow);
    m_blocks.append({newId, newType, QString()});
    endInsertRows();
    emit blockCountChanged();
    return newId;
}

void BlockModel::removeBlock(const QString &currentPageId, const QString &blockId) {
    if (m_blocks.size() <= 1) return;

    int row = -1;
    for (int i = 0; i < m_blocks.size(); ++i)
        if (m_blocks[i].id == blockId) { row = i; break; }
    if (row < 0) return;

    m_store->removeBlock(currentPageId, blockId);

    beginRemoveRows({}, row, row);
    m_blocks.removeAt(row);
    endRemoveRows();
    emit blockCountChanged();
}

void BlockModel::updateContent(const QString &currentPageId, const QString &blockId,
                                const QString &content) {
    m_store->updateBlockContent(currentPageId, blockId, content);

    for (int i = 0; i < m_blocks.size(); ++i) {
        if (m_blocks[i].id == blockId) {
            m_blocks[i].content = content;
            emit dataChanged(index(i), index(i), {ContentRole});
            return;
        }
    }
}

void BlockModel::onCurrentPageChanged(const QString &pageId) {
    m_currentPageId = pageId;
    beginResetModel();
    syncFromStore(pageId);
    endResetModel();
    emit blockCountChanged();
}

void BlockModel::syncFromStore(const QString &pageId) {
    m_blocks.clear();
    QList<BlockData> pageBlocks = m_store->blocksForPage(pageId);
    for (const auto &b : pageBlocks)
        m_blocks.append({b.id, b.type, b.content});
}