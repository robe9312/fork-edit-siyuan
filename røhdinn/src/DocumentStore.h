#pragma once
#include <QObject>
#include <QString>
#include <QStringList>
#include <QList>
#include <QTimer>
#include "Document.h"
#include "BlockEngine.h"

class PersistenceEngine;
class PermissionEngine;

struct PageData {
    QString id;
    QString name;
};

struct BlockData {
    QString id;
    QString type;
    QString content;
};

class DocumentStore : public QObject {
    Q_OBJECT
    Q_PROPERTY(int pageCount READ pageCount NOTIFY pagesChanged)
    Q_PROPERTY(QString currentPageId READ currentPageId NOTIFY currentPageChanged)
    Q_PROPERTY(QObject* blockEngine READ blockEngineQml CONSTANT)

public:
    explicit DocumentStore(QObject *parent = nullptr);

    Document *document() const { return m_document; }
    BlockEngine *blockEngine() const { return m_blockEngine; }
    QObject *blockEngineQml() const { return m_blockEngine; }

    int pageCount() const { return m_pages.size(); }
    QList<PageData> pages() const { return m_pages; }
    const PageData *findPage(const QString &id) const;
    QStringList searchPages(const QString &query) const;

    // Lista de bloques dentro de una "página". Cada bloque se asocia al tipo.
    QList<BlockData> blocksForPage(const QString &pageId) const;

    QString currentPageId() const { return m_currentPageId; }

    Q_INVOKABLE QString pageName(const QString &id) const;
    Q_INVOKABLE QString createPage(const QString &name);
    Q_INVOKABLE void deletePage(const QString &id);
    Q_INVOKABLE void renamePage(const QString &id, const QString &name);
    Q_INVOKABLE void setCurrentPage(const QString &id);

    Q_INVOKABLE QString addBlock(const QString &pageId, const QString &afterId = {});
    Q_INVOKABLE void removeBlock(const QString &pageId, const QString &blockId);
    Q_INVOKABLE void updateBlockContent(const QString &pageId, const QString &blockId,
                                       const QString &content);

    // Persistence
    void setPersistenceEngine(PersistenceEngine *pe);
    void setPermissionEngine(PermissionEngine *pe) { m_permissionEngine = pe; }
    bool loadFromPersistence(const QString &persistenceKey);
    Q_INVOKABLE void saveToPersistence();
    void setPersistenceKey(const QString &key) { m_persistenceKey = key; }

signals:
    void pagesChanged();
    void currentPageChanged(const QString &id);
    void blocksChanged(const QString &pageId);

private slots:
    void onPageChanged();
    void onDataModified();

private:
    void rebuildPagesFromDoc();
    void rebuildBlocksForPage(const QString &pageId);
    void setDisplayNamePublic(const QString &id, const QString &name);
    QString focusNextPageId(const QString &id) const;

    Document *m_document;
    BlockEngine *m_blockEngine = nullptr;
    PersistenceEngine *m_persistence = nullptr;
    PermissionEngine *m_permissionEngine = nullptr;
    QString m_persistenceKey;
    QTimer m_autoSaveTimer;
    QList<PageData> m_pages;
    QString m_currentPageId;
};
