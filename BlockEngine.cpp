#include "BlockEngine.h"
#include "ParagraphBlock.h"
#include "DatabaseBlock.h"
#include <QJsonDocument>
#include <QUuid>
#include <algorithm>

BlockEngine::BlockEngine(Document *doc, QObject *parent)
    : QObject(parent)
    , m_doc(doc)
{
}

QString BlockEngine::resolveDefaultType() const {
    // Por ahora: párrafo
    return QStringLiteral("paragraph");
}

QString BlockEngine::createBlock(const QString &type, const QString &parentId, int position) {
    if (!m_doc) return {};
    QString effectiveType = type.isEmpty() ? resolveDefaultType() : type;
    QString newId = m_doc->addNode(effectiveType, parentId, position);
    if (newId.isEmpty()) return {};
    return newId;
}

bool BlockEngine::removeBlock(const QString &id) {
    if (!m_doc || id == m_doc->rootId()) return false;
    auto *d = m_blockData.take(id);
    delete d;
    return m_doc->removeNode(id);
}

QString BlockEngine::duplicateBlock(const QString &id) {
    if (!m_doc) return {};
    auto *node = m_doc->node(id);
    if (!node) return {};
    if (node->parentId.isEmpty()) return {};
    int pos = m_doc->node(node->parentId)->children.indexOf(id);
    return createBlock(node->type, node->parentId, pos + 1);
}

bool BlockEngine::moveBlock(const QString &id, const QString &newParentId, int position) {
    if (!m_doc) return false;
    return m_doc->moveNode(id, newParentId, position);
}

QString BlockEngine::splitBlock(const QString &id, const QJsonObject &payload) {
    if (!m_doc) return {};
    auto *node = m_doc->node(id);
    if (!node || node->parentId.isEmpty()) return {};
    int pos = m_doc->node(node->parentId)->children.indexOf(id);
    // Por ahora: split crea un bloque del mismo tipo.
    // Comentado: los bloques del tipo "database" no deberían dividirse; el dispatcher
    // lo negaría vía IBlock::permiteDivision(). Aquí lo aplicamos dentro del dispatcher.
    QString newId = createBlock(node->type, node->parentId, pos + 1);
    Q_UNUSED(payload);
    return newId;
}

bool BlockEngine::mergeBlock(const QString &id) {
    if (!m_doc) return false;
    auto *node = m_doc->node(id);
    if (!node) return false;
    // Por simplificar: merge simplemente remueve el bloque; el bloque destino absorbe
    // (asume que el IBlock destino ya hizo la fusión en su IBlockData).
    auto *parent = m_doc->node(node->parentId);
    if (!parent) return false;
    int idx = parent->children.indexOf(id);
    if (idx < 0 || idx >= parent->children.size() - 1) return false;
    QString nextId = parent->children.at(idx + 1);
    Q_UNUSED(nextId);
    // La fusión del contenido depende del bloque
    return m_doc->removeNode(id);
}

QStringList BlockEngine::childrenPreorder(const QString &rootId) const {
    QStringList out;
    if (!m_doc) return out;
    std::function<void(const QString &)> walk = [&](const QString &idIn) {
        out.append(idIn);
        const DocumentNode *n = m_doc->node(idIn);
        if (!n) return;
        for (const QString &c : n->children)
            walk(c);
    };
    walk(rootId);
    return out;
}

QString BlockEngine::findIdAfter(const QStringList &preorder, const QString &id) {
    int idx = preorder.indexOf(id);
    if (idx < 0 || idx >= preorder.size() - 1) return {};
    return preorder.at(idx + 1);
}

QString BlockEngine::findIdBefore(const QStringList &preorder, const QString &id) {
    int idx = preorder.indexOf(id);
    if (idx <= 0) return {};
    return preorder.at(idx - 1);
}

QString BlockEngine::focusNext(const QString &currentId) {
    auto list = childrenPreorder(m_doc->rootId());
    QString next = findIdAfter(list, currentId);
    if (next.isEmpty()) return currentId;
    setFocus(next);
    return next;
}

QString BlockEngine::focusPrevious(const QString &currentId) {
    auto list = childrenPreorder(m_doc->rootId());
    QString prev = findIdBefore(list, currentId);
    if (prev.isEmpty()) return currentId;
    setFocus(prev);
    return prev;
}

QString BlockEngine::getNextBlock(const QString &id) const {
    return findIdAfter(childrenPreorder(m_doc->rootId()), id);
}

QString BlockEngine::getPreviousBlock(const QString &id) const {
    return findIdBefore(childrenPreorder(m_doc->rootId()), id);
}

