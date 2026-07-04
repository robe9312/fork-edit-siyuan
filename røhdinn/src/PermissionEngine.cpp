#include "PermissionEngine.h"

PermissionEngine::PermissionEngine(QObject *parent)
    : QObject(parent)
{
    m_users = {
        {"admin",    "admin", "creator",   "Admin (Creador)"},
        {"maria",    "1234",  "secretaria", "María"},
        {"juan",     "1234",  "jefatura",   "Juan"},
        {"carlos",   "1234",  "docente",    "Carlos"},
        {"emilio",   "1234",  "alumno",     "Emilio"},
        {"director", "1234",  "director",   "Director"}
    };

    m_roles = {"secretaria", "jefatura", "docente", "alumno", "director"};
}

bool PermissionEngine::login(const QString &username, const QString &password) {
    for (int i = 0; i < m_users.size(); ++i) {
        if (m_users[i].username == username && m_users[i].password == password) {
            m_currentUser = i;
            emit loginChanged();
            return true;
        }
    }
    return false;
}

void PermissionEngine::logout() {
    m_currentUser = -1;
    emit loginChanged();
}

QString PermissionEngine::currentUsername() const {
    if (m_currentUser < 0) return {};
    return m_users[m_currentUser].displayName;
}

QString PermissionEngine::currentRole() const {
    if (m_currentUser < 0) return {};
    return m_users[m_currentUser].role;
}

bool PermissionEngine::isCreator() const {
    return m_currentUser >= 0 && m_users[m_currentUser].role == "creator";
}

QVariantList PermissionEngine::users() const {
    QVariantList list;
    for (const auto &u : m_users) {
        QVariantMap m;
        m["username"] = u.username;
        m["displayName"] = u.displayName;
        m["role"] = u.role;
        list.append(m);
    }
    return list;
}

bool PermissionEngine::addUser(const QString &username, const QString &password,
                                const QString &role, const QString &displayName) {
    for (const auto &u : m_users)
        if (u.username == username) return false;
    m_users.append({username, password, role, displayName});
    ++m_dataVersion; emit dataChanged();
    return true;
}

bool PermissionEngine::removeUser(const QString &username) {
    for (int i = 0; i < m_users.size(); ++i) {
        if (m_users[i].username == username && m_users[i].role != "creator") {
            m_users.removeAt(i);
            if (m_currentUser == i) m_currentUser = -1;
            else if (m_currentUser > i) --m_currentUser;
            ++m_dataVersion; emit dataChanged();
            return true;
        }
    }
    return false;
}

bool PermissionEngine::setUserRole(const QString &username, const QString &role) {
    for (auto &u : m_users) {
        if (u.username == username && u.role != "creator") {
            u.role = role;
            ++m_dataVersion; emit dataChanged();
            return true;
        }
    }
    return false;
}

bool PermissionEngine::addRole(const QString &role) {
    if (role == "creator" || m_roles.contains(role)) return false;
    m_roles.append(role);
    ++m_dataVersion; emit dataChanged();
    return true;
}

bool PermissionEngine::removeRole(const QString &role) {
    if (!m_roles.contains(role)) return false;
    m_roles.removeAll(role);
    for (auto it = m_sectionGrants.begin(); it != m_sectionGrants.end(); ++it)
        it.value().remove(role);
    for (auto it = m_nodeGrants.begin(); it != m_nodeGrants.end(); ++it)
        it.value().remove(role);
    ++m_dataVersion; emit dataChanged();
    return true;
}

void PermissionEngine::registerSection(const QString &name) {
    if (m_sectionOrder.contains(name)) return;
    m_sectionOrder.append(name);
    m_sectionTableNodeIds[name] = {};
    ++m_dataVersion; emit dataChanged();
}

void PermissionEngine::registerTable(const QString &section, const QString &tableName, const QString &nodeId) {
    if (!m_sectionTableNodeIds.contains(section))
        registerSection(section);
    auto &tables = m_sectionTableNodeIds[section];
    if (!tables.contains(nodeId))
        tables.append(nodeId);
    m_nodeTableNames[nodeId] = tableName;
    m_nodeSections[nodeId] = section;
    ++m_dataVersion; emit dataChanged();
}

QVariantList PermissionEngine::sectionsWithTables() const {
    QVariantList list;
    for (const auto &sec : m_sectionOrder) {
        QVariantMap secMap;
        secMap["name"] = sec;
        QVariantList tbls;
        for (const auto &nodeId : m_sectionTableNodeIds.value(sec)) {
            QVariantMap tbl;
            tbl["name"] = m_nodeTableNames.value(nodeId);
            tbl["nodeId"] = nodeId;
            tbls.append(tbl);
        }
        secMap["tables"] = tbls;
        list.append(secMap);
    }
    return list;
}

