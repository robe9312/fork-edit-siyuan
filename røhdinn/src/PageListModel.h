#pragma once
#include <QAbstractListModel>
#include <QStringList>
#include <QVariantMap>

class DocumentStore;

class PageListModel : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(QString searchQuery READ searchQuery WRITE setSearchQuery NOTIFY searchQueryChanged)

public:
    enum Roles {
        PageIdRole = Qt::UserRole + 1,
        NameRole,
        IsCurrentRole
    };

    explicit PageListModel(DocumentStore *store, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    Q_INVOKABLE QVariantMap get(int row);

    QString searchQuery() const;
    void setSearchQuery(const QString &query);

signals:
    void searchQueryChanged();

private slots:
    void rebuild();

private:
    DocumentStore *m_store;
    QStringList m_filteredIds;
    QString m_searchQuery;
};