QString BlockEngine::insertBefore(const QString &referenceId) {
    if (!m_doc) return {};
    auto *n = m_doc->node(referenceId);
    if (!n || n->parentId.isEmpty()) return {};
    auto *p = m_doc->node(n->parentId);
    int pos = p->children.indexOf(referenceId);
    return createBlock(resolveDefaultType(), n->parentId, pos);
}

QString BlockEngine::insertAfter(const QString &referenceId) {
    return insertBlockAfter(referenceId, resolveDefaultType());
}

QString BlockEngine::insertBlockAfter(const QString &referenceId, const QString &type) {
    if (!m_doc) return {};
    auto *n = m_doc->node(referenceId);
    if (!n || n->parentId.isEmpty()) return {};
    auto *p = m_doc->node(n->parentId);
    int pos = p->children.indexOf(referenceId);
    return createBlock(type, n->parentId, pos + 1);
}

QJsonObject BlockEngine::serializeDocument() const {
    // Estructura vacía; los IBlock concretos exponen serialize en su IBlockData.
    QJsonObject out;
    out["rootId"] = m_doc->rootId();
    return out;
}

bool BlockEngine::deserializeDocument(const QJsonObject &json) {
    Q_UNUSED(json);
    return false;
}

void BlockEngine::setFocus(const QString &id) {
    if (id == m_focusedId) return;
    m_focusedId = id;
    emit focusChanged(id);
}

void BlockEngine::setSelection(const QStringList &ids) {
    m_selection = ids;
    emit selectionChanged();
}

bool BlockEngine::validatePosition(const QString &parentId) const {
    return m_doc && m_doc->node(parentId);
}

QStringList BlockEngine::getAncestors(const QString &id) const {
    return m_doc ? m_doc->ancestors(id) : QStringList{};
}

void BlockEngine::registerBlock(const QString &type, IBlock *factory) {
    m_blockFactories.insert(type, factory);
}

IBlockData *BlockEngine::blockData(const QString &id) {
    if (!m_doc) return nullptr;
    auto *node = m_doc->node(id);
    if (!node) return nullptr;
    auto dit = m_blockData.constFind(id);
    if (dit != m_blockData.constEnd())
        return dit.value();
    IBlock *blk = nullptr;
    auto it = m_blockFactories.find(node->type);
    if (it != m_blockFactories.end())
        blk = it.value();
    else
        blk = IBlock::create(node->type);
    if (!blk) return nullptr;
    IBlockData *d = blk->createData(this);
    m_blockData.insert(id, d);
    return d;
}

void BlockEngine::setBlockContent(const QString &id, const QString &text) {
    IBlockData *d = blockData(id);
    if (!d) return;
    if (auto *pd = qobject_cast<ParagraphData *>(d)) {
        pd->content = text;
        emit pd->stateChanged();
    }
}

QStringList BlockEngine::registeredBlockTypes() const {
    return IBlock::registeredTypes();
}

bool BlockEngine::dispatchEvent(const QString &nodeId, const QString &eventType,
                                const QJsonObject &payload) {
    if (!m_doc) return false;
    auto *node = m_doc->node(nodeId);
    if (!node) return false;

    IBlock *blk = nullptr;
    auto it = m_blockFactories.find(node->type);
    if (it != m_blockFactories.end())
        blk = it.value();
    else
        blk = IBlock::create(node->type);  // BlockRegistry estático
    if (!blk) return false;

    QStringList ancestors = getAncestors(nodeId);
    QJsonObject cmd = blk->manejarEvento(nodeId, eventType,
                                         QStringLiteral("delivery"), payload, ancestors);
    QString op = cmd.value("operacion").toString();
    if (op == QStringLiteral("splitBlock")) {
        QString newId = splitBlock(nodeId, cmd.value("payload").toObject());
        if (!newId.isEmpty()) setFocus(newId);
    } else if (op == QStringLiteral("removeBlock")) {
        if (!m_doc) return false;
        DocumentNode *n = m_doc->node(nodeId);
        if (n && !n->parentId.isEmpty()) {
            DocumentNode *p = m_doc->node(n->parentId);
            if (p && p->children.size() > 0 && p->children.first() == nodeId)
                return true; // first child — preserve
        }
        QString nextId = getPreviousBlock(nodeId);
        if (!nextId.isEmpty()) {
            removeBlock(nodeId);
            setFocus(nextId);
        }
    } else if (op == QStringLiteral("focusNext")) {
        focusNext(nodeId);
    } else if (op == QStringLiteral("focusPrevious")) {
        focusPrevious(nodeId);
    } else if (op == QStringLiteral("insertAfter")) {
        QString newId = insertAfter(nodeId);
        if (!newId.isEmpty()) setFocus(newId);
    }
    // Para addColumn, contentChanged, etc. no se necesita acción estructural
    // del motor — el IBlock ya modificó sus datos en manejarEvento.
    return true;
}

