cmake_minimum_required(VERSION 3.16)
project(Rohdinn
    VERSION 0.1.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Qml Quick QuickControls2 Widgets Sql)

qt_add_executable(rohdinn
    src/main.cpp
    src/ThemeManager.cpp
    src/DocumentStore.cpp
    src/Document.cpp
    src/IBlock.cpp
    src/BlockEngine.cpp
    src/ParagraphBlock.cpp
    src/DatabaseBlock.cpp
    src/BlockModel.cpp
    src/PageListModel.cpp
    src/RootNodesModel.cpp
    src/ChildrenModel.cpp
    src/FormulaEngine.cpp
    src/PermissionEngine.cpp
    src/PersistenceEngine.cpp
    src/DemoData.cpp
    src/SqlitePersistence.cpp
)

qt_add_qml_module(rohdinn
    URI Rohdinn
    VERSION 0.1
    QML_FILES
        Main.qml
        qml/MainWindow.qml
        qml/TopBar.qml
        qml/Sidebar.qml
        qml/DocumentView.qml
        qml/Page.qml
        qml/ParagraphBlock.qml
        qml/DatabaseBlock.qml
        qml/BlockInsertMenu.qml
        qml/LoginScreen.qml
        qml/ConfigPanel.qml
)

target_link_libraries(rohdinn PRIVATE
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Widgets
    Qt6::Sql
)

target_include_directories(rohdinn PRIVATE src)

# Copy themes directory next to the binary for development
configure_file(
    ${CMAKE_SOURCE_DIR}/themes/blackbook.json
    ${CMAKE_BINARY_DIR}/themes/blackbook.json COPYONLY
)
configure_file(
    ${CMAKE_SOURCE_DIR}/themes/dark.json
    ${CMAKE_BINARY_DIR}/themes/dark.json COPYONLY
)
configure_file(
    ${CMAKE_SOURCE_DIR}/themes/dracula.json
    ${CMAKE_BINARY_DIR}/themes/dracula.json COPYONLY
)
configure_file(
    ${CMAKE_SOURCE_DIR}/themes/light.json
    ${CMAKE_BINARY_DIR}/themes/light.json COPYONLY
)

install(TARGETS rohdinn RUNTIME DESTINATION bin)
install(DIRECTORY themes/ DESTINATION share/rohdinn/themes)
