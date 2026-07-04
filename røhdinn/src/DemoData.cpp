#include "DemoData.h"
#include "PermissionEngine.h"
#include "Document.h"
#include "BlockEngine.h"
#include "DatabaseBlock.h"
#include <QUuid>

static void addRow(Document *doc, const QString &dbNodeId,
                   const QList<QString> &colIds,
                   const QStringList &values)
{
    auto *dbNode = doc->node(dbNodeId);
    if (!dbNode) return;
    QString rowId = doc->addNode(QStringLiteral("row"), dbNodeId, dbNode->children.size());
    for (int i = 0; i < colIds.size() && i < values.size(); ++i) {
        QString cellId = doc->addNode(QStringLiteral("cell"), rowId, i);
        doc->setDisplayName(cellId, values[i]);
    }
}

static QString createDatabase(Document *doc, BlockEngine *engine,
                               const QString &parentId,
                               const QString &displayName,
                               const QList<ColumnDef> &columns)
{
    auto *parentNode = doc->node(parentId);
    if (!parentNode) return {};
    QString nodeId = doc->addNode(QStringLiteral("database"), parentId, parentNode->children.size());
    doc->setDisplayName(nodeId, displayName);

    auto *dd = qobject_cast<DatabaseData*>(engine->blockData(nodeId));
    if (dd) {
        dd->displayName = displayName;
        dd->columns = columns;
    }
    return nodeId;
}

