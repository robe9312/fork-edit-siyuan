#pragma once
#include <QObject>
#include <QString>
#include <QJsonObject>
#include <QStringList>

class IBlockData : public QObject {
    Q_OBJECT
public:
    explicit IBlockData(QObject *parent = nullptr) : QObject(parent) {}
    virtual ~IBlockData() = default;

    virtual QJsonObject serialize() const = 0;
    virtual void deserialize(const QJsonObject &json) = 0;

    virtual QString rawContent() const { return QString(); }

signals:
    void stateChanged();
};

/**
 * Interfaz que cada bloque concreto (Paragraph, Database, etc.) debe implementar.
 * Reside en la capa del motor para que cuando una operación necesita pedir algo al
 * bloque concreto, el motor tenga siempre el mismo punto de contacto.
 */
class IBlock {
public:
    virtual ~IBlock() = default;

    // Identidad y metadatos
    virtual QString id() const = 0;
    virtual QString type() const = 0;
    virtual IBlockData *data() const = 0;
    virtual IBlockData *createData(QObject *parent = nullptr) const = 0;

    // Permisos universales (BLOCKENGINE_SPEC §6.1.1)
    virtual bool permiteFoco() const { return true; }
    virtual bool permiteDivision() const { return true; }
    virtual bool permiteFusion() const { return true; }
    virtual bool permiteEliminacion() const { return true; }
    virtual bool permiteDuplicacion() const { return true; }
    virtual int  longitudMinima() const { return 0; }

    // Manejador de eventos. devuelven comandos de motor estructurados.
    // Para Sprint 1 el motor sólo entiende {operacion:"splitBlock",...},
    // {operacion:"removeBlock",...}, {operacion:"focusNext"|"focusPrevious"},
    // {operacion:"storeFocusNext"}, y omite la lista completa.
    virtual QJsonObject manejarEvento(
        const QString &, // bloqueId  (el receptor)
        const QString &eventType,
        const QString &phase,
        const QJsonObject &payload,
        const QStringList &ancestors) = 0;

    // Ciclo de vida
    virtual void onFocusGained() {}
    virtual void onFocusLost() {}
    virtual void onCreate() {}
    virtual bool onRemove() { return true; }  // true = permite eliminación

    // Registro estático de tipos en el BlockRegistry (global).
    // Se invoca al cargar el shared library del bloque; por ahora es estática
    // y se invoca desde el constructor de cada subclase específica.
    static void registerType(const QString &typeName, IBlock *(*factory)());
    static IBlock *create(const QString &typeName);
    static QStringList registeredTypes();

private:
    static QHash<QString, IBlock *(*)()> s_factories;
};
