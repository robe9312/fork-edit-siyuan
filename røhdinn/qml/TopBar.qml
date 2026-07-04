import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root
    color: ThemeManager.bgWorkspace

    property string _sectionBreadcrumb: {
        var w = root.parent
        return w && w.currentSection ? w.currentSection : ""
    }
    property string _tableBreadcrumb: {
        var w = root.parent
        return w && w.currentTable ? w.currentTable : ""
    }
    readonly property string _role: PermissionEngine.currentRole || ""
    readonly property string _grant: PermissionEngine.loggedIn && root._sectionBreadcrumb && root._tableBreadcrumb
        ? PermissionEngine.grantString(PermissionEngine.currentRole, root._sectionBreadcrumb, root._tableBreadcrumb)
        : ""

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 16
        anchors.rightMargin: 8
        spacing: 12

        // Left side: breadcrumb
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            RowLayout {
                anchors.verticalCenter: parent.verticalCenter
                spacing: 6

                // Role badge
                Rectangle {
                    height: 24
                    radius: 4
                    color: {
                        if (root._role === "creator") return ThemeManager.accent
                        return ThemeManager.hover
                    }
                    visible: PermissionEngine.loggedIn

                    RowLayout {
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter
                        anchors.leftMargin: 8
                        anchors.rightMargin: 8
                        spacing: 4

                        Text {
                            text: root._role === "creator" ? "\uD83D\uDC51" : "\uD83D\uDEE1"
                            font.pixelSize: 12
                            color: root._role === "creator" ? ThemeManager.accentText : ThemeManager.fgMuted
                        }

                        Text {
                            text: root._role === "creator"
                                ? "Creador — acceso total"
                                : root._role + " (" + root._grant + ")"
                            color: root._role === "creator" ? ThemeManager.accentText : ThemeManager.fgMuted
                            font.pixelSize: 11
                            font.weight: root._role === "creator" ? Font.Bold : Font.Normal
                        }
                    }
                }

                Text {
                    text: "/"
                    color: ThemeManager.fgMuted
                    font.pixelSize: 13
                    visible: root._sectionBreadcrumb !== ""
                }

                Text {
                    text: root._sectionBreadcrumb
                    color: ThemeManager.fgPrimary
                    font.pixelSize: 13
                    font.weight: Font.Medium
                    visible: text !== ""
                }

                Text {
                    text: "/"
                    color: ThemeManager.fgMuted
                    font.pixelSize: 13
                    visible: root._tableBreadcrumb !== ""
                }

                Text {
                    text: root._tableBreadcrumb
                    color: ThemeManager.fgPrimary
                    font.pixelSize: 13
                    font.weight: Font.Bold
                    visible: text !== ""
                }
            }
        }

        // Right side: user & theme
        Text {
            text: PermissionEngine.currentUsername
            color: ThemeManager.fgMuted
            font.pixelSize: 12
        }

        Item {
            Layout.preferredWidth: 32
            Layout.fillHeight: true

            Rectangle {
                id: themeBtn
                anchors.centerIn: parent
                width: 24
                height: 24
                radius: 4
                color: "transparent"

                Behavior on color {
                    ColorAnimation { duration: ThemeManager.transitionFast }
                }

                Text {
                    anchors.centerIn: parent
                    text: "\u2630"
                    color: ThemeManager.fgMuted
                    font.pixelSize: 14
                }

                MouseArea {
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onEntered: themeBtn.color = ThemeManager.hover
                    onExited: themeBtn.color = "transparent"
                    onClicked: themeMenu.open()
                }

                Popup {
                    id: themeMenu
                    y: parent.height + 4
                    x: -120
                    padding: 4
                    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

                    background: Rectangle {
                        color: ThemeManager.bgPage
                        border.color: ThemeManager.border
                        radius: 4
                    }

                    contentItem: Column {
                        spacing: 2

                        Repeater {
                            model: ListModel {
                                ListElement { display: "BlackBook"; file: "blackbook" }
                                ListElement { display: "Dark"; file: "dark" }
                                ListElement { display: "Dracula"; file: "dracula" }
                                ListElement { display: "Light"; file: "light" }
                            }

                            delegate: Rectangle {
                                required property string display
                                required property string file
                                width: 120
                                height: 28
                                radius: 2
                                color: mouse.containsMouse ? ThemeManager.hover : "transparent"

                                Text {
                                    anchors.verticalCenter: parent.verticalCenter
                                    anchors.left: parent.left
                                    anchors.leftMargin: 8
                                    text: parent.display
                                    color: ThemeManager.fgPrimary
                                    font.pixelSize: 13
                                }

                                MouseArea {
                                    id: mouse
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: {
                                        ThemeManager.switchTheme(file)
                                        themeMenu.close()
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: 1
        color: ThemeManager.border
    }
}
