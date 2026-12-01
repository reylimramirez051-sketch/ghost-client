import QtQuick
import QtQuick.Controls.Basic

ApplicationWindow {
    id: window
    width: 380
    height: 520
    minimumWidth: 380
    minimumHeight: 520
    maximumWidth: 380
    maximumHeight: 520
    visible: true
    title: "Ghost Client"
    color: "#0b1118"

    property bool loggedIn: loginManager.loggedIn
    property string userName: loginManager.userName
    property string userEmail: "Cuenta verificada"

    // Fondo con degradado
    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0.0; color: "#16222f" }
            GradientStop { position: 1.0; color: "#070b10" }
        }
    }

    // ================= PANTALLA DE LOGIN =================
    Item {
        anchors.fill: parent
        visible: !window.loggedIn

        // Logo (triangulo simple hecho con Canvas)
        Canvas {
            id: logo
            width: 90; height: 90
            anchors.horizontalCenter: parent.horizontalCenter
            y: 50
            onPaint: {
                var ctx = getContext("2d")
                ctx.reset()
                ctx.fillStyle = "#2d8cff"
                ctx.beginPath()
                ctx.moveTo(width / 2, 0)
                ctx.lineTo(width, height)
                ctx.lineTo(width * 0.62, height)
                ctx.lineTo(width / 2, height * 0.45)
                ctx.lineTo(width * 0.38, height)
                ctx.lineTo(0, height)
                ctx.closePath()
                ctx.fill()
            }
        }

        Text {
            id: title
            anchors.horizontalCenter: parent.horizontalCenter
            y: 160
            text: "GhostClient"
            color: "white"
            font.pixelSize: 38
            font.bold: true
        }

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            y: 212
            text: "Conecta. Juega. Explora."
            color: "#9fb0c3"
            font.pixelSize: 15
        }

        // Boton Microsoft
        Button {
            id: msButton
            width: 320; height: 52
            anchors.horizontalCenter: parent.horizontalCenter
            y: 290
            enabled: !loginManager.busy
            onClicked: loginManager.login()

            background: Rectangle {
                radius: 6
                color: !msButton.enabled ? "#3b4a5c"
                       : (msButton.down ? "#1a64c4" : (msButton.hovered ? "#3a8cf0" : "#2d7ff0"))
            }
            contentItem: Row {
                spacing: 12
                anchors.centerIn: parent
                Grid {
                    columns: 2; spacing: 2
                    anchors.verticalCenter: parent.verticalCenter
                    Rectangle { width: 10; height: 10; color: "#f25022" }
                    Rectangle { width: 10; height: 10; color: "#7fba00" }
                    Rectangle { width: 10; height: 10; color: "#00a4ef" }
                    Rectangle { width: 10; height: 10; color: "#ffb900" }
                }
                Text {
                    text: "Iniciar sesión con Microsoft"
                    color: "white"
                    font.pixelSize: 16
                    anchors.verticalCenter: parent.verticalCenter
                }
            }
        }

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            y: 358
            horizontalAlignment: Text.AlignHCenter
            text: "Usa tu cuenta de Microsoft para acceder\na todos los servidores."
            color: "#9fb0c3"
            font.pixelSize: 13
        }

        // Mensaje de estado del login
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            y: 410
            width: parent.width - 40
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
            text: loginManager.status
            color: "#f0b429"
            font.pixelSize: 12
        }

        // Barra inferior
        Text {
            x: 20; y: parent.height - 70
            text: "⚙  Configuración"
            color: "#c5d1de"
            font.pixelSize: 13
        }
        Text {
            anchors.right: parent.right
            anchors.rightMargin: 20
            y: parent.height - 70
            text: "?  Ayuda"
            color: "#c5d1de"
            font.pixelSize: 13
        }
        Text {
            x: 20; y: parent.height - 30
            text: "v1.0.0"
            color: "#5d6c7d"
            font.pixelSize: 11
        }
        Text {
            anchors.right: parent.right
            anchors.rightMargin: 20
            y: parent.height - 30
            text: "By Reylim"
            color: "#5d6c7d"
            font.pixelSize: 11
        }
    }

    // ================= PANTALLA DE BIENVENIDA =================
    Item {
        anchors.fill: parent
        visible: window.loggedIn

        Rectangle {
            id: avatar
            width: 110; height: 110; radius: 55
            anchors.horizontalCenter: parent.horizontalCenter
            y: 50
            color: "#1b2a3a"
            border.color: "#2d7ff0"
            border.width: 3
            Text {
                anchors.centerIn: parent
                text: window.userName.charAt(0)
                color: "white"
                font.pixelSize: 48
                font.bold: true
            }
            Rectangle {
                width: 24; height: 24; radius: 12
                color: "#2ecc71"
                border.color: "#0b1118"; border.width: 3
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                anchors.rightMargin: 4
                anchors.bottomMargin: 4
            }
        }

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            y: 185
            text: "¡Bienvenido, " + window.userName + "!"
            color: "white"
            font.pixelSize: 26
            font.bold: true
        }

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            y: 225
            text: window.userEmail
            color: "#9fb0c3"
            font.pixelSize: 15
        }

        Rectangle {
            width: 320; height: 48
            anchors.horizontalCenter: parent.horizontalCenter
            y: 275
            radius: 6
            color: "#12301f"
            border.color: "#1f6b3f"
            Text {
                anchors.centerIn: parent
                text: "✔  Cuenta verificada con Microsoft"
                color: "#d6f5e3"
                font.pixelSize: 14
            }
        }

        Button {
            id: continueBtn
            width: 320; height: 52
            anchors.horizontalCenter: parent.horizontalCenter
            y: 350
            text: "Continuar  →"
            onClicked: console.log("Ir a la ventana principal")

            background: Rectangle {
                radius: 6
                color: continueBtn.down ? "#1a64c4" : (continueBtn.hovered ? "#3a8cf0" : "#2d7ff0")
            }
            contentItem: Text {
                text: continueBtn.text
                color: "white"
                font.pixelSize: 16
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }
        }

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            y: parent.height - 40
            text: "Cerrar sesión"
            color: "#c5d1de"
            font.pixelSize: 13
            MouseArea {
                anchors.fill: parent
                cursorShape: Qt.PointingHandCursor
                onClicked: loginManager.logout()
            }
        }
    }
}