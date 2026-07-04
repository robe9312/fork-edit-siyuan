#include <QApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QDir>
#include "ThemeManager.h"
#include "DocumentStore.h"
#include "BlockEngine.h"
#include "Document.h"
#include "BlockModel.h"
#include "PageListModel.h"
#include "RootNodesModel.h"
#include "ChildrenModel.h"
#include "IBlock.h"
#include "ParagraphBlock.h"
#include "DatabaseBlock.h"
#include "PermissionEngine.h"
#include "DemoData.h"
#include "SqlitePersistence.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("Rohdinn"));
    app.setOrganizationName(QStringLiteral("Rohdinn"));

    QString themesDir = QCoreApplication::applicationDirPath() + "/../themes";
    if (!QDir(themesDir).exists())
        themesDir = QCoreApplication::applicationDirPath() + "/../../themes";

    ThemeManager themeManager(themesDir);
    PermissionEngine permissionEngine;
    DocumentStore documentStore;
    BlockModel blockModel(&documentStore);
    PageListModel pageListModel(&documentStore);
    RootNodesModel rootNodesModel(documentStore.document());
    ChildrenModel childrenModel(documentStore.document(), documentStore.blockEngine());

    ParagraphBlock::registerType();
    DatabaseBlock::registerType();

    documentStore.blockEngine()->registerBlock(QStringLiteral("paragraph"), IBlock::create(QStringLiteral("paragraph")));
    documentStore.blockEngine()->registerBlock(QStringLiteral("page"),      IBlock::create(QStringLiteral("paragraph")));
    documentStore.blockEngine()->registerBlock(QStringLiteral("database"), IBlock::create(QStringLiteral("database")));

    QObject::connect(&documentStore, &DocumentStore::currentPageChanged,
                     &rootNodesModel, [&]() { rootNodesModel.setCurrentId(documentStore.currentPageId()); });

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("ThemeManager", &themeManager);
    engine.rootContext()->setContextProperty("PermissionEngine", &permissionEngine);
    engine.rootContext()->setContextProperty("DocumentStore", &documentStore);
    engine.rootContext()->setContextProperty("BlockEngine", static_cast<QObject*>(documentStore.blockEngine()));
    engine.rootContext()->setContextProperty("Document", static_cast<QObject*>(documentStore.document()));
    engine.rootContext()->setContextProperty("BlockModel", &blockModel);
    engine.rootContext()->setContextProperty("PageListModel", &pageListModel);
    engine.rootContext()->setContextProperty("RootNodesModel", &rootNodesModel);
    engine.rootContext()->setContextProperty("ChildrenModel", &childrenModel);

    // Wire PermissionEngine → BlockEngine for dispatchEvent guards
    documentStore.blockEngine()->setPermissionEngine(&permissionEngine);
    documentStore.setPermissionEngine(&permissionEngine);

    // Persistence: SQLite database next to the executable
    QString dbPath = QCoreApplication::applicationDirPath() + QStringLiteral("/rohdinn.db");
    auto *sqlite = new SqlitePersistence(dbPath, &app);
    documentStore.setPersistenceEngine(sqlite);

    // Use a fixed key so the document survives across runs
    documentStore.setPersistenceKey(QStringLiteral("main"));
    if (!documentStore.loadFromPersistence(QStringLiteral("main"))) {
        initDemoData(&permissionEngine, documentStore.document(), documentStore.blockEngine());
        // Save the initial demo data so it persists across sessions
        documentStore.saveToPersistence();
    }

    // Catches any future removal of setPermissionEngine above —
    // without it, all three guard points silently fail open.
    Q_ASSERT_X(documentStore.blockEngine()->hasPermissionEngine(),
               "main", "PermissionEngine not wired — guards fail open.");

    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed,
                     &app, []() { QCoreApplication::exit(-1); },
                     Qt::QueuedConnection);

    engine.loadFromModule("Rohdinn", "Main");

    return app.exec();
}
