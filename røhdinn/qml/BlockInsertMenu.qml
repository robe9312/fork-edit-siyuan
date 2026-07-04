import QtQuick
import QtQuick.Controls

Popup {
    id: root

    signal blockTypeSelected(string typeName)
    property var _blockTypes: BlockEngine.registeredBlockTypes()

    width: 200
    height: Math.min(contentHeight, 300)
    padding: 0
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    background: Rectangle {
        radius: 8
        color: ThemeManager.bgPage
        border.width: 1
        border.color: ThemeManager.border
    }

    ListView {
        id: list
        property var popup: root
        anchors.fill: parent
        anchors.margins: 0
        implicitHeight: contentHeight
        spacing: 2
        clip: true
        model: root._blockTypes

        delegate: Item {
            required property string modelData
            readonly property var _menu: root

            width: list.width
            height: 36

            Rectangle {
                anchors.fill: parent
                anchors.leftMargin: 4
                anchors.rightMargin: 4
                radius: 4
                color: mouse.containsMouse ? ThemeManager.hover : "transparent"
            }

            Text {
                anchors.verticalCenter: parent.verticalCenter
                anchors.left: parent.left
                anchors.leftMargin: 12
                text: modelData
                color: ThemeManager.fgPrimary
                font.pixelSize: 13
                font.family: ThemeManager.fontFamily
                font.capitalization: Font.Capitalize
            }

            MouseArea {
                id: mouse
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: {
                    _menu.blockTypeSelected(modelData)
                    _menu.close()
                }
            }
        }
    }
}
