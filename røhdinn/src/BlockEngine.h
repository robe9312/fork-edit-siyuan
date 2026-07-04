#pragma once
#include <QObject>
#include <QString>
#include <QStringList>
#include <QJsonObject>
#include "Document.h"
#include "IBlock.h"

class PermissionEngine;

class BlockEngine : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString focusedId READ focusedId NOTIFY focusChanged)

public:
    explicit BlockEngine(Document *doc, QObject *parent = nullptr);

    Document *document() const { return m_doc; }

    QString focusedId() const { return m_focusedId; }

    // === BLOCKENGINE_SPEC §5 — operaciones universales ===

    // 5.1 createBlock — regresa el ID nuevo
    QString createBlock(const QString &type, const QString &parentId, int position = -1);

    // Acceso directo a data del bloque
    IBlockData *blockData(const QString &id);
    Q_INVOKABLE void setBlockContent(const QString &id, const QString &text);

    // 5.2 removeBlock
    bool removeBlock(const QString &id);

    // 5.3 duplicateBlock — devuelve el ID del duplicado
    QString duplicateBlock(const QString &id);

    // 5.4 moveBlock
    bool moveBlock(const QString &id, const QString &newParentId, int position);

    // 5.5 splitBlock — payload opaco (información específica del tipo)
    QString splitBlock(const QString &id, const QJsonObject &payload);

    // 5.6 mergeBlock
    bool mergeBlock(const QString &id);

    // 5.7 focusNext / focusPrevious — ignorando bloques no focuseables (permiteFoco=false)
    Q_INVOKABLE QString focusNext(const QString &currentId);
    Q_INVOKABLE QString focusPrevious(const QString &currentId);

    // 5.8 insertBefore / insertAfter — usando BlockRegistry para resolver el tipo
    QString insertBefore(const QString &referenceId);
    QString insertAfter(const QString &referenceId);
    Q_INVOKABLE QString insertBlockAfter(const QString &referenceId, const QString &type);

    // 5.9 getNextBlock / getPreviousBlock — recorrido preorden
    Q_INVOKABLE QString getNextBlock(const QString &id) const;
    Q_INVOKABLE QString getPreviousBlock(const QString &id) const;

    // 5.10 serialize — la serialización la lleva el IBlock; aquí solo orquesta
    QJsonObject serializeDocument() const;

    // 5.11 deserialize
    bool deserializeDocument(const QJsonObject &json);

    // 5.13 getFocus / setFocus
    QString getFocus() const { return m_focusedId; }
    Q_INVOKABLE void setFocus(const QString &id);

    // 5.14 getSelection / setSelection
    QStringList getSelection() const { return m_selection; }
    void setSelection(const QStringList &ids);

    // Permission engine hook (for permission guards in dispatchEvent)
    void setPermissionEngine(PermissionEngine *pe) { m_permissionEngine = pe; }
    bool hasPermissionEngine() const { return m_permissionEngine != nullptr; }

    // 5.15 validatePosition — ¿es válida padre/posición para colocar un bloque?
    bool validatePosition(const QString &parentId) const;

    // 5.16 getAncestors — ordena Raíz → Padre (sin el destino)
    Q_INVOKABLE QStringList getAncestors(const QString &id) const;

    // Consulta tipos de bloque registrados
    Q_INVOKABLE QStringList registeredBlockTypes() const;

    // IBlock: despacha para el node; el bloque decide qué hacer
    void registerBlock(const QString &type, IBlock *factory);

    // dispatcher de eventos (sin cola síncrona por ahora)
    Q_INVOKABLE bool dispatchEvent(const QString &nodeId, const QString &eventType,
                        const QJsonObject &payload = {});

    // Helpers invocables desde QML para operaciones atómicas sin pasar por el dispatcher.
    Q_INVOKABLE QString dispatchKeyReturn(const QString &nodeId);
    Q_INVOKABLE QString dispatchKeyBackspace(const QString &nodeId);
    Q_INVOKABLE QString dispatchKeyFocusPrevious(const QString &nodeId);
    Q_INVOKABLE QString dispatchKeyFocusNext(const QString &nodeId);

    // Serializa el IBlockData de un bloque a JSON string para QML
    Q_INVOKABLE QString blockDataJson(const QString &id) const;

signals:
    void focusChanged(const QString &id);
    void selectionChanged();
    void blockDataModified();

private:
    QString resolveDefaultType() const;
    QStringList childrenPreorder(const QString &rootId) const;
    static QString findIdAfter(const QStringList &preorder, const QString &id);
    static QString findIdBefore(const QStringList &preorder, const QString &id);
    IBlock *resolveBlock(const QString &id) const;

    Document *m_doc;
    PermissionEngine *m_permissionEngine = nullptr;
    QHash<QString, IBlock *> m_blockFactories;
    QHash<QString, IBlockData *> m_blockData;
    QString m_focusedId;
    QStringList m_selection;
};