#include "BlockEngine.h"
#include "ParagraphBlock.h"
#include "DatabaseBlock.h"
#include "FormulaEngine.h"
#include "PermissionEngine.h"
#include <QJsonDocument>
#include <QJsonArray>
#include <QDateTime>
#include <QUuid>
#include <algorithm>
#include <functional>

BlockEngine::BlockEngine(Document *doc, QObject *parent)
    : QObject(parent), m_doc(doc) {}

QString BlockEngine::createBlock(const QString &type, const QString &parentId, int position) {
    if (!m_doc) return {};
    QString effectiveType = type.isEmpty() ? resolveDefaultType() : type;
    QString newId = m_doc->addNode(effectiveType, parentId, position);
    if (newId.isEmpty()) return {};
    return newId;
}

bool BlockEngine::removeBlock(const QString &id) {
    if (!m_doc || id == m_doc->rootId()) return false;

    auto *node = m_doc->node(id);
    if (!node) return false;

    // Consultar veto del IBlock (§5.2, §6.1.2)
    IBlock *blk = resolveBlock(id);
    if (blk) {
        if (!blk->permiteEliminacion()) return false;
        if (!blk->onRemove()) return false;
    }

    // Primer hijo no eliminable — el árbol necesita al menos un hijo
    if (!node->parentId.isEmpty()) {
        DocumentNode *p = m_doc->node(node->parentId);
        if (p && !p->children.isEmpty() && p->children.first() == id)
            return false;
    }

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
    auto *p = m_doc->node(node->parentId);
    if (!p) return {};

    IBlock *blk = resolveBlock(id);
    if (blk && !blk->permiteDivision()) return {};

    int pos = p->children.indexOf(id);
    QString newId = createBlock(node->type, node->parentId, pos + 1);
    return newId;
}

bool BlockEngine::mergeBlock(const QString &id) {
    Q_UNUSED(id);
    // Sprint 1 — placeholder
    return false;
}

static IBlockData *resolveParagraphData(BlockEngine *engine, const QString &blockId) {
    auto *d = engine ? engine->blockData(blockId) : nullptr;
    return d;  // ParagraphData es un IBlockData sin typed specific
}

static DatabaseData *resolveDatabaseData(BlockEngine *engine, const QString &blockId) {
    auto *d = engine ? engine->blockData(blockId) : nullptr;
    return qobject_cast<DatabaseData *>(d);
}

IBlock *BlockEngine::resolveBlock(const QString &id) const {
    if (!m_doc) return nullptr;
    auto *node = m_doc->node(id);
    if (!node) return nullptr;
    auto it = m_blockFactories.find(node->type);
    if (it != m_blockFactories.end()) return it.value();
    return IBlock::create(node->type);
}

QString BlockEngine::focusNext(const QString &currentId) {
    if (!m_doc) return {};
    auto *node = m_doc->node(currentId);
    if (!node) return {};

    auto *parent = m_doc->node(node->parentId);
    if (!parent) return {};

    int idx = parent->children.indexOf(currentId);
    if (idx < 0) return {};

    for (int i = idx + 1, n = parent->children.size(); i < n; ++i) {
        IBlock *blk = resolveBlock(parent->children[i]);
        if (blk && !blk->permiteFoco()) continue;
        return parent->children[i];
    }
    return {};
}

QString BlockEngine::focusPrevious(const QString &currentId) {
    if (!m_doc) return {};
    auto *node = m_doc->node(currentId);
    if (!node) return {};

    auto *parent = m_doc->node(node->parentId);
    if (!parent) return {};

    int idx = parent->children.indexOf(currentId);
    if (idx < 0) return {};

    for (int i = idx - 1; i >= 0; --i) {
        IBlock *blk = resolveBlock(parent->children[i]);
        if (blk && !blk->permiteFoco()) continue;
        return parent->children[i];
    }
    return {};
}

QString BlockEngine::insertBefore(const QString &referenceId) {
    if (!m_doc) return {};
    auto *n = m_doc->node(referenceId);
    if (!n || n->parentId.isEmpty()) return {};
    int pos = m_doc->node(n->parentId)->children.indexOf(referenceId);
    return createBlock(resolveDefaultType(), n->parentId, pos);
}

QString BlockEngine::insertAfter(const QString &referenceId) {
    if (!m_doc) return {};
    auto *n = m_doc->node(referenceId);
    if (!n || n->parentId.isEmpty()) return {};
    auto *p = m_doc->node(n->parentId);
    if (!p) return {};
    return createBlock(resolveDefaultType(), n->parentId, p->children.indexOf(referenceId) + 1);
}

