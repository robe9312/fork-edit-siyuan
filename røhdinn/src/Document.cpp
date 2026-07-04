#include "Document.h"

Document::Document(QObject *parent) : QObject(parent) {
    // Raíz del documento: es un bloque contenedor, normalmente dedicado.
    m_rootId = QUuid::createUuid().toString(QUuid::Id128);
    auto *root = new DocumentNode;
    root->id = m_rootId;
    root->type = QStringLiteral("document");
    root->parentId.clear();
    m_nodes.insert(m_rootId, root);
}

const DocumentNode *Document::node(const QString &id) const {
    return m_nodes.value(id, nullptr);
}

DocumentNode *Document::node(const QString &id) {
    return m_nodes.value(id, nullptr);
}

QStringList Document::ancestors(const QString &id) const {
    QStringList out;
    const DocumentNode *cur = node(id);
    while (cur && !cur->parentId.isEmpty()) {
        out.prepend(cur->parentId);
        cur = node(cur->parentId);
    }
    return out;
}

QString Document::addNode(const QString &type, const QString &parentId, int position) {
    DocumentNode *parent = node(parentId);
    if (!parent) return {};
    QString newId = QUuid::createUuid().toString(QUuid::Id128);
    return addNodeWithId(newId, type, parentId, position);
}

QString Document::addNodeWithId(const QString &id, const QString &type,
                                 const QString &parentId, int position) {
    DocumentNode *parent = node(parentId);
    if (!parent) return {};
    if (m_nodes.contains(id)) return {};
    auto *n = new DocumentNode;
    n->id = id;
    n->type = type;
    n->parentId = parentId;
    if (position < 0 || position > parent->children.size())
        position = parent->children.size();
    n->indexInParent = position;
    m_nodes.insert(id, n);
    parent->children.insert(position, id);
    rebuildIndexes();
    emit structureChanged();
    return id;
}

void Document::setDisplayName(const QString &nodeId, const QString &name) {
    DocumentNode *n = node(nodeId);
    if (!n) return;
    if (n->displayName != name) {
        n->displayName = name;
        emit structureChanged();
    }
}

bool Document::removeNode(const QString &id) {
    if (id == m_rootId) return false;
    DocumentNode *n = node(id);
    if (!n) return false;
    // Elimina toda su descendencia
    QStringList toRemove;
    std::function<void(QString)> gather = [&](const QString &idIn) {
        DocumentNode *cur = node(idIn);
        if (!cur) return;
        toRemove.append(idIn);
        for (const QString &c : cur->children)
            gather(c);
    };
    gather(id);
    // Desadjuntar del padre
    DocumentNode *parent = node(n->parentId);
    if (parent) parent->children.removeAll(id);
    for (const QString &rid : std::as_const(toRemove)) {
        DocumentNode *cur = node(rid);
        delete cur;
        m_nodes.remove(rid);
    }
    rebuildIndexes();
    emit structureChanged();
    return true;
}

bool Document::moveNode(const QString &id, const QString &newParentId, int position) {
    if (id == m_rootId) return false;
    DocumentNode *n = node(id);
    DocumentNode *newParent = node(newParentId);
    if (!n || !newParent) return false;
    // Prohibido mover un nodo dentro de sí mismo o de su descendencia
    if (isAncestor(id, newParentId)) return false;
    DocumentNode *oldParent = node(n->parentId);
    if (!oldParent) return false;
    oldParent->children.removeAll(id);
    if (position < 0 || position > newParent->children.size())
        position = newParent->children.size();
    newParent->children.insert(position, id);
    n->parentId = newParentId;
    rebuildIndexes();
    emit structureChanged();
    return true;
}

bool Document::isAncestor(const QString &maybeAncestorId, const QString &descendantId) const {
    if (maybeAncestorId.isEmpty() || descendantId.isEmpty()) return false;
    const DocumentNode *cur = node(descendantId);
    while (cur && !cur->parentId.isEmpty()) {
        if (cur->parentId == maybeAncestorId) return true;
        cur = node(cur->parentId);
    }
    return false;
}

void Document::setRootId(const QString &newId) {
    if (newId == m_rootId || newId.isEmpty()) return;
    auto *root = m_nodes.take(m_rootId);
    if (!root) return;
    QString oldId = m_rootId;
    m_rootId = newId;
    root->id = newId;
    m_nodes.insert(newId, root);
    for (auto it = m_nodes.begin(); it != m_nodes.end(); ++it) {
        if (it.value()->parentId == oldId)
            it.value()->parentId = newId;
    }
    rebuildIndexes();
    emit structureChanged();
}

void Document::clear() {
    QList<QString> toRemove;
    for (auto it = m_nodes.begin(); it != m_nodes.end(); ++it) {
        if (it.key() != m_rootId)
            toRemove.append(it.key());
    }
    for (const QString &id : toRemove) {
        delete m_nodes.value(id);
        m_nodes.remove(id);
    }
    auto *root = m_nodes.value(m_rootId);
    if (root) {
        root->children.clear();
        root->type = QStringLiteral("document");
        root->displayName.clear();
    }
    rebuildIndexes();
    emit structureChanged();
}

void Document::rebuildIndexes() {
    for (auto it = m_nodes.begin(); it != m_nodes.end(); ++it) {
        DocumentNode *n = it.value();
        DocumentNode *p = node(n->parentId);
        n->parent = p;
        if (p) {
            int idx = p->children.indexOf(n->id);
            n->indexInParent = idx;
        } else {
            n->indexInParent = -1;
        }
    }
}
