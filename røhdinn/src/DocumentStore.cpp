#include "DocumentStore.h"
#include "BlockEngine.h"
#include "PersistenceEngine.h"
#include "PermissionEngine.h"
#include <QJsonDocument>
#include <QJsonObject>

DocumentStore::DocumentStore(QObject *parent)
    : QObject(parent)
    , m_document(new Document(this))
    , m_blockEngine(new BlockEngine(m_document, this))
{
    m_document->setParent(this);
    m_blockEngine->setParent(this);
    connect(m_document, &Document::structureChanged, this, &DocumentStore::rebuildPagesFromDoc);
    connect(m_blockEngine, &BlockEngine::blockDataModified, this, &DocumentStore::onDataModified);

    m_autoSaveTimer.setSingleShot(true);
    m_autoSaveTimer.setInterval(500);
    connect(&m_autoSaveTimer, &QTimer::timeout, this, &DocumentStore::saveToPersistence);

    // Crea una página inicial. La página ya añade su primer párrafo internamente.
    QString initialPage = createPage("Bienvenido");
    setCurrentPage(initialPage);

    // Cuando se cambia de página, enfocamos el primer bloque disponible.
    connect(this, &DocumentStore::currentPageChanged, this, &DocumentStore::onPageChanged);
}

const PageData *DocumentStore::findPage(const QString &id) const {
    for (const PageData &p : m_pages)
        if (p.id == id)
            return &p;
    return nullptr;
}

QStringList DocumentStore::searchPages(const QString &query) const {
    QStringList r;
    for (const PageData &p : m_pages) {
        if (query.isEmpty() || p.name.contains(query, Qt::CaseInsensitive))
            r.append(p.id);
    }
    return r;
}

QList<BlockData> DocumentStore::blocksForPage(const QString &pageId) const {
    QList<BlockData> r;
    DocumentNode *p = m_document->node(pageId);
    if (!p) return r;
    for (const QString &id : p->children) {
        DocumentNode *n = m_document->node(id);
        if (!n) continue;
        BlockData b;
        b.id = n->id;
        b.type = n->type;
        // Contenido se mantiene fuera del árbol como datos del bloque;
        // por simplicidad inicial, codificamos "content" en IBlockData o lo
        // tomamos de metadata del nodo si existe. Aquí devolvemos vacío.
        b.content = QString();
        r.append(b);
    }
    return r;
}

QString DocumentStore::pageName(const QString &id) const {
    auto *p = findPage(id);
    return p ? p->name : QString();
}

QString DocumentStore::createPage(const QString &name) {
    if (!m_document) return {};
    QString newId = m_document->addNode(QStringLiteral("page"), m_document->rootId(), -1);
    if (newId.isEmpty()) return {};
    if (m_currentPageId.isEmpty())
        m_currentPageId = newId;
    DocumentStore::setDisplayNamePublic(newId, name.isEmpty() ? QStringLiteral("Página sin título") : name);
    // Cada página arranca con un párrafo vacío.
    addBlock(newId, QString());
    return newId;
}

void DocumentStore::deletePage(const QString &id) {
    if (id.isEmpty() || id == m_document->rootId()) return;
    if (id == m_currentPageId) {
        QString next = focusNextPageId(id);
        m_currentPageId = next;
        emit currentPageChanged(m_currentPageId);
    }
    m_document->removeNode(id);
}

void DocumentStore::renamePage(const QString &id, const QString &name) {
    if (!m_document) return;
    DocumentStore::setDisplayNamePublic(id, name);
}

void DocumentStore::setCurrentPage(const QString &id) {
    if (id == m_currentPageId) return;
    if (!findPage(id)) return;
    m_currentPageId = id;
    emit currentPageChanged(id);
}

