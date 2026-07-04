import QtQuick
import QtQuick.Controls

Item {
    id: root

    property string blockId: ""
    property string content: ""
    property bool focusOnReady: false
    property alias cursorTarget: textArea
    property int minWidth: parent ? parent.width : 0
    property bool _overflowWrap: false

    signal contentCommitted(string newContent)
    signal enterPressed()
    signal backspaceOnEmpty()
    signal moveFocusUp()
    signal moveFocusDown()
    signal insertBlockAfter(string typeName)

    width: Math.max(minWidth, textArea.contentWidth)
    height: textArea.implicitHeight + 4

    function _checkOverflow() {
        var threshold = textArea.width * 1.05
        if (!_overflowWrap && textArea.contentWidth > threshold)
            _overflowWrap = true
        else if (_overflowWrap && textArea.contentWidth < textArea.width * 0.9)
            _overflowWrap = false
    }

    ListView.onIsCurrentItemChanged: {
        if (ListView.isCurrentItem) {
            Qt.callLater(function() {
                textArea.forceActiveFocus()
                textArea.cursorPosition = textArea.text.length
            })
        }
    }

    onFocusOnReadyChanged: {
        if (focusOnReady && textArea) {
            textArea.forceActiveFocus()
            textArea.cursorPosition = textArea.text.length
        }
    }

    Component.onCompleted: {
        textArea.text = root.content
        if (root.focusOnReady) {
            Qt.callLater(function() {
                textArea.forceActiveFocus()
                textArea.cursorPosition = textArea.text.length
            })
        }
    }

    TextEdit {
        id: textArea
        x: 0
        width: root.minWidth
        y: 2
        height: contentHeight
        leftPadding: 0
        rightPadding: 0

        color: ThemeManager.fgPrimary
        font.pixelSize: ThemeManager.fontSize
        font.family: ThemeManager.fontFamily
        font.letterSpacing: 0.2
        wrapMode: root._overflowWrap ? TextEdit.WrapAnywhere : TextEdit.WordWrap
        selectByMouse: true
        selectionColor: ThemeManager.selectionBg
        selectedTextColor: ThemeManager.selectionFg
        topPadding: 2
        bottomPadding: 2

        cursorVisible: activeFocus

        onContentWidthChanged: {
            root._checkOverflow()
        }

        Keys.onPressed: function(event) {
            if (event.key === Qt.Key_Return
                    && !(event.modifiers & Qt.ShiftModifier)
                    && !(event.modifiers & Qt.ControlModifier)) {
                event.accepted = true
                root.enterPressed()
                return
            }
            if (event.key === Qt.Key_Backspace && textArea.text.length === 0) {
                event.accepted = true
                root.backspaceOnEmpty()
                return
            }
            if (event.key === Qt.Key_Up && textArea.cursorPosition === 0) {
                event.accepted = true
                root.moveFocusUp()
                return
            }
            if (event.key === Qt.Key_Down
                    && textArea.cursorPosition === textArea.text.length) {
                event.accepted = true
                root.moveFocusDown()
                return
            }
        }

        onTextChanged: {
            if (textArea.text === "/") {
                insertMenu.open()
            } else if (insertMenu.opened && !textArea.text.startsWith("/")) {
                insertMenu.close()
            }
            root.contentCommitted(textArea.text)
        }
    }

    BlockInsertMenu {
        id: insertMenu
        parent: root
        x: 0
        y: textArea.cursorRectangle.y + 20
        onBlockTypeSelected: function(typeName) {
            textArea.text = ""
            root.contentCommitted("")
            root.insertBlockAfter(typeName)
        }
    }

    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: 1
        color: textArea.activeFocus ? ThemeManager.accent : "transparent"
        opacity: textArea.activeFocus ? 0.3 : 0

        Behavior on color {
            ColorAnimation { duration: ThemeManager.transitionFast }
        }
        Behavior on opacity {
            NumberAnimation { duration: ThemeManager.transitionFast }
        }
    }
}