QString BlockEngine::insertBlockAfter(const QString &referenceId, const QString &type) {
    if (!m_doc) return {};
    auto *n = m_doc->node(referenceId);
    if (!n || n->parentId.isEmpty()) return {};
    auto *p = m_doc->node(n->parentId);
    int pos = p->children.indexOf(referenceId);
    return createBlock(type, n->parentId, pos + 1);
}

QString BlockEngine::getNextBlock(const QString &id) const {
    if (!m_doc) return {};
    auto *node = m_doc->node(id);
    if (!node || node->parentId.isEmpty()) return {};
    auto *p = m_doc->node(node->parentId);
    int idx = p->children.indexOf(id);
    return (idx >= 0 && idx + 1 < p->children.size()) ? p->children[idx + 1] : QString();
}

QString BlockEngine::getPreviousBlock(const QString &id) const {
    if (!m_doc) return {};
    auto *node = m_doc->node(id);
    if (!node || node->parentId.isEmpty()) return {};
    auto *p = m_doc->node(node->parentId);
    int idx = p->children.indexOf(id);
    return (idx > 0) ? p->children[idx - 1] : QString();
}

static QJsonObject buildSubtree(const Document *doc, const QString &nodeId) {
    auto *node = doc->node(nodeId);
    QJsonObject obj;
    obj["id"] = nodeId;
    QJsonArray children;
    for (const QString &childId : node->children)
        children.append(buildSubtree(doc, childId));
    if (!children.isEmpty())
        obj["hijos"] = children;
    return obj;
}

QJsonObject BlockEngine::serializeDocument() const {
    QJsonObject out;

    if (!m_doc) return out;

    out["version"] = 1;

    // Document metadata
    QJsonObject docMeta;
    auto *rootNode = m_doc->node(m_doc->rootId());
    docMeta["id"] = m_doc->rootId();
    docMeta["nombre"] = rootNode ? rootNode->displayName : QStringLiteral("Untitled");
    docMeta["creado"] = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
    docMeta["modificado"] = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
    docMeta["etiquetas"] = QJsonArray();
    out["documento"] = docMeta;

    // Blocks data map — walk all nodes
    QJsonObject bloques;
    QStringList allIds;
    std::function<void(const QString&)> collectIds = [&](const QString &nid) {
        allIds.append(nid);
        auto *n = m_doc->node(nid);
        if (n)
            for (const QString &c : n->children)
                collectIds(c);
    };
    collectIds(m_doc->rootId());

    for (const QString &nid : allIds) {
        auto *node = m_doc->node(nid);
        if (!node) continue;
        QJsonObject blockEntry;
        blockEntry["tipo"] = node->type;

        auto dit = m_blockData.constFind(nid);
        if (dit != m_blockData.constEnd()) {
            blockEntry["data"] = dit.value()->serialize();
        } else {
            QJsonObject dataObj;
            if (!node->displayName.isEmpty())
                dataObj["displayName"] = node->displayName;
            blockEntry["data"] = dataObj;
        }

        bloques[nid] = blockEntry;
    }
    out["bloques"] = bloques;

    // Tree structure
    QJsonObject arbol;
    arbol["raizId"] = m_doc->rootId();
    QJsonObject rootSubtree = buildSubtree(m_doc, m_doc->rootId());
    arbol["hijos"] = rootSubtree.value("hijos");
    out["arbol"] = arbol;

    return out;
}

