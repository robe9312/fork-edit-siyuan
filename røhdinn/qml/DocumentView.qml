import QtQuick
import QtQuick.Controls

Rectangle {
    id: root
    color: ThemeManager.bgWorkspace

    property var pageId: DocumentStore.currentPageId
    property string currentFocusId: ""
    property var _blockEngine: BlockEngine

    function _focusCurrent() {
        var delegate = blockList.currentItem
        var block = delegate ? delegate.activeBlock : null
        if (block && block.cursorTarget)
            block.cursorTarget.forceActiveFocus()
    }

    onPageIdChanged: {
        ChildrenModel.parentId = pageId
        blockList.contentY = 0
        blockList.currentIndex = 0
        Qt.callLater(_focusCurrent)
    }

    Component.onCompleted: {
        ChildrenModel.parentId = pageId
        blockList.currentIndex = 0
        Qt.callLater(_focusCurrent)
    }

    Connections {
        target: DocumentStore
        function onCurrentPageChanged() {
            ChildrenModel.parentId = DocumentStore.currentPageId
            blockList.contentY = 0
            blockList.currentIndex = 0
            Qt.callLater(root._focusCurrent)
        }
    }

    Connections {
        target: root._blockEngine
        function onFocusChanged(id) {
            root.currentFocusId = id
            var row = ChildrenModel.rowOf(id)
            if (row >= 0) {
                blockList.currentIndex = row
                blockList.positionViewAtIndex(row, ListView.Contain)
                Qt.callLater(root._focusCurrent)
            }
        }
    }

    Item {
        anchors.fill: parent
        anchors.topMargin: 40
        anchors.bottomMargin: 40

        Rectangle {
            id: page
            x: Math.max((parent.width - width) / 2, 0)
            y: 0
            width: Math.min(ThemeManager.pageMaxWidth, parent.width - 32)
            height: parent.height
            color: ThemeManager.bgPage
            radius: ThemeManager.radius
            clip: true

            ListView {
                id: blockList
                anchors.fill: parent
                anchors.leftMargin: ThemeManager.pagePaddingH
                anchors.rightMargin: ThemeManager.pagePaddingH
                anchors.topMargin: ThemeManager.pagePaddingV
                anchors.bottomMargin: ThemeManager.pagePaddingV
                model: ChildrenModel
                spacing: ThemeManager.blockSpacing
                clip: true
                contentWidth: contentItem.childrenRect.width
                boundsBehavior: Flickable.StopAtBounds
                pixelAligned: true
                focus: true
                keyNavigationEnabled: false
                highlightFollowsCurrentItem: false

                ScrollBar.vertical: ScrollBar {
                    id: scrollBar
                    width: 6
                    policy: ScrollBar.AsNeeded
                    background: Rectangle { color: "transparent" }
                    contentItem: Rectangle {
                        radius: 3
                        color: ThemeManager.scrollbar
                        Behavior on color {
                            ColorAnimation { duration: ThemeManager.transitionNormal }
                        }
                    }
                }

                ScrollBar.horizontal: ScrollBar {
                    policy: ScrollBar.AsNeeded
                    height: 6
                    background: Rectangle { color: "transparent" }
                    contentItem: Rectangle {
                        radius: 3
                        color: ThemeManager.scrollbar
                        Behavior on color {
                            ColorAnimation { duration: ThemeManager.transitionNormal }
                        }
                    }
                }

                delegate: Item {
                    id: blockDelegate
                    required property string nodeId
                    required property string nodeType
                    required property string content

                    readonly property Item activeBlock: nodeType === "database" ? dbBlock : paraBlock

                    property string _blockDataCache: nodeType === "database" ? root._blockEngine.blockDataJson(nodeId) : ""

                    ParagraphBlock {
                        id: paraBlock
                        readonly property var _engine: root._blockEngine

                        visible: blockDelegate.nodeType !== "database"
                        blockId: blockDelegate.nodeId
                        content: blockDelegate.content
                        minWidth: blockList.width
                        focusOnReady: root.currentFocusId === blockDelegate.nodeId

                        onEnterPressed: {
                            _engine.dispatchKeyReturn(blockId)
                        }

                        onBackspaceOnEmpty: {
                            _engine.dispatchKeyBackspace(blockId)
                        }

                        onContentCommitted: function(newContent) {
                            _engine.setBlockContent(blockId, newContent)
                        }

                        onMoveFocusUp: {
                            _engine.dispatchKeyFocusPrevious(blockId)
                        }

                        onMoveFocusDown: {
                            _engine.dispatchKeyFocusNext(blockId)
                        }

                        onInsertBlockAfter: function(typeName) {
                            var newId = _engine.insertBlockAfter(blockId, typeName)
                            if (newId) {
                                _engine.setFocus(newId)
                            }
                        }
                    }

                    DatabaseBlock {
                        id: dbBlock
                        visible: blockDelegate.nodeType === "database"
                        blockId: blockDelegate.nodeId
                        blockDataJson: blockDelegate._blockDataCache
                        engine: root._blockEngine
                        minWidth: blockList.width
                        focusOnReady: root.currentFocusId === blockDelegate.nodeId
                    }
                }

                add: Transition {
                    NumberAnimation {
                        property: "opacity"
                        from: 0
                        to: 1
                        duration: ThemeManager.transitionFast
                    }
                }

                remove: Transition {
                    NumberAnimation {
                        property: "opacity"
                        from: 1
                        to: 0
                        duration: ThemeManager.transitionFast
                    }
                }

                displaced: Transition {
                    NumberAnimation {
                        properties: "y"
                        duration: ThemeManager.transitionFast
                    }
                }
            }
        }
    }
}
