import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root

    property int sidebarWidth: ThemeManager.sidebarWidth
    property real _resizeStartX: 0
    property real _resizeStartWidth: 0
    property string currentSection: ""
    property string currentTable: ""
    property string currentTableNodeId: ""

    function refreshFromLogin() {
        var secs = PermissionEngine.sectionsWithTables()
        if (secs.length > 0) {
            root.currentSection = secs[0].name
            if (secs[0].tables.length > 0) {
                root.currentTable = secs[0].tables[0].name
                root.currentTableNodeId = secs[0].tables[0].nodeId
            }
        }
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        Sidebar {
            id: sidebar
            Layout.preferredWidth: root.sidebarWidth
            Layout.maximumWidth: 400
            Layout.minimumWidth: 180
            Layout.fillHeight: true
            currentSection: root.currentSection
            currentTable: root.currentTable
            onSectionSelected: function(sec) {
                root.currentSection = sec
                if (sec === "Configuración")
                    root.currentTable = ""
            }
            onTableSelected: function(sec, tbl, nodeId) {
                root.currentSection = sec
                root.currentTable = tbl
                root.currentTableNodeId = nodeId
            }
        }

        MouseArea {
            id: resizeHandle
            Layout.preferredWidth: 4
            Layout.fillHeight: true
            cursorShape: Qt.SplitHCursor

            Rectangle {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                color: ThemeManager.border
                opacity: 0.5
            }

            onPressed: {
                _resizeStartWidth = root.sidebarWidth
                _resizeStartX = mapToItem(root, mouseX, 0).x
            }

            onPositionChanged: function(mouse) {
                if (pressed) {
                    var curX = mapToItem(root, mouseX, 0).x
                    var delta = curX - _resizeStartX
                    root.sidebarWidth = Math.max(180, Math.min(400, _resizeStartWidth + delta))
                }
            }
        }

        Item {
            id: documentContainer
            Layout.fillWidth: true
            Layout.fillHeight: true

            TopBar {
                id: topBar
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                height: ThemeManager.topbarHeight
            }

            // ConfigPanel for Configuración section
            ConfigPanel {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: topBar.bottom
                anchors.bottom: parent.bottom
                visible: root.currentSection === "Configuración"
            }

            // DatabaseBlock for data tables
            DatabaseBlock {
                id: dataTable
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.verticalCenter: parent.verticalCenter
                anchors.verticalCenterOffset: -10
                width: Math.min(parent.width - 24, 900)
                height: implicitHeight
                visible: root.currentSection !== "Configuración" && root.currentTable !== ""
                sectionName: root.currentSection
                tableName: root.currentTable
                blockId: root.currentTableNodeId
                engine: BlockEngine
            }

            // DocumentView fallback
            DocumentView {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: topBar.bottom
                anchors.bottom: parent.bottom
                visible: root.currentSection !== "Configuración" && root.currentTable === ""
            }
        }
    }
}
