#pragma once
#include <QAbstractListModel>
#include <QString>

class Document;
class BlockEngine;

class ChildrenModel : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(QString parentId READ parentId WRITE setParentId NOTIFY parentIdChanged)

public:
    enum Roles {
        IdRole = Qt::UserRole + 1,
        TypeRole,
        DisplayNameRole,
        ContentRole
    };

    explicit ChildrenModel(Document *doc, BlockEngine *engine, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString parentId() const { return m_parentId; }
    void setParentId(const QString &id);
    Q_INVOKABLE int rowOf(const QString &nodeId) const;

signals:
    void parentIdChanged();

private slots:
    void refresh();

private:
    Document *m_document = nullptr;
    BlockEngine *m_blockEngine = nullptr;
    QString m_parentId;
};