QStringList PermissionEngine::sectionNames() const {
    return m_sectionOrder;
}

QString PermissionEngine::sectionForNode(const QString &nodeId) const {
    return m_nodeSections.value(nodeId);
}

// --- Permission grant resolution ---

GrantLevel PermissionEngine::grantFor(const QString &role, const QString &section,
                                       const QString &table) const {
    if (role == "creator") return GrantLevel::Structure;

    if (!table.isEmpty()) {
        // Resolve table name → node UUID
        const auto &tables = m_sectionTableNodeIds.value(section);
        for (const auto &nodeId : tables) {
            if (m_nodeTableNames.value(nodeId) == table) {
                auto nit = m_nodeGrants.constFind(nodeId);
                if (nit != m_nodeGrants.constEnd()) {
                    auto rit = nit->constFind(role);
                    if (rit != nit->constEnd())
                        return rit.value();
                }
                break;
            }
        }
    }

    // Section-level fallback
    auto sit = m_sectionGrants.constFind(section);
    if (sit != m_sectionGrants.constEnd()) {
        auto rit = sit->constFind(role);
        if (rit != sit->constEnd())
            return rit.value();
    }

    return GrantLevel::NoAccess;
}

QString PermissionEngine::grantString(const QString &role, const QString &section,
                                       const QString &table) const {
    return grantLevelToString(grantFor(role, section, table));
}

void PermissionEngine::setGrant(const QString &section, const QString &table,
                                 const QString &role, const QString &level) {
    if (!table.isEmpty()) {
        const auto &tables = m_sectionTableNodeIds.value(section);
        for (const auto &nodeId : tables) {
            if (m_nodeTableNames.value(nodeId) == table) {
                if (level.isEmpty()) {
                    auto it = m_nodeGrants.find(nodeId);
                    if (it != m_nodeGrants.end()) {
                        it->remove(role);
                        if (it->isEmpty()) m_nodeGrants.erase(it);
                    }
                } else {
                    m_nodeGrants[nodeId][role] = grantLevelFromString(level);
                }
                ++m_dataVersion; emit dataChanged();
                return;
            }
        }
    }

    // Section-level
    if (level.isEmpty()) {
        auto it = m_sectionGrants.find(section);
        if (it != m_sectionGrants.end()) {
            it->remove(role);
            if (it->isEmpty()) m_sectionGrants.erase(it);
        }
    } else {
        m_sectionGrants[section][role] = grantLevelFromString(level);
    }
    ++m_dataVersion; emit dataChanged();
}

// --- UUID-based guards ---

GrantLevel PermissionEngine::grantForNode(const QString &nodeId, const QString &role) const {
    if (role == "creator") return GrantLevel::Structure;

    // Table-level override
    auto nit = m_nodeGrants.constFind(nodeId);
    if (nit != m_nodeGrants.constEnd()) {
        auto rit = nit->constFind(role);
        if (rit != nit->constEnd())
            return rit.value();
    }

    // Section-level fallback
    QString section = m_nodeSections.value(nodeId);
    if (!section.isEmpty()) {
        auto sit = m_sectionGrants.constFind(section);
        if (sit != m_sectionGrants.constEnd()) {
            auto rit = sit->constFind(role);
            if (rit != sit->constEnd())
                return rit.value();
        }
    }

    return GrantLevel::NoAccess;
}

bool PermissionEngine::canRead(const QString &nodeId) const {
    if (isCreator()) return true;
    if (m_currentUser < 0) return false;
    return grantForNode(nodeId, m_users[m_currentUser].role) >= GrantLevel::Read;
}

bool PermissionEngine::canWrite(const QString &nodeId) const {
    if (isCreator()) return true;
    if (m_currentUser < 0) return false;
    auto g = grantForNode(nodeId, m_users[m_currentUser].role);
    return g == GrantLevel::Write || g == GrantLevel::Structure;
}

bool PermissionEngine::canStructure(const QString &nodeId) const {
    if (isCreator()) return true;
    if (m_currentUser < 0) return false;
    return grantForNode(nodeId, m_users[m_currentUser].role) >= GrantLevel::Structure;
}

bool PermissionEngine::canReadSection(const QString &section) const {
    if (isCreator()) return true;
    if (m_currentUser < 0) return false;
    QString role = m_users[m_currentUser].role;

    // Check section-level first
    auto sit = m_sectionGrants.constFind(section);
    if (sit != m_sectionGrants.constEnd()) {
        auto rit = sit->constFind(role);
        if (rit != sit->constEnd() && rit.value() >= GrantLevel::Read)
            return true;
    }

    // Check any table in the section
    for (const auto &nodeId : m_sectionTableNodeIds.value(section)) {
        if (grantForNode(nodeId, role) >= GrantLevel::Read)
            return true;
    }

    return false;
}

