#pragma once
#include <QObject>
#include <QString>
#include <QStringList>
#include <QJsonObject>
#include <QJsonArray>
#include <QHash>
#include <QVector>
#include <QVariantMap>

enum class GrantLevel {
    NoAccess = 0,
    Read     = 1,
    Write    = 2,
    Structure = 3
};

inline QString grantLevelToString(GrantLevel l) {
    switch (l) {
        case GrantLevel::NoAccess:  return QStringLiteral("sin acceso");
        case GrantLevel::Read:      return QStringLiteral("lectura");
        case GrantLevel::Write:     return QStringLiteral("escritura");
        case GrantLevel::Structure: return QStringLiteral("estructura");
    }
    return QStringLiteral("sin acceso");
}

inline GrantLevel grantLevelFromString(const QString &s) {
    if (s == QStringLiteral("lectura"))   return GrantLevel::Read;
    if (s == QStringLiteral("escritura")) return GrantLevel::Write;
    if (s == QStringLiteral("estructura")) return GrantLevel::Structure;
    return GrantLevel::NoAccess;
}

struct UserInfo {
    QString username;
    QString password;
    QString role;
    QString displayName;
};

class PermissionEngine : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool loggedIn READ isLoggedIn NOTIFY loginChanged)
    Q_PROPERTY(QString currentUsername READ currentUsername NOTIFY loginChanged)
    Q_PROPERTY(QString currentRole READ currentRole NOTIFY loginChanged)
    Q_PROPERTY(QStringList roles READ roles NOTIFY dataChanged)
    Q_PROPERTY(QStringList sectionNames READ sectionNames NOTIFY dataChanged)
    Q_PROPERTY(int dataVersion READ dataVersion NOTIFY dataChanged)

public:
    explicit PermissionEngine(QObject *parent = nullptr);

    // === Authentication — implicit session (pattern A) ===
    Q_INVOKABLE bool login(const QString &username, const QString &password);
    Q_INVOKABLE void logout();
    bool isLoggedIn() const { return m_currentUser >= 0; }
    QString currentUsername() const;
    QString currentRole() const;

    // === User management ===
    Q_INVOKABLE QVariantList users() const;
    Q_INVOKABLE bool addUser(const QString &username, const QString &password,
                             const QString &role, const QString &displayName);
    Q_INVOKABLE bool removeUser(const QString &username);
    Q_INVOKABLE bool setUserRole(const QString &username, const QString &role);

    // === Role management ===
    QStringList roles() const { return m_roles; }
    Q_INVOKABLE bool addRole(const QString &role);
    Q_INVOKABLE bool removeRole(const QString &role);

    int dataVersion() const { return m_dataVersion; }

    // === Section / Table structure (stores names + Document node UUIDs) ===
    Q_INVOKABLE void registerSection(const QString &name);
    Q_INVOKABLE void registerTable(const QString &section, const QString &tableName, const QString &nodeId);
    Q_INVOKABLE QVariantList sectionsWithTables() const;
    QStringList sectionNames() const;
    Q_INVOKABLE QString sectionForNode(const QString &nodeId) const;

    // === Permissions — name-based API (for ConfigPanel) ===
    GrantLevel grantFor(const QString &role, const QString &section,
                        const QString &table = {}) const;
    Q_INVOKABLE QString grantString(const QString &role, const QString &section,
                                     const QString &table = {}) const;
    Q_INVOKABLE void setGrant(const QString &section, const QString &table,
                               const QString &role, const QString &level);

    // === Permission guards — node-UUID API (for programmatic checks) ===
    GrantLevel grantForNode(const QString &nodeId, const QString &role) const;
    Q_INVOKABLE bool canRead(const QString &nodeId) const;
    Q_INVOKABLE bool canWrite(const QString &nodeId) const;
    Q_INVOKABLE bool canStructure(const QString &nodeId) const;

    // === Section-level convenience (for sidebar visibility) ===
    Q_INVOKABLE bool canReadSection(const QString &section) const;

    // === Serialization ===
    QJsonObject serialize() const;
    void deserialize(const QJsonObject &json);

signals:
    void loginChanged();
    void dataChanged();

private:
    bool isCreator() const;

    QVector<UserInfo> m_users;
    QStringList m_roles;

    // Sections: ordered names, then section → list of table node UUIDs
    QStringList m_sectionOrder;
    QHash<QString, QStringList> m_sectionTableNodeIds; // section → list of node UUIDs

    // Node metadata: node UUID → {tableName, sectionName}
    QHash<QString, QString> m_nodeTableNames;    // nodeId → display name
    QHash<QString, QString> m_nodeSections;      // nodeId → section name

    // Grants keyed by section name (section-level fallback)
    QHash<QString, QHash<QString, GrantLevel>> m_sectionGrants;

    // Grants keyed by node UUID (table-level, overrides section)
    QHash<QString, QHash<QString, GrantLevel>> m_nodeGrants;

    int m_currentUser = -1;
    int m_dataVersion = 0;
};
