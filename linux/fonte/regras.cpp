#include "regras.hpp"

#include <QRegularExpression>
#include <QUrlQuery>

#include <algorithm>
#include <cmath>

namespace brisa::regras {

const QList<Secao> &secoes() {
    static const QList<Secao> kSecoes = {
        {QStringLiteral("Inscrições"), QStringLiteral("aba-inscricoes"), QString::fromLatin1(kAbaInicial), true},
        {QStringLiteral("Assistir mais tarde"), QStringLiteral("aba-tarde"), QStringLiteral("/playlist?list=WL"), false},
        {QStringLiteral("Indicações"), QStringLiteral("aba-indicacoes"), QStringLiteral("/"), false},
        {QStringLiteral("Histórico"), QStringLiteral("aba-historico"), QStringLiteral("/feed/history"), false},
        {QStringLiteral("Playlists"), QStringLiteral("aba-playlists"), QStringLiteral("/feed/playlists"), false},
        {QStringLiteral("Canais"), QStringLiteral("aba-canais"), QStringLiteral("/feed/channels"), false},
        {QStringLiteral("Música"), QStringLiteral("aba-musica"), QString::fromLatin1(kAbaMusica), false},
    };
    return kSecoes;
}

bool ehAbaValida(const QString &caminho) {
    for (const Secao &s : secoes()) {
        if (s.caminho == caminho)
            return true;
    }
    return false;
}

QUrl enderecoDaAba(const QString &caminho) {
    if (caminho.startsWith(QStringLiteral("https://")))
        return QUrl(caminho);
    return QUrl(QString::fromLatin1(kSite) + caminho);
}

bool hostDeDentro(const QString &host) {
    const QString h = host.toLower();
    if (h.isEmpty())
        return false;

    static const QStringList kHostsDentro = {
        QStringLiteral("youtube.com"),
        QStringLiteral("google.com"),
        QStringLiteral("google.com.br"),
        QStringLiteral("gstatic.com"),
        QStringLiteral("googleusercontent.com"),
        QStringLiteral("youtube-nocookie.com"),
        QStringLiteral("ytimg.com"),
        QStringLiteral("googlevideo.com"),
        QStringLiteral("gg.google.com"),
    };

    for (const QString &dominio : kHostsDentro) {
        if (h == dominio || h.endsWith(QLatin1Char('.') + dominio))
            return true;
    }
    return false;
}

bool hostEhYouTube(const QString &host) {
    const QString h = host.toLower();
    return h == QStringLiteral("youtube.com") || h.endsWith(QStringLiteral(".youtube.com"));
}

bool esquemaExternoPermitido(const QUrl &url) {
    if (!url.isValid())
        return false;
    const QString esquema = url.scheme().toLower();
    if (esquema == QStringLiteral("http") || esquema == QStringLiteral("https"))
        return !url.host().isEmpty();
    return esquema == QStringLiteral("mailto");
}

bool idShortsValido(const QString &id) {
    if (id.isEmpty())
        return false;
    for (const QChar c : id) {
        const char16_t u = c.unicode();
        const bool asciiLetra = (u >= u'A' && u <= u'Z') || (u >= u'a' && u <= u'z');
        const bool asciiDigito = (u >= u'0' && u <= u'9');
        const bool permitido = asciiLetra || asciiDigito || u == u'-' || u == u'_';
        if (!permitido)
            return false;
    }
    return true;
}

QString extrairDestinoShorts(const QString &caminhoUrl) {
    const QString prefixo = QStringLiteral("/shorts/");
    if (!caminhoUrl.startsWith(prefixo))
        return QString::fromLatin1(kSite) + QString::fromLatin1(kAbaInicial);

    const QString resto = caminhoUrl.mid(prefixo.size());
    const qsizetype barra = resto.indexOf(QLatin1Char('/'));
    const QString id = (barra >= 0) ? resto.left(barra) : resto;

    if (idShortsValido(id))
        return QString::fromLatin1(kSite) + QStringLiteral("/watch?v=") + id;
    return QString::fromLatin1(kSite) + QString::fromLatin1(kAbaInicial);
}

DecisaoNavegacao decidirNavegacao(const QUrl &url, bool mainFrame) {
    if (!mainFrame)
        return {AcaoNavegacao::Permitir, {}};
    if (!url.isValid() || url.isEmpty())
        return {AcaoNavegacao::Permitir, {}};

    const QString esquema = url.scheme().toLower();
    if (esquema == QStringLiteral("about")
        || esquema == QStringLiteral("blob")
        || esquema == QStringLiteral("data")) {
        return {AcaoNavegacao::Permitir, {}};
    }

    const QString host = url.host();
    if (hostDeDentro(host) && url.path() == QStringLiteral("/redirect")) {
        const QUrlQuery query(url);
        const QString q = query.queryItemValue(QStringLiteral("q"), QUrl::FullyDecoded);
        if (!q.isEmpty()) {
            const QUrl fora(q);
            if (fora.isValid())
                return {AcaoNavegacao::AbrirFora, fora};
        }
    }

    if (hostDeDentro(host) && url.path().startsWith(QStringLiteral("/shorts/"))) {
        return {AcaoNavegacao::Redirecionar, QUrl(extrairDestinoShorts(url.path()))};
    }

    if (!hostDeDentro(host) && (esquema == QStringLiteral("http") || esquema == QStringLiteral("https"))) {
        return {AcaoNavegacao::AbrirFora, url};
    }

    return {AcaoNavegacao::Permitir, {}};
}

QUrl urlDeBusca(const QString &termoBruto, const QString &abaAtual) {
    const QString limpo = termoBruto.trimmed();
    if (limpo.isEmpty())
        return {};
    const QString codificado = QString::fromUtf8(QUrl::toPercentEncoding(limpo));
    if (abaAtual == QString::fromLatin1(kAbaMusica))
        return QUrl(QString::fromLatin1(kAbaMusica) + QStringLiteral("search?q=") + codificado);
    return QUrl(QString::fromLatin1(kSite) + QStringLiteral("/results?search_query=") + codificado);
}

QString montarUrlEntrarGoogle() {
    const QByteArray destino = QByteArrayLiteral(
        "https://www.youtube.com/signin?action_handle_signin=true&next=%2Ffeed%2Fsubscriptions");
    return QStringLiteral("https://accounts.google.com/ServiceLogin?service=youtube&continue=")
        + QString::fromUtf8(QUrl::toPercentEncoding(QString::fromLatin1(destino)));
}

double limitarZoom(double zoom) {
    if (!std::isfinite(zoom))
        return 1.0;
    const double limitado = std::clamp(zoom, 0.5, 2.0);
    return std::round(limitado * 10.0) / 10.0;
}

double zoomInicial(double zoomSalvo) {
    if (!std::isfinite(zoomSalvo) || zoomSalvo <= 0.0)
        return 1.0;
    return limitarZoom(zoomSalvo);
}

int calcularColunasGrade(double larguraPx, double zoom) {
    if (!std::isfinite(larguraPx) || larguraPx <= 0.0)
        return 1;
    const double z = std::max(0.3, std::isfinite(zoom) ? zoom : 1.0);
    const double largura = larguraPx / z;
    const int colunas = static_cast<int>(std::floor((largura - 112.0 + 40.0) / (380.0 + 40.0)));
    return std::clamp(colunas, 1, 6);
}

int calcularTopoCssPx(double alturaBarraPx, double zoom) {
    if (!std::isfinite(alturaBarraPx) || alturaBarraPx <= 0.0)
        return 0;
    const double z = std::max(0.3, std::isfinite(zoom) ? zoom : 1.0);
    return static_cast<int>(std::lround(alturaBarraPx / z));
}

QString codigoHlYouTube(const QString &idiomaSalvo, const QString &regiaoSistema) {
    if (idiomaSalvo == QStringLiteral("pt"))
        return QStringLiteral("pt");
    if (idiomaSalvo == QStringLiteral("en")) {
        return regiaoSistema.compare(QStringLiteral("GB"), Qt::CaseInsensitive) == 0
            ? QStringLiteral("en-GB")
            : QStringLiteral("en");
    }
    if (idiomaSalvo == QStringLiteral("es")) {
        return regiaoSistema.compare(QStringLiteral("ES"), Qt::CaseInsensitive) == 0
            ? QStringLiteral("es")
            : QStringLiteral("es-419");
    }
    return {};
}

QString atualizarValorCookiePref(const QString &valorAtual, const QString &codigoHl) {
    const QStringList partesBrutas = valorAtual.split(QLatin1Char('&'), Qt::SkipEmptyParts);
    QStringList partes;
    partes.reserve(partesBrutas.size() + 1);
    for (const QString &parte : partesBrutas) {
        if (!parte.startsWith(QStringLiteral("hl=")))
            partes.append(parte);
    }
    if (!codigoHl.isEmpty())
        partes.append(QStringLiteral("hl=") + codigoHl);
    return partes.join(QLatin1Char('&'));
}

QStringList normalizarAbasOcultas(const QStringList &ocultas) {
    QStringList resultado;
    for (const QString &caminho : ocultas) {
        if (caminho == QString::fromLatin1(kAbaInicial))
            continue;
        if (!ehAbaValida(caminho))
            continue;
        if (!resultado.contains(caminho))
            resultado.append(caminho);
    }
    return resultado;
}

QList<Secao> abasVisiveis(const QStringList &ocultas) {
    const QStringList norm = normalizarAbasOcultas(ocultas);
    QList<Secao> visiveis;
    for (const Secao &s : secoes()) {
        if (s.fixa || !norm.contains(s.caminho))
            visiveis.append(s);
    }
    return visiveis;
}

QList<Secao> secoesPrincipaisVisiveis(const QStringList &ocultas) {
    const QStringList norm = normalizarAbasOcultas(ocultas);
    const auto &todas = secoes();
    const qsizetype limite = std::min<qsizetype>(4, todas.size());
    QList<Secao> resultado;
    resultado.reserve(limite);
    for (qsizetype i = 0; i < limite; ++i) {
        const Secao &s = todas[i];
        if (s.fixa || !norm.contains(s.caminho))
            resultado.append(s);
    }
    return resultado;
}

QStringList alternarAbaOculta(const QStringList &ocultas, const QString &caminho) {
    QStringList norm = normalizarAbasOcultas(ocultas);
    if (caminho == QString::fromLatin1(kAbaInicial) || !ehAbaValida(caminho))
        return norm;

    const qsizetype idx = norm.indexOf(caminho);
    if (idx >= 0)
        norm.removeAt(idx);
    else
        norm.append(caminho);
    return norm;
}

QStringList abasParaPreCarregar(const QString &modo, const QStringList &ocultas) {
    if (modo == QStringLiteral("todas")) {
        const QList<Secao> vis = abasVisiveis(ocultas);
        QStringList caminhosVisiveis;
        caminhosVisiveis.reserve(vis.size());
        for (const Secao &s : vis)
            caminhosVisiveis.append(s.caminho);
        return caminhosVisiveis;
    }
    if (modo == QStringLiteral("desligado"))
        return {QString::fromLatin1(kAbaInicial)};

    // "principais" (e fallback): subconjunto visível das 4 primeiras seções.
    const QList<Secao> principais = secoesPrincipaisVisiveis(ocultas);
    QStringList resultado;
    resultado.reserve(principais.size());
    for (const Secao &s : principais)
        resultado.append(s.caminho);
    return resultado;
}

QString caminhoRelativoDaUrl(const QUrl &url) {
    if (!url.isValid() || url.isEmpty())
        return {};
    QString caminho = url.path();
    if (url.hasQuery())
        caminho += QLatin1Char('?') + url.query(QUrl::FullyEncoded);
    return caminho;
}

QString limparUserAgent(const QString &uaOriginal) {
    static const QRegularExpression kReQtWebEngine(QStringLiteral(R"(QtWebEngine/\S+\s*)"));
    QString limpo = uaOriginal;
    limpo.remove(kReQtWebEngine);
    return limpo.simplified();
}

QString scriptChromeApp() {
    // O renderer do Chrome expõe window.chrome.app em toda página, mas o QtWebEngine
    // deixa window.chrome como {}. Sem window.chrome.app, o accounts.google.com recusa
    // o login com /v3/signin/rejected (rrk=46: "Esse navegador ou app pode não ser seguro").
    // Define exatamente o objeto padrão do Chrome para páginas que não são apps instalados,
    // preservando qualquer window.chrome.app já existente.
    return QStringLiteral(R"JS((() => {
  const chrome = window.chrome || (window.chrome = {});
  if (chrome.app)
    return;
  chrome.app = {
    isInstalled: false,
    InstallState: {
      DISABLED: 'disabled',
      INSTALLED: 'installed',
      NOT_INSTALLED: 'not_installed'
    },
    RunningState: {
      CANNOT_RUN: 'cannot_run',
      READY_TO_RUN: 'ready_to_run',
      RUNNING: 'running'
    },
    getDetails() { return null; },
    getIsInstalled() { return false; },
    installState(callback) { if (callback) callback('not_installed'); },
    runningState() { return 'cannot_run'; }
  };
})();
)JS");
}

bool ehAmbienteTiling(const QString &xdgCurrentDesktop,
                      const QString &hyprlandSig,
                      const QString &swaySock,
                      const QString &i3Sock) {
    if (!hyprlandSig.isEmpty() || !swaySock.isEmpty() || !i3Sock.isEmpty())
        return true;

    static const QStringList kWmsTiling = {
        QStringLiteral("hyprland"),
        QStringLiteral("sway"),
        QStringLiteral("i3"),
        QStringLiteral("river"),
        QStringLiteral("bspwm"),
        QStringLiteral("dwm"),
        QStringLiteral("awesome"),
        QStringLiteral("xmonad"),
        QStringLiteral("qtile"),
        QStringLiteral("niri"),
    };

    const QStringList tokens = xdgCurrentDesktop.toLower().split(QLatin1Char(':'), Qt::SkipEmptyParts);
    for (const QString &token : tokens) {
        if (kWmsTiling.contains(token.trimmed()))
            return true;
    }
    return false;
}

} // namespace brisa::regras
