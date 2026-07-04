#pragma once
#include <QAbstractListModel>
#include <QString>

class Document;

/**
 * Modelado: hijos directos del nodo raíz. Por convención, se usan para
 * representar las "páginas" del workspace. Cada fila expone id, type y
 * nombre display del nodo.
 */
class RootNodesModel : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(QString currentId READ currentId NOTIFY currentIdChanged)
public:
    enum Roles {
        IdRole = Qt::UserRole + 1,
        TypeRole,
        DisplayNameRole,
        IsCurrentRole
    };

    explicit RootNodesModel(Document *doc, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setCurrentId(const QString &id);
    QString currentId() const { return m_currentId; }

signals:
    void currentIdChanged();

private slots:
    void refresh();

private:
    Document *m_document = nullptr;
    QString m_currentId;
};
