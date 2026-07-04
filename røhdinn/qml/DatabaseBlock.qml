import QtQuick
import QtQuick.Controls

Rectangle {
    id: root

    property string sectionName: ""
    property string tableName: ""
    property string blockId: ""
    property string blockDataJson: ""
    property var engine: null
    property int minWidth: parent ? parent.width : 0
    property bool focusOnReady: false
    property alias cursorTarget: focusItem

    readonly property bool _loggedIn: PermissionEngine.loggedIn
    readonly property bool _canWrite: _loggedIn && blockId ? PermissionEngine.canWrite(blockId) : false
    readonly property bool _canStructure: _loggedIn && blockId ? PermissionEngine.canStructure(blockId) : false
    readonly property string _grant: _loggedIn && blockId
        ? PermissionEngine.grantString(PermissionEngine.currentRole,
            PermissionEngine.sectionForNode(blockId),
            blockId.length > 0 ? tableName : "")
        : "sin acceso"

    readonly property var _data: {
        _refreshTick;
        return _parseData()
    }
    readonly property var _columns: _data.columns || []
    readonly property var _rows: _data.rows || []
    property int _refreshTick: 0

    function _parseData() {
        var src = root.blockDataJson
        if (!src || src === "{}")
            src = root.engine ? root.engine.blockDataJson(root.blockId) : "{}"
        try { return JSON.parse(src) }
        catch(e) { return {} }
    }

    function refresh() {
        root.blockDataJson = root.engine ? root.engine.blockDataJson(root.blockId) : "{}"
        _refreshTick++
    }

    onBlockDataJsonChanged: _refreshTick++
    onBlockIdChanged: refresh()

    readonly property var _typeIcons: ({
        "texto": "\uD83D\uDCDD",
        "numero": "#",
        "fecha": "\uD83D\uDCC5",
        "booleano": "\u2611",
        "selector": "\u25BC",
        "formula": "fx",
        "referencia": "\uD83D\uDD17",
        "archivo": "\uD83D\uDCC4",
        "enlace": "\uD83D\uDD17",
        "email": "\u2709",
        "telefono": "\uD83D\uDCDE"
    })

    implicitWidth: Math.max(minWidth, 600)
    implicitHeight: Math.max(160, headerSection.height + Math.min(150, tableBody.implicitHeight) + 12)

    color: "transparent"

    Item { id: focusItem; visible: false }

    onFocusOnReadyChanged: {
        if (focusOnReady)
            focusItem.forceActiveFocus()
    }

    Component.onCompleted: {
        if (root.focusOnReady)
            focusItem.forceActiveFocus()
    }

    Column {
        id: headerSection
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        spacing: 0

        // Permission badge for non-creator
        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            height: 28
            visible: PermissionEngine.currentRole !== "creator" && root._data && Object.keys(root._data).length > 0
            color: "transparent"

            Text {
                anchors.verticalCenter: parent.verticalCenter
                anchors.left: parent.left
                anchors.leftMargin: 4
                text: root._grant === "lectura"
                    ? "\uD83D\uDC41 Solo lectura."
                    : "\u270F Puedes introducir datos. Fórmulas y estructura las gestiona el admin."
                color: ThemeManager.fgMuted
                font.pixelSize: 12
            }
        }

        // --- Fixed header row ---
        Row {
            id: headerRow
            anchors.left: parent.left
            anchors.right: parent.right
            height: childrenRect.height
            spacing: 0
            clip: true

            Repeater {
                id: colRepeater
                model: root._columns

                delegate: Item {
                    required property var modelData
                    readonly property var _col: modelData
                    readonly property bool _isFormula: _col.type === "formula"

                    width: 160
                    height: _isFormula && root._canStructure ? 56 : 32

                    Column {
                        anchors.fill: parent
                        spacing: 0

                        // Header cell
                        Rectangle {
                            width: parent.width
                            height: 32
                            color: ThemeManager.border

                            Row {
                                anchors.left: parent.left
                                anchors.right: _canStructure ? delColBtn.left : parent.right
                                anchors.leftMargin: 8
                                anchors.rightMargin: 4
                                anchors.verticalCenter: parent.verticalCenter
                                spacing: 4
                                clip: true

                                Item {
                                    anchors.verticalCenter: parent.verticalCenter
                                    width: childrenRect.width
                                    height: childrenRect.height
                                    Text {
                                        id: typeIcon
                                        text: root._typeIcons[_col.type] || "?"
                                        color: _isFormula ? ThemeManager.accent : ThemeManager.fgMuted
                                        font.pixelSize: 13
                                        ToolTip {
                                            visible: typeMouse.containsMouse
                                            text: _col.type
                                            font.pixelSize: 11
                                            delay: 300
                                        }
                                    }
                                    MouseArea {
                                        id: typeMouse
                                        anchors.fill: parent
                                        hoverEnabled: true
                                        cursorShape: Qt.ArrowCursor
                                        acceptedButtons: Qt.NoButton
                                    }
                                }

                                TextInput {
                                    id: colNameInput
                                    anchors.verticalCenter: parent.verticalCenter
                                    width: Math.max(60, parent.width - 30)
                                    text: _col.name || ""
                                    color: ThemeManager.fgPrimary
                                    font.pixelSize: 13
                                    font.weight: _isFormula ? Font.Bold : Font.Normal
                                    readOnly: !root._canStructure
                                    activeFocusOnPress: root._canStructure
                                    clip: true

                                    onEditingFinished: {
                                        if (root._canStructure && _col.id && text !== _col.name)
                                            root.engine.dispatchEvent(root.blockId, "structureChanged",
                                                JSON.parse(JSON.stringify({operacion: "renameColumn", columnId: _col.id, name: text})))
                                    }
                                }
                            }

                            // Delete column button
                            Rectangle {
                                id: delColBtn
                                anchors.right: parent.right
                                anchors.rightMargin: 2
                                anchors.verticalCenter: parent.verticalCenter
                                width: 20
                                height: 20
                                radius: 3
                                visible: root._canStructure && !_isFormula
                                color: delColMouse.containsMouse ? "#ffeeee" : "transparent"

                                Text {
                                    anchors.centerIn: parent
                                    text: "\u2716"
                                    color: ThemeManager.fgMuted
                                    font.pixelSize: 11
                                }

                                MouseArea {
                                    id: delColMouse
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: {
                                        root.engine.dispatchEvent(root.blockId, "structureChanged",
                                            JSON.parse(JSON.stringify({operacion: "deleteColumn", columnId: _col.id})))
                                        root.refresh()
                                    }
                                }
                            }
                        }

                        // Formula input (for structure users)
                        Rectangle {
                            width: parent.width
                            height: _isFormula && root._canStructure ? 24 : 0
                            visible: _isFormula && root._canStructure
                            color: ThemeManager.hover

                            TextInput {
                                anchors.left: parent.left
                                anchors.right: parent.right
                                anchors.verticalCenter: parent.verticalCenter
                                anchors.leftMargin: 8
                                anchors.rightMargin: 4
                                text: _col.formula || ""
                                color: ThemeManager.accent
                                font.pixelSize: 11
                                font.family: "monospace"
                                activeFocusOnPress: true

                                onEditingFinished: {
                                    if (_col.id) {
                                        root.engine.dispatchEvent(root.blockId, "structureChanged",
                                            JSON.parse(JSON.stringify({operacion: "setFormula", columnId: _col.id, formula: text})))
                                        root.refresh()
                                    }
                                }
                            }
                        }
                    }
                }
            }

            // Add column button
            Rectangle {
                width: root._canStructure ? 32 : 0
                height: 32
                visible: root._canStructure
                color: addColMouse.containsMouse ? ThemeManager.hover : ThemeManager.border

                Text {
                    anchors.centerIn: parent
                    text: "+"
                    color: ThemeManager.fgPrimary
                    font.pixelSize: 16
                }

                MouseArea {
                    id: addColMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        var pos = mapToItem(root, 0, height + 4)
                        typePicker.x = pos.x
                        typePicker.y = pos.y
                        typePicker.open()
                    }
                }
            }
        }

        // Separator line
        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            height: 1
            color: ThemeManager.border
        }
    }

    // --- Scrollable body ---
    Flickable {
        id: scrollView
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: headerSection.bottom
        anchors.bottom: parent.bottom
        contentWidth: width
        clip: true
        interactive: true
        boundsBehavior: Flickable.StopAtBounds
        boundsMovement: Flickable.FollowBoundsBehavior

        ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

        Column {
            id: tableBody
            width: parent.width
            spacing: 0

            // --- Rows ---
            Repeater {
                model: root._rows

                delegate: Rectangle {
                    required property var modelData
                    required property int index
                    readonly property var _row: modelData
                    width: tableBody.width
                    height: 30
                    color: index % 2 === 0 ? ThemeManager.bgPage : ThemeManager.hover

                    Row {
                        anchors.fill: parent
                        anchors.leftMargin: 0
                        spacing: 0

                        Repeater {
                            model: root._columns

                            delegate: Item {
                                required property var modelData
                                readonly property var _col: modelData
                                readonly property bool _isFormula: _col.type === "formula"
                                readonly property string _cellValue: _row && _col && _row.values ? (_row.values[_col.id] || "") : ""

                                readonly property var _selectorOptions: {
                                    if (_col.type !== "selector") return []
                                    var seen = {}
                                    var opts = []
                                    var rows = root._rows || []
                                    for (var ri = 0; ri < rows.length; ri++) {
                                        var v = rows[ri].values && rows[ri].values[_col.id]
                                        if (v && !seen[v]) { seen[v] = true; opts.push(v) }
                                    }
                                    if (_cellValue && !seen[_cellValue])
                                        opts.unshift(_cellValue)
                                    return opts
                                }

                                width: 160
                                height: parent.height

                                    // Formula cell (display-only)
                                    Text {
                                        anchors.fill: parent
                                        anchors.leftMargin: 8
                                        anchors.rightMargin: 4
                                        verticalAlignment: Text.AlignVCenter
                                        visible: _isFormula
                                        text: _cellValue
                                        color: ThemeManager.accent
                                        font.pixelSize: 13
                                        font.family: "monospace"
                                        font.italic: true
                                        elide: Text.ElideRight
                                    }

                                    // Text / Number cell
                                    TextInput {
                                        anchors.fill: parent
                                        anchors.leftMargin: 8
                                        anchors.rightMargin: root._canStructure ? 22 : 4
                                        verticalAlignment: Text.AlignVCenter
                                        visible: !_isFormula && (_col.type === "texto" || _col.type === "numero")
                                        text: _cellValue
                                        color: root._canWrite ? ThemeManager.fgPrimary : ThemeManager.fgMuted
                                        font.pixelSize: 13
                                        readOnly: !root._canWrite
                                        activeFocusOnPress: root._canWrite
                                        clip: true
                                        onEditingFinished: {
                                            if (root._canWrite && _row.id && _col.id) {
                                                root.engine.dispatchEvent(root.blockId, "structureChanged",
                                                    JSON.parse(JSON.stringify({operacion: "setCellValue", rowId: _row.id, colId: _col.id, value: text})))
                                                root.refresh()
                                            }
                                        }
                                    }

                                    // Date cell — text field with mask + today button
                                    Item {
                                        anchors.fill: parent
                                        visible: !_isFormula && _col.type === "fecha"

                                        TextInput {
                                            id: dateInput
                                            anchors.left: parent.left
                                            anchors.right: todayBtn.left
                                            anchors.rightMargin: 4
                                            anchors.verticalCenter: parent.verticalCenter
                                            anchors.leftMargin: 8
                                            verticalAlignment: Text.AlignVCenter
                                            text: _cellValue
                                            color: root._canWrite ? ThemeManager.fgPrimary : ThemeManager.fgMuted
                                            font.pixelSize: 13
                                            readOnly: !root._canWrite
                                            activeFocusOnPress: root._canWrite
                                            clip: true
                                            inputMask: "00/00/0000"
                                            onEditingFinished: {
                                                if (root._canWrite && _row.id && _col.id) {
                                                    root.engine.dispatchEvent(root.blockId, "structureChanged",
                                                        JSON.parse(JSON.stringify({operacion: "setCellValue", rowId: _row.id, colId: _col.id, value: text})))
                                                    root.refresh()
                                                }
                                            }
                                        }

                                        Rectangle {
                                            id: todayBtn
                                            anchors.right: parent.right
                                            anchors.rightMargin: 2
                                            anchors.verticalCenter: parent.verticalCenter
                                            width: 20
                                            height: 20
                                            radius: 3
                                            visible: root._canWrite
                                            color: todayMouse.containsMouse ? ThemeManager.hover : "transparent"
                                            Text {
                                                anchors.centerIn: parent
                                                text: "\uD83D\uDCC5"
                                                font.pixelSize: 10
                                            }
                                            MouseArea {
                                                id: todayMouse
                                                anchors.fill: parent
                                                hoverEnabled: true
                                                cursorShape: Qt.PointingHandCursor
                                                onClicked: {
                                                    var d = new Date()
                                                    var dd = ("0" + d.getDate()).slice(-2)
                                                    var mm = ("0" + (d.getMonth()+1)).slice(-2)
                                                    var yyyy = d.getFullYear()
                                                    dateInput.text = dd + "/" + mm + "/" + yyyy
                                                    if (_row.id && _col.id) {
                                                        root.engine.dispatchEvent(root.blockId, "structureChanged",
                                                            JSON.parse(JSON.stringify({operacion: "setCellValue", rowId: _row.id, colId: _col.id, value: dateInput.text})))
                                                        root.refresh()
                                                    }
                                                }
                                            }
                                        }
                                    }

                                    // Boolean cell
                                    Rectangle {
                                        anchors.fill: parent
                                        visible: !_isFormula && _col.type === "booleano"
                                        color: "transparent"

                                        CheckBox {
                                            anchors.centerIn: parent
                                            checked: _cellValue === "true" || _cellValue === "1"
                                            enabled: root._canWrite
                                            onCheckedChanged: {
                                                if (root._canWrite && _row.id && _col.id) {
                                                    var newVal = checked ? "true" : "false"
                                                    if (newVal !== _cellValue) {
                                                        root.engine.dispatchEvent(root.blockId, "structureChanged",
                                                            JSON.parse(JSON.stringify({operacion: "setCellValue", rowId: _row.id, colId: _col.id, value: newVal})))
                                                        root.refresh()
                                                    }
                                                }
                                            }
                                        }
                                    }

                                    // Selector cell — editable combo with existing values as model
                                    Item {
                                        anchors.fill: parent
                                        visible: !_isFormula && _col.type === "selector"

                                        ComboBox {
                                            anchors.left: parent.left
                                            anchors.right: parent.right
                                            anchors.rightMargin: root._canStructure ? 22 : 4
                                            anchors.verticalCenter: parent.verticalCenter
                                            anchors.leftMargin: 4
                                            height: 24
                                            model: _selectorOptions
                                            currentIndex: {
                                                var idx = _selectorOptions.indexOf(_cellValue)
                                                return idx >= 0 ? idx : (_cellValue ? -1 : 0)
                                            }
                                            editable: root._canWrite
                                            enabled: root._canWrite
                                            font.pixelSize: 13
                                            onActivated: function(index) {
                                                if (_row.id && _col.id) {
                                                    root.engine.dispatchEvent(root.blockId, "structureChanged",
                                                        JSON.parse(JSON.stringify({operacion: "setCellValue", rowId: _row.id, colId: _col.id, value: textAt(index)})))
                                                    root.refresh()
                                                }
                                            }
                                            onAccepted: {
                                                if (editable && _row.id && _col.id) {
                                                    root.engine.dispatchEvent(root.blockId, "structureChanged",
                                                        JSON.parse(JSON.stringify({operacion: "setCellValue", rowId: _row.id, colId: _col.id, value: editText})))
                                                    root.refresh()
                                                }
                                            }
                                        }
                                    }

                                    // Delete row button (shown on first column for structure users)
                                    Rectangle {
                                        anchors.right: parent.right
                                        anchors.rightMargin: 2
                                        anchors.verticalCenter: parent.verticalCenter
                                        width: 18
                                        height: 18
                                        radius: 2
                                        visible: root._canStructure && _col === root._columns[0]
                                        color: delRowMouse.containsMouse ? "#ffeeee" : "transparent"

                                        Text {
                                            anchors.centerIn: parent
                                            text: "\uD83D\uDDD1"
                                            color: ThemeManager.fgMuted
                                            font.pixelSize: 10
                                        }

                                        MouseArea {
                                            id: delRowMouse
                                            anchors.fill: parent
                                            hoverEnabled: true
                                            cursorShape: Qt.PointingHandCursor
                                            onClicked: {
                                                root.engine.dispatchEvent(root.blockId, "structureChanged",
                                                    JSON.parse(JSON.stringify({operacion: "deleteRow", rowId: _row.id})))
                                                root.refresh()
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }

            // Add row button
            Rectangle {
                anchors.left: parent.left
                anchors.right: parent.right
                height: root._canWrite ? 28 : 0
                visible: root._canWrite && root._columns.length > 0

                color: addRowMouse.containsMouse ? ThemeManager.hover : "transparent"

                Text {
                    anchors.left: parent.left
                    anchors.leftMargin: 8
                    anchors.verticalCenter: parent.verticalCenter
                    text: "+ fila"
                    color: ThemeManager.fgPrimary
                    font.pixelSize: 12
                }

                MouseArea {
                    id: addRowMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        root.engine.dispatchEvent(root.blockId, "structureChanged",
                            JSON.parse(JSON.stringify({operacion: "addRow"})))
                        root.refresh()
                    }
                }
            }
        }
    }

    // Column type picker popup
    Popup {
        id: typePicker
        width: 200
        height: Math.min(columnTypeList.contentHeight + 8, 300)
        padding: 4
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

        background: Rectangle {
            radius: 6
            color: ThemeManager.bgPage
            border.width: 1
            border.color: ThemeManager.border
        }

        Column {
            anchors.fill: parent
            spacing: 2

            Text {
                text: "Tipo de columna"
                font.pixelSize: 11
                color: ThemeManager.fgMuted
                leftPadding: 6
                topPadding: 4
                bottomPadding: 2
            }

            ListView {
                id: columnTypeList
                anchors.left: parent.left
                anchors.right: parent.right
                height: contentHeight
                spacing: 1
                clip: true
                model: ["texto", "numero", "fecha", "booleano", "selector", "formula"]

                delegate: Rectangle {
                    required property string modelData
                    width: columnTypeList.width
                    height: 28
                    radius: 3
                    color: typeMouse.containsMouse ? ThemeManager.hover : "transparent"

                    Row {
                        anchors.left: parent.left
                        anchors.leftMargin: 8
                        anchors.verticalCenter: parent.verticalCenter
                        spacing: 6

                        Text {
                            text: root._typeIcons[modelData] || "?"
                            color: ThemeManager.fgMuted
                            font.pixelSize: 12
                        }

                        Text {
                            text: modelData
                            color: ThemeManager.fgPrimary
                            font.pixelSize: 12
                            font.capitalization: Font.Capitalize
                        }
                    }

                    MouseArea {
                        id: typeMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            typePicker.close()
                            root.engine.dispatchEvent(root.blockId, "structureChanged",
                                JSON.parse(JSON.stringify({operacion: "addColumn", tipo: modelData})))
                            root.refresh()
                        }
                    }
                }
            }
        }
    }
}
