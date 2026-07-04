#pragma once
#include <QAbstractListModel>
#include <QString>
#include <QList>

class DocumentStore;

struct BlockEntry {
    QString id;
    QString type;
    QString content;
};

class BlockModel : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(int blockCount READ blockCount NOTIFY blockCountChanged)

public:
    enum Roles {
        BlockIdRole = Qt::UserRole + 1,
        TypeRole,
        ContentRole,
        IsFirstRole
    };

    explicit BlockModel(DocumentStore *store, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int blockCount() const;

    Q_INVOKABLE QString blockIdAt(int row) const;
    Q_INVOKABLE int blockRow(const QString &blockId) const;
    Q_INVOKABLE QString addBlock(const QString &currentPageId, const QString &afterBlockId);
    Q_INVOKABLE void removeBlock(const QString &currentPageId, const QString &blockId);
    Q_INVOKABLE void updateContent(const QString &currentPageId, const QString &blockId,
                                    const QString &content);

private slots:
    void onCurrentPageChanged(const QString &pageId);

private:
    void syncFromStore(const QString &pageId);

    DocumentStore *m_store;
    QList<BlockEntry> m_blocks;
    QString m_currentPageId;

signals:
    void blockCountChanged();
};