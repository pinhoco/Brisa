// Barra superior flutuante em estilo Liquid Glass (fiel ao docs/inscricoes.png do macOS 26 Tahoe).
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: barra

    property Item fonteConteudo: null
    property Window janela: null
    property bool menuContaAberto: false

    signal voltarClicado()
    signal avancarClicado()
    signal alternarMenuConta()
    signal alternarMaximizar()
    signal devolverFocoPagina()

    readonly property bool escuro: controlador.janelaEscura
    readonly property string corIconeHex: escuro ? "f5f5f7" : "1d1d1f"
    readonly property string corIconeSuaveHex: escuro ? "aeaeb8" : "6e6e73"
    readonly property color corTexto: escuro ? "#f5f5f7" : "#1d1d1f"
    readonly property color corPlaceholder: escuro
                                            ? Qt.rgba(235 / 255, 235 / 255, 245 / 255, 0.48)
                                            : Qt.rgba(60 / 255, 60 / 255, 67 / 255, 0.50)
    readonly property color corHover: escuro ? Qt.rgba(1, 1, 1, 0.11) : Qt.rgba(0, 0, 0, 0.055)
    readonly property color corPress: escuro ? Qt.rgba(1, 1, 1, 0.18) : Qt.rgba(0, 0, 0, 0.10)
    readonly property color corDivisor: escuro ? Qt.rgba(1, 1, 1, 0.11) : Qt.rgba(0, 0, 0, 0.08)
    readonly property color corAbaAtiva: escuro ? Qt.rgba(1, 1, 1, 0.18) : "#e7e7e7"
    readonly property color corAbaAtivaBorda: escuro ? Qt.rgba(1, 1, 1, 0.12) : Qt.rgba(0, 0, 0, 0.04)

    // Largura adaptativa da busca: 260px em janelas largas, reduz suavemente até 152px em 820px
    readonly property real larguraBusca: {
        const extra = controlador.mostrarBotoesJanela ? 106 : 0
        const maxBusca = 260
        const minBusca = 152
        const folga = barra.width - 960 - extra
        if (folga >= 0) return maxBusca
        return Math.max(minBusca, maxBusca + folga * 0.42)
    }

    readonly property real limiteEsquerdoAbas: pilulaNav.x + pilulaNav.width + 12
    readonly property real limiteDireitoAbas: Math.max(limiteEsquerdoAbas + 80, grupoDireita.x - 12)
    readonly property real espacoDisponivelAbas: Math.max(80, limiteDireitoAbas - limiteEsquerdoAbas)
    readonly property real larguraIdealAbas: linhaAbas.implicitWidth + 6
    readonly property real larguraAbas: Math.min(larguraIdealAbas, espacoDisponivelAbas)
    readonly property real xIdealAbas: (barra.width - larguraAbas) / 2
    readonly property real xSeguroAbas: Math.max(
        limiteEsquerdoAbas,
        Math.min(xIdealAbas, limiteDireitoAbas - larguraAbas)
    )

    readonly property int revisaoGeometria: Math.round(barra.width) * 13
                                            + Math.round(grupoDireita.x) * 7
                                            + Math.round(xSeguroAbas) * 3

    readonly property Item ancoraMenuConta: pilulaTemaConta
    property Item botaoAbaAtivo: null

    function focarBusca() {
        campoBusca.forceActiveFocus()
        campoBusca.selectAll()
    }

    function atualizarCapsulaPara(item) {
        botaoAbaAtivo = item
        if (!item) {
            capsulaAtiva.visible = false
            return
        }
        capsulaAtiva.x = item.x
        capsulaAtiva.width = item.width
        capsulaAtiva.visible = true
        // Garante que a aba ativa fique visível quando houver rolagem horizontal
        if (rolagemAbas.contentWidth > rolagemAbas.width) {
            const margem = 12
            if (item.x < rolagemAbas.contentX) {
                rolagemAbas.contentX = Math.max(0, item.x - margem)
            } else if (item.x + item.width > rolagemAbas.contentX + rolagemAbas.width) {
                rolagemAbas.contentX = Math.min(
                    rolagemAbas.contentWidth - rolagemAbas.width,
                    item.x + item.width - rolagemAbas.width + margem
                )
            }
        } else {
            rolagemAbas.contentX = 0
        }
        if (!capsulaAtiva.animacaoPronta) {
            Qt.callLater(function() {
                capsulaAtiva.animacaoPronta = true
            })
        }
    }

    function verificarCapsulaVisivel() {
        const lista = controlador.abasVisiveis
        let existe = false
        for (let i = 0; i < lista.length; i++) {
            if (lista[i].caminho === controlador.abaAtual) {
                existe = true
                break
            }
        }
        if (!existe) {
            botaoAbaAtivo = null
            capsulaAtiva.visible = false
        }
    }

    height: 52
    y: controlador.modoCinema ? -height : 0
    opacity: controlador.modoCinema ? 0.0 : 1.0
    enabled: !controlador.modoCinema
    visible: opacity > 0.01

    Behavior on opacity {
        NumberAnimation {
            duration: 210
            easing.type: Easing.OutCubic
        }
    }

    Behavior on y {
        NumberAnimation {
            duration: 230
            easing.type: Easing.OutCubic
        }
    }

    Connections {
        target: controlador
        function onAbaAtualChanged() { barra.verificarCapsulaVisivel() }
        function onAbasChanged() { barra.verificarCapsulaVisivel() }
        function onIdiomaChanged() { barra.verificarCapsulaVisivel() }
    }

    Component.onCompleted: verificarCapsulaVisivel()

    // Área vazia da barra: arrastar move a janela, duplo clique maximiza/restaura (paridade Alca)
    Item {
        anchors.fill: parent

        TapHandler {
            onDoubleTapped: barra.alternarMaximizar()
        }

        DragHandler {
            target: null
            onActiveChanged: {
                if (active && barra.janela) {
                    barra.janela.startSystemMove()
                }
            }
        }
    }

    // 1. Pílula de Navegação (Voltar / Avançar)
    Item {
        id: pilulaNav
        x: 14
        anchors.verticalCenter: parent.verticalCenter
        width: 72
        height: 36

        VidroFundo {
            anchors.fill: parent
            fonteConteudo: barra.fonteConteudo
            raio: 18
            escuro: barra.escuro
            ativo: barra.visible && !controlador.modoCinema
            revisaoPosicao: barra.revisaoGeometria
        }

        Row {
            anchors.centerIn: parent
            spacing: 0

            // Voltar
            Item {
                width: 34
                height: 30

                Rectangle {
                    anchors.fill: parent
                    radius: 15
                    color: !controlador.podeVoltar
                           ? "transparent"
                           : (mouseVoltar.pressed ? barra.corPress
                              : (mouseVoltar.containsMouse ? barra.corHover : "transparent"))
                }

                Image {
                    anchors.centerIn: parent
                    source: "image://icone/voltar/" + barra.corIconeHex
                    sourceSize: Qt.size(30, 30)
                    width: 15
                    height: 15
                    fillMode: Image.PreserveAspectFit
                    smooth: true
                    opacity: controlador.podeVoltar ? 0.94 : 0.28
                }

                MouseArea {
                    id: mouseVoltar
                    anchors.fill: parent
                    hoverEnabled: true
                    enabled: controlador.podeVoltar
                    cursorShape: controlador.podeVoltar ? Qt.PointingHandCursor : Qt.ArrowCursor
                    onClicked: barra.voltarClicado()
                }

                ToolTip.visible: mouseVoltar.containsMouse
                ToolTip.delay: 480
                ToolTip.text: controlador.texto("Voltar", controlador.revisaoIdioma)
            }

            Rectangle {
                width: 1
                height: 14
                anchors.verticalCenter: parent.verticalCenter
                color: barra.corDivisor
            }

            // Avançar
            Item {
                width: 34
                height: 30

                Rectangle {
                    anchors.fill: parent
                    radius: 15
                    color: !controlador.podeAvancar
                           ? "transparent"
                           : (mouseAvancar.pressed ? barra.corPress
                              : (mouseAvancar.containsMouse ? barra.corHover : "transparent"))
                }

                Image {
                    anchors.centerIn: parent
                    source: "image://icone/avancar/" + barra.corIconeHex
                    sourceSize: Qt.size(30, 30)
                    width: 15
                    height: 15
                    fillMode: Image.PreserveAspectFit
                    smooth: true
                    opacity: controlador.podeAvancar ? 0.94 : 0.28
                }

                MouseArea {
                    id: mouseAvancar
                    anchors.fill: parent
                    hoverEnabled: true
                    enabled: controlador.podeAvancar
                    cursorShape: controlador.podeAvancar ? Qt.PointingHandCursor : Qt.ArrowCursor
                    onClicked: barra.avancarClicado()
                }

                ToolTip.visible: mouseAvancar.containsMouse
                ToolTip.delay: 480
                ToolTip.text: controlador.texto("Avançar", controlador.revisaoIdioma)
            }
        }
    }

    // 2. Pílula Central Segmentada de Abas (com cápsula interna deslizante na aba ativa)
    Item {
        id: pilulaAbas
        x: barra.xSeguroAbas
        anchors.verticalCenter: parent.verticalCenter
        width: barra.larguraAbas
        height: 36

        readonly property bool abasTransbordam: linhaAbas.implicitWidth > (pilulaAbas.width - 6)
        readonly property color corFadeVidro: barra.escuro
                                              ? Qt.rgba(30 / 255, 30 / 255, 38 / 255, 0.94)
                                              : Qt.rgba(251 / 255, 251 / 255, 253 / 255, 0.95)
        readonly property color corFadeTransparente: barra.escuro
                                                     ? Qt.rgba(30 / 255, 30 / 255, 38 / 255, 0.0)
                                                     : Qt.rgba(251 / 255, 251 / 255, 253 / 255, 0.0)

        VidroFundo {
            anchors.fill: parent
            fonteConteudo: barra.fonteConteudo
            raio: 18
            escuro: barra.escuro
            ativo: barra.visible && !controlador.modoCinema
            revisaoPosicao: barra.revisaoGeometria
        }

        Flickable {
            id: rolagemAbas
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.topMargin: 3
            anchors.bottomMargin: 3
            anchors.leftMargin: pilulaAbas.abasTransbordam ? 9 : 3
            anchors.rightMargin: pilulaAbas.abasTransbordam ? 9 : 3
            contentWidth: linhaAbas.implicitWidth
            contentHeight: height
            clip: true
            interactive: contentWidth > width
            boundsBehavior: Flickable.StopAtBounds
            onWidthChanged: if (barra.botaoAbaAtivo) Qt.callLater(function() { barra.atualizarCapsulaPara(barra.botaoAbaAtivo) })

            WheelHandler {
                enabled: rolagemAbas.contentWidth > rolagemAbas.width
                onWheel: function(event) {
                    const delta = event.angleDelta.x !== 0 ? event.angleDelta.x : event.angleDelta.y
                    const maxX = Math.max(0, rolagemAbas.contentWidth - rolagemAbas.width)
                    rolagemAbas.contentX = Math.max(0, Math.min(maxX, rolagemAbas.contentX - delta * 0.45))
                }
            }

            // Cápsula elevada atrás da aba ativa (#e7e7e7 claro / branco 18% escuro)
            Rectangle {
                id: capsulaAtiva
                property bool animacaoPronta: false
                y: 0
                height: 30
                radius: 15
                visible: false
                color: barra.corAbaAtiva
                border.width: 1
                border.color: barra.corAbaAtivaBorda

                Behavior on x {
                    enabled: capsulaAtiva.animacaoPronta
                    NumberAnimation {
                        duration: 180
                        easing.type: Easing.OutCubic
                    }
                }

                Behavior on width {
                    enabled: capsulaAtiva.animacaoPronta
                    NumberAnimation {
                        duration: 180
                        easing.type: Easing.OutCubic
                    }
                }
            }

            Row {
                id: linhaAbas
                height: 30
                spacing: 2

                Repeater {
                    id: repetidorAbasBarra
                    model: controlador.abasVisiveis

                    delegate: Item {
                        id: botaoAba
                        required property var modelData
                        readonly property bool abaAtiva: controlador.abaAtual === modelData.caminho

                        height: 30
                        width: Math.ceil(textoAba.implicitWidth) + 24

                        onAbaAtivaChanged: if (abaAtiva) Qt.callLater(function() { barra.atualizarCapsulaPara(botaoAba) })
                        onXChanged: if (abaAtiva) Qt.callLater(function() { barra.atualizarCapsulaPara(botaoAba) })
                        onWidthChanged: if (abaAtiva) Qt.callLater(function() { barra.atualizarCapsulaPara(botaoAba) })
                        Component.onCompleted: if (abaAtiva) Qt.callLater(function() { barra.atualizarCapsulaPara(botaoAba) })
                        Component.onDestruction: if (barra.botaoAbaAtivo === botaoAba) barra.botaoAbaAtivo = null

                        Rectangle {
                            anchors.fill: parent
                            radius: 15
                            color: (!botaoAba.abaAtiva && mouseAba.containsMouse)
                                   ? barra.corHover
                                   : "transparent"
                        }

                        Text {
                            id: textoAba
                            anchors.centerIn: parent
                            text: botaoAba.modelData.nome
                            color: barra.corTexto
                            opacity: botaoAba.abaAtiva ? 1.0 : (mouseAba.containsMouse ? 0.96 : 0.84)
                            font.pixelSize: 13
                            font.weight: botaoAba.abaAtiva ? Font.DemiBold : Font.Medium
                        }

                        MouseArea {
                            id: mouseAba
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: controlador.selecionarAba(botaoAba.modelData.caminho)
                        }

                        ToolTip.visible: mouseAba.containsMouse
                        ToolTip.delay: 520
                        ToolTip.text: botaoAba.modelData.nome
                    }
                }
            }
        }

        // Dissolve suave nas bordas esquerda/direita quando as abas transbordam em janelas estreitas
        Rectangle {
            visible: rolagemAbas.contentWidth > rolagemAbas.width && rolagemAbas.contentX > 1
            x: rolagemAbas.x
            y: rolagemAbas.y
            width: 28
            height: rolagemAbas.height
            z: 2
            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop { position: 0.0; color: pilulaAbas.corFadeVidro }
                GradientStop { position: 0.28; color: pilulaAbas.corFadeVidro }
                GradientStop { position: 1.0; color: pilulaAbas.corFadeTransparente }
            }
        }

        Rectangle {
            visible: rolagemAbas.contentWidth > rolagemAbas.width
                     && rolagemAbas.contentX < (rolagemAbas.contentWidth - rolagemAbas.width - 1)
            x: rolagemAbas.x + rolagemAbas.width - width
            y: rolagemAbas.y
            width: 28
            height: rolagemAbas.height
            z: 2
            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop { position: 0.0; color: pilulaAbas.corFadeTransparente }
                GradientStop { position: 0.72; color: pilulaAbas.corFadeVidro }
                GradientStop { position: 1.0; color: pilulaAbas.corFadeVidro }
            }
        }
    }

    // Grupo da direita: Cinema + Busca + (Tema | Conta) + [Botões da janela opcional]
    Row {
        id: grupoDireita
        anchors.right: parent.right
        anchors.rightMargin: 14
        anchors.verticalCenter: parent.verticalCenter
        spacing: 10

        // 3. Pílula Circular Modo Cinema
        Item {
            id: pilulaCinema
            width: 36
            height: 36

            VidroFundo {
                anchors.fill: parent
                fonteConteudo: barra.fonteConteudo
                raio: 18
                escuro: barra.escuro
                ativo: barra.visible && !controlador.modoCinema
                revisaoPosicao: barra.revisaoGeometria
            }

            Rectangle {
                anchors.fill: parent
                anchors.margins: 3
                radius: 15
                color: !controlador.podeCinema
                       ? "transparent"
                       : (mouseCinema.pressed ? barra.corPress
                          : (mouseCinema.containsMouse ? barra.corHover : "transparent"))
            }

            Image {
                anchors.centerIn: parent
                source: "image://icone/cinema/" + barra.corIconeHex
                sourceSize: Qt.size(32, 32)
                width: 16
                height: 16
                fillMode: Image.PreserveAspectFit
                smooth: true
                opacity: controlador.podeCinema ? 0.94 : 0.28
            }

            MouseArea {
                id: mouseCinema
                anchors.fill: parent
                hoverEnabled: true
                enabled: controlador.podeCinema
                cursorShape: controlador.podeCinema ? Qt.PointingHandCursor : Qt.ArrowCursor
                onClicked: controlador.alternarCinema()
            }

            ToolTip.visible: mouseCinema.containsMouse
            ToolTip.delay: 480
            ToolTip.text: controlador.texto("Modo cinema: só o vídeo na janela (Ctrl+Shift+C)", controlador.revisaoIdioma)
        }

        // 4. Pílula de Busca
        Item {
            id: pilulaBusca
            width: barra.larguraBusca
            height: 36

            VidroFundo {
                anchors.fill: parent
                fonteConteudo: barra.fonteConteudo
                raio: 18
                escuro: barra.escuro
                ativo: barra.visible && !controlador.modoCinema
                revisaoPosicao: barra.revisaoGeometria
            }

            // Anel de foco sutil inspirado no azul-ciano do ícone do Brisa
            Rectangle {
                anchors.fill: parent
                radius: 18
                color: "transparent"
                border.width: campoBusca.activeFocus ? 1.5 : 0
                border.color: barra.escuro
                              ? Qt.rgba(94 / 255, 200 / 255, 1, 0.58)
                              : Qt.rgba(0, 122 / 255, 1, 0.42)
            }

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 8
                spacing: 8

                Image {
                    source: "image://icone/busca/" + barra.corIconeSuaveHex
                    sourceSize: Qt.size(28, 28)
                    Layout.preferredWidth: 14
                    Layout.preferredHeight: 14
                    fillMode: Image.PreserveAspectFit
                    smooth: true
                }

                Item {
                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    Text {
                        anchors.fill: parent
                        verticalAlignment: Text.AlignVCenter
                        visible: campoBusca.text.length === 0
                        text: controlador.ehMusica
                              ? controlador.texto("Buscar no YouTube Music", controlador.revisaoIdioma)
                              : controlador.texto("Buscar no YouTube", controlador.revisaoIdioma)
                        color: barra.corPlaceholder
                        font.pixelSize: 13
                        elide: Text.ElideRight
                    }

                    TextInput {
                        id: campoBusca
                        anchors.fill: parent
                        verticalAlignment: TextInput.AlignVCenter
                        color: barra.corTexto
                        selectionColor: barra.escuro
                                        ? Qt.rgba(94 / 255, 200 / 255, 1, 0.38)
                                        : Qt.rgba(0, 122 / 255, 1, 0.24)
                        selectedTextColor: barra.corTexto
                        font.pixelSize: 13
                        clip: true
                        selectByMouse: true

                        Keys.onReturnPressed: {
                            controlador.buscar(campoBusca.text)
                            campoBusca.focus = false
                            barra.devolverFocoPagina()
                        }

                        Keys.onEnterPressed: {
                            controlador.buscar(campoBusca.text)
                            campoBusca.focus = false
                            barra.devolverFocoPagina()
                        }

                        Keys.onEscapePressed: {
                            campoBusca.focus = false
                            barra.devolverFocoPagina()
                        }
                    }
                }

                Item {
                    visible: campoBusca.text.length > 0
                    Layout.preferredWidth: 22
                    Layout.preferredHeight: 22

                    Rectangle {
                        anchors.fill: parent
                        radius: 11
                        color: mouseLimpar.containsMouse ? barra.corHover : "transparent"
                    }

                    Image {
                        anchors.centerIn: parent
                        source: "image://icone/limpar/" + barra.corIconeSuaveHex
                        sourceSize: Qt.size(28, 28)
                        width: 14
                        height: 14
                        fillMode: Image.PreserveAspectFit
                        smooth: true
                    }

                    MouseArea {
                        id: mouseLimpar
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            campoBusca.text = ""
                            campoBusca.forceActiveFocus()
                        }
                    }

                    ToolTip.visible: mouseLimpar.containsMouse
                    ToolTip.delay: 480
                    ToolTip.text: controlador.texto("Limpar", controlador.revisaoIdioma)
                }
            }
        }

        // 5. Pílula Compartilhada de Tema + Conta (igual ao macOS 26 Tahoe em docs/inscricoes.png)
        Item {
            id: pilulaTemaConta
            width: 74
            height: 36

            VidroFundo {
                anchors.fill: parent
                fonteConteudo: barra.fonteConteudo
                raio: 18
                escuro: barra.escuro
                ativo: barra.visible && !controlador.modoCinema
                revisaoPosicao: barra.revisaoGeometria
            }

            Row {
                anchors.centerIn: parent
                spacing: 0

                // Botão Tema (lua no claro, sol no escuro)
                Item {
                    width: 34
                    height: 30

                    Rectangle {
                        anchors.fill: parent
                        radius: 15
                        color: mouseTema.pressed ? barra.corPress
                               : (mouseTema.containsMouse ? barra.corHover : "transparent")
                    }

                    Image {
                        anchors.centerIn: parent
                        source: "image://icone/" + (controlador.temaClaro ? "lua" : "sol") + "/" + barra.corIconeHex
                        sourceSize: Qt.size(32, 32)
                        width: 16
                        height: 16
                        fillMode: Image.PreserveAspectFit
                        smooth: true
                    }

                    MouseArea {
                        id: mouseTema
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: controlador.alternarTema()
                    }

                    ToolTip.visible: mouseTema.containsMouse
                    ToolTip.delay: 480
                    ToolTip.text: controlador.texto("Alternar modo claro e escuro", controlador.revisaoIdioma)
                }

                Rectangle {
                    width: 1
                    height: 14
                    anchors.verticalCenter: parent.verticalCenter
                    color: barra.corDivisor
                }

                // Botão Conta (avatar circular 22x22 ou ícone conta)
                Item {
                    id: botaoConta
                    width: 34
                    height: 30

                    Rectangle {
                        anchors.fill: parent
                        radius: 15
                        color: (barra.menuContaAberto || mouseConta.pressed) ? barra.corPress
                               : (mouseConta.containsMouse ? barra.corHover : "transparent")
                    }

                    Image {
                        anchors.centerIn: parent
                        visible: controlador.fotoContaFonte.length > 0
                        source: controlador.fotoContaFonte
                        sourceSize: Qt.size(44, 44)
                        width: 22
                        height: 22
                        fillMode: Image.PreserveAspectCrop
                        smooth: true
                        mipmap: true
                    }

                    Rectangle {
                        anchors.centerIn: parent
                        visible: controlador.fotoContaFonte.length > 0
                        width: 22
                        height: 22
                        radius: 11
                        color: "transparent"
                        border.width: 1
                        border.color: barra.escuro ? Qt.rgba(1, 1, 1, 0.16) : Qt.rgba(0, 0, 0, 0.10)
                    }

                    Image {
                        anchors.centerIn: parent
                        visible: controlador.fotoContaFonte.length === 0
                        source: "image://icone/conta/" + barra.corIconeHex
                        sourceSize: Qt.size(36, 36)
                        width: 18
                        height: 18
                        fillMode: Image.PreserveAspectFit
                        smooth: true
                    }

                    MouseArea {
                        id: mouseConta
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: barra.alternarMenuConta()
                    }

                    ToolTip.visible: mouseConta.containsMouse && !barra.menuContaAberto
                    ToolTip.delay: 480
                    ToolTip.text: controlador.texto("Conta", controlador.revisaoIdioma)
                }
            }
        }

        // 6. Controles de janela (APENAS em DEs empilháveis GNOME/KDE/XFCE; oculto no Hyprland/Omarchy/Sway)
        Item {
            id: pilulaJanela
            visible: controlador.mostrarBotoesJanela
            width: 96
            height: 36

            VidroFundo {
                anchors.fill: parent
                fonteConteudo: barra.fonteConteudo
                raio: 18
                escuro: barra.escuro
                ativo: barra.visible && pilulaJanela.visible && !controlador.modoCinema
                revisaoPosicao: barra.revisaoGeometria
            }

            Row {
                anchors.centerIn: parent
                spacing: 0

                // Minimizar
                Item {
                    width: 30
                    height: 30

                    Rectangle {
                        anchors.fill: parent
                        radius: 15
                        color: mouseMin.pressed ? barra.corPress
                               : (mouseMin.containsMouse ? barra.corHover : "transparent")
                    }

                    Image {
                        anchors.centerIn: parent
                        source: "image://icone/minimizar/" + barra.corIconeHex
                        sourceSize: Qt.size(26, 26)
                        width: 13
                        height: 13
                        fillMode: Image.PreserveAspectFit
                        smooth: true
                    }

                    MouseArea {
                        id: mouseMin
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: if (barra.janela) barra.janela.showMinimized()
                    }

                    ToolTip.visible: mouseMin.containsMouse
                    ToolTip.delay: 480
                    ToolTip.text: controlador.texto("Minimizar", controlador.revisaoIdioma)
                }

                // Maximizar / Restaurar
                Item {
                    width: 30
                    height: 30

                    Rectangle {
                        anchors.fill: parent
                        radius: 15
                        color: mouseMax.pressed ? barra.corPress
                               : (mouseMax.containsMouse ? barra.corHover : "transparent")
                    }

                    Image {
                        anchors.centerIn: parent
                        source: "image://icone/maximizar/" + barra.corIconeHex
                        sourceSize: Qt.size(24, 24)
                        width: 12
                        height: 12
                        fillMode: Image.PreserveAspectFit
                        smooth: true
                    }

                    MouseArea {
                        id: mouseMax
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: barra.alternarMaximizar()
                    }

                    ToolTip.visible: mouseMax.containsMouse
                    ToolTip.delay: 480
                    ToolTip.text: (barra.janela && barra.janela.visibility === Window.Maximized)
                                  ? controlador.texto("Restaurar", controlador.revisaoIdioma)
                                  : controlador.texto("Maximizar", controlador.revisaoIdioma)
                }

                // Fechar
                Item {
                    width: 30
                    height: 30

                    Rectangle {
                        anchors.fill: parent
                        radius: 15
                        color: mouseFechar.pressed
                               ? Qt.rgba(235 / 255, 68 / 255, 68 / 255, 0.30)
                               : (mouseFechar.containsMouse
                                  ? Qt.rgba(235 / 255, 68 / 255, 68 / 255, 0.18)
                                  : "transparent")
                    }

                    Image {
                        anchors.centerIn: parent
                        source: "image://icone/fechar/"
                                + (mouseFechar.containsMouse ? "ff5f57" : barra.corIconeHex)
                        sourceSize: Qt.size(26, 26)
                        width: 13
                        height: 13
                        fillMode: Image.PreserveAspectFit
                        smooth: true
                    }

                    MouseArea {
                        id: mouseFechar
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: if (barra.janela) barra.janela.close()
                    }

                    ToolTip.visible: mouseFechar.containsMouse
                    ToolTip.delay: 480
                    ToolTip.text: controlador.texto("Fechar", controlador.revisaoIdioma)
                }
            }
        }
    }
}
