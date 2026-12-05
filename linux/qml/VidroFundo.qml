// Fundo de vidro translúcido ao vivo (Qt >= 6.5): captura o conteúdo atrás da pílula
// via ShaderEffectSource e aplica desfoque real com MultiEffect, borda especular e sombra suave.
import QtQuick
import QtQuick.Effects

Item {
    id: raiz

    property Item fonteConteudo: null
    property real raio: height / 2
    property bool escuro: false
    property bool ativo: true
    property bool comSombra: true
    property real opacidadeTint: escuro ? 0.56 : 0.80
    property real nivelBlur: 0.78

    property real recorteX: 0
    property real recorteY: 0
    property int revisaoPosicao: 0

    readonly property bool capturaAtiva: ativo && visible && fonteConteudo !== null && width > 0 && height > 0

    function atualizarRecorte() {
        if (!fonteConteudo || width <= 0 || height <= 0) {
            return
        }
        const ponto = raiz.mapToItem(fonteConteudo, 0, 0)
        recorteX = ponto.x
        recorteY = ponto.y
    }

    onXChanged: atualizarRecorte()
    onYChanged: atualizarRecorte()
    onWidthChanged: atualizarRecorte()
    onHeightChanged: atualizarRecorte()
    onVisibleChanged: if (visible) Qt.callLater(atualizarRecorte)
    onAtivoChanged: if (ativo) Qt.callLater(atualizarRecorte)
    onCapturaAtivaChanged: if (capturaAtiva) Qt.callLater(atualizarRecorte)
    onFonteConteudoChanged: atualizarRecorte()
    onRevisaoPosicaoChanged: atualizarRecorte()
    Component.onCompleted: Qt.callLater(atualizarRecorte)

    Connections {
        target: raiz.parent
        ignoreUnknownSignals: true
        function onXChanged() { raiz.atualizarRecorte() }
        function onYChanged() { raiz.atualizarRecorte() }
        function onWidthChanged() { raiz.atualizarRecorte() }
        function onHeightChanged() { raiz.atualizarRecorte() }
    }

    Connections {
        target: raiz.fonteConteudo
        ignoreUnknownSignals: true
        function onWidthChanged() { raiz.atualizarRecorte() }
        function onHeightChanged() { raiz.atualizarRecorte() }
    }

    // Sombra suave de elevação atrás da pílula (como as pílulas flutuantes do macOS Tahoe)
    Rectangle {
        id: formaSombra
        anchors.fill: parent
        radius: raiz.raio
        color: raiz.escuro ? "#18181f" : "#ffffff"
        visible: false
    }

    MultiEffect {
        anchors.fill: formaSombra
        source: formaSombra
        visible: raiz.comSombra
        autoPaddingEnabled: true
        shadowEnabled: true
        shadowBlur: raiz.escuro ? 0.72 : 0.62
        shadowHorizontalOffset: 0
        shadowVerticalOffset: raiz.escuro ? 4 : 2
        shadowOpacity: raiz.escuro ? 0.42 : 0.11
        shadowColor: "#000000"
    }

    // Máscara arredondada usada para recortar o desfoque ao vivo nas bordas da pílula
    Rectangle {
        id: mascaraRecorte
        anchors.fill: parent
        radius: raiz.raio
        color: "#ffffff"
        visible: false
        layer.enabled: true
        layer.smooth: true
    }

    // Captura somente a fatia exata atrás desta pílula (evita recomputar a janela inteira)
    ShaderEffectSource {
        id: capturaFundo
        anchors.fill: parent
        visible: false
        live: raiz.capturaAtiva
        hideSource: false
        recursive: false
        smooth: true
        sourceItem: raiz.capturaAtiva ? raiz.fonteConteudo : null
        sourceRect: Qt.rect(raiz.recorteX, raiz.recorteY, raiz.width, raiz.height)
    }

    MultiEffect {
        anchors.fill: parent
        visible: raiz.capturaAtiva
        source: capturaFundo
        autoPaddingEnabled: false
        blurEnabled: true
        blur: raiz.nivelBlur
        blurMax: 32
        saturation: raiz.escuro ? 0.22 : 0.28
        maskEnabled: true
        maskSource: mascaraRecorte
        maskThresholdMin: 0.5
        maskSpreadAtMin: 1.0
    }

    // Camada translúcida do vidro (tinta escura ou clara fosca sobre o conteúdo borrado)
    Rectangle {
        anchors.fill: parent
        radius: raiz.raio
        color: raiz.escuro
               ? Qt.rgba(34 / 255, 34 / 255, 42 / 255, raiz.opacidadeTint)
               : Qt.rgba(253 / 255, 253 / 255, 254 / 255, raiz.opacidadeTint)
        border.width: 1
        border.color: raiz.escuro
                      ? Qt.rgba(1, 1, 1, 0.14)
                      : Qt.rgba(0, 0, 0, 0.075)
    }

    // Brilho especular sutil no topo do vidro (assinatura visual do Liquid Glass)
    Rectangle {
        anchors.fill: parent
        anchors.margins: 1
        radius: Math.max(0, raiz.raio - 1)
        gradient: Gradient {
            GradientStop {
                position: 0.0
                color: raiz.escuro ? Qt.rgba(1, 1, 1, 0.15) : Qt.rgba(1, 1, 1, 0.72)
            }
            GradientStop {
                position: 0.35
                color: raiz.escuro ? Qt.rgba(1, 1, 1, 0.03) : Qt.rgba(1, 1, 1, 0.14)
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
