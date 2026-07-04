import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root
    color: ThemeManager.bgWorkspace

    property string currentSection: ""
    property string currentTable: ""

    signal sectionSelected(string section)
    signal tableSelected(string section, string table, string nodeId)

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // Header with user info and logout
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 44
            color: "transparent"

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 16
                anchors.rightMargin: 8
                spacing: 4

                Text {
                    text: "RØHDINN"
                    color: ThemeManager.fgPrimary
                    font.pixelSize: 13
                    font.weight: Font.Bold
                }

                Item { Layout.fillWidth: true }

                Text {
                    text: PermissionEngine.currentUsername
                    color: ThemeManager.fgMuted
                    font.pixelSize: 11
                    visible: PermissionEngine.loggedIn
                }

                Rectangle {
                    width: 20
                    height: 20
                    radius: 4
                    color: "transparent"

                    Text {
                        anchors.centerIn: parent
                        text: "\u23FB"
                        color: ThemeManager.fgMuted
                        font.pixelSize: 14
                    }

                    MouseArea {
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: PermissionEngine.logout()
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 1
            color: ThemeManager.border
        }

        ListView {
            id: sectionList
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.leftMargin: 4
            Layout.rightMargin: 4
            Layout.topMargin: 4
            clip: true
            spacing: 1

            model: {
                PermissionEngine.dataVersion
                var allItems = PermissionEngine.sectionsWithTables()
                var filtered = []

                // Configuración only for creator
                if (PermissionEngine.currentRole === "creator")
                    filtered.push({name: "Configuración", tables: []})

                for (var i = 0; i < allItems.length; i++) {
                    var sec = allItems[i]
                    // Skip sections where user has no read access
                    if (PermissionEngine.currentRole !== "creator" && !PermissionEngine.canReadSection(sec.name))
                        continue

                    // Filter tables within section to only those user can read
                    var visibleTables = []
                    for (var t = 0; t < sec.tables.length; t++) {
                        var tbl = sec.tables[t]
                        if (PermissionEngine.currentRole === "creator" || PermissionEngine.canRead(tbl.nodeId))
                            visibleTables.push(tbl)
                    }

                    filtered.push({name: sec.name, tables: visibleTables})
                }
                return filtered
            }

            delegate: Item {
                id: secItem
                required property var modelData
                width: sectionList.width
                height: secHeader.height + tablesCol.height + 4

                property var sec: modelData
                readonly property bool _isConfig: sec.name === "Configuración"

                Rectangle {
                    id: secHeader
                    width: parent.width
                    height: 32
                    radius: 4
                    color: {
                        if (root.currentSection === sec.name)
                            return ThemeManager.accent
                        if (secMouse.containsMouse)
                            return ThemeManager.hover
                        return "transparent"
                    }

                    Behavior on color {
                        ColorAnimation { duration: ThemeManager.transitionFast }
                    }

                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        anchors.left: parent.left
                        anchors.leftMargin: 10
                        text: _isConfig ? "\u2699 " + sec.name : "\uD83D\uDCC1 " + sec.name
                        color: root.currentSection === sec.name ? ThemeManager.accentText : ThemeManager.fgPrimary
                        font.pixelSize: 13
                        font.weight: root.currentSection === sec.name ? Font.Medium : Font.Normal
                        elide: Text.ElideRight
                    }

                    MouseArea {
                        id: secMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            root.sectionSelected(sec.name)
                            if (sec.tables.length > 0)
                                root.tableSelected(sec.name, sec.tables[0].name, sec.tables[0].nodeId)
                        }
                    }
                }

                Column {
                    id: tablesCol
                    anchors.top: secHeader.bottom
                    anchors.left: parent.left
                    anchors.leftMargin: 8
                    anchors.right: parent.right
                    spacing: 1
                    visible: root.currentSection === sec.name && !_isConfig

                    Repeater {
                        model: sec.tables

                        delegate: Rectangle {
                            required property var modelData
                            readonly property var _tbl: modelData
                            width: parent.width
                            height: 28
                            radius: 3
                            color: {
                                if (root.currentTable === _tbl.name && root.currentSection === sec.name)
                                    return ThemeManager.hover
                                return "transparent"
                            }

                            Text {
                                anchors.verticalCenter: parent.verticalCenter
                                anchors.left: parent.left
                                anchors.leftMargin: 12
                                text: "\u2500 " + _tbl.name
                                color: root.currentTable === _tbl.name ? ThemeManager.fgPrimary : ThemeManager.fgMuted
                                font.pixelSize: 12
                                elide: Text.ElideRight
                            }

                            MouseArea {
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: root.tableSelected(sec.name, _tbl.name, _tbl.nodeId)
                            }
                        }
                    }

                    Text {
                        anchors.left: parent.left
                        anchors.leftMargin: 12
                        height: sec.tables.length === 0 ? 20 : 0
                        visible: sec.tables.length === 0
                        text: "sin tablas"
                        color: ThemeManager.fgMuted
                        font.pixelSize: 11
                    }
                }
            }

            ScrollBar.vertical: ScrollBar {
                width: 6
                policy: ScrollBar.AsNeeded
                background: Rectangle { color: "transparent" }
                contentItem: Rectangle {
                    radius: 3
                    color: ThemeManager.scrollbar
                }
            }
        }

        // New section input for creator
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: PermissionEngine.currentRole === "creator" ? 44 : 0
            visible: PermissionEngine.currentRole === "creator"
            color: "transparent"

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 8
                spacing: 6

                TextField {
                    id: newSecField
                    Layout.fillWidth: true
                    Layout.preferredHeight: 28
                    placeholderText: "nueva sección"
                    color: ThemeManager.fgPrimary
                    font.pixelSize: 12
                    background: Rectangle {
                        radius: 4
                        color: ThemeManager.hover
                        border.width: newSecField.activeFocus ? 1 : 0
                        border.color: ThemeManager.accent
                    }
                }

                Button {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 28
                    text: "+ sección"
                    font.pixelSize: 12
                    onClicked: {
                        var name = newSecField.text.trim()
                        if (name) {
                            PermissionEngine.registerSection(name)
                            root.sectionSelected(name)
                            newSecField.text = ""
                        }
                    }
                }
            }
        }
    }
}
