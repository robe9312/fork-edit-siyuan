#include "DatabaseBlock.h"
#include <QUuid>

DatabaseBlock::DatabaseBlock(QObject *parent)
    : QObject(parent)
{
    m_id = QUuid::createUuid().toString(QUuid::WithoutBraces);
}

QString DatabaseBlock::id() const {
    return m_id;
}

QJsonObject DatabaseData::serialize() const {
    QJsonArray cols;
    for (const auto &c : columns)
        cols.append(c.toJson());
    QJsonObject o;
    o["columns"] = cols;
    o["displayName"] = displayName;
    return o;
}

void DatabaseData::deserialize(const QJsonObject &json) {
    columns.clear();
    for (const auto &v : json["columns"].toArray())
        columns.append(ColumnDef::fromJson(v.toObject()));
    displayName = json["displayName"].toString();
}

QHash<QString, QVariant> DatabaseData::computeRow(const QHash<QString, QString> &rawValues) const {
    QHash<QString, QVariant> byName;
    for (const auto &c : columns)
        if (c.type != QStringLiteral("formula"))
            byName[c.name] = rawValues.value(c.id);
    for (const auto &c : columns)
        if (c.type == QStringLiteral("formula"))
            byName[c.name] = FormulaEngine::evaluate(c.formula, byName);
    return byName;
}

QJsonObject DatabaseBlock::manejarEvento(const QString &nodeId,
                                          const QString &eventType,
                                          const QString &phase,
                                          const QJsonObject &payload,
                                          const QStringList &ancestors) {
    Q_UNUSED(ancestors);
    Q_UNUSED(phase);

    if (eventType == QStringLiteral("keyReturn")) {
        return {{"operacion", QStringLiteral("none")}};
    }

    if (eventType == QStringLiteral("structureChanged")) {
        QString op = payload.value("operacion").toString();

        if (op == QStringLiteral("addColumn")) {
            QString tipo = payload.value("tipo").toString(QStringLiteral("texto"));
            QJsonObject out;
            out["operacion"] = QStringLiteral("addColumn");
            out["tipo"] = tipo;
            return out;
        }

        if (op == QStringLiteral("deleteColumn")) {
            QString colId = payload.value("columnId").toString();
            QJsonObject out;
            out["operacion"] = QStringLiteral("deleteColumn");
            out["columnId"] = colId;
            return out;
        }

        if (op == QStringLiteral("renameColumn")) {
            QString colId = payload.value("columnId").toString();
            QString name = payload.value("name").toString();
            QJsonObject out;
            out["operacion"] = QStringLiteral("renameColumn");
            out["columnId"] = colId;
            out["name"] = name;
            return out;
        }

        if (op == QStringLiteral("resizeColumn")) {
            QString colId = payload.value("columnId").toString();
            int w = payload.value("width").toInt(150);
            QJsonObject out;
            out["operacion"] = QStringLiteral("resizeColumn");
            out["columnId"] = colId;
            out["width"] = w;
            return out;
        }

        if (op == QStringLiteral("reorderColumns")) {
            QJsonObject out;
            out["operacion"] = QStringLiteral("reorderColumns");
            out["columnOrder"] = payload.value("columnOrder").toArray();
            return out;
        }

        if (op == QStringLiteral("setFormula")) {
            return {{"operacion", QStringLiteral("setFormula")},
                    {"columnId", payload.value("columnId")},
                    {"formula", payload.value("formula")}};
        }

        // Row operations
        if (op == QStringLiteral("addRow")) {
            return {{"operacion", QStringLiteral("addRow")}};
        }

        if (op == QStringLiteral("deleteRow")) {
            QString rowId = payload.value("rowId").toString();
            return {{"operacion", QStringLiteral("deleteRow")},
                    {"rowId", rowId}};
        }

        if (op == QStringLiteral("setCellValue")) {
            return {{"operacion", QStringLiteral("setCellValue")},
                    {"rowId", payload.value("rowId")},
                    {"colId", payload.value("colId")},
                    {"value", payload.value("value")}};
        }
    }

    Q_UNUSED(nodeId);
    return {{"operacion", QStringLiteral("none")}};
}