// --- Serialization ---

QJsonObject PermissionEngine::serialize() const {
    QJsonObject o;
    QJsonArray usersArr;
    for (const auto &u : m_users) {
        QJsonObject uo;
        uo["username"] = u.username;
        uo["password"] = u.password;
        uo["role"] = u.role;
        uo["displayName"] = u.displayName;
        usersArr.append(uo);
    }
    o["users"] = usersArr;

    QJsonArray rolesArr;
    for (const auto &r : m_roles) rolesArr.append(r);
    o["roles"] = rolesArr;

    // Serialize grants by section name (backward compat for ConfigPanel)
    QJsonArray grantsArr;
    for (auto sit = m_sectionGrants.constBegin(); sit != m_sectionGrants.constEnd(); ++sit) {
        QJsonObject go;
        go["section"] = sit.key();
        go["table"] = QString();
        QJsonObject levels;
        for (auto rit = sit.value().constBegin(); rit != sit.value().constEnd(); ++rit)
            levels[rit.key()] = grantLevelToString(rit.value());
        go["levels"] = levels;
        grantsArr.append(go);
    }
    for (auto nit = m_nodeGrants.constBegin(); nit != m_nodeGrants.constEnd(); ++nit) {
        QJsonObject go;
        go["section"] = m_nodeSections.value(nit.key());
        go["table"] = m_nodeTableNames.value(nit.key());
        QJsonObject levels;
        for (auto rit = nit.value().constBegin(); rit != nit.value().constEnd(); ++rit)
            levels[rit.key()] = grantLevelToString(rit.value());
        go["levels"] = levels;
        grantsArr.append(go);
    }
    o["grants"] = grantsArr;

    QJsonObject secs;
    for (const auto &sec : m_sectionOrder) {
        QJsonArray tbls;
        for (const auto &nodeId : m_sectionTableNodeIds.value(sec)) {
            QJsonObject tbl;
            tbl["name"] = m_nodeTableNames.value(nodeId);
            tbl["nodeId"] = nodeId;
            tbls.append(tbl);
        }
        secs[sec] = tbls;
    }
    o["sections"] = secs;

    return o;
}

void PermissionEngine::deserialize(const QJsonObject &json) {
    m_users.clear();
    for (const auto &v : json["users"].toArray()) {
        QJsonObject uo = v.toObject();
        m_users.append({uo["username"].toString(), uo["password"].toString(),
                        uo["role"].toString(), uo["displayName"].toString()});
    }

    m_roles.clear();
    for (const auto &v : json["roles"].toArray())
        m_roles.append(v.toString());

    // Restore section/table structure FIRST so nodeId lookups work in grants below
    m_sectionOrder.clear();
    m_sectionTableNodeIds.clear();
    m_nodeTableNames.clear();
    m_nodeSections.clear();
    QJsonObject secs = json["sections"].toObject();
    for (auto it = secs.begin(); it != secs.end(); ++it) {
        m_sectionOrder.append(it.key());
        QStringList nodeIds;
        for (const auto &v : it.value().toArray()) {
            QJsonObject tbl = v.toObject();
            QString nodeId = tbl["nodeId"].toString();
            QString name = tbl["name"].toString();
            nodeIds.append(nodeId);
            m_nodeTableNames[nodeId] = name;
            m_nodeSections[nodeId] = it.key();
        }
        m_sectionTableNodeIds[it.key()] = nodeIds;
    }

    // Restore grants (table-level lookups now work because maps are populated)
    m_sectionGrants.clear();
    m_nodeGrants.clear();
    for (const auto &v : json["grants"].toArray()) {
        QJsonObject go = v.toObject();
        QString section = go["section"].toString();
        QString table = go["table"].toString();
        QJsonObject levels = go["levels"].toObject();

        if (table.isEmpty()) {
            QHash<QString, GrantLevel> &map = m_sectionGrants[section];
            for (auto it = levels.begin(); it != levels.end(); ++it)
                map[it.key()] = grantLevelFromString(it.value().toString());
        } else {
            const auto &tables = m_sectionTableNodeIds.value(section);
            for (const auto &nodeId : tables) {
                if (m_nodeTableNames.value(nodeId) == table) {
                    QHash<QString, GrantLevel> &map = m_nodeGrants[nodeId];
                    for (auto it = levels.begin(); it != levels.end(); ++it)
                        map[it.key()] = grantLevelFromString(it.value().toString());
                    break;
                }
            }
        }
    }

    if (m_currentUser >= m_users.size())
        m_currentUser = -1;
    ++m_dataVersion; emit dataChanged();
}
