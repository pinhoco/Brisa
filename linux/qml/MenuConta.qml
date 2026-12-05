// Menu flutuante da Conta do YouTube e Ajustes do app (paridade 1:1 com fonte/main.swift).
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Popup {
    id: popup

    property Item fonteConteudo: null
    property string secaoAberta: ""

    readonly property bool escuro: controlador.janelaEscura
    readonly property string corIconeHex: escuro ? "f5f5f7" : "1d1d1f"
    readonly property string corIconeSuaveHex: escuro ? "aeaeb8" : "686870"
    readonly property color corTexto: escuro ? "#f5f5f7" : "#1d1d1f"
    readonly property color corTextoSuave: escuro
                                           ? Qt.rgba(235 / 255, 235 / 255, 245 / 255, 0.56)
                                           : Qt.rgba(60 / 255, 60 / 255, 67 / 255, 0.58)
    readonly property color corHover: escuro ? Qt.rgba(1, 1, 1, 0.10) : Qt.rgba(0, 0, 0, 0.055)
    readonly property color corSubfundo: escuro ? Qt.rgba(1, 1, 1, 0.055) : Qt.rgba(0, 0, 0, 0.035)
    readonly property color corSeparador: escuro ? Qt.rgba(1, 1, 1, 0.09) : Qt.rgba(0, 0, 0, 0.08)

    width: 316
    implicitHeight: Math.min(
        colunaMenu.implicitHeight + 16,
        Math.max(220, (popup.parent ? popup.parent.height : 720) - 70)
    )
    padding: 0
    margins: 0
    modal: false
    focus: true
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    onClosed: {
        secaoAberta = ""
    }

    function alternarSecao(idSecao) {
        secaoAberta = (secaoAberta === idSecao) ? "" : idSecao
    }

    function resumoIdioma() {
        const rev = controlador.revisaoIdioma
        if (controlador.idiomaSalvo === "pt") return "Português"
        if (controlador.idiomaSalvo === "en") return "English"
        if (controlador.idiomaSalvo === "es") return "Español"
        return controlador.texto("Automático (do sistema)", rev).split(" ")[0]
    }

    function resumoPreCarregar() {
        const rev = controlador.revisaoIdioma
        if (controlador.modoPreCarregar === "principais") return controlador.texto("Principais", rev)
        if (controlador.modoPreCarregar === "todas") return controlador.texto("Todas as abas", rev)
        return controlador.texto("Desligado (carrega ao clicar)", rev).split(" ")[0]
    }

    function textoTamanhoAtual() {
        const modelo = controlador.texto("Tamanho: %d%%", controlador.revisaoIdioma)
        return modelo.replace("%d", String(controlador.zoomPercentual)).replace("%%", "%")
    }

    enter: Transition {
        ParallelAnimation {
            NumberAnimation {
                property: "opacity"
                from: 0.0
                to: 1.0
                duration: 140
                easing.type: Easing.OutCubic
            }
            NumberAnimation {
                property: "scale"
                from: 0.96
                to: 1.0
                duration: 140
                easing.type: Easing.OutCubic
            }
        }
    }

    exit: Transition {
        NumberAnimation {
            property: "opacity"
            from: 1.0
            to: 0.0
            duration: 100
            easing.type: Easing.InCubic
        }
    }

    background: VidroFundo {
        fonteConteudo: popup.fonteConteudo
        raio: 14
        escuro: popup.escuro
        ativo: popup.opened
        comSombra: true
        opacidadeTint: popup.escuro ? 0.90 : 0.94
        nivelBlur: 0.90
        revisaoPosicao: Math.round(popup.x) * 7 + Math.round(popup.y) * 3 + (popup.opened ? 1 : 0)
    }

    component CabecalhoSecao: Item {
        property string titulo: ""
        Layout.fillWidth: true
        implicitHeight: 24

        Text {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.leftMargin: 12
            anchors.rightMargin: 12
            anchors.verticalCenter: parent.verticalCenter
            text: parent.titulo
            color: popup.corTextoSuave
            font.pixelSize: 11
            font.weight: Font.DemiBold
            elide: Text.ElideRight
        }
    }

    component SeparadorMenu: Rectangle {
        Layout.fillWidth: true
        Layout.topMargin: 5
        Layout.bottomMargin: 5
        Layout.leftMargin: 8
        Layout.rightMargin: 8
        implicitHeight: 1
        color: popup.corSeparador
    }

    component LinhaAcao: Item {
        id: linhaAcao
        property string nomeIcone: ""
        property string rotulo: ""
        property bool mostrarCheck: false
        property bool marcado: false
        signal acionado()

        Layout.fillWidth: true
        implicitHeight: Math.max(32, textoRotulo.implicitHeight + 12)

        Rectangle {
            anchors.fill: parent
            radius: 8
            color: mouseAcao.containsMouse ? popup.corHover : "transparent"
        }

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 10
            anchors.rightMargin: 10
            spacing: 10

            Image {
                visible: linhaAcao.nomeIcone.length > 0
                source: linhaAcao.nomeIcone.length > 0
                        ? ("image://icone/" + linhaAcao.nomeIcone + "/" + popup.corIconeHex)
                        : ""
                sourceSize: Qt.size(32, 32)
                Layout.preferredWidth: 16
                Layout.preferredHeight: 16
                fillMode: Image.PreserveAspectFit
                smooth: true
            }

            Text {
                id: textoRotulo
                Layout.fillWidth: true
                text: linhaAcao.rotulo
                color: popup.corTexto
                font.pixelSize: 13
                font.weight: Font.Normal
                wrapMode: Text.WordWrap
                maximumLineCount: 2
                elide: Text.ElideRight
            }

            Image {
                visible: linhaAcao.mostrarCheck && linhaAcao.marcado
                source: "image://icone/check/" + popup.corIconeHex
                sourceSize: Qt.size(28, 28)
                Layout.preferredWidth: 14
                Layout.preferredHeight: 14
                fillMode: Image.PreserveAspectFit
                smooth: true
            }
        }

        MouseArea {
            id: mouseAcao
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: linhaAcao.acionado()
        }
    }

    component LinhaSubmenu: Item {
        id: linhaSub
        property string nomeIcone: ""
        property string rotulo: ""
        property string resumo: ""
        property bool aberta: false
        signal alternar()

        Layout.fillWidth: true
        implicitHeight: 32

        Rectangle {
            anchors.fill: parent
            radius: 8
            color: (mouseSub.containsMouse || linhaSub.aberta) ? popup.corHover : "transparent"
        }

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 10
            anchors.rightMargin: 10
            spacing: 10

            Image {
                source: "image://icone/" + linhaSub.nomeIcone + "/" + popup.corIconeHex
                sourceSize: Qt.size(32, 32)
                Layout.preferredWidth: 16
                Layout.preferredHeight: 16
                fillMode: Image.PreserveAspectFit
                smooth: true
            }

            Text {
                Layout.fillWidth: true
                text: linhaSub.rotulo
                color: popup.corTexto
                font.pixelSize: 13
                elide: Text.ElideRight
            }

            Text {
                visible: linhaSub.resumo.length > 0 && !linhaSub.aberta
                text: linhaSub.resumo
                color: popup.corTextoSuave
                font.pixelSize: 12
                elide: Text.ElideRight
                Layout.maximumWidth: 94
            }

            Image {
                source: "image://icone/seta-menu/" + popup.corIconeSuaveHex
                sourceSize: Qt.size(26, 26)
                Layout.preferredWidth: 13
                Layout.preferredHeight: 13
                fillMode: Image.PreserveAspectFit
                smooth: true
                rotation: linhaSub.aberta ? 90 : 0
                Behavior on rotation {
                    NumberAnimation {
                        duration: 150
                        easing.type: Easing.OutCubic
                    }
                }
            }
        }

        MouseArea {
            id: mouseSub
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: linhaSub.alternar()
        }
    }

    component SubItemOpcao: Item {
        id: subItem
        property string rotulo: ""
        property string nomeIcone: ""
        property bool marcado: false
        property bool desabilitado: false
        property string dica: ""
        property string atalho: ""
        signal acionado()

        Layout.fillWidth: true
        implicitHeight: Math.max(29, textoSubItem.implicitHeight + 10)

        Rectangle {
            anchors.fill: parent
            radius: 7
            color: (!subItem.desabilitado && mouseSubItem.containsMouse) ? popup.corHover : "transparent"
        }

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 8
            anchors.rightMargin: 8
            spacing: 8
            opacity: subItem.desabilitado ? 0.56 : 1.0

            Item {
                Layout.preferredWidth: 14
                Layout.preferredHeight: 14

                Image {
                    anchors.fill: parent
                    visible: subItem.marcado
                    source: "image://icone/check/" + popup.corIconeHex
                    sourceSize: Qt.size(28, 28)
                    fillMode: Image.PreserveAspectFit
                    smooth: true
                }
            }

            Image {
                visible: subItem.nomeIcone.length > 0
                source: subItem.nomeIcone.length > 0
                        ? ("image://icone/" + subItem.nomeIcone + "/" + popup.corIconeHex)
                        : ""
                sourceSize: Qt.size(30, 30)
                Layout.preferredWidth: 15
                Layout.preferredHeight: 15
                fillMode: Image.PreserveAspectFit
                smooth: true
            }

            Text {
                id: textoSubItem
                Layout.fillWidth: true
                text: subItem.rotulo
                color: popup.corTexto
                font.pixelSize: 13
                wrapMode: Text.WordWrap
            }

            Text {
                visible: subItem.atalho.length > 0
                text: subItem.atalho
                color: popup.corTextoSuave
                font.pixelSize: 11
            }
        }

        MouseArea {
            id: mouseSubItem
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: subItem.desabilitado ? Qt.ArrowCursor : Qt.PointingHandCursor
            onClicked: {
                if (!subItem.desabilitado) {
                    subItem.acionado()
                }
            }
        }

        ToolTip.visible: subItem.dica.length > 0 && mouseSubItem.containsMouse
        ToolTip.delay: 420
        ToolTip.text: subItem.dica
    }

    contentItem: Flickable {
        id: rolagemMenu
        anchors.fill: parent
        contentWidth: width
        contentHeight: colunaMenu.implicitHeight + 16
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        interactive: contentHeight > height

        ScrollBar.vertical: ScrollBar {
            policy: rolagemMenu.contentHeight > rolagemMenu.height ? ScrollBar.AsNeeded : ScrollBar.AlwaysOff
        }

        ColumnLayout {
            id: colunaMenu
            x: 8
            y: 8
            width: rolagemMenu.width - 16
            spacing: 2

            // --- Conta do YouTube ---
            CabecalhoSecao {
                titulo: controlador.texto("Conta do YouTube", controlador.revisaoIdioma)
            }

            LinhaAcao {
                nomeIcone: "entrar"
                rotulo: controlador.texto("Entrar na conta do Google", controlador.revisaoIdioma)
                onAcionado: {
                    controlador.abrirAcaoConta("entrar")
                    popup.close()
                }
            }

            LinhaAcao {
                nomeIcone: "pessoas"
                rotulo: controlador.texto("Trocar de conta", controlador.revisaoIdioma)
                onAcionado: {
                    controlador.abrirAcaoConta("trocar")
                    popup.close()
                }
            }

            LinhaAcao {
                nomeIcone: "sino"
                rotulo: controlador.texto("Notificações", controlador.revisaoIdioma)
                onAcionado: {
                    controlador.abrirAcaoConta("notificacoes")
                    popup.close()
                }
            }

            LinhaAcao {
                nomeIcone: "engrenagem"
                rotulo: controlador.texto("Configurações do YouTube", controlador.revisaoIdioma)
                onAcionado: {
                    controlador.abrirAcaoConta("configuracoes")
                    popup.close()
                }
            }

            LinhaAcao {
                nomeIcone: "sair"
                rotulo: controlador.texto("Sair da conta", controlador.revisaoIdioma)
                onAcionado: {
                    controlador.abrirAcaoConta("sair")
                    popup.close()
                }
            }

            SeparadorMenu {}

            // --- Ajustes do app ---
            CabecalhoSecao {
                titulo: controlador.texto("Ajustes do app", controlador.revisaoIdioma)
            }

            // 1. Abas na barra
            LinhaSubmenu {
                nomeIcone: "abas"
                rotulo: controlador.texto("Abas na barra", controlador.revisaoIdioma)
                resumo: String(controlador.abasVisiveis.length) + "/" + String(controlador.todasAbas.length)
                aberta: popup.secaoAberta === "abas"
                onAlternar: popup.alternarSecao("abas")
            }

            Rectangle {
                visible: popup.secaoAberta === "abas"
                Layout.fillWidth: true
                Layout.leftMargin: 6
                Layout.rightMargin: 2
                Layout.topMargin: 2
                Layout.bottomMargin: 4
                implicitHeight: colAbas.implicitHeight + 8
                radius: 9
                color: popup.corSubfundo
                border.width: 1
                border.color: popup.corSeparador

                ColumnLayout {
                    id: colAbas
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: 4
                    spacing: 1

                    Repeater {
                        model: controlador.todasAbas
                        delegate: SubItemOpcao {
                            required property var modelData
                            rotulo: modelData.nome
                            nomeIcone: modelData.icone
                            marcado: !!modelData.visivel
                            desabilitado: !!modelData.fixa
                            dica: modelData.fixa
                                  ? controlador.texto("Inscrições fica sempre na barra", controlador.revisaoIdioma)
                                  : ""
                            onAcionado: controlador.alternarAbaVisivel(modelData.caminho)
                        }
                    }
                }
            }

            // 2. Tema (Escuro / Claro)
            LinhaSubmenu {
                nomeIcone: "tema"
                rotulo: controlador.texto("Tema", controlador.revisaoIdioma)
                resumo: controlador.temaClaro
                        ? controlador.texto("Claro", controlador.revisaoIdioma)
                        : controlador.texto("Escuro", controlador.revisaoIdioma)
                aberta: popup.secaoAberta === "tema"
                onAlternar: popup.alternarSecao("tema")
            }

            Rectangle {
                visible: popup.secaoAberta === "tema"
                Layout.fillWidth: true
                Layout.leftMargin: 6
                Layout.rightMargin: 2
                Layout.topMargin: 2
                Layout.bottomMargin: 4
                implicitHeight: colTema.implicitHeight + 8
                radius: 9
                color: popup.corSubfundo
                border.width: 1
                border.color: popup.corSeparador

                ColumnLayout {
                    id: colTema
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: 4
                    spacing: 1

                    SubItemOpcao {
                        rotulo: controlador.texto("Escuro", controlador.revisaoIdioma)
                        marcado: !controlador.temaClaro
                        onAcionado: controlador.definirTemaClaro(false)
                    }

                    SubItemOpcao {
                        rotulo: controlador.texto("Claro", controlador.revisaoIdioma)
                        marcado: controlador.temaClaro
                        onAcionado: controlador.definirTemaClaro(true)
                    }
                }
            }

            // 3. Idioma
            LinhaSubmenu {
                nomeIcone: "globo"
                rotulo: controlador.texto("Idioma", controlador.revisaoIdioma)
                resumo: popup.resumoIdioma()
                aberta: popup.secaoAberta === "idioma"
                onAlternar: popup.alternarSecao("idioma")
            }

            Rectangle {
                visible: popup.secaoAberta === "idioma"
                Layout.fillWidth: true
                Layout.leftMargin: 6
                Layout.rightMargin: 2
                Layout.topMargin: 2
                Layout.bottomMargin: 4
                implicitHeight: colIdioma.implicitHeight + 8
                radius: 9
                color: popup.corSubfundo
                border.width: 1
                border.color: popup.corSeparador

                ColumnLayout {
                    id: colIdioma
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: 4
                    spacing: 1

                    SubItemOpcao {
                        rotulo: controlador.texto("Automático (do sistema)", controlador.revisaoIdioma)
                        marcado: controlador.idiomaSalvo === "auto"
                        onAcionado: controlador.definirIdioma("auto")
                    }

                    SeparadorMenu {
                        Layout.topMargin: 3
                        Layout.bottomMargin: 3
                    }

                    SubItemOpcao {
                        rotulo: "Português"
                        marcado: controlador.idiomaSalvo === "pt"
                        onAcionado: controlador.definirIdioma("pt")
                    }

                    SubItemOpcao {
                        rotulo: "English"
                        marcado: controlador.idiomaSalvo === "en"
                        onAcionado: controlador.definirIdioma("en")
                    }

                    SubItemOpcao {
                        rotulo: "Español"
                        marcado: controlador.idiomaSalvo === "es"
                        onAcionado: controlador.definirIdioma("es")
                    }
                }
            }

            // 4. Recomendações ao lado dos comentários
            LinhaAcao {
                nomeIcone: "recomendacoes"
                rotulo: controlador.texto("Recomendações ao lado dos comentários", controlador.revisaoIdioma)
                mostrarCheck: true
                marcado: !controlador.semRecomendacoes
                onAcionado: controlador.alternarRecomendacoes()
            }

            // 5. Tamanho da interface (Zoom)
            LinhaSubmenu {
                nomeIcone: "tamanho"
                rotulo: controlador.texto("Tamanho da interface", controlador.revisaoIdioma)
                resumo: String(controlador.zoomPercentual) + "%"
                aberta: popup.secaoAberta === "tamanho"
                onAlternar: popup.alternarSecao("tamanho")
            }

            Rectangle {
                visible: popup.secaoAberta === "tamanho"
                Layout.fillWidth: true
                Layout.leftMargin: 6
                Layout.rightMargin: 2
                Layout.topMargin: 2
                Layout.bottomMargin: 4
                implicitHeight: colTamanho.implicitHeight + 8
                radius: 9
                color: popup.corSubfundo
                border.width: 1
                border.color: popup.corSeparador

                ColumnLayout {
                    id: colTamanho
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: 4
                    spacing: 1

                    Item {
                        Layout.fillWidth: true
                        implicitHeight: 24

                        Text {
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.leftMargin: 30
                            anchors.rightMargin: 8
                            anchors.verticalCenter: parent.verticalCenter
                            text: popup.textoTamanhoAtual()
                            color: popup.corTextoSuave
                            font.pixelSize: 12
                            font.weight: Font.Medium
                        }
                    }

                    SeparadorMenu {
                        Layout.topMargin: 3
                        Layout.bottomMargin: 3
                    }

                    SubItemOpcao {
                        rotulo: controlador.texto("Aumentar", controlador.revisaoIdioma)
                        atalho: "Ctrl++"
                        onAcionado: controlador.aumentarZoom()
                    }

                    SubItemOpcao {
                        rotulo: controlador.texto("Diminuir", controlador.revisaoIdioma)
                        atalho: "Ctrl+-"
                        onAcionado: controlador.diminuirZoom()
                    }

                    SubItemOpcao {
                        rotulo: controlador.texto("Tamanho normal", controlador.revisaoIdioma)
                        atalho: "Ctrl+0"
                        onAcionado: controlador.resetarZoom()
                    }
                }
            }

            // 6. Pré-carregar abas
            LinhaSubmenu {
                nomeIcone: "raio"
                rotulo: controlador.texto("Pré-carregar abas", controlador.revisaoIdioma)
                resumo: popup.resumoPreCarregar()
                aberta: popup.secaoAberta === "pre"
                onAlternar: popup.alternarSecao("pre")
            }

            Rectangle {
                visible: popup.secaoAberta === "pre"
                Layout.fillWidth: true
                Layout.leftMargin: 6
                Layout.rightMargin: 2
                Layout.topMargin: 2
                Layout.bottomMargin: 4
                implicitHeight: colPre.implicitHeight + 8
                radius: 9
                color: popup.corSubfundo
                border.width: 1
                border.color: popup.corSeparador

                ColumnLayout {
                    id: colPre
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: 4
                    spacing: 1

                    SubItemOpcao {
                        rotulo: controlador.texto("Desligado (carrega ao clicar)", controlador.revisaoIdioma)
                        marcado: controlador.modoPreCarregar === "desligado"
                        onAcionado: controlador.definirModoPreCarregar("desligado")
                    }

                    SubItemOpcao {
                        rotulo: controlador.legendaPrincipais
                        marcado: controlador.modoPreCarregar === "principais"
                        onAcionado: controlador.definirModoPreCarregar("principais")
                    }

                    SubItemOpcao {
                        rotulo: controlador.texto("Todas as abas", controlador.revisaoIdioma)
                        marcado: controlador.modoPreCarregar === "todas"
                        onAcionado: controlador.definirModoPreCarregar("todas")
                    }

                    SeparadorMenu {
                        Layout.topMargin: 3
                        Layout.bottomMargin: 3
                    }

                    Item {
                        Layout.fillWidth: true
                        implicitHeight: notaMemoria.implicitHeight + 8

                        Text {
                            id: notaMemoria
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.leftMargin: 10
                            anchors.rightMargin: 10
                            anchors.verticalCenter: parent.verticalCenter
                            text: controlador.texto("Cada aba carregada usa uns 400 a 650 MB de memória", controlador.revisaoIdioma)
                            color: popup.corTextoSuave
                            font.pixelSize: 12
                            wrapMode: Text.WordWrap
                        }
                    }
                }
            }
        }
    }
}
