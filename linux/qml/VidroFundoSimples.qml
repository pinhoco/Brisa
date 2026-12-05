// Fallback de vidro translúcido para Qt 6.4 (sem QtQuick.Effects):
// mantém exatamente a mesma interface pública de VidroFundo.qml.
import QtQuick

Item {
    id: raiz

    property Item fonteConteudo: null
    property real raio: height / 2
    property bool escuro: false
    property bool ativo: true
    property bool comSombra: true
    property real opacidadeTint: escuro ? 0.84 : 0.90
    property real nivelBlur: 0.78
    property int revisaoPosicao: 0

    function atualizarRecorte() {
    }

    // Sombra suave em duas camadas (sem dependência de MultiEffect)
    Rectangle {
        visible: raiz.comSombra
        x: -2
        y: raiz.escuro ? 4 : 2
        width: parent.width + 4
        height: parent.height + 2
        radius: raiz.raio + 2
        color: raiz.escuro ? Qt.rgba(0, 0, 0, 0.24) : Qt.rgba(0, 0, 0, 0.045)
    }

    Rectangle {
        visible: raiz.comSombra
        x: 0
        y: raiz.escuro ? 2 : 1
        width: parent.width
        height: parent.height
        radius: raiz.raio
        color: raiz.escuro ? Qt.rgba(0, 0, 0, 0.26) : Qt.rgba(0, 0, 0, 0.05)
    }

    // Superfície fosca translúcida
    Rectangle {
        anchors.fill: parent
        radius: raiz.raio
        color: raiz.escuro
               ? Qt.rgba(30 / 255, 30 / 255, 38 / 255, Math.min(0.95, raiz.opacidadeTint + 0.16))
               : Qt.rgba(252 / 255, 252 / 255, 254 / 255, Math.min(0.96, raiz.opacidadeTint + 0.10))
        border.width: 1
        border.color: raiz.escuro
                      ? Qt.rgba(1, 1, 1, 0.14)
                      : Qt.rgba(0, 0, 0, 0.085)
    }

    // Brilho especular no topo da pílula
    Rectangle {
        anchors.fill: parent
        anchors.margins: 1
        radius: Math.max(0, raiz.raio - 1)
        gradient: Gradient {
            GradientStop {
                position: 0.0
                color: raiz.escuro ? Qt.rgba(1, 1, 1, 0.14) : Qt.rgba(1, 1, 1, 0.78)
            }
            GradientStop {
                position: 0.4
                color: raiz.escuro ? Qt.rgba(1, 1, 1, 0.02) : Qt.rgba(1, 1, 1, 0.14)
            }
            GradientStop {
                position: 1.0
                color: "transparent"
            }
        }
        border.width: 1
        border.color: raiz.escuro ? Qt.rgba(1, 1, 1, 0.06) : Qt.rgba(1, 1, 1, 0.55)
    }
}