bool BlockEngine::deserializeDocument(const QJsonObject &json) {
    if (!m_doc) return false;
    if (!json.contains("version") || !json.contains("arbol")) return false;

    int version = json["version"].toInt();
    if (version < 1 || version > 1) return false;

    QJsonObject arbol = json["arbol"].toObject();
    QString storedRootId = arbol["raizId"].toString();
    if (storedRootId.isEmpty()) return false;

    // Clear existing block data
    for (auto it = m_blockData.begin(); it != m_blockData.end(); ++it)
        delete it.value();
    m_blockData.clear();

    // Clear document tree and set root ID
    m_doc->clear();
    m_doc->setRootId(storedRootId);

    // Restore root displayName from documento metadata
    if (json.contains("documento")) {
        QJsonObject docMeta = json["documento"].toObject();
        auto *root = m_doc->node(storedRootId);
        if (root)
            root->displayName = docMeta["nombre"].toString();
    }

    QJsonObject bloques = json["bloques"].toObject();

    // Build tree recursively (signals suppressed during bulk build)
    m_doc->blockSignals(true);
    std::function<void(const QString&, const QJsonArray&)> buildNodes;
    buildNodes = [&](const QString &parentId, const QJsonArray &children) {
        for (const auto &childVal : children) {
            QJsonObject childObj = childVal.toObject();
            QString childId = childObj["id"].toString();
            if (childId.isEmpty()) continue;

            QString type = QStringLiteral("paragraph");
            if (bloques.contains(childId))
                type = bloques[childId].toObject()["tipo"].toString();

            m_doc->addNodeWithId(childId, type, parentId, -1);

            QJsonArray childHijos = childObj["hijos"].toArray();
            if (!childHijos.isEmpty())
                buildNodes(childId, childHijos);
        }
    };

    QJsonArray rootChildren = arbol["hijos"].toArray();
    buildNodes(storedRootId, rootChildren);
    m_doc->blockSignals(false);

    // Deserialize block data
    for (auto it = bloques.begin(); it != bloques.end(); ++it) {
        QString nodeId = it.key();
        QJsonObject blockEntry = it.value().toObject();
        QString type = blockEntry["tipo"].toString();
        QJsonObject data = blockEntry["data"].toObject();

        auto *node = m_doc->node(nodeId);
        if (!node) continue;

        if (type == QStringLiteral("document")) {
            if (data.contains("displayName"))
                node->displayName = data["displayName"].toString();
            continue;
        }

        // Skip types without IBlockData (row, cell, etc.)
        IBlock *blk = resolveBlock(nodeId);
        if (!blk) {
            if (data.contains("displayName"))
                node->displayName = data["displayName"].toString();
            continue;
        }

        IBlockData *bd = blockData(nodeId);
        if (bd)
            bd->deserialize(data);
    }

    emit m_doc->structureChanged();
    return true;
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

QString BlockEngine::resolveDefaultType() const {
    return QStringLiteral("paragraph");
}

QStringList BlockEngine::childrenPreorder(const QString &rootId) const {
    QStringList result;
    if (!m_doc) return result;
    auto *node = m_doc->node(rootId);
    if (!node) return result;
    for (const QString &childId : node->children) {
        result.append(childId);
        result.append(childrenPreorder(childId));
    }
    return result;
}

QString BlockEngine::findIdAfter(const QStringList &preorder, const QString &id) {
    int idx = preorder.indexOf(id);
    return (idx >= 0 && idx + 1 < preorder.size()) ? preorder[idx + 1] : QString();
}

QString BlockEngine::findIdBefore(const QStringList &preorder, const QString &id) {
    int idx = preorder.indexOf(id);
    return (idx > 0) ? preorder[idx - 1] : QString();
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
    IBlock *blk = resolveBlock(id);
    if (!blk) return nullptr;
    IBlockData *d = blk->createData(this);
    m_blockData.insert(id, d);
    connect(d, &IBlockData::stateChanged, this, &BlockEngine::blockDataModified);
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

    auto *dd = resolveDatabaseData(this, nodeId);

    // Permission guard — check at engine level per PERMISSIONS_SPEC.md §6
    // This prevents bypassing UI-level guards via direct dispatchEvent calls.
    // TODO: guard currently only covers DatabaseData (dd != nullptr);
    // extend when other block types need role-based permissions (§2.4)
    if (m_permissionEngine && dd) {
        QString op = payload.value("operacion").toString();
        if (eventType == QStringLiteral("structureChanged")) {
            bool needsStructure = (op == QStringLiteral("addColumn")
                || op == QStringLiteral("deleteColumn")
                || op == QStringLiteral("renameColumn")
                || op == QStringLiteral("resizeColumn")
                || op == QStringLiteral("reorderColumns")
                || op == QStringLiteral("setFormula"));
            bool needsWrite = (op == QStringLiteral("addRow")
                || op == QStringLiteral("deleteRow")
                || op == QStringLiteral("setCellValue"));
            if (needsStructure && !m_permissionEngine->canStructure(nodeId)) return false;
            if (needsWrite && !m_permissionEngine->canWrite(nodeId)) return false;
        }
    }

    IBlock *blk = resolveBlock(nodeId);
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
            if (p && !p->children.isEmpty() && p->children.first() == nodeId)
                return true;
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

    // ── Column operations ──

    } else if (op == QStringLiteral("addColumn")) {
        if (!dd) return true;
        QString colType = cmd.value("tipo").toString(QStringLiteral("texto"));
        ColumnDef col;
        col.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        col.name = QStringLiteral("Columna %1").arg(dd->columns.size() + 1);
        col.type = colType;
        col.order = dd->columns.size();
        col.width = 150;
        if (colType == QStringLiteral("formula"))
            col.formula = QString();
        dd->columns.append(col);

        if (colType != QStringLiteral("formula")) {
            auto *dbNode = m_doc->node(nodeId);
            if (dbNode) {
                for (const QString &rowId : dbNode->children) {
                    auto *rowNode = m_doc->node(rowId);
                    if (!rowNode || rowNode->type != QStringLiteral("row")) continue;
                    QString cellId = m_doc->addNode(QStringLiteral("cell"), rowId, rowNode->children.size());
                    m_doc->setDisplayName(cellId, QString());
                }
            }
        }
        emit dd->stateChanged();

    } else if (op == QStringLiteral("deleteColumn")) {
        if (!dd) return true;
        QString colId = cmd.value("columnId").toString();
        int colIdx = -1;
        for (int i = 0; i < dd->columns.size(); ++i) {
            if (dd->columns[i].id == colId) { colIdx = i; break; }
        }
        if (colIdx < 0) return true;
        dd->columns.removeAt(colIdx);

        // Remove corresponding cells from all rows (fixes positional index bug)
        auto *dbNode = m_doc->node(nodeId);
        if (dbNode) {
            for (const QString &rowId : dbNode->children) {
                auto *rowNode = m_doc->node(rowId);
                if (!rowNode || rowNode->type != QStringLiteral("row")) continue;
                if (colIdx < rowNode->children.size()) {
                    QString cellId = rowNode->children[colIdx];
                    m_doc->removeNode(cellId);
                }
            }
        }
        emit dd->stateChanged();

    } else if (op == QStringLiteral("renameColumn")) {
        if (!dd) return true;
        QString colId = cmd.value("columnId").toString();
        QString name = cmd.value("name").toString();
        for (auto &c : dd->columns)
            if (c.id == colId) { c.name = name; break; }
        emit dd->stateChanged();

    } else if (op == QStringLiteral("resizeColumn")) {
        if (!dd) return true;
        QString colId = cmd.value("columnId").toString();
        int w = cmd.value("width").toInt(150);
        for (auto &c : dd->columns)
            if (c.id == colId) { c.width = w; break; }
        emit dd->stateChanged();

    } else if (op == QStringLiteral("reorderColumns")) {
        // Reorder columns AND cells in rows to match
        // Payload: { columnOrder: ["colId1", "colId2", ...] }
        if (!dd) return true;
        QJsonArray newOrder = cmd.value("columnOrder").toArray();
        if (newOrder.size() != dd->columns.size()) return true;
        QList<ColumnDef> reordered;
        for (const auto &v : newOrder) {
            QString cid = v.toString();
            for (auto &c : dd->columns) {
                if (c.id == cid) { reordered.append(c); break; }
            }
        }
        if (reordered.size() != dd->columns.size()) {
            emit dd->stateChanged();
            return true;
        }

        // Save old columns before reassigning (needed for columnId→cellId remapping)
        QList<ColumnDef> oldColumns = dd->columns;
        dd->columns = reordered;

        // Reorder cells in each row to match new column order
        auto *dbNode = m_doc->node(nodeId);
        if (dbNode) {
            for (const QString &rowId : dbNode->children) {
                auto *rowNode = m_doc->node(rowId);
                if (!rowNode || rowNode->type != QStringLiteral("row")) continue;
                QList<QString> oldCellOrder = rowNode->children;

                // Map old columnId → cellId (not positional index)
                QHash<QString, QString> colIdToCell;
                for (int i = 0; i < oldCellOrder.size() && i < oldColumns.size(); ++i)
                    colIdToCell[oldColumns[i].id] = oldCellOrder[i];

                // Build new cell order matching new column order
                QStringList newCellOrder;
                for (const auto &col : dd->columns)
                    newCellOrder.append(colIdToCell.value(col.id));

                // Re-insert cells in new order (remove and re-add)
                for (const QString &cellId : oldCellOrder)
                    m_doc->removeNode(cellId);
                for (int i = 0; i < newCellOrder.size(); ++i) {
                    QString newCellId = m_doc->addNode(QStringLiteral("cell"), rowId, i);
                    auto *oldCellNode = m_doc->node(newCellOrder[i]);
                    if (oldCellNode)
                        m_doc->setDisplayName(newCellId, oldCellNode->displayName);
                }
            }
        }
        emit dd->stateChanged();

    } else if (op == QStringLiteral("setFormula")) {
        if (!dd) return true;
        QString colId = cmd.value("columnId").toString();
        QString formula = cmd.value("formula").toString();
        for (auto &c : dd->columns)
            if (c.id == colId) { c.formula = formula; break; }
        emit dd->stateChanged();

    // ── Row operations ──

    } else if (op == QStringLiteral("addRow")) {
        if (!dd) return true;
        auto *dbNode = m_doc->node(nodeId);
        if (!dbNode) return true;
        QString rowId = m_doc->addNode(QStringLiteral("row"), nodeId, dbNode->children.size());
        // Create cells for each non-formula column
        for (const auto &col : dd->columns) {
            if (col.type != QStringLiteral("formula")) {
                QString cellId = m_doc->addNode(QStringLiteral("cell"), rowId, 0);
                m_doc->setDisplayName(cellId, QString());
            }
        }
        emit dd->stateChanged();

    } else if (op == QStringLiteral("deleteRow")) {
        if (!dd) return true;
        QString rowId = cmd.value("rowId").toString();
        // Remove all cell children first
        auto *rowNode = m_doc->node(rowId);
        if (rowNode) {
            QList<QString> cells = rowNode->children;
            for (const QString &cellId : cells)
                m_doc->removeNode(cellId);
        }
        m_doc->removeNode(rowId);
        emit dd->stateChanged();

    } else if (op == QStringLiteral("setCellValue")) {
        QString rowId = cmd.value("rowId").toString();
        QString colId = cmd.value("colId").toString();
        QString value = cmd.value("value").toString();
        auto *rowNode = m_doc->node(rowId);
        if (!rowNode || rowNode->type != QStringLiteral("row")) return true;
        if (!dd) return true;
        // Find cell index by column ID
        // NOTE: positional invariant rowNode->children[i] ↔ columns[i] is maintained
        // by deleteColumn and reorderColumns; revisit if cell-column association
        // needs to survive independent mutations
        int colIdx = -1;
        for (int i = 0; i < dd->columns.size(); ++i) {
            if (dd->columns[i].id == colId) { colIdx = i; break; }
        }
        if (colIdx < 0 || colIdx >= rowNode->children.size()) return true;
        QString cellId = rowNode->children[colIdx];
        m_doc->setDisplayName(cellId, value);
        emit dd->stateChanged();
    }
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

    auto dit = m_blockData.constFind(id);
    if (dit != m_blockData.constEnd()) {
        o = dit.value()->serialize();
    } else {
        IBlock *blk = const_cast<BlockEngine*>(this)->resolveBlock(id);
        if (blk) {
            IBlockData *d = blk->createData(const_cast<BlockEngine*>(this));
            const_cast<BlockEngine*>(this)->m_blockData.insert(id, d);
            o = d->serialize();
        } else {
            o["type"] = node->type;
            o["displayName"] = node->displayName;
        }
    }

    // Para database: incluir rows desde el árbol de nodos
    if (node->type == QStringLiteral("database")) {
        auto *dd = resolveDatabaseData(const_cast<BlockEngine*>(this), id);

        // Permission guard: deny read if user lacks Read grant on this node
        if (m_permissionEngine && dd && !m_permissionEngine->canRead(id))
            return QStringLiteral("{}");

        QJsonArray rowsArr;
        for (const QString &childId : node->children) {
            auto *rowNode = m_doc->node(childId);
            if (!rowNode || rowNode->type != QStringLiteral("row")) continue;
            QJsonObject rowObj;
            rowObj["id"] = rowNode->id;
            QJsonObject values;

            // Paso 1: recoger valores crudos y construir mapa nombre→valor
            QHash<QString, QVariant> valuesByName;
            int colIdx = 0;
            for (const QString &cellId : rowNode->children) {
                auto *cellNode = m_doc->node(cellId);
                if (!cellNode || cellNode->type != QStringLiteral("cell")) continue;
                QString key;
                if (dd && colIdx < dd->columns.size())
                    key = dd->columns[colIdx].id;
                else
                    key = QString::number(colIdx);
                values[key] = cellNode->displayName;

                if (dd && colIdx < dd->columns.size())
                    valuesByName[dd->columns[colIdx].name] = cellNode->displayName;
                ++colIdx;
            }

            // Paso 2: evaluar fórmulas y reemplazar valores
            if (dd) {
                for (int colIdx = 0; colIdx < dd->columns.size(); ++colIdx) {
                    const auto &col = dd->columns[colIdx];
                    if (col.type == QStringLiteral("formula") && !col.formula.isEmpty()) {
                        QVariant result = FormulaEngine::evaluate(col.formula, valuesByName);
                        values[col.id] = result.toString();
                        valuesByName[col.name] = result;
                    }
                }
            }

            rowObj["values"] = values;
            rowsArr.append(rowObj);
        }
        o["rows"] = rowsArr;
    }

    return QString::fromUtf8(QJsonDocument(o).toJson(QJsonDocument::Compact));
}