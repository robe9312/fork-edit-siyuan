#pragma once
#include <QObject>
#include <QString>
#include <QStringList>
#include <QJsonObject>

class PersistenceEngine : public QObject {
    Q_OBJECT
public:
    struct Metadata {
        QString id;
        QString nombre;
        QString creado;
        QString modificado;
        int version = 0;
    };

    explicit PersistenceEngine(QObject *parent = nullptr) : QObject(parent) {}
    ~PersistenceEngine() override;

    virtual bool save(const QString &documentoId, const QJsonObject &data) = 0;
    virtual QJsonObject load(const QString &documentoId) = 0;
    virtual bool deleteDoc(const QString &documentoId) = 0;
    virtual QStringList list() = 0;
    virtual bool exists(const QString &documentoId) = 0;
    virtual Metadata getMetadata(const QString &documentoId) = 0;
    virtual int getVersion(const QString &documentoId) = 0;

    virtual bool beginTransaction() = 0;
    virtual bool commit() = 0;
    virtual bool rollback() = 0;
};
