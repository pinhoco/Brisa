// Janela principal do Brisa Linux: WebViews persistentes por aba sob barra flutuante Liquid Glass.
import QtQuick
import QtQuick.Controls
import QtQuick.Window

ApplicationWindow {
    id: janela

    visible: true
    width: controlador.larguraSalva
    height: controlador.alturaSalva
    minimumWidth: 820
    minimumHeight: 560
    title: "Brisa"
    color: controlador.corFundoJanela
    flags: controlador.semBordaCSD ? (Qt.Window | Qt.FramelessWindowHint) : Qt.Window

    property int visibilidadeAntesTelaCheia: Window.Windowed
    property var paginasPorCaminho: ({})

    function paginaAtiva() {
        return paginasPorCaminho[controlador.abaAtual] || null
    }

    function voltarNaAbaAtiva() {
        const p = paginaAtiva()
        if (p) p.voltar()
    }

    function avancarNaAbaAtiva() {
        const p = paginaAtiva()
        if (p) p.avancar()
    }

    function recarregarAbaAtiva() {
        const p = paginaAtiva()
        if (p) p.recarregar()
    }

    function focarAbaAtiva() {
        const p = paginaAtiva()
        if (p) p.focar()
    }

    function alternarMaximizar() {
        if (janela.visibility === Window.Maximized) {
            janela.showNormal()
        } else if (janela.visibility === Window.FullScreen) {
            janela.visibility = visibilidadeAntesTelaCheia
        } else {
            janela.showMaximized()
        }
    }

    function alternarTelaCheia() {
        if (janela.visibility === Window.FullScreen) {
            janela.visibility = visibilidadeAntesTelaCheia
        } else {
            visibilidadeAntesTelaCheia = (janela.visibility === Window.Maximized)
                                         ? Window.Maximized
                                         : Window.Windowed
            janela.showFullScreen()
        }
    }

    function aplicarTelaCheiaWeb(ligar) {
        if (ligar && janela.visibility !== Window.FullScreen) {
            visibilidadeAntesTelaCheia = (janela.visibility === Window.Maximized)
                                         ? Window.Maximized
                                         : Window.Windowed
            janela.showFullScreen()
        } else if (!ligar && janela.visibility === Window.FullScreen) {
            janela.visibility = visibilidadeAntesTelaCheia
        }
    }

    function notificarDimensoes() {
        const alturaBarra = controlador.modoCinema ? 0 : barraTopo.height
        controlador.notificarDimensoesConteudo(conteudoWeb.width, alturaBarra)
    }

    function coletarEstadoDepurar(destinoTxt) {
        const snapshots = []
        if (controlador.semWebEngine) {
            snapshots.push({
                "caminho": controlador.abaAtual,
                "carregando": false,
                "url": controlador.urlInicialDaAba(controlador.abaAtual),
                "vista": true,
                "tema": controlador.janelaEscura ? "escuro" : "claro"
            })
        } else {
            const caminhos = Object.keys(paginasPorCaminho)
            for (let i = 0; i < caminhos.length; i++) {
                const pagina = paginasPorCaminho[caminhos[i]]
                if (pagina) {
                    snapshots.push(pagina.snapshotEstado())
                }
            }
        }
        controlador.aoEstadoDepurarColetado(destinoTxt, snapshots)
    }

    function agendarSalvarTamanho() {
        if (janela.visibility === Window.Windowed
                && janela.width >= janela.minimumWidth
                && janela.height >= janela.minimumHeight) {
            timerSalvarTamanho.restart()
        }
    }

    onWidthChanged: {
        notificarDimensoes()
        agendarSalvarTamanho()
    }

    onHeightChanged: {
        notificarDimensoes()
        agendarSalvarTamanho()
    }

    Component.onCompleted: {
        notificarDimensoes()
    }

    Timer {
        id: timerSalvarTamanho
        interval: 450
        repeat: false
        onTriggered: {
            if (janela.visibility === Window.Windowed) {
                controlador.salvarTamanhoJanela(Math.round(janela.width), Math.round(janela.height))
            }
        }
    }

    Connections {
        target: controlador

        function onModoCinemaChanged() {
            janela.notificarDimensoes()
            if (controlador.modoCinema && menuConta.opened) {
                menuConta.close()
            }
        }

        function onZoomChanged() {
            janela.notificarDimensoes()
        }

        function onAbaAtualChanged() {
            janela.notificarDimensoes()
        }

        function onPedirAlternarTelaCheiaJanela() {
            janela.alternarTelaCheia()
        }

        function onPedirFocarAbaAtiva() {
            janela.focarAbaAtiva()
        }

        function onPedirEstadoDepurar(destinoTxt) {
            janela.coletarEstadoDepurar(destinoTxt)
        }

        function onPedirFotoDepurar(destinoPng) {
            if (controlador.semWebEngine) {
                conteudoWeb.grabToImage(function(resultado) {
                    const ok = resultado ? resultado.saveToFile(destinoPng) : false
                    controlador.aoFotoDepurarPronta(ok ? destinoPng : "")
                })
            }
        }
    }

    // ---------- Atalhos de janela (disparam antes do DevTools / find do Chromium) ----------
    Shortcut { sequence: "Ctrl+1"; context: Qt.WindowShortcut; onActivated: controlador.selecionarAbaPorIndice(0) }
    Shortcut { sequence: "Ctrl+2"; context: Qt.WindowShortcut; onActivated: controlador.selecionarAbaPorIndice(1) }
    Shortcut { sequence: "Ctrl+3"; context: Qt.WindowShortcut; onActivated: controlador.selecionarAbaPorIndice(2) }
    Shortcut { sequence: "Ctrl+4"; context: Qt.WindowShortcut; onActivated: controlador.selecionarAbaPorIndice(3) }
    Shortcut { sequence: "Ctrl+5"; context: Qt.WindowShortcut; onActivated: controlador.selecionarAbaPorIndice(4) }
    Shortcut { sequence: "Ctrl+6"; context: Qt.WindowShortcut; onActivated: controlador.selecionarAbaPorIndice(5) }
    Shortcut { sequence: "Ctrl+7"; context: Qt.WindowShortcut; onActivated: controlador.selecionarAbaPorIndice(6) }

    Shortcut {
        sequences: ["Ctrl+F", "Ctrl+L"]
        context: Qt.WindowShortcut
        onActivated: {
            if (!controlador.modoCinema) {
                barraTopo.focarBusca()
            }
        }
    }

    Shortcut {
        sequences: ["Ctrl+[", "Alt+Left"]
        context: Qt.WindowShortcut
        onActivated: janela.voltarNaAbaAtiva()
    }

    Shortcut {
        sequences: ["Ctrl+]", "Alt+Right"]
        context: Qt.WindowShortcut
        onActivated: janela.avancarNaAbaAtiva()
    }

    Shortcut {
        sequences: ["Ctrl+R", "F5"]
        context: Qt.WindowShortcut
        onActivated: janela.recarregarAbaAtiva()
    }

    Shortcut {
        sequence: "Ctrl+Shift+C"
        context: Qt.WindowShortcut
        onActivated: controlador.alternarCinema()
    }

    Shortcut {
        sequences: ["Ctrl++", "Ctrl+="]
        context: Qt.WindowShortcut
        onActivated: controlador.aumentarZoom()
    }

    Shortcut {
        sequence: "Ctrl+-"
        context: Qt.WindowShortcut
        onActivated: controlador.diminuirZoom()
    }

    Shortcut {
        sequence: "Ctrl+0"
        context: Qt.WindowShortcut
        onActivated: controlador.resetarZoom()
    }

    Shortcut {
        sequence: "F11"
        context: Qt.WindowShortcut
        onActivated: janela.alternarTelaCheia()
    }

    Shortcut {
        sequence: "Ctrl+,"
        context: Qt.WindowShortcut
        onActivated: {
            if (controlador.modoCinema) {
                return
            }
            if (menuConta.opened) {
                menuConta.close()
            } else {
                menuConta.open()
            }
        }
    }

    Shortcut {
        sequence: "Ctrl+Q"
        context: Qt.WindowShortcut
        onActivated: Qt.quit()
    }

    // ---------- Conteúdo Web (irmão atrás da barra, capturado por VidroFundo) ----------
    Item {
        id: conteudoWeb
        anchors.fill: parent

        readonly property var caminhosFixosAbas: [
            "/feed/subscriptions",
            "/playlist?list=WL",
            "/",
            "/feed/history",
            "/feed/playlists",
            "/feed/channels",
            "https://music.youtube.com/"
        ]

        Rectangle {
            anchors.fill: parent
            color: controlador.corFundoJanela
        }

        // WebEngineViews persistentes por aba: modelo fixo de 7 slots para que abrir ou descartar
        // uma aba nunca destrua nem recarregue as outras abas já montadas (ex.: Música tocando).
        Repeater {
            id: repetidorAbas
            model: controlador.semWebEngine ? [] : conteudoWeb.caminhosFixosAbas

            delegate: Loader {
                id: carregadorAba
                required property string modelData
                readonly property bool ehMusica: modelData === "https://music.youtube.com/"
                readonly property bool estaAtiva: controlador.abaAtual === modelData
                readonly property bool deveEstarInstanciada: controlador.abasInstanciadas.indexOf(modelData) >= 0

                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                anchors.top: parent.top
                anchors.topMargin: ehMusica ? (controlador.modoCinema ? 0 : barraTopo.height) : 0

                // Mantém abas inativas montadas com opacity 0 (nunca visible: false) para troca instantânea
                // e áudio contínuo no YouTube Music em segundo plano (paridade alphaValue do macOS).
                z: estaAtiva ? 2 : 0
                opacity: estaAtiva ? 1.0 : 0.0
                enabled: estaAtiva

                active: deveEstarInstanciada

                onActiveChanged: {
                    if (active) {
                        setSource("PaginaAba.qml", { "abaCaminho": modelData })
                    } else {
                        source = ""
                        delete janela.paginasPorCaminho[modelData]
                    }
                }

                Component.onCompleted: {
                    if (active) {
                        setSource("PaginaAba.qml", { "abaCaminho": modelData })
                    }
                }

                onLoaded: {
                    if (carregadorAba.item) {
                        janela.paginasPorCaminho[modelData] = carregadorAba.item
                    }
                }

                Component.onDestruction: {
                    delete janela.paginasPorCaminho[modelData]
                }

                Binding {
                    target: carregadorAba.item
                    property: "ativa"
                    value: carregadorAba.estaAtiva
                    when: carregadorAba.status === Loader.Ready
                }

                Connections {
                    target: carregadorAba.item
                    ignoreUnknownSignals: true
                    function onTelaCheiaSolicitada(ligar) {
                        janela.aplicarTelaCheiaWeb(ligar)
                    }
                }
            }
        }

        // Prévia temática limpa quando BRISA_SEM_WEBENGINE=1 (ex.: captura offscreen de QA da barra)
        Item {
            id: previaOffscreen
            anchors.fill: parent
            visible: controlador.semWebEngine
            z: 2

            readonly property int colunas: Math.min(
                6,
                Math.max(1, Math.floor(((width / Math.max(0.3, controlador.zoom)) - 112 + 40) / 420))
            )
            readonly property real margemLateral: 56
            readonly property real vaoColuna: 40
            readonly property real vaoLinha: 32
            readonly property real larguraCartao: Math.max(
                220,
                (width - margemLateral * 2 - vaoColuna * (colunas - 1)) / colunas
            )

            Grid {
                x: previaOffscreen.margemLateral
                y: controlador.ehMusica ? barraTopo.height + 24 : barraTopo.height + 10
                columns: previaOffscreen.colunas
                columnSpacing: previaOffscreen.vaoColuna
                rowSpacing: previaOffscreen.vaoLinha

                Repeater {
                    model: [
                        { "cor1": "#364060", "cor2": "#181d2c", "dur": "22:37", "titulo": "Arquitetura de interface nativa no Linux", "canal": "Brisa Studio · 42 mil · há 2 h" },
                        { "cor1": "#6a4c3b", "cor2": "#251c17", "dur": "18:14", "titulo": "Fotografia editorial com luz natural", "canal": "Luz & Quadro · 19 mil · há 4 h" },
                        { "cor1": "#2a4f5e", "cor2": "#112028", "dur": "40:18", "titulo": "Engenharia de som e acústica de estúdio", "canal": "Sinal Limpo · 84 mil · há 6 h" },
                        { "cor1": "#543b5c", "cor2": "#1e1624", "dur": "11:39", "titulo": "Como o YouTube fica limpo sem distrações", "canal": "Oficina Visual · 12 mil · há 8 h" },
                        { "cor1": "#2d5242", "cor2": "#12211a", "dur": "25:00", "titulo": "Tipografia, grade fluida e ritmo visual", "canal": "Forma Clara · 31 mil · há 10 h" },
                        { "cor1": "#61423e", "cor2": "#241817", "dur": "15:42", "titulo": "Linux no desktop: Wayland, Qt e GPU", "canal": "Código Aberto · 65 mil · há 12 h" },
                        { "cor1": "#3d4c66", "cor2": "#171d29", "dur": "51:52", "titulo": "Sistemas minimalistas que duram anos", "canal": "Arquivo Digital · 110 mil · há 1 d" },
                        { "cor1": "#4c5439", "cor2": "#1b1f14", "dur": "08:03", "titulo": "Modo cinema sem poluição na tela", "canal": "Tela Cheia · 9,4 mil · há 1 d" }
                    ]

                    delegate: Item {
                        required property var modelData
                        width: previaOffscreen.larguraCartao
                        height: Math.round(width * 9 / 16) + 64

                        Rectangle {
                            id: capaPrevia
                            width: parent.width
                            height: Math.round(parent.width * 9 / 16)
                            radius: 14
                            gradient: Gradient {
                                GradientStop { position: 0.0; color: modelData.cor1 }
                                GradientStop { position: 1.0; color: modelData.cor2 }
                            }

                            Rectangle {
                                anchors.right: parent.right
                                anchors.bottom: parent.bottom
                                anchors.margins: 10
                                width: textoDuracao.implicitWidth + 12
                                height: 20
                                radius: 6
                                color: Qt.rgba(0, 0, 0, 0.72)

                                Text {
                                    id: textoDuracao
                                    anchors.centerIn: parent
                                    text: modelData.dur
                                    color: "#f5f5f7"
                                    font.pixelSize: 11
                                    font.weight: Font.DemiBold
                                }
                            }
                        }

                        Row {
                            anchors.top: capaPrevia.bottom
                            anchors.topMargin: 10
                            anchors.left: parent.left
                            anchors.right: parent.right
                            spacing: 10

                            Rectangle {
                                width: 32
                                height: 32
                                radius: 16
                                color: modelData.cor1
                            }

                            Column {
                                width: parent.width - 42
                                spacing: 3

                                Text {
                                    width: parent.width
                                    text: modelData.titulo
                                    color: controlador.janelaEscura ? "#f5f5f7" : "#1d1d1f"
                                    font.pixelSize: 14
                                    font.weight: Font.DemiBold
                                    elide: Text.ElideRight
                                }

                                Text {
                                    width: parent.width
                                    text: modelData.canal
                                    color: controlador.janelaEscura
                                           ? Qt.rgba(235 / 255, 235 / 255, 245 / 255, 0.52)
                                           : Qt.rgba(60 / 255, 60 / 255, 67 / 255, 0.56)
                                    font.pixelSize: 12
                                    elide: Text.ElideRight
                                }
                            }
                        }
                    }
                }
            }

            // Gradiente superior equivalente ao body::before do web/estilo.css
            Rectangle {
                visible: !controlador.ehMusica && !controlador.modoCinema
                anchors.top: parent.top
                anchors.left: parent.left
                anchors.right: parent.right
                height: barraTopo.height + 18
                gradient: Gradient {
                    GradientStop {
                        position: 0.0
                        color: controlador.janelaEscura
                               ? Qt.rgba(10 / 255, 10 / 255, 13 / 255, 0.92)
                               : Qt.rgba(245 / 255, 245 / 255, 247 / 255, 0.92)
                    }
                    GradientStop {
                        position: 0.6
                        color: controlador.janelaEscura
                               ? Qt.rgba(10 / 255, 10 / 255, 13 / 255, 0.72)
                               : Qt.rgba(245 / 255, 245 / 255, 247 / 255, 0.72)
                    }
                    GradientStop {
                        position: 1.0
                        color: "transparent"
                    }
                }
            }
        }
    }

    // ---------- Barra flutuante Liquid Glass ----------
    BarraTopo {
        id: barraTopo
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        z: 10
        fonteConteudo: conteudoWeb
        janela: janela
        menuContaAberto: menuConta.opened

        onVoltarClicado: janela.voltarNaAbaAtiva()
        onAvancarClicado: janela.avancarNaAbaAtiva()
        onAlternarMaximizar: janela.alternarMaximizar()
        onDevolverFocoPagina: janela.focarAbaAtiva()
        onAlternarMenuConta: {
            if (menuConta.opened) {
                menuConta.close()
            } else {
                menuConta.open()
            }
        }
    }

    // ---------- Faixa superior invisível no modo cinema (Alca: arrastar janela + acordar controles) ----------
    Item {
        id: alcaCinema
        visible: controlador.modoCinema
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        height: 38
        z: 12

        HoverHandler {
            onHoveredChanged: if (hovered) controlador.aoMovimentoTopoCinema()
            onPointChanged: controlador.aoMovimentoTopoCinema()
        }

        TapHandler {
            onDoubleTapped: janela.alternarMaximizar()
        }

        DragHandler {
            target: null
            onActiveChanged: if (active) janela.startSystemMove()
        }
    }

    // Botões flutuantes discretos no modo cinema (apenas em DEs empilháveis; somem com controlesCinemaVisiveis)
    Item {
        id: botoesJanelaCinema
        visible: controlador.modoCinema && controlador.mostrarBotoesJanela && opacity > 0.01
        opacity: controlador.controlesCinemaVisiveis ? 1.0 : 0.0
        anchors.top: parent.top
        anchors.topMargin: 8
        anchors.right: parent.right
        anchors.rightMargin: 14
        width: 96
        height: 36
        z: 13

        Behavior on opacity {
            NumberAnimation {
                duration: 300
                easing.type: Easing.OutCubic
            }
        }

        VidroFundo {
            anchors.fill: parent
            fonteConteudo: conteudoWeb
            raio: 18
            escuro: true
            ativo: botoesJanelaCinema.visible
        }

        Row {
            anchors.centerIn: parent
            spacing: 0

            Item {
                width: 30
                height: 30
                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: janela.showMinimized()
                }
                Image {
                    anchors.centerIn: parent
                    source: "image://icone/minimizar/f5f5f7"
                    sourceSize: Qt.size(26, 26)
                    width: 13
                    height: 13
                    fillMode: Image.PreserveAspectFit
                    smooth: true
                }
            }

            Item {
                width: 30
                height: 30
                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: janela.alternarMaximizar()
                }
                Image {
                    anchors.centerIn: parent
                    source: "image://icone/maximizar/f5f5f7"
                    sourceSize: Qt.size(24, 24)
                    width: 12
                    height: 12
                    fillMode: Image.PreserveAspectFit
                    smooth: true
                }
            }

            Item {
                width: 30
                height: 30
                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: janela.close()
                }
                Image {
                    anchors.centerIn: parent
                    source: "image://icone/fechar/f5f5f7"
                    sourceSize: Qt.size(26, 26)
                    width: 13
                    height: 13
                    fillMode: Image.PreserveAspectFit
                    smooth: true
                }
            }
        }
    }

    // ---------- Menu flutuante da Conta e Ajustes ----------
    MenuConta {
        id: menuConta
        parent: janela.contentItem
        fonteConteudo: conteudoWeb
        x: Math.max(14, janela.width - width - (controlador.mostrarBotoesJanela ? 120 : 14))
        y: barraTopo.height
        z: 15
    }

    // ---------- Bordas invisíveis de 6px para redimensionar janela CSD (Wayland e X11) ----------
    Item {
        id: bordasRedimensionar
        anchors.fill: parent
        visible: controlador.semBordaCSD && janela.visibility === Window.Windowed
        z: 20

        readonly property int espessura: 6
        readonly property int canto: 10

        MouseArea {
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.leftMargin: bordasRedimensionar.canto
            anchors.rightMargin: bordasRedimensionar.canto
            height: bordasRedimensionar.espessura
            cursorShape: Qt.SizeVerCursor
            onPressed: janela.startSystemResize(Qt.TopEdge)
        }

        MouseArea {
            anchors.bottom: parent.bottom
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.leftMargin: bordasRedimensionar.canto
            anchors.rightMargin: bordasRedimensionar.canto
            height: bordasRedimensionar.espessura
            cursorShape: Qt.SizeVerCursor
            onPressed: janela.startSystemResize(Qt.BottomEdge)
        }

        MouseArea {
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            anchors.topMargin: bordasRedimensionar.canto
            anchors.bottomMargin: bordasRedimensionar.canto
            width: bordasRedimensionar.espessura
            cursorShape: Qt.SizeHorCursor
            onPressed: janela.startSystemResize(Qt.LeftEdge)
        }

        MouseArea {
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            anchors.topMargin: bordasRedimensionar.canto
            anchors.bottomMargin: bordasRedimensionar.canto
            width: bordasRedimensionar.espessura
            cursorShape: Qt.SizeHorCursor
            onPressed: janela.startSystemResize(Qt.RightEdge)
        }

        MouseArea {
            anchors.top: parent.top
            anchors.left: parent.left
            width: bordasRedimensionar.canto
            height: bordasRedimensionar.canto
            cursorShape: Qt.SizeFDiagCursor
            onPressed: janela.startSystemResize(Qt.TopEdge | Qt.LeftEdge)
        }

        MouseArea {
            anchors.top: parent.top
            anchors.right: parent.right
            width: bordasRedimensionar.canto
            height: bordasRedimensionar.canto
            cursorShape: Qt.SizeBDiagCursor
            onPressed: janela.startSystemResize(Qt.TopEdge | Qt.RightEdge)
        }

        MouseArea {
            anchors.bottom: parent.bottom
            anchors.left: parent.left
            width: bordasRedimensionar.canto
            height: bordasRedimensionar.canto
            cursorShape: Qt.SizeBDiagCursor
            onPressed: janela.startSystemResize(Qt.BottomEdge | Qt.LeftEdge)
        }

        MouseArea {
            anchors.bottom: parent.bottom
            anchors.right: parent.right
            width: bordasRedimensionar.canto
            height: bordasRedimensionar.canto
            cursorShape: Qt.SizeFDiagCursor
            onPressed: janela.startSystemResize(Qt.BottomEdge | Qt.RightEdge)
        }
    }
}
