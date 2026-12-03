#include "perfil.hpp"
#include "regras.hpp"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QLocale>
#include <QMetaObject>
#include <QNetworkCookie>
#include <QTimer>
#include <QUrl>
#include <QVariant>
#include <QWebChannel>
#include <QWebEngineCookieStore>
#include <QWebEngineScript>
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
#include <QWebEngineClientHints>
#endif

namespace brisa {

namespace {

bool dominioEhYouTubeCookie(const QString &dominioBruto) {
    QString d = dominioBruto.trimmed().toLower();
    while (d.startsWith(QLatin1Char('.')))
        d.remove(0, 1);
    return regras::hostEhYouTube(d);
}

QWebEngineScript criarScript(const QString &nome, const QString &codigo) {
    QWebEngineScript s;
    s.setName(nome);
    s.setSourceCode(codigo);
    s.setInjectionPoint(QWebEngineScript::DocumentCreation);
    s.setRunsOnSubFrames(false);
    s.setWorldId(QWebEngineScript::MainWorld);
    return s;
}

} // namespace

PerfilWeb::PerfilWeb(const QString &caminhoDados, const QString &caminhoCache, QObject *parent)
    : QObject(parent) {
    // Garante vínculo direto com libQt6WebChannel antes do carregamento do QML,
    // mantendo :/qtwebchannel/qwebchannel.js registrado mesmo com --as-needed.
    (void)QWebChannel::staticMetaObject;

    QDir().mkpath(caminhoDados);
    QDir().mkpath(caminhoCache);

    m_perfil = new QQuickWebEngineProfile(QStringLiteral("brisa"), this);
    m_perfil->setOffTheRecord(false);
    m_perfil->setPersistentStoragePath(caminhoDados);
    m_perfil->setCachePath(caminhoCache);
    m_perfil->setHttpCacheType(QQuickWebEngineProfile::DiskHttpCache);
    m_perfil->setPersistentCookiesPolicy(QQuickWebEngineProfile::ForcePersistentCookies);

    // Remove o token QtWebEngine/... do User-Agent (e dos Client Hints no Qt 6.8+)
    // para que o login do Google reconheça o Chromium subjacente normalmente.
    const QString uaEnv = qEnvironmentVariable("BRISA_USER_AGENT").trimmed();
    if (!uaEnv.isEmpty()) {
        m_perfil->setHttpUserAgent(uaEnv);
    } else {
        m_perfil->setHttpUserAgent(regras::limparUserAgent(m_perfil->httpUserAgent()));
    }

#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
    if (QWebEngineClientHints *hints = m_perfil->clientHints()) {
        const QVariantMap original = hints->fullVersionList();
        QVariantMap filtrada;
        bool mudou = false;
        for (auto it = original.cbegin(); it != original.cend(); ++it) {
            if (it.key().contains(QStringLiteral("QtWebEngine"), Qt::CaseInsensitive)) {
                mudou = true;
                continue;
            }
            filtrada.insert(it.key(), it.value());
        }
        if (mudou)
            hints->setFullVersionList(filtrada);
    }
#endif

    // Timer de carência (150 ms) para a carga assíncrona inicial de cookies do disco:
    // evita gravar PREF vazio antes de receber o PREF já salvo (tz, f6, etc.).
    m_timerCookiesIniciais.setSingleShot(true);
    m_timerCookiesIniciais.setInterval(150);
    connect(&m_timerCookiesIniciais, &QTimer::timeout, this, [this]() {
        if (m_cookiesIniciaisProntos)
            return;
        m_cookiesIniciaisProntos = true;
        if (m_sincronizacaoInicialPendente) {
            m_sincronizacaoInicialPendente = false;
            const bool gravou = aplicarCookiePrefSeNecessario(m_valorPrefAtual, m_idiomaCookieAlvo);
            if (!gravou)
                concluirCallbackCookie();
        }
    });

    // Fallback de segurança (250 ms) caso Chromium não ecoe cookieAdded após setCookie.
    m_timerCommitCookie.setSingleShot(true);
    m_timerCommitCookie.setInterval(250);
    connect(&m_timerCommitCookie, &QTimer::timeout, this, [this]() {
        m_aguardandoCommitCookie = false;
        m_valorPrefEsperado.clear();
        concluirCallbackCookie();
    });

    if (QWebEngineCookieStore *loja = m_perfil->cookieStore()) {
        connect(loja, &QWebEngineCookieStore::cookieAdded, this, [this](const QNetworkCookie &cookie) {
            if (cookie.name() != QByteArrayLiteral("PREF"))
                return;
            if (!dominioEhYouTubeCookie(cookie.domain()))
                return;

            const QString valor = QString::fromUtf8(cookie.value());

            if (!m_cookiesIniciaisProntos) {
                m_valorPrefAtual = valor;
                m_cookiesIniciaisProntos = true;
                m_timerCookiesIniciais.stop();
                if (m_sincronizacaoInicialPendente) {
                    m_sincronizacaoInicialPendente = false;
                    const bool gravou = aplicarCookiePrefSeNecessario(valor, m_idiomaCookieAlvo);
                    if (!gravou)
                        concluirCallbackCookie();
                    return;
                }
            }

            if (m_aguardandoCommitCookie) {
                if (valor == m_valorPrefEsperado) {
                    m_valorPrefAtual = valor;
                    m_aguardandoCommitCookie = false;
                    m_valorPrefEsperado.clear();
                    m_timerCommitCookie.stop();
                    concluirCallbackCookie();
                }
                return;
            }

            m_valorPrefAtual = valor;
            aplicarCookiePrefSeNecessario(valor, m_idiomaCookieAlvo);
        });
        connect(loja, &QWebEngineCookieStore::cookieRemoved, this, [this](const QNetworkCookie &cookie) {
            if (cookie.name() == QByteArrayLiteral("PREF") && dominioEhYouTubeCookie(cookie.domain()))
                m_valorPrefAtual.clear();
        });
        m_timerCookiesIniciais.start();
        loja->loadAllCookies();
    } else {
        m_cookiesIniciaisProntos = true;
    }
}

QString PerfilWeb::lerRecursoTexto(const QString &caminhoQrc) {
    QFile arquivo(caminhoQrc);
    if (!arquivo.open(QIODevice::ReadOnly))
        return {};
    return QString::fromUtf8(arquivo.readAll());
}

QString PerfilWeb::montarScriptPonte() {
    // Emula window.webkit.messageHandlers.tela.postMessage sobre QWebChannel
    // (preservando web/tela.js 100% intacto) e entrega o retorno assíncrono de
    // window.telaNavegar() de volta ao C++.
    return QStringLiteral(
        "(() => {\n"
        "  if (window.__brisaPonteInstalada) return;\n"
        "  window.__brisaPonteInstalada = true;\n"
        "  const filaMsg = [];\n"
        "  const filaNav = [];\n"
        "  let canal = null;\n"
        "  let ligando = false;\n"
        "  const descarregar = () => {\n"
        "    if (!canal) return;\n"
        "    while (filaMsg.length) canal.enviar(filaMsg.shift());\n"
        "    while (filaNav.length) {\n"
        "      const item = filaNav.shift();\n"
        "      canal.navegarPronto(item[0], item[1]);\n"
        "    }\n"
        "  };\n"
        "  const iniciar = () => {\n"
        "    if (canal || ligando) return;\n"
        "    if (typeof QWebChannel === 'undefined' || !window.qt || !window.qt.webChannelTransport) return;\n"
        "    ligando = true;\n"
        "    try {\n"
        "      new QWebChannel(window.qt.webChannelTransport, (ch) => {\n"
        "        canal = ch && ch.objects ? ch.objects.brisaPonte : null;\n"
        "        ligando = false;\n"
        "        descarregar();\n"
        "      });\n"
        "    } catch (e) {\n"
        "      ligando = false;\n"
        "    }\n"
        "  };\n"
        "  if (!window.webkit || !window.webkit.messageHandlers || !window.webkit.messageHandlers.tela) {\n"
        "    window.webkit = window.webkit || {};\n"
        "    window.webkit.messageHandlers = window.webkit.messageHandlers || {};\n"
        "    window.webkit.messageHandlers.tela = {\n"
        "      postMessage(msg) {\n"
        "        iniciar();\n"
        "        if (canal) canal.enviar(msg); else filaMsg.push(msg);\n"
        "      }\n"
        "    };\n"
        "  }\n"
        "  window.__brisaNavegar = (caminho, reqId) => {\n"
        "    const responder = (ok) => {\n"
        "      iniciar();\n"
        "      if (canal) canal.navegarPronto(reqId, !!ok); else filaNav.push([reqId, !!ok]);\n"
        "    };\n"
        "    try {\n"
        "      if (typeof window.telaNavegar !== 'function') { responder(false); return; }\n"
        "      Promise.resolve(window.telaNavegar(caminho)).then((ok) => responder(!!ok), () => responder(false));\n"
        "    } catch (e) {\n"
        "      responder(false);\n"
        "    }\n"
        "  };\n"
        "  iniciar();\n"
        "  document.addEventListener('DOMContentLoaded', iniciar, { once: true });\n"
        "})();\n"
    );
}

QString PerfilWeb::montarScriptTela(bool temaClaro, bool semRecomendacoes, textos::Idioma idioma) {
    // web/estilo.css e web/tela.js são embutidos 100% intactos; apenas acrescentamos
    // em memória o fallback de fonte limpa de Linux para não alterar web/estilo.css.
    // No Chromium/Blink, DocumentCreation pode rodar antes de <html> existir
    // (document.documentElement === null), então aguardamos o primeiro nó raiz via
    // MutationObserver antes de executar web/tela.js sem nenhum flash visual.
    QString css = lerRecursoTexto(QStringLiteral(":/brisa/web/estilo.css"));
    css += QStringLiteral(
        "\n:root{--tela-fonte:system-ui,\"Inter\",\"Noto Sans\",sans-serif;"
        "--tela-fonte-titulo:system-ui,\"Inter\",\"Noto Sans\",sans-serif}\n"
    );

    const QString telaJs = lerRecursoTexto(QStringLiteral(":/brisa/web/tela.js"));
    const QString claroStr = temaClaro ? QStringLiteral("true") : QStringLiteral("false");
    const QString semRecStr = semRecomendacoes ? QStringLiteral("true") : QStringLiteral("false");

    return QStringLiteral(
               "if (/(^|\\.)youtube\\.com$/.test(location.hostname) && location.hostname !== 'music.youtube.com') {\n"
               "  const __brisaRodar = () => {\n"
               "    if (window.__tela) return true;\n"
               "    if (!document.documentElement) return false;\n"
               "    const TELA_CLARO = %1;\n"
               "    const TELA_SEM_REC = %2;\n"
               "    const TELA_TEXTOS = %3;\n"
               "    const TELA_CSS = %4;\n"
               "%5\n"
               "    return true;\n"
               "  };\n"
               "  if (!__brisaRodar()) {\n"
               "    const __brisaObs = new MutationObserver(() => {\n"
               "      if (__brisaRodar()) __brisaObs.disconnect();\n"
               "    });\n"
               "    __brisaObs.observe(document, { childList: true });\n"
               "    document.addEventListener('DOMContentLoaded', () => {\n"
               "      if (__brisaRodar()) __brisaObs.disconnect();\n"
               "    }, { once: true });\n"
               "  }\n"
               "}\n")
        .arg(claroStr, semRecStr, textos::textosDaPaginaJson(idioma), textos::citarStringJs(css), telaJs);
}

QString PerfilWeb::montarScriptMusica() {
    return QStringLiteral(
        "if (location.hostname === 'music.youtube.com') {\n"
        "  const __brisaMusica = () => {\n"
        "    const alvo = document.head || document.documentElement;\n"
        "    if (!alvo) return false;\n"
        "    if (document.getElementById('brisa-musica-rolagem')) return true;\n"
        "    const s = document.createElement('style');\n"
        "    s.id = 'brisa-musica-rolagem';\n"
        "    s.textContent = 'html, body, * { scrollbar-width: none !important; } "
        "::-webkit-scrollbar { display: none !important; width: 0 !important; height: 0 !important; }';\n"
        "    alvo.appendChild(s);\n"
        "    return true;\n"
        "  };\n"
        "  if (!__brisaMusica()) {\n"
        "    const __obsM = new MutationObserver(() => { if (__brisaMusica()) __obsM.disconnect(); });\n"
        "    __obsM.observe(document, { childList: true });\n"
        "    document.addEventListener('DOMContentLoaded', () => { if (__brisaMusica()) __obsM.disconnect(); }, { once: true });\n"
        "  }\n"
        "}\n"
    );
}

QString PerfilWeb::regiaoSistemaAtual() {
    const QString nome = QLocale::system().name(); // ex.: "pt_BR", "en_GB", "es_ES"
    const qsizetype sep = nome.indexOf(QLatin1Char('_'));
    if (sep >= 0 && sep + 1 < nome.size())
        return nome.mid(sep + 1).toUpper();
    return {};
}

void PerfilWeb::atualizarScripts(bool temaClaro, bool semRecomendacoes, textos::Idioma idioma) {
    if (!m_perfil)
        return;

    QObject *colecao = m_perfil->property("userScripts").value<QObject *>();
    if (!colecao) {
        qWarning("Brisa: não foi possível acessar userScripts do perfil WebEngine.");
        return;
    }

    QList<QWebEngineScript> scripts;
    scripts.reserve(4);

    const QString qwcCodigo = lerRecursoTexto(QStringLiteral(":/qtwebchannel/qwebchannel.js"));
    if (!qwcCodigo.isEmpty()) {
        scripts.append(criarScript(QStringLiteral("brisa-qwebchannel"), qwcCodigo));
    } else {
        QWebEngineScript qwc;
        qwc.setName(QStringLiteral("brisa-qwebchannel"));
        qwc.setSourceUrl(QUrl(QStringLiteral("qrc:/qtwebchannel/qwebchannel.js")));
        qwc.setInjectionPoint(QWebEngineScript::DocumentCreation);
        qwc.setRunsOnSubFrames(false);
        qwc.setWorldId(QWebEngineScript::MainWorld);
        scripts.append(qwc);
    }

    scripts.append(criarScript(QStringLiteral("brisa-ponte"), montarScriptPonte()));
    scripts.append(criarScript(QStringLiteral("brisa-tela"), montarScriptTela(temaClaro, semRecomendacoes, idioma)));
    scripts.append(criarScript(QStringLiteral("brisa-musica"), montarScriptMusica()));

    if (!QMetaObject::invokeMethod(colecao, "clear"))
        qWarning("Brisa: falha ao limpar userScripts do perfil WebEngine.");
    for (const QWebEngineScript &script : scripts) {
        if (!QMetaObject::invokeMethod(colecao, "insert", Q_ARG(QWebEngineScript, script)))
            qWarning("Brisa: falha ao inserir userScript '%s'.", qPrintable(script.name()));
    }
}

void PerfilWeb::atualizarIdiomaHttp(const QString &idiomaSalvo) {
    if (!m_perfil)
        return;

    if (idiomaSalvo == QStringLiteral("pt"))
        m_perfil->setHttpAcceptLanguage(QStringLiteral("pt-BR,pt;q=0.9,en;q=0.5"));
    else if (idiomaSalvo == QStringLiteral("en"))
        m_perfil->setHttpAcceptLanguage(QStringLiteral("en-US,en;q=0.9"));
    else if (idiomaSalvo == QStringLiteral("es"))
        m_perfil->setHttpAcceptLanguage(QStringLiteral("es-419,es;q=0.9,en;q=0.5"));
    else
        m_perfil->setHttpAcceptLanguage(QString());
}

bool PerfilWeb::aplicarCookiePrefSeNecessario(const QString &valorExistente, const QString &idiomaSalvo) {
    if (!m_perfil)
        return false;
    QWebEngineCookieStore *loja = m_perfil->cookieStore();
    if (!loja)
        return false;

    const QString hl = regras::codigoHlYouTube(idiomaSalvo, regiaoSistemaAtual());
    const QString novoValor = regras::atualizarValorCookiePref(valorExistente, hl);
    if (novoValor == valorExistente)
        return false;

    QNetworkCookie cookie(QByteArrayLiteral("PREF"), novoValor.toUtf8());
    cookie.setDomain(QStringLiteral(".youtube.com"));
    cookie.setPath(QStringLiteral("/"));
    cookie.setSecure(true);
    cookie.setExpirationDate(QDateTime::currentDateTimeUtc().addYears(2));

    m_valorPrefAtual = novoValor;
    m_valorPrefEsperado = novoValor;
    m_aguardandoCommitCookie = true;
    m_timerCommitCookie.start();
    loja->setCookie(cookie, QUrl(QStringLiteral("https://www.youtube.com/")));
    return true;
}

void PerfilWeb::concluirCallbackCookie() {
    if (!m_callbackCookiePendente)
        return;
    auto cb = std::move(m_callbackCookiePendente);
    m_callbackCookiePendente = {};
    cb();
}

void PerfilWeb::sincronizarCookieIdioma(const QString &idiomaSalvo, std::function<void()> aoConcluir) {
    m_idiomaCookieAlvo = idiomaSalvo;
    if (aoConcluir)
        m_callbackCookiePendente = std::move(aoConcluir);

    // Durante o arranque, aguarda o loadAllCookies() entregar o PREF existente (ou 150 ms).
    if (!m_cookiesIniciaisProntos) {
        m_sincronizacaoInicialPendente = true;
        return;
    }

    const bool gravou = aplicarCookiePrefSeNecessario(m_valorPrefAtual, idiomaSalvo);
    if (!gravou && m_callbackCookiePendente) {
        QTimer::singleShot(0, this, [this]() { concluirCallbackCookie(); });
    }
}

} // namespace brisa