void initDemoData(PermissionEngine *pe, Document *doc, BlockEngine *engine)
{
    QString rootId = doc->rootId();

    // ── Ventas section ──
    QString ventasId = doc->addNode(QStringLiteral("page"), rootId, 0);
    doc->setDisplayName(ventasId, QStringLiteral("Ventas"));
    pe->registerSection(QStringLiteral("Ventas"));

    // Clientes table
    {
        QList<ColumnDef> cols;
        auto c1 = ColumnDef{QUuid::createUuid().toString(QUuid::WithoutBraces), QStringLiteral("Nombre"), QStringLiteral("texto"), 0, true, 150};
        auto c2 = ColumnDef{QUuid::createUuid().toString(QUuid::WithoutBraces), QStringLiteral("Compras"), QStringLiteral("numero"), 1, true, 150};
        auto c3 = ColumnDef{QUuid::createUuid().toString(QUuid::WithoutBraces), QStringLiteral("Precio unit."), QStringLiteral("numero"), 2, true, 150};
        auto c4 = ColumnDef{QUuid::createUuid().toString(QUuid::WithoutBraces), QStringLiteral("Total"), QStringLiteral("formula"), 3, true, 150, QStringLiteral("[Compras]*[Precio unit.]")};
        cols.append(c1); cols.append(c2); cols.append(c3); cols.append(c4);

        QString nodeId = createDatabase(doc, engine, ventasId, QStringLiteral("Clientes"), cols);
        pe->registerTable(QStringLiteral("Ventas"), QStringLiteral("Clientes"), nodeId);

        QList<QString> colIds = {c1.id, c2.id, c3.id};
        addRow(doc, nodeId, colIds, {QStringLiteral("Carlos Nsue"), QStringLiteral("3"), QStringLiteral("50")});
        addRow(doc, nodeId, colIds, {QStringLiteral("Elena Obama"), QStringLiteral("1"), QStringLiteral("120")});
        addRow(doc, nodeId, colIds, {QStringLiteral("Miguel Ndong"), QStringLiteral("5"), QStringLiteral("35")});
        addRow(doc, nodeId, colIds, {QStringLiteral("Ana Bikoro"), QStringLiteral("2"), QStringLiteral("200")});
        addRow(doc, nodeId, colIds, {QStringLiteral("Pedro Mba"), QStringLiteral("4"), QStringLiteral("75")});
        addRow(doc, nodeId, colIds, {QStringLiteral("Laura Nve"), QStringLiteral("6"), QStringLiteral("60")});
        addRow(doc, nodeId, colIds, {QStringLiteral("Juan Asumu"), QStringLiteral("3"), QStringLiteral("90")});
        addRow(doc, nodeId, colIds, {QStringLiteral("Sara Ndong"), QStringLiteral("2"), QStringLiteral("150")});
        addRow(doc, nodeId, colIds, {QStringLiteral("Tomas Nzang"), QStringLiteral("7"), QStringLiteral("45")});
        addRow(doc, nodeId, colIds, {QStringLiteral("Maria Mangue"), QStringLiteral("8"), QStringLiteral("55")});
        addRow(doc, nodeId, colIds, {QStringLiteral("Oscar Mico"), QStringLiteral("1"), QStringLiteral("300")});
        addRow(doc, nodeId, colIds, {QStringLiteral("Lucia Eyi"), QStringLiteral("9"), QStringLiteral("40")});
    }

    // Facturas table
    {
        QList<ColumnDef> cols;
        auto c1 = ColumnDef{QUuid::createUuid().toString(QUuid::WithoutBraces), QStringLiteral("N. Factura"), QStringLiteral("texto"), 0, true, 150};
        auto c2 = ColumnDef{QUuid::createUuid().toString(QUuid::WithoutBraces), QStringLiteral("Monto"), QStringLiteral("numero"), 1, true, 150};
        cols.append(c1); cols.append(c2);

        QString nodeId = createDatabase(doc, engine, ventasId, QStringLiteral("Facturas"), cols);
        pe->registerTable(QStringLiteral("Ventas"), QStringLiteral("Facturas"), nodeId);

        QList<QString> colIds = {c1.id, c2.id};
        addRow(doc, nodeId, colIds, {QStringLiteral("F-001"), QStringLiteral("320")});
        addRow(doc, nodeId, colIds, {QStringLiteral("F-002"), QStringLiteral("150")});
        addRow(doc, nodeId, colIds, {QStringLiteral("F-003"), QStringLiteral("480")});
        addRow(doc, nodeId, colIds, {QStringLiteral("F-004"), QStringLiteral("90")});
        addRow(doc, nodeId, colIds, {QStringLiteral("F-005"), QStringLiteral("750")});
        addRow(doc, nodeId, colIds, {QStringLiteral("F-006"), QStringLiteral("200")});
        addRow(doc, nodeId, colIds, {QStringLiteral("F-007"), QStringLiteral("610")});
        addRow(doc, nodeId, colIds, {QStringLiteral("F-008"), QStringLiteral("330")});
    }

    // ── Inventario section ──
    QString inventarioId = doc->addNode(QStringLiteral("page"), rootId, 1);
    doc->setDisplayName(inventarioId, QStringLiteral("Inventario"));
    pe->registerSection(QStringLiteral("Inventario"));

    // Almacen table
    {
        QList<ColumnDef> cols;
        auto c1 = ColumnDef{QUuid::createUuid().toString(QUuid::WithoutBraces), QStringLiteral("Producto"), QStringLiteral("texto"), 0, true, 150};
        auto c2 = ColumnDef{QUuid::createUuid().toString(QUuid::WithoutBraces), QStringLiteral("Cantidad"), QStringLiteral("numero"), 1, true, 150};
        auto c3 = ColumnDef{QUuid::createUuid().toString(QUuid::WithoutBraces), QStringLiteral("Estado"), QStringLiteral("formula"), 2, true, 150, QStringLiteral("SI([Cantidad]<5,\"Bajo stock\",\"OK\")")};
        cols.append(c1); cols.append(c2); cols.append(c3);

        QString nodeId = createDatabase(doc, engine, inventarioId, QStringLiteral("Almacen"), cols);
        pe->registerTable(QStringLiteral("Inventario"), QStringLiteral("Almacen"), nodeId);

        QList<QString> colIds = {c1.id, c2.id};
        addRow(doc, nodeId, colIds, {QStringLiteral("Tinta impresora"), QStringLiteral("2")});
        addRow(doc, nodeId, colIds, {QStringLiteral("Papel A4"), QStringLiteral("40")});
        addRow(doc, nodeId, colIds, {QStringLiteral("Boligrafos azules"), QStringLiteral("3")});
        addRow(doc, nodeId, colIds, {QStringLiteral("Libretas A5"), QStringLiteral("50")});
        addRow(doc, nodeId, colIds, {QStringLiteral("Grapas"), QStringLiteral("15")});
        addRow(doc, nodeId, colIds, {QStringLiteral("Archivadores"), QStringLiteral("12")});
        addRow(doc, nodeId, colIds, {QStringLiteral("Pizarron blanco"), QStringLiteral("4")});
        addRow(doc, nodeId, colIds, {QStringLiteral("Rotuladores"), QStringLiteral("1")});
        addRow(doc, nodeId, colIds, {QStringLiteral("Toner impresora"), QStringLiteral("6")});
        addRow(doc, nodeId, colIds, {QStringLiteral("Subrayadores"), QStringLiteral("3")});
    }

    // ── Permission grants (matching HTML prototype) ──
    pe->setGrant(QStringLiteral("Ventas"),    QString(), QStringLiteral("secretaria"), QStringLiteral("lectura"));
    pe->setGrant(QStringLiteral("Ventas"),    QString(), QStringLiteral("jefatura"),   QStringLiteral("lectura"));
    pe->setGrant(QStringLiteral("Ventas"),    QString(), QStringLiteral("docente"),    QStringLiteral("sin acceso"));
    pe->setGrant(QStringLiteral("Ventas"),    QString(), QStringLiteral("alumno"),     QStringLiteral("sin acceso"));
    pe->setGrant(QStringLiteral("Ventas"),    QString(), QStringLiteral("director"),   QStringLiteral("lectura"));

    pe->setGrant(QStringLiteral("Inventario"), QString(), QStringLiteral("secretaria"), QStringLiteral("lectura"));
    pe->setGrant(QStringLiteral("Inventario"), QString(), QStringLiteral("jefatura"),   QStringLiteral("lectura"));
    pe->setGrant(QStringLiteral("Inventario"), QString(), QStringLiteral("docente"),    QStringLiteral("sin acceso"));
    pe->setGrant(QStringLiteral("Inventario"), QString(), QStringLiteral("alumno"),     QStringLiteral("sin acceso"));
    pe->setGrant(QStringLiteral("Inventario"), QString(), QStringLiteral("director"),   QStringLiteral("lectura"));

    pe->setGrant(QStringLiteral("Ventas"),    QStringLiteral("Clientes"), QStringLiteral("secretaria"), QStringLiteral("escritura"));
    pe->setGrant(QStringLiteral("Ventas"),    QStringLiteral("Clientes"), QStringLiteral("jefatura"),   QStringLiteral("lectura"));
    pe->setGrant(QStringLiteral("Ventas"),    QStringLiteral("Clientes"), QStringLiteral("docente"),    QStringLiteral("lectura"));
    pe->setGrant(QStringLiteral("Ventas"),    QStringLiteral("Clientes"), QStringLiteral("director"),   QStringLiteral("escritura"));

    pe->setGrant(QStringLiteral("Ventas"),    QStringLiteral("Facturas"), QStringLiteral("secretaria"), QStringLiteral("escritura"));
    pe->setGrant(QStringLiteral("Ventas"),    QStringLiteral("Facturas"), QStringLiteral("jefatura"),   QStringLiteral("escritura"));
    pe->setGrant(QStringLiteral("Ventas"),    QStringLiteral("Facturas"), QStringLiteral("director"),   QStringLiteral("escritura"));

    pe->setGrant(QStringLiteral("Inventario"), QStringLiteral("Almacen"),  QStringLiteral("secretaria"), QStringLiteral("escritura"));
    pe->setGrant(QStringLiteral("Inventario"), QStringLiteral("Almacen"),  QStringLiteral("jefatura"),   QStringLiteral("lectura"));
    pe->setGrant(QStringLiteral("Inventario"), QStringLiteral("Almacen"),  QStringLiteral("docente"),    QStringLiteral("lectura"));
    pe->setGrant(QStringLiteral("Inventario"), QStringLiteral("Almacen"),  QStringLiteral("director"),   QStringLiteral("escritura"));
}