QString DocumentStore::addBlock(const QString &pageId, const QString &afterId) {
    DocumentNode *page = m_document->node(pageId);
    if (!page) return {};
    int pos = -1;
    if (!afterId.isEmpty()) {
        pos = page->children.indexOf(afterId);
        if (pos < 0) return {};
        pos += 1; // insertar después del afterId
    } else {
        pos = page->children.size();
    }
    return m_blockEngine->createBlock(QStringLiteral("paragraph"), pageId, pos);
}

void DocumentStore::removeBlock(const QString &pageId, const QString &blockId) {
    if (!m_document->node(blockId)) return;
    m_blockEngine->removeBlock(blockId);
    Q_UNUSED(pageId);
}

void DocumentStore::updateBlockContent(const QString &pageId, const QString &blockId,
                                       const QString &content) {
    // Sprint1 keep-it-simple: persistir contenido en metadatos en la lista
    // auxiliar o como dato del documento. Por ahora, omitimos persistencia del
    // texto al cerrar la app y sólo lo propagamos al modelo (BlockModel).
    Q_UNUSED(pageId);
    Q_UNUSED(blockId);
    Q_UNUSED(content);
    emit blocksChanged(pageId);
}

void DocumentStore::setPersistenceEngine(PersistenceEngine *pe) {
    m_persistence = pe;
}

bool DocumentStore::loadFromPersistence(const QString &persistenceKey) {
    if (!m_persistence) return false;
    if (!m_persistence->exists(persistenceKey)) return false;

    QJsonObject data = m_persistence->load(persistenceKey);
    if (data.isEmpty()) return false;

    // Deserialize document tree + block data
    if (!m_blockEngine->deserializeDocument(data)) return false;

    // Restore permissions if present
    if (m_permissionEngine && data.contains("permisos"))
        m_permissionEngine->deserialize(data["permisos"].toObject());

    // Rebuild page list from deserialized tree
    rebuildPagesFromDoc();

    // Set first page as current
    if (!m_pages.isEmpty())
        setCurrentPage(m_pages.first().id);

    return true;
}

void DocumentStore::saveToPersistence() {
    if (!m_persistence) return;
    if (!m_document) return;

    QJsonObject data = m_blockEngine->serializeDocument();

    // Include permission data if available
    if (m_permissionEngine)
        data["permisos"] = m_permissionEngine->serialize();

    QString key = m_persistenceKey.isEmpty() ? m_document->rootId() : m_persistenceKey;
    m_persistence->save(key, data);
}

void DocumentStore::onDataModified() {
    if (m_persistence)
        m_autoSaveTimer.start();
}

void DocumentStore::rebuildPagesFromDoc() {
    QList<PageData> next;
    DocumentNode *root = m_document->node(m_document->rootId());
    if (!root) {
        m_pages = next;
        emit pagesChanged();
        return;
    }
    for (const QString &id : root->children) {
        DocumentNode *n = m_document->node(id);
        if (!n || n->type != QStringLiteral("page")) continue;
        PageData p;
        p.id = n->id;
        p.name = n->displayName.isEmpty() ? QStringLiteral("Página") : n->displayName;
        next.append(p);
    }
    m_pages = next;
    emit pagesChanged();
}

void DocumentStore::setDisplayNamePublic(const QString &id, const QString &name) {
    m_document->setDisplayName(id, name);
}

QString DocumentStore::focusNextPageId(const QString &id) const {
    for (int i = 0; i < m_pages.size(); ++i) {
        if (m_pages.at(i).id == id) {
            if (i + 1 < m_pages.size()) return m_pages.at(i + 1).id;
            if (m_pages.size() >= 1) return m_pages.first().id;
        }
    }
    return {};
}

void DocumentStore::rebuildBlocksForPage(const QString &pageId) {
    emit blocksChanged(pageId);
}

void DocumentStore::onPageChanged() {
    DocumentNode *page = m_document->node(m_currentPageId);
    if (!page) return;
    if (page->children.isEmpty()) return;
    const QString first = page->children.first();
    m_blockEngine->setFocus(first);
}
