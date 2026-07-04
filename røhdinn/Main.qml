import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: root
    visible: true
    width: 1280
    height: 860
    minimumWidth: 640
    minimumHeight: 480
    title: "RØHDINN — " + (docName || "Documento sin título")

    color: ThemeManager.bgWorkspace

    property string docName: ""

    function updateTitle() {
        docName = DocumentStore.pageName(DocumentStore.currentPageId) || ""
    }

    Connections {
        target: DocumentStore
        function onCurrentPageChanged() { updateTitle() }
        function onPagesChanged() { updateTitle() }
    }

    Component.onCompleted: updateTitle()

    MainWindow {
        id: mainWindow
        anchors.fill: parent
        visible: PermissionEngine.loggedIn
    }

    LoginScreen {
        id: loginScreen
        anchors.fill: parent
        visible: !PermissionEngine.loggedIn

        onLoginSucceeded: {
            mainWindow.refreshFromLogin()
        }
    }
}