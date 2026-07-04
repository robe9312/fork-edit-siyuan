#pragma once
#include "IBlock.h"
#include "FormulaEngine.h"
#include <QJsonArray>
#include <QJsonObject>
#include <QStringList>

struct ColumnDef {
    QString id;
    QString name;
    QString type;
    int order = 0;
    bool visible = true;
    int width = 150;
    QString formula; // solo relevante si type == "formula"

    QJsonObject toJson() const {
        return {{"id", id}, {"name", name}, {"type", type},
                {"order", order}, {"visible", visible}, {"width", width},
                {"formula", formula}};
    }

    static ColumnDef fromJson(const QJsonObject &o) {
        ColumnDef c{o["id"].toString(), o["name"].toString(), o["type"].toString(),
                    o["order"].toInt(), o["visible"].toBool(true), o["width"].toInt(150)};
        c.formula = o["formula"].toString();
        return c;
    }
};

class DatabaseData : public IBlockData {
    Q_OBJECT
public:
    explicit DatabaseData(QObject *parent = nullptr) : IBlockData(parent) {}

    QList<ColumnDef> columns;
    QString displayName;

    QJsonObject serialize() const override;
    void deserialize(const QJsonObject &json) override;
    QString rawContent() const override { return displayName; }

    // Devuelve nombre_columna -> valor calculado para una fila dada.
    // values: mapa columnaId -> valor crudo (como ya se serializa en blockDataJson).
    QHash<QString, QVariant> computeRow(const QHash<QString, QString> &rawValues) const;
};

class DatabaseBlock : public QObject, public IBlock {
    Q_OBJECT
public:
    explicit DatabaseBlock(QObject *parent = nullptr);

    QString id() const override;
    QString type() const override { return QStringLiteral("database"); }
    IBlockData *data() const override { return nullptr; }
    IBlockData *createData(QObject *parent = nullptr) const override {
        return new DatabaseData(parent);
    }

    bool permiteDivision() const override { return false; }
    bool permiteFusion() const override { return false; }

    // manejarEvento: solo interpreta/valida el evento, devuelve comando.
    // NUNCA muta IBlockData — esa responsabilidad es del BlockEngine.
    QJsonObject manejarEvento(const QString &nodeId,
                              const QString &eventType,
                              const QString &phase,
                              const QJsonObject &payload,
                              const QStringList &ancestors) override;

    static DatabaseBlock *create() { return new DatabaseBlock; }
    static void registerType() {
        IBlock::registerType(QStringLiteral("database"), []() -> IBlock * {
            return DatabaseBlock::create();
        });
    }

private:
    QString m_id;
};