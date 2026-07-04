#pragma once
#include <QObject>
#include <QString>
#include <QList>
#include <QUuid>
#include <QHash>

struct DocumentNode {
    QString id;          // UUID inmutable
    QString type;        // tipo registrado (paragraph, database, etc.)
    QString parentId;    // UUID del padre (vacío solo en la raíz)
    QList<QString> children;  // lista ordenada de IDs hijos
    QObject *blockData = nullptr;  // puntero al IBlockData (no propiedad); propiedad para IBlockData
    // Metadatos accesibles sin necesidad de navegar al IBlockData. Solo se usan
    // para tipos que no tienen su propio IBlockData todavía. Para tipos completos
    // (Paragraph, Database, etc.), la metadata vive en su IBlockData.
    QString displayName;

    DocumentNode *parent = nullptr;
    int indexInParent = -1;
};

class Document : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString rootId READ rootId NOTIFY structureChanged)
    Q_PROPERTY(int nodeCount READ nodeCount NOTIFY structureChanged)

public:
    explicit Document(QObject *parent = nullptr);

    QString rootId() const { return m_rootId; }
    int nodeCount() const { return m_nodes.size(); }
    const DocumentNode *node(const QString &id) const;
    DocumentNode *node(const QString &id);

    // Devuelve la cadena raíz→destino EXCLUSIVO el destino. Sí incluye cada antecesor.
    // Habilita §5.16 del BLOCKENGINE_SPEC.
    Q_INVOKABLE QStringList ancestors(const QString &id) const;

    // Acceso de modificación (cambian árbol, no estilos visibles)
    QString addNode(const QString &type, const QString &parentId, int position);
    QString addNodeWithId(const QString &id, const QString &type, const QString &parentId, int position);
    void setRootId(const QString &newId);
    void clear();
    void setDisplayName(const QString &nodeId, const QString &name);
    bool removeNode(const QString &id);
    bool moveNode(const QString &id, const QString &newParentId, int position);
    bool isAncestor(const QString &maybeAncestorId, const QString &descendantId) const;

signals:
    void structureChanged();

private:
    void rebuildIndexes();

    QString m_rootId;
    QHash<QString, DocumentNode *> m_nodes;
};
