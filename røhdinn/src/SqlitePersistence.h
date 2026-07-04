#pragma once
#include "PersistenceEngine.h"
#include <QSqlDatabase>
#include <QString>

class SqlitePersistence : public PersistenceEngine {
    Q_OBJECT
public:
    explicit SqlitePersistence(const QString &dbPath, QObject *parent = nullptr);
    ~SqlitePersistence() override;

    bool save(const QString &documentoId, const QJsonObject &data) override;
    QJsonObject load(const QString &documentoId) override;
    bool deleteDoc(const QString &documentoId) override;
    QStringList list() override;
    bool exists(const QString &documentoId) override;
    Metadata getMetadata(const QString &documentoId) override;
    int getVersion(const QString &documentoId) override;

    bool beginTransaction() override;
    bool commit() override;
    bool rollback() override;

private:
    void ensureSchema();
    QSqlDatabase m_db;
};
