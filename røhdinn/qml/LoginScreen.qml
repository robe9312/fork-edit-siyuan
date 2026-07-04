import QtQuick
import QtQuick.Controls

Rectangle {
    id: root
    color: ThemeManager.bgWorkspace

    signal loginSucceeded()

    Rectangle {
        anchors.centerIn: parent
        width: 340
        height: 260
        radius: 12
        color: ThemeManager.bgPage
        border.width: 1
        border.color: ThemeManager.border

        Column {
            anchors.centerIn: parent
            spacing: 14
            width: parent.width - 48

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: "\uf023 Acceso"
                color: ThemeManager.fgPrimary
                font.pixelSize: 20
                font.weight: Font.Bold
            }

            TextField {
                id: usernameField
                width: parent.width
                height: 36
                placeholderText: "Usuario"
                text: "admin"
                color: ThemeManager.fgPrimary
                font.pixelSize: 13
                background: Rectangle {
                    radius: 6
                    color: ThemeManager.hover
                    border.width: usernameField.activeFocus ? 1 : 0
                    border.color: ThemeManager.accent
                }
            }

            TextField {
                id: passwordField
                width: parent.width
                height: 36
                placeholderText: "Contraseña"
                text: "admin"
                echoMode: TextInput.Password
                color: ThemeManager.fgPrimary
                font.pixelSize: 13
                background: Rectangle {
                    radius: 6
                    color: ThemeManager.hover
                    border.width: passwordField.activeFocus ? 1 : 0
                    border.color: ThemeManager.accent
                }
                onAccepted: loginBtn.clicked()
            }

            Text {
                id: errorText
                text: "Usuario o contraseña incorrectos"
                color: "#dc2626"
                font.pixelSize: 12
                visible: false
                anchors.horizontalCenter: parent.horizontalCenter
            }

            Button {
                id: loginBtn
                width: parent.width
                height: 36
                text: "Iniciar sesión"
                font.weight: Font.Bold
                onClicked: {
                    var ok = PermissionEngine.login(usernameField.text, passwordField.text)
                    if (ok) {
                        errorText.visible = false
                        root.loginSucceeded()
                    } else {
                        errorText.visible = true
                    }
                }
            }

            Text {
                text: "demo: admin/admin · maria/1234 · carlos/1234"
                color: ThemeManager.fgMuted
                font.pixelSize: 10
                anchors.horizontalCenter: parent.horizontalCenter
                horizontalAlignment: Text.AlignHCenter
            }
        }
    }
}
