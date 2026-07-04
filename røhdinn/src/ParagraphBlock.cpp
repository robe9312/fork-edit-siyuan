#include "ParagraphBlock.h"

ParagraphBlock::ParagraphBlock(QObject *parent)
    : QObject(parent)
    , m_data(new ParagraphData(this))
{
    m_id = QString(); // se asignará cuando se vincule al DocumentNode
}

QString ParagraphBlock::id() const {
    return m_id;
}

QJsonObject ParagraphData::serialize() const {
    QJsonObject j;
    j["content"] = content;
    return j;
}

void ParagraphData::deserialize(const QJsonObject &json) {
    content = json.value("content").toString();
}

QJsonObject ParagraphBlock::manejarEvento(const QString &nodeId,
                                          const QString &eventType,
                                          const QString &phase,
                                          const QJsonObject &payload,
                                          const QStringList &ancestors) {
    Q_UNUSED(ancestors);
    Q_UNUSED(payload);
    Q_UNUSED(phase);

    if (eventType == QStringLiteral("keyReturn")) {
        // Enter: el motor hace splitBlock; el nuevo bloque hereda tipo.
        QJsonObject out;
        out["operacion"] = "splitBlock";
        out["bloqueId"] = nodeId;
        return out;
    }
    if (eventType == QStringLiteral("keyBackspace") && m_data->content.isEmpty()) {
        QJsonObject out;
        out["operacion"] = "removeBlock";
        out["bloqueId"] = nodeId;
        return out;
    }
    if (eventType == QStringLiteral("keyUp")) {
        QJsonObject out;
        out["operacion"] = "focusPrevious";
        out["bloqueId"] = nodeId;
        return out;
    }
    if (eventType == QStringLiteral("keyDown")) {
        QJsonObject out;
        out["operacion"] = "focusNext";
        out["bloqueId"] = nodeId;
        return out;
    }
    return {};
}
