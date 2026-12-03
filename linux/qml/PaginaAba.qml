// Página de uma aba individual com WebEngineView persistente e ponte QWebChannel.
import QtQuick
import QtWebEngine
import QtWebChannel

Item {
    id: raiz

    property string abaCaminho: ""
    property bool ativa: false

    readonly property bool ehMusica: abaCaminho === "https://music.youtube.com/"
    readonly property bool carregando: web.loading
    readonly property string urlAtual: web.url.toString()
    readonly property bool podeVoltar: web.canGoBack
    readonly property bool podeAvancar: web.canGoForward
    readonly property string temaAtual: (ehMusica || !controlador.temaClaro) ? "escuro" : "claro"

    signal telaCheiaSolicitada(bool ligar)

    function voltar() {
        if (web.canGoBack) {
            web.goBack()
        }
    }

    function avancar() {
        if (web.canGoForward) {
            web.goForward()
        }
    }

    function recarregar() {
        web.reload()
    }

    function focar() {
        web.forceActiveFocus()
    }

    function snapshotEstado() {
        const u = web.url.toString()
        return {
            "caminho": abaCaminho,
            "carregando": web.loading,
            "url": u.length > 0 ? u : "-",
            "vista": ativa,
            "tema": temaAtual
        }
    }

    function capturarFoto(destinoPng) {
        web.grabToImage(function(resultado) {
            if (!resultado) {
                controlador.aoFotoDepurarPronta("")
                return
            }
            const ok = resultado.saveToFile(destinoPng)
            controlador.aoFotoDepurarPronta(ok ? destinoPng : "")
        })
    }

    WebChannel {
        id: canalAba
    }

    WebEngineView {
        id: web
        anchors.fill: parent
        profile: perfilWeb
        backgroundColor: raiz.ehMusica
                         ? "#000000"
                         : (controlador.temaClaro ? "#f5f5f7" : "#0a0a0d")
        zoomFactor: controlador.zoom
        webChannel: canalAba
        webChannelWorld: WebEngineScript.ApplicationWorld
        lifecycleState: WebEngineView.Active

        settings.playbackRequiresUserGesture: false
        settings.fullScreenSupportEnabled: true
        settings.javascriptCanOpenWindows: true
        settings.localStorageEnabled: true
        settings.showScrollBars: false

        Component.onCompleted: {
            if (raiz.abaCaminho.length > 0) {
                const ponte = controlador.ponteDaAba(raiz.abaCaminho)
                if (ponte) {
                    canalAba.registerObjects({ "brisaPonte": ponte })
                }
                web.url = controlador.urlInicialDaAba(raiz.abaCaminho)
            }
        }

        onNavigationRequested: function(request) {
            const decisao = controlador.tratarNavegacao(request.url.toString(), request.isMainFrame)
            if (decisao === "permitir") {
                request.accept()
            } else if (decisao.startsWith("redirecionar:")) {
                const destino = decisao.substring("redirecionar:".length)
                request.reject()
                Qt.callLater(function() {
                    web.url = destino
                })
            } else {
                request.reject()
            }
        }

        onNewWindowRequested: function(request) {
            // Nunca cria janela popup solta: links internos abrem na mesma aba, externos no navegador.
            controlador.tratarNovaJanela(request.requestedUrl.toString(), raiz.abaCaminho)
        }

        onFullScreenRequested: function(request) {
            request.accept()
            raiz.telaCheiaSolicitada(request.toggleOn)
        }

        onLoadingChanged: function(loadingInfo) {
            if (loadingInfo.status === WebEngineView.LoadSucceededStatus) {
                controlador.aoCarregamentoConcluido(raiz.abaCaminho, loadingInfo.url.toString(), true)
            } else if (loadingInfo.status === WebEngineView.LoadFailedStatus) {
                controlador.aoCarregamentoConcluido(raiz.abaCaminho, loadingInfo.url.toString(), false)
            }
        }

        onUrlChanged: {
            controlador.aoUrlMudou(raiz.abaCaminho, web.url.toString(), web.canGoBack, web.canGoForward)
        }

        onCanGoBackChanged: {
            controlador.aoUrlMudou(raiz.abaCaminho, web.url.toString(), web.canGoBack, web.canGoForward)
        }

        onCanGoForwardChanged: {
            controlador.aoUrlMudou(raiz.abaCaminho, web.url.toString(), web.canGoBack, web.canGoForward)
        }

        onRenderProcessTerminated: function(terminationStatus, exitCode) {
            if (terminationStatus !== WebEngineView.NormalTerminationStatus) {
                controlador.aoProcessoTerminado(raiz.abaCaminho)
            }
        }
    }

    Connections {
        target: controlador

        function onCarregarUrlNaAba(abaCaminho, url) {
            if (abaCaminho === raiz.abaCaminho) {
                web.url = url
            }
        }

        function onRecarregarAba(abaCaminho) {
            if (abaCaminho === raiz.abaCaminho) {
                web.reload()
            }
        }

        function onExecutarJsNaAba(abaCaminho, js) {
            if (abaCaminho === raiz.abaCaminho) {
                web.runJavaScript(js)
            }
        }

        function onExecutarJsEmTodas(js, incluirMusica) {
            if (incluirMusica || !raiz.ehMusica) {
                web.runJavaScript(js)
            }
        }

        function onPedirVoltarNaAba(abaCaminho) {
            if (abaCaminho === raiz.abaCaminho && web.canGoBack) {
                web.goBack()
            }
        }

        function onPedirAvancarNaAba(abaCaminho) {
            if (abaCaminho === raiz.abaCaminho && web.canGoForward) {
                web.goForward()
            }
        }

        function onPedirEntrarCinemaNaAba(abaCaminho) {
            if (abaCaminho === raiz.abaCaminho) {
                web.runJavaScript("window.telaCinema ? window.telaCinema(true) : false", function(r) {
                    controlador.aoRespostaCinema(raiz.abaCaminho, !!r)
                })
            }
        }

        function onPedirVoltarInicioAba(abaCaminho, reqId) {
            if (abaCaminho === raiz.abaCaminho) {
                const jsVoltar = "(function(){if(typeof window.__brisaNavegar==='function'){"
                    + "window.__brisaNavegar(" + JSON.stringify(raiz.abaCaminho) + "," + reqId + ");"
                    + "return true;}return false;})()"
                web.runJavaScript(jsVoltar, function(temSpa) {
                    if (!temSpa) {
                        const ponte = controlador.ponteDaAba(raiz.abaCaminho)
                        if (ponte) {
                            ponte.navegarPronto(reqId, false)
                        }
                    }
                })
            }
        }

        function onPedirExtrairAvatar(abaCaminho) {
            if (abaCaminho === raiz.abaCaminho) {
                const jsAvatar = "(function(){var r=document.querySelector('ytd-topbar-menu-button-renderer');"
                    + "var t=r&&r.data&&r.data.avatar&&r.data.avatar.thumbnails;"
                    + "if(t&&t.length)return t[t.length-1].url;"
                    + "var i=document.querySelector('#avatar-btn img');if(i&&i.src)return i.src;"
                    + "return document.querySelector('ytd-masthead a[href*=\"ServiceLogin\"], #buttons a[href*=\"ServiceLogin\"]')?'SAIU':'';})()"
                web.runJavaScript(jsAvatar, function(r) {
                    controlador.aoAvatarExtraido(r !== undefined && r !== null ? String(r) : "")
                })
            }
        }

        function onPedirExecutarJsDepurar(js) {
            if (raiz.ativa) {
                web.runJavaScript(js, function(r) {
                    if (r === undefined || r === null) {
                        controlador.aoResultadoJsDepurar("nil")
                    } else if (typeof r === "object") {
                        try {
                            controlador.aoResultadoJsDepurar(JSON.stringify(r))
                        } catch (e) {
                            controlador.aoResultadoJsDepurar(String(r))
                        }
                    } else {
                        controlador.aoResultadoJsDepurar(String(r))
                    }
                })
            }
        }

        function onPedirFotoDepurar(destinoPng) {
            if (raiz.ativa) {
                raiz.capturarFoto(destinoPng)
            }
        }
    }
}
