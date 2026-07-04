import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root

    property string currentTab: "usuarios"

    function refresh() { tabRepeater.model = 0; tabRepeater.model = tabsModel }

    readonly property var tabsModel: [
        { id: "usuarios",  label: "Usuarios" },
        { id: "roles",     label: "Roles" },
        { id: "permisos",  label: "Permisos" }
    ]

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // Tabs
        Row {
            id: tabRow
            Layout.fillWidth: true
            Layout.preferredHeight: 36
            spacing: 4
            leftPadding: 8

            Repeater {
                id: tabRepeater
                model: tabsModel

                delegate: Rectangle {
                    required property var modelData
                    width: 100
                    height: parent.height
                    radius: 6
                    color: modelData.id === root.currentTab ? ThemeManager.bgPage : "transparent"

                    Text {
                        anchors.centerIn: parent
                        text: modelData.label
                        color: modelData.id === root.currentTab ? ThemeManager.accent : ThemeManager.fgMuted
                        font.pixelSize: 13
                        font.weight: modelData.id === root.currentTab ? Font.Bold : Font.Normal
                    }

                    MouseArea {
                        anchors.fill: parent
                        onClicked: { root.currentTab = modelData.id; contentLoader.sourceComponent = undefined; Qt.callLater(loadTab) }
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 1
            color: ThemeManager.border
        }

        Loader {
            id: contentLoader
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.margins: 12
        }
    }

    Component.onCompleted: Qt.callLater(loadTab)

    function loadTab() {
        if (root.currentTab === "usuarios") contentLoader.sourceComponent = usersTab
        else if (root.currentTab === "roles") contentLoader.sourceComponent = rolesTab
        else contentLoader.sourceComponent = permisosTab
    }

    // --- Users Tab ---
    Component {
        id: usersTab
        ColumnLayout {
            spacing: 10

            Text { text: "Usuarios"; font.pixelSize: 16; font.weight: Font.Bold; color: ThemeManager.fgPrimary }

            ListView {
                Layout.fillWidth: true
                Layout.preferredHeight: Math.min(240, count * 36)
                model: PermissionEngine.users()
                clip: true
                spacing: 4

                delegate: Rectangle {
                    required property var modelData
                    width: parent.width
                    height: 32
                    color: "transparent"
                    radius: 4

                    RowLayout {
                        anchors.fill: parent
                        spacing: 8

                        Text {
                            text: modelData.displayName
                            color: ThemeManager.fgPrimary
                            font.pixelSize: 13
                            Layout.preferredWidth: 140
                        }

                        Text {
                            text: "@" + modelData.username
                            color: ThemeManager.fgMuted
                            font.pixelSize: 12
                            Layout.preferredWidth: 100
                        }

                        ComboBox {
                            model: PermissionEngine.roles
                            currentIndex: {
                                var idx = model.indexOf(modelData.role)
                                return idx >= 0 ? idx : 0
                            }
                            enabled: modelData.role !== "creator"
                            Layout.preferredWidth: 120
                            onActivated: function(index) {
                                PermissionEngine.setUserRole(modelData.username, model[index])
                            }
                        }

                        Button {
                            text: "eliminar"
                            visible: modelData.username !== "admin"
                            flat: true
                            onClicked: PermissionEngine.removeUser(modelData.username)
                        }
                    }
                }
            }

            RowLayout {
                spacing: 6

                TextField {
                    id: nuName
                    placeholderText: "Nombre"
                    Layout.preferredWidth: 120
                    color: ThemeManager.fgPrimary
                }
                TextField {
                    id: nuLogin
                    placeholderText: "usuario"
                    Layout.preferredWidth: 100
                    color: ThemeManager.fgPrimary
                }
                TextField {
                    id: nuPass
                    placeholderText: "contraseña"
                    Layout.preferredWidth: 100
                    echoMode: TextInput.Password
                    color: ThemeManager.fgPrimary
                }
                ComboBox {
                    id: nuRole
                    model: PermissionEngine.roles
                    Layout.preferredWidth: 100
                }
                Button {
                    text: "Añadir"
                    onClicked: {
                        if (nuName.text && nuLogin.text && nuPass.text)
                            PermissionEngine.addUser(nuLogin.text, nuPass.text, nuRole.currentText, nuName.text)
                    }
                }
            }
        }
    }

    // --- Roles Tab ---
    Component {
        id: rolesTab
        ColumnLayout {
            spacing: 10

            Text { text: "Roles"; font.pixelSize: 16; font.weight: Font.Bold; color: ThemeManager.fgPrimary }

            ListView {
                Layout.fillWidth: true
                Layout.preferredHeight: Math.min(240, count * 36)
                model: PermissionEngine.roles
                clip: true
                spacing: 4

                delegate: Rectangle {
                    required property string modelData
                    width: parent.width
                    height: 32
                    color: "transparent"

                    RowLayout {
                        anchors.fill: parent
                        spacing: 8

                        Text {
                            text: modelData
                            color: ThemeManager.fgPrimary
                            font.pixelSize: 13
                            Layout.preferredWidth: 140
                        }

                        Button {
                            text: "eliminar"
                            flat: true
                            onClicked: PermissionEngine.removeRole(modelData)
                        }
                    }
                }
            }

            RowLayout {
                spacing: 6
                TextField {
                    id: nrName
                    placeholderText: "Nuevo rol"
                    Layout.preferredWidth: 140
                    color: ThemeManager.fgPrimary
                }
                Button {
                    text: "Añadir"
                    onClicked: {
                        if (nrName.text) PermissionEngine.addRole(nrName.text)
                    }
                }
            }
        }
    }

    // --- Permissions Tab (matching HTML prototype) ---
    Component {
        id: permisosTab
        ColumnLayout {
            spacing: 10

            Text { text: "Permisos por sección y tabla"; font.pixelSize: 16; font.weight: Font.Bold; color: ThemeManager.fgPrimary }
            Text { text: "Si una tabla no tiene override, hereda el permiso de su sección."; font.pixelSize: 12; color: ThemeManager.fgMuted }

            Flickable {
                Layout.fillWidth: true
                Layout.fillHeight: true
                contentWidth: permTable.width
                contentHeight: permTable.height
                clip: true

                Column {
                    id: permTable
                    spacing: 0

                    // Header row
                    Row {
                        spacing: 0
                        Rectangle {
                            width: 180
                            height: 32
                            color: ThemeManager.border
                            Text {
                                anchors.verticalCenter: parent.verticalCenter
                                anchors.left: parent.left
                                anchors.leftMargin: 8
                                text: "Sección / Tabla"
                                font.pixelSize: 12
                                font.weight: Font.Bold
                                color: ThemeManager.fgPrimary
                            }
                        }

                        Repeater {
                            model: PermissionEngine.roles
                            delegate: Rectangle {
                                width: 110
                                height: 32
                                color: ThemeManager.border
                                Text {
                                    anchors.centerIn: parent
                                    text: modelData
                                    font.pixelSize: 11
                                    font.weight: Font.Bold
                                    color: ThemeManager.fgPrimary
                                    font.capitalization: Font.Capitalize
                                }
                            }
                        }
                    }

                    // Section and table rows
                    Repeater {
                        model: PermissionEngine.sectionsWithTables()

                        delegate: Item {
                            required property var modelData
                            readonly property var sec: modelData
                            width: permTable.width
                            height: childrenRect.height
                            visible: sec.name !== "Configuración"

                            Column {
                                width: parent.width
                                spacing: 0

                                // Section row
                                Rectangle {
                                    width: parent.width
                                    height: 30
                                    color: ThemeManager.hover

                                    Row {
                                        spacing: 0
                                        Rectangle {
                                            width: 180
                                            height: parent.height
                                            color: "transparent"
                                            Text {
                                                anchors.verticalCenter: parent.verticalCenter
                                                anchors.left: parent.left
                                                anchors.leftMargin: 8
                                                text: "\uD83D\uDCC1 " + sec.name
                                                font.pixelSize: 12
                                                font.weight: Font.Bold
                                                color: ThemeManager.fgPrimary
                                            }
                                        }

                                        Repeater {
                                            model: PermissionEngine.roles
                                            delegate: Rectangle {
                                                required property string modelData
                                                readonly property string _roleName: modelData
                                                width: 110
                                                height: 30
                                                color: "transparent"

                                                ComboBox {
                                                    anchors.centerIn: parent
                                                    width: parent.width - 8
                                                    height: 24
                                                    font.pixelSize: 11
                                                    model: ["sin acceso", "lectura", "escritura", "estructura"]
                                                    currentIndex: {
                                                        PermissionEngine.dataVersion
                                                        var v = PermissionEngine.grantString(_roleName, sec.name, "")
                                                        return model.indexOf(v)
                                                    }
                                                    onActivated: function(idx) {
                                                        PermissionEngine.setGrant(sec.name, "", _roleName, model[idx])
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }

                                // Table rows
                                Repeater {
                                    model: sec.tables

                                    delegate: Rectangle {
                                        required property var modelData
                                        readonly property string _tblName: typeof modelData === "string" ? modelData : modelData.name
                                        width: parent.width
                                        height: 30
                                        color: "transparent"

                                        Row {
                                            spacing: 0
                                            Rectangle {
                                                width: 180
                                                height: parent.height
                                                color: "transparent"
                                                Text {
                                                    anchors.verticalCenter: parent.verticalCenter
                                                    anchors.left: parent.left
                                                    anchors.leftMargin: 24
                                                    text: "\u2514\u2500 " + _tblName
                                                    font.pixelSize: 12
                                                    color: ThemeManager.fgPrimary
                                                }
                                            }

                                            Repeater {
                                                model: PermissionEngine.roles
                                                delegate: Rectangle {
                                                    required property string modelData
                                                    readonly property string _roleName: modelData
                                                    width: 110
                                                    height: 30
                                                    color: "transparent"

                                                    ComboBox {
                                                        anchors.centerIn: parent
                                                        width: parent.width - 8
                                                        height: 24
                                                        font.pixelSize: 11
                                                        model: {
                                                            PermissionEngine.dataVersion
                                                            var inherited = PermissionEngine.grantString(_roleName, sec.name, "")
                                                            return ["(hereda: " + inherited + ")", "sin acceso", "lectura", "escritura", "estructura"]
                                                        }
                                                        currentIndex: {
                                                            PermissionEngine.dataVersion
                                                            var v = PermissionEngine.grantString(_roleName, sec.name, _tblName)
                                                            if (v === PermissionEngine.grantString(_roleName, sec.name, "")) return 0
                                                            var idx = ["(hereda: " + PermissionEngine.grantString(_roleName, sec.name, "") + ")", "sin acceso", "lectura", "escritura", "estructura"].indexOf(v)
                                                            return idx >= 0 ? idx : 0
                                                        }
                                                        onActivated: function(idx) {
                                                            if (idx === 0) {
                                                                PermissionEngine.setGrant(sec.name, _tblName, _roleName, "")
                                                            } else {
                                                                PermissionEngine.setGrant(sec.name, _tblName, _roleName, model[idx])
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
