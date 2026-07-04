import QtQuick
import QtQuick.Controls

Rectangle {
    id: root

    implicitHeight: column.y + column.implicitHeight + ThemeManager.pagePaddingV
    color: ThemeManager.bgPage
    radius: ThemeManager.radius

    property string targetBlockId: ""
    property var pageId: DocumentStore.currentPageId

    onPageIdChanged: {
        if (BlockModel.blockCount > 0) {
            targetBlockId = BlockModel.blockIdAt(0)
        }
    }

    Column {
        id: column
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.leftMargin: ThemeManager.pagePaddingH
        anchors.rightMargin: ThemeManager.pagePaddingH
        anchors.topMargin: ThemeManager.pagePaddingV
        spacing: ThemeManager.blockSpacing

        Repeater {
            model: BlockModel

            delegate: ParagraphBlock {
                blockId: model.blockId
                content: model.content
                isFirst: model.isFirst
                width: column.width
                focusOnReady: root.targetBlockId === model.blockId

                onFocusClaimed: {
                    root.targetBlockId = ""
                }

                onEnterPressed: {
                    var newId = BlockModel.addBlock(root.pageId, model.blockId)
                    root.targetBlockId = newId
                }

                onBackspaceOnEmpty: {
                    if (!isFirst) {
                        var row = BlockModel.blockRow(model.blockId)
                        if (row > 0) {
                            var prevId = BlockModel.blockIdAt(row - 1)
                            root.targetBlockId = prevId
                        }
                        BlockModel.removeBlock(root.pageId, model.blockId)
                    }
                }

                onContentCommitted: function(newContent) {
                    BlockModel.updateContent(root.pageId, model.blockId, newContent)
                }
            }
        }
    }
}