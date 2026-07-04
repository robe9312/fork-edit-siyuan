#include "SqlitePersistence.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QJsonDocument>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>

SqlitePersistence::SqlitePersistence(const QString &dbPath, QObject *parent)
    : PersistenceEngine(parent)
{
    m_db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("rohdinn_persist"));
    m_db.setDatabaseName(dbPath);

    QFileInfo fi(dbPath);
    QDir().mkpath(fi.absolutePath());

    if (!m_db.open()) {
        qWarning("SqlitePersistence: failed to open %s: %s",
                 qPrintable(dbPath), qPrintable(m_db.lastError().text()));
        return;
    }

    ensureSchema();
}

SqlitePersistence::~SqlitePersistence() {
    if (m_db.isOpen())
        m_db.close();
}

void SqlitePersistence::ensureSchema() {
    QSqlQuery q(m_db);
    q.exec(QStringLiteral(
        "CREATE TABLE IF NOT EXISTS documentos ("
        "  id TEXT PRIMARY KEY,"
        "  nombre TEXT NOT NULL DEFAULT '',"
        "  creado TEXT NOT NULL DEFAULT '',"
        "  modificado TEXT NOT NULL DEFAULT '',"
        "  version INTEGER NOT NULL DEFAULT 1,"
        "  data TEXT NOT NULL DEFAULT '{}'"
        ")"
    ));
}

bool SqlitePersistence::save(const QString &documentoId, const QJsonObject &data) {
    QJsonDocument jdoc(data);
    QString serialized = QString::fromUtf8(jdoc.toJson(QJsonDocument::Compact));

    QJsonObject docMeta = data.value(QStringLiteral("documento")).toObject();
    QString nombre = docMeta.value(QStringLiteral("nombre")).toString();
    QString modificado = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);

    // Ensure creado survives from previous save
    QString creado = modificado;
    if (exists(documentoId))
        creado = getMetadata(documentoId).creado;

    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(
        "INSERT OR REPLACE INTO documentos (id, nombre, creado, modificado, version, data) "
        "VALUES (:id, :nombre, :creado, :modificado, :version, :data)"
    ));
    q.bindValue(QStringLiteral(":id"), documentoId);
    q.bindValue(QStringLiteral(":nombre"), nombre);
    q.bindValue(QStringLiteral(":creado"), creado);
    q.bindValue(QStringLiteral(":modificado"), modificado);
    q.bindValue(QStringLiteral(":version"), 1);
    q.bindValue(QStringLiteral(":data"), serialized);

    if (!q.exec()) {
        qWarning("SqlitePersistence::save: %s", qPrintable(q.lastError().text()));
        return false;
    }
    return true;
}

QJsonObject SqlitePersistence::load(const QString &documentoId) {
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("SELECT data FROM documentos WHERE id = :id"));
    q.bindValue(QStringLiteral(":id"), documentoId);

    if (!q.exec() || !q.next()) {
        qWarning("SqlitePersistence::load: not found or error");
        return {};
    }

    QString raw = q.value(0).toString();
    QJsonDocument jdoc = QJsonDocument::fromJson(raw.toUtf8());
    return jdoc.object();
}

bool SqlitePersistence::deleteDoc(const QString &documentoId) {
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("DELETE FROM documentos WHERE id = :id"));
    q.bindValue(QStringLiteral(":id"), documentoId);
    return q.exec();
}

QStringList SqlitePersistence::list() {
    QStringList result;
    QSqlQuery q(m_db);
    if (q.exec(QStringLiteral("SELECT id FROM documentos ORDER BY modificado DESC"))) {
        while (q.next())
            result.append(q.value(0).toString());
    }
    return result;
}

bool SqlitePersistence::exists(const QString &documentoId) {
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("SELECT 1 FROM documentos WHERE id = :id"));
    q.bindValue(QStringLiteral(":id"), documentoId);
    return q.exec() && q.next();
}

PersistenceEngine::Metadata SqlitePersistence::getMetadata(const QString &documentoId) {
    Metadata m;
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("SELECT id, nombre, creado, modificado, version FROM documentos WHERE id = :id"));
    q.bindValue(QStringLiteral(":id"), documentoId);
    if (q.exec() && q.next()) {
        m.id = q.value(0).toString();
        m.nombre = q.value(1).toString();
        m.creado = q.value(2).toString();
        m.modificado = q.value(3).toString();
        m.version = q.value(4).toInt();
    }
    return m;
}

int SqlitePersistence::getVersion(const QString &documentoId) {
    return getMetadata(documentoId).version;
}

bool SqlitePersistence::beginTransaction() {
    return m_db.transaction();
}

bool SqlitePersistence::commit() {
    return m_db.commit();
}

bool SqlitePersistence::rollback() {
    return m_db.rollback();
}
