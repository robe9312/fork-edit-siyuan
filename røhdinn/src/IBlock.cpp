#include "IBlock.h"

QHash<QString, IBlock *(*)()> IBlock::s_factories;

void IBlock::registerType(const QString &typeName, IBlock *(*factory)()) {
    s_factories.insert(typeName, factory);
}

IBlock *IBlock::create(const QString &typeName) {
    auto it = s_factories.find(typeName);
    if (it == s_factories.end()) return nullptr;
    return it.value()();
}

QStringList IBlock::registeredTypes() {
    return s_factories.keys();
}