QString BlockEngine::dispatchKeyReturn(const QString &nodeId) {
    dispatchEvent(nodeId, QStringLiteral("keyReturn"));
    return getFocus();
}

QString BlockEngine::dispatchKeyBackspace(const QString &nodeId) {
    dispatchEvent(nodeId, QStringLiteral("keyBackspace"));
    return getFocus();
}

QString BlockEngine::dispatchKeyFocusPrevious(const QString &nodeId) {
    dispatchEvent(nodeId, QStringLiteral("keyUp"));
    return getFocus();
}

QString BlockEngine::dispatchKeyFocusNext(const QString &nodeId) {
    dispatchEvent(nodeId, QStringLiteral("keyDown"));
    return getFocus();
}

QString BlockEngine::blockDataJson(const QString &id) const {
    auto *node = m_doc ? m_doc->node(id) : nullptr;
    if (!node) return QStringLiteral("{}");

    QJsonObject o;

    // Serializar IBlockData si existe
    auto dit = m_blockData.constFind(id);
    if (dit != m_blockData.constEnd()) {
        o = dit.value()->serialize();
    } else {
        // Crear datos si no existen para tipos conocidos
        auto it = m_blockFactories.find(node->type);
        IBlock *blk = (it != m_blockFactories.end()) ? it.value() : nullptr;
        if (blk) {
            IBlockData *d = blk->createData(const_cast<BlockEngine*>(this));
            const_cast<BlockEngine*>(this)->m_blockData.insert(id, d);
            o = d->serialize();
        } else {
            o["type"] = node->type;
            o["displayName"] = node->displayName;
        }
    }

    // Para database: incluir rows desde el árbol
    if (node->type == QStringLiteral("database")) {
        QJsonArray rowsArr;
        for (const QString &childId : node->children) {
            auto *rowNode = m_doc->node(childId);
            if (!rowNode || rowNode->type != QStringLiteral("row")) continue;
            QJsonObject rowObj;
            rowObj["id"] = rowNode->id;
            QJsonObject values;
            int colIdx = 0;
            for (const QString &cellId : rowNode->children) {
                auto *cellNode = m_doc->node(cellId);
                if (!cellNode || cellNode->type != QStringLiteral("cell")) continue;
                values[QString::number(colIdx)] = cellNode->displayName;
                ++colIdx;
            }
            rowObj["values"] = values;
            rowsArr.append(rowObj);
        }
        o["rows"] = rowsArr;
    }

    return QString::fromUtf8(QJsonDocument(o).toJson(QJsonDocument::Compact));
}

static DatabaseData *resolveDatabaseData(BlockEngine *engine, const QString &blockId) {
    auto *d = engine ? engine->blockData(blockId) : nullptr;
    return qobject_cast<DatabaseData *>(d);
}

QString BlockEngine::databaseAddColumn(const QString &blockId, const QString &tipo) {
    QString effectiveType = tipo.isEmpty() ? QStringLiteral("text") : tipo;
    QJsonObject payload;
    payload["tipo"] = effectiveType;
    payload["operacion"] = QStringLiteral("addColumn");
    dispatchEvent(blockId, QStringLiteral("structureChanged"), payload);
    return blockDataJson(blockId);
}

QString BlockEngine::databaseDeleteColumn(const QString &blockId, const QString &columnId) {
    auto *dd = resolveDatabaseData(this, blockId);
    if (!dd) return blockDataJson(blockId);
    dd->columns.erase(std::remove_if(dd->columns.begin(), dd->columns.end(),
        [&](const ColumnDef &c) { return c.id == columnId; }), dd->columns.end());
    emit dd->stateChanged();
    return blockDataJson(blockId);
}

QString BlockEngine::databaseRenameColumn(const QString &blockId, const QString &columnId, const QString &newName) {
    auto *dd = resolveDatabaseData(this, blockId);
    if (!dd) return blockDataJson(blockId);
    for (auto &c : dd->columns)
        if (c.id == columnId) { c.name = newName; break; }
    emit dd->stateChanged();
    return blockDataJson(blockId);
}

QString BlockEngine::databaseResizeColumn(const QString &blockId, const QString &columnId, int newWidth) {
    auto *dd = resolveDatabaseData(this, blockId);
    if (!dd) return blockDataJson(blockId);
    for (auto &c : dd->columns)
        if (c.id == columnId) { c.width = newWidth; break; }
    emit dd->stateChanged();
    return blockDataJson(blockId);
}
