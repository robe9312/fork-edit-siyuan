#pragma once
#include "IBlock.h"

class ParagraphData : public IBlockData {
    Q_OBJECT
public:
    explicit ParagraphData(QObject *parent = nullptr) : IBlockData(parent) {}

    QString content;

    QJsonObject serialize() const override;
    void deserialize(const QJsonObject &json) override;
    QString rawContent() const override { return content; }
};

class ParagraphBlock : public QObject, public IBlock {
    Q_OBJECT
public:
    explicit ParagraphBlock(QObject *parent = nullptr);

    QString id() const override;
    QString type() const override { return QStringLiteral("paragraph"); }
    IBlockData *data() const override { return m_data; }
    IBlockData *createData(QObject *parent = nullptr) const override {
        return new ParagraphData(parent);
    }

    QJsonObject manejarEvento(const QString &nodeId,
                              const QString &eventType,
                              const QString &phase,
                              const QJsonObject &payload,
                              const QStringList &ancestors) override;

    static ParagraphBlock *create() { return new ParagraphBlock; }
    static void registerType() {
        IBlock::registerType(QStringLiteral("paragraph"), []() -> IBlock * {
            return ParagraphBlock::create();
        });
    }

private:
    ParagraphData *m_data;
    QString m_id;
};
