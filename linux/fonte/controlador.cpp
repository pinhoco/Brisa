#include "controlador.hpp"
#include "perfil.hpp"

#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPointer>
#include <QSaveFile>
#include <QSet>

#include <algorithm>
#include <cmath>

namespace brisa {

namespace {

const QString kJsPausarVideos = QStringLiteral(
    "(function(){var p=document.getElementById('movie_player');"
    "if(p&&p.pauseVideo)p.pauseVideo();"
    "document.querySelectorAll('video').forEach(function(x){if(!x.paused)x.pause();});})()");

const QString kJsNotificacoes = QStringLiteral(
    "document.querySelector('ytd-notification-topbar-button-renderer button, #notification-button button')?.click()");

} // namespace

Controlador::Controlador(Ajustes &ajustes,
                         std::shared_ptr<CacheAvatar> cacheAvatar,
                         PerfilWeb *perfilWeb,
                         bool semWebEngine,
                         QObject *parent)
    : QObject(parent)
    , m_ajustes(ajustes)
    , m_cacheAvatar(std::move(cacheAvatar))
    , m_perfilWeb(perfilWeb)
    , m_abaAtual(QString::fromLatin1(regras::kAbaInicial))
    , m_abasOcultas(ajustes.abasOcultas())
    , m_abasInstanciadas({QString::fromLatin1(regras::kAbaInicial)})
    , m_temaClaro(ajustes.temaClaro())
    , m_semRecomendacoes(ajustes.semRecomendacoes())
    , m_zoom(ajustes.zoom())
    , m_modoPreCarregar(ajustes.modoPreCarregar())
    , m_idiomaSalvo(ajustes.idioma())
    , m_idiomaAtivo(textos::resolverIdioma(m_idiomaSalvo, textos::idiomasPreferidosDoSistema()))
    , m_semWebEngine(semWebEngine)
    , m_larguraSalva(ajustes.larguraJanela())
    , m_alturaSalva(ajustes.alturaJanela()) {
    const QString decoracaoSistema = qEnvironmentVariable("BRISA_DECORACAO_SISTEMA").trimmed();
    m_semBordaCSD = (decoracaoSistema != QStringLiteral("1"));

    const bool tiling = regras::ehAmbienteTiling(
        qEnvironmentVariable("XDG_CURRENT_DESKTOP"),
        qEnvironmentVariable("HYPRLAND_INSTANCE_SIGNATURE"),
        qEnvironmentVariable("SWAYSOCK"),
        qEnvironmentVariable("I3SOCK"));
    const QString botoesEnv = qEnvironmentVariable("BRISA_BOTOES_JANELA").trimmed();
    if (botoesEnv == QStringLiteral("1"))
        m_mostrarBotoesJanela = true;
    else if (botoesEnv == QStringLiteral("0"))
        m_mostrarBotoesJanela = false;
    else
        m_mostrarBotoesJanela = m_semBordaCSD && !tiling;

    m_estadosAbas.insert(m_abaAtual, EstadoAba{regras::enderecoDaAba(m_abaAtual), true, false, false});

    // Restaura a última foto de conta salva para evitar piscar o ícone padrão na abertura.
    const QByteArray fotoSalva = m_ajustes.fotoConta();
    if (!fotoSalva.isEmpty() && m_cacheAvatar) {
        const QImage img = QImage::fromData(fotoSalva);
        if (!img.isNull()) {
            m_cacheAvatar->definir(img);
            m_fotoContaRev = 1;
        }
    }

    if (m_perfilWeb) {
        m_perfilWeb->atualizarIdiomaHttp(m_idiomaSalvo);
        atualizarScriptsPerfil();
        m_perfilWeb->sincronizarCookieIdioma(m_idiomaSalvo);
    }

    // Timeout de segurança de 15 s por aba pré-carregada (espelho de main.swift:278).
    m_timerTimeoutPre.setSingleShot(true);
    m_timerTimeoutPre.setInterval(15000);
    connect(&m_timerTimeoutPre, &QTimer::timeout, this, [this]() {
        m_carregandoPre.clear();
        proximaPre();
    });

    // A cada 10 minutos, atualiza em segundo plano abas paradas em sua página inicial (nunca Música).
    m_timerAtualizarPorTras.setInterval(600000);
    connect(&m_timerAtualizarPorTras, &QTimer::timeout, this, &Controlador::atualizarAbasPorTras);
    m_timerAtualizarPorTras.start();

    ligarDepuracao();
}

QVariantList Controlador::todasAbas() const {
    QVariantList lista;
    const auto &todas = regras::secoes();
    lista.reserve(todas.size());
    for (const regras::Secao &s : todas) {
        const bool visivel = s.fixa || !m_abasOcultas.contains(s.caminho);
        lista.append(QVariantMap{
            {QStringLiteral("nome"), textos::traduzir(s.nome, m_idiomaAtivo)},
            {QStringLiteral("caminho"), s.caminho},
            {QStringLiteral("icone"), s.icone},
            {QStringLiteral("visivel"), visivel},
            {QStringLiteral("fixa"), s.fixa},
        });
    }
    return lista;
}

QVariantList Controlador::abasVisiveis() const {
    QVariantList lista;
    const QList<regras::Secao> visiveis = regras::abasVisiveis(m_abasOcultas);
    lista.reserve(visiveis.size());
    for (const regras::Secao &s : visiveis) {
        lista.append(QVariantMap{
            {QStringLiteral("nome"), textos::traduzir(s.nome, m_idiomaAtivo)},
            {QStringLiteral("caminho"), s.caminho},
            {QStringLiteral("icone"), s.icone},
        });
    }
    return lista;
}

QString Controlador::corFundoJanela() const {
    if (ehMusica())
        return QStringLiteral("#000000");
    return m_temaClaro ? QStringLiteral("#f5f5f7") : QStringLiteral("#0a0a0d");
}

int Controlador::zoomPercentual() const {
    return static_cast<int>(std::lround(m_zoom * 100.0));
}

QString Controlador::legendaPrincipais() const {
    const QList<regras::Secao> principais = regras::secoesPrincipaisVisiveis(m_abasOcultas);
    QStringList nomes;
    nomes.reserve(principais.size());
    for (const regras::Secao &s : principais)
        nomes.append(textos::traduzir(s.nome, m_idiomaAtivo));
    return textos::formatarLegendaPrincipais(nomes, m_idiomaAtivo);
}

bool Controlador::podeVoltar() const {
    return m_estadosAbas.value(m_abaAtual).podeVoltar;
}

bool Controlador::podeAvancar() const {
    return m_estadosAbas.value(m_abaAtual).podeAvancar;
}

bool Controlador::podeCinema() const {
    if (ehMusica())
        return false;
    return m_estadosAbas.value(m_abaAtual).urlAtual.path() == QStringLiteral("/watch");
}

QString Controlador::fotoContaFonte() const {
    if (m_fotoContaRev <= 0 || !m_cacheAvatar || !m_cacheAvatar->possuiImagem())
        return {};
    return QStringLiteral("image://avatar/%1").arg(m_fotoContaRev);
}

QString Controlador::versaoApp() const {
    return QStringLiteral(BRISA_VERSAO);
}

QString Controlador::texto(const QString &chave, int rev) const {
    Q_UNUSED(rev);
    return textos::traduzir(chave, m_idiomaAtivo);
}

void Controlador::selecionarAba(const QString &caminho) {
    if (!regras::ehAbaValida(caminho))
        return;

    if (m_modoCinema)
        sairCinema();

    if (caminho == m_abaAtual) {
        voltarAoInicioDaAba(caminho);
        return;
    }

    // Nunca pausa a aba Música ao sair dela para manter o áudio tocando por trás.
    if (!ehMusica())
        emit executarJsNaAba(m_abaAtual, kJsPausarVideos);

    const bool jaInstanciada = m_abasInstanciadas.contains(caminho);
    if (!jaInstanciada) {
        m_abasInstanciadas.append(caminho);
        m_estadosAbas.insert(caminho, EstadoAba{regras::enderecoDaAba(caminho), true, false, false});
        emit abasInstanciadasChanged();
    } else if (m_caidas.remove(caminho)) {
        // Aba que caiu em segundo plano recarrega só quando volta à vista (PR #2).
        m_estadosAbas[caminho].carregando = true;
        emit recarregarAba(caminho);
    }

    m_abaAtual = caminho;
    emit abaAtualChanged();
    emit temaChanged();
    emit navegacaoEstadoChanged();

    if (!ehMusica())
        avisarAlturaDaBarra(true, m_abaAtual);
    emit pedirFocarAbaAtiva();
}

void Controlador::selecionarAbaPorIndice(int indice) {
    const auto &todas = regras::secoes();
    if (indice < 0 || indice >= todas.size())
        return;
    selecionarAba(todas[indice].caminho);
}

void Controlador::alternarAbaVisivel(const QString &caminho) {
    if (caminho == QString::fromLatin1(regras::kAbaInicial) || !regras::ehAbaValida(caminho))
        return;

    m_abasOcultas = regras::alternarAbaOculta(m_abasOcultas, caminho);
    m_ajustes.definirAbasOcultas(m_abasOcultas);

    // Se escondeu a aba ativa, volta imediatamente para Inscrições (PR #2).
    if (m_abasOcultas.contains(m_abaAtual))
        selecionarAba(QString::fromLatin1(regras::kAbaInicial));

    emit abasChanged();
    if (m_comecouPre)
        comecarPreCarregamento();
}

void Controlador::buscar(const QString &termo) {
    const QUrl destino = regras::urlDeBusca(termo, m_abaAtual);
    if (!destino.isValid() || destino.isEmpty())
        return;
    if (m_modoCinema)
        sairCinema();
    emit carregarUrlNaAba(m_abaAtual, destino.toString(QUrl::FullyEncoded));
    emit pedirFocarAbaAtiva();
}

void Controlador::definirTemaClaro(bool claro) {
    if (m_temaClaro == claro)
        return;
    m_temaClaro = claro;
    m_ajustes.definirTemaClaro(claro);
    atualizarScriptsPerfil();
    emit executarJsEmTodas(
        QStringLiteral("window.telaTema && window.telaTema(%1)").arg(claro ? QStringLiteral("true") : QStringLiteral("false")),
        false);
    emit temaChanged();
}

void Controlador::alternarTema() {
    definirTemaClaro(!m_temaClaro);
}

void Controlador::definirIdioma(const QString &codigo) {
    const QString normalizado = (codigo == QStringLiteral("pt")
                                 || codigo == QStringLiteral("en")
                                 || codigo == QStringLiteral("es"))
        ? codigo
        : QStringLiteral("auto");
    if (normalizado == m_idiomaSalvo)
        return;

    m_idiomaSalvo = normalizado;
    m_ajustes.definirIdioma(m_idiomaSalvo);
    m_idiomaAtivo = textos::resolverIdioma(m_idiomaSalvo, textos::idiomasPreferidosDoSistema());
    ++m_revisaoIdioma;

    if (m_perfilWeb) {
        m_perfilWeb->atualizarIdiomaHttp(m_idiomaSalvo);
        atualizarScriptsPerfil();
    }

    emit executarJsEmTodas(
        QStringLiteral("window.telaIdioma && window.telaIdioma(%1)").arg(textos::textosDaPaginaJson(m_idiomaAtivo)),
        false);
    emit idiomaChanged();
    emit abasChanged();

    const auto recarregarAposCookie = [this]() {
        // A aba Música só recarrega se estiver à vista, pra não cortar música em segundo plano (v1.2.0).
        const QString musica = QString::fromLatin1(regras::kAbaMusica);
        for (const QString &c : std::as_const(m_abasInstanciadas)) {
            if (c != musica || c == m_abaAtual)
                emit recarregarAba(c);
        }
    };

    if (m_perfilWeb)
        m_perfilWeb->sincronizarCookieIdioma(m_idiomaSalvo, recarregarAposCookie);
    else
        recarregarAposCookie();
}

void Controlador::alternarRecomendacoes() {
    m_semRecomendacoes = !m_semRecomendacoes;
    m_ajustes.definirSemRecomendacoes(m_semRecomendacoes);
    atualizarScriptsPerfil();
    emit executarJsEmTodas(
        QStringLiteral("window.telaRecomendacoes && window.telaRecomendacoes(%1)")
            .arg(!m_semRecomendacoes ? QStringLiteral("true") : QStringLiteral("false")),
        false);
    emit semRecomendacoesChanged();
}

void Controlador::aplicarZoom(double novoZoom) {
    const double limitado = regras::limitarZoom(novoZoom);
    if (std::abs(limitado - m_zoom) < 1e-6)
        return;
    m_zoom = limitado;
    m_ajustes.definirZoom(m_zoom);
    emit zoomChanged();
    avisarAlturaDaBarra(false);
}

void Controlador::aumentarZoom() {
    aplicarZoom(m_zoom + 0.1);
}

void Controlador::diminuirZoom() {
    aplicarZoom(m_zoom - 0.1);
}

void Controlador::resetarZoom() {
    aplicarZoom(1.0);
}

void Controlador::definirModoPreCarregar(const QString &modo) {
    if (modo != QStringLiteral("desligado")
        && modo != QStringLiteral("principais")
        && modo != QStringLiteral("todas")) {
        return;
    }

    m_modoPreCarregar = modo;
    m_ajustes.definirModoPreCarregar(modo);

    // Libera imediatamente a memória das abas que saíram da lista (menos ativa e Inscrições, PR #2).
    const QStringList manterLista = regras::abasParaPreCarregar(m_modoPreCarregar, m_abasOcultas);
    QSet<QString> manter(manterLista.cbegin(), manterLista.cend());
    manter.insert(m_abaAtual);
    manter.insert(QString::fromLatin1(regras::kAbaInicial));

    QStringList paraDescartar;
    for (const QString &c : std::as_const(m_abasInstanciadas)) {
        if (!manter.contains(c))
            paraDescartar.append(c);
    }
    for (const QString &c : paraDescartar)
        descartarAba(c);

    if (!paraDescartar.isEmpty())
        emit abasInstanciadasChanged();

    emit modoPreCarregarChanged();
    comecarPreCarregamento();
}

void Controlador::alternarCinema() {
    if (m_modoCinema)
        sairCinema();
    else
        entrarCinema();
}

void Controlador::entrarCinema() {
    if (m_modoCinema || !podeCinema())
        return;
    emit pedirEntrarCinemaNaAba(m_abaAtual);
}

void Controlador::sairCinema() {
    if (!m_modoCinema)
        return;
    m_modoCinema = false;
    m_controlesCinemaVisiveis = true;
    emit modoCinemaChanged();
    emit controlesCinemaVisiveisChanged();
    emit executarJsNaAba(m_abaAtual, QStringLiteral("window.telaCinema && window.telaCinema(false)"));
    avisarAlturaDaBarra(false);
}

void Controlador::abrirAcaoConta(const QString &acao) {
    const QString site = QString::fromLatin1(regras::kSite);
    if (acao == QStringLiteral("entrar")) {
        emit carregarUrlNaAba(m_abaAtual, regras::montarUrlEntrarGoogle());
    } else if (acao == QStringLiteral("trocar")) {
        emit carregarUrlNaAba(m_abaAtual, site + QStringLiteral("/channel_switcher"));
    } else if (acao == QStringLiteral("notificacoes")) {
        emit executarJsNaAba(m_abaAtual, kJsNotificacoes);
    } else if (acao == QStringLiteral("configuracoes")) {
        emit carregarUrlNaAba(m_abaAtual, site + QStringLiteral("/account"));
    } else if (acao == QStringLiteral("sair")) {
        emit carregarUrlNaAba(m_abaAtual, site + QStringLiteral("/logout"));
    }
}

void Controlador::salvarTamanhoJanela(int largura, int altura) {
    if (largura < 820 || altura < 560)
        return;
    if (largura == m_larguraSalva && altura == m_alturaSalva)
        return;
    m_larguraSalva = largura;
    m_alturaSalva = altura;
    m_ajustes.definirTamanhoJanela(largura, altura);
    emit tamanhoJanelaChanged();
}

QString Controlador::urlInicialDaAba(const QString &caminho) const {
    return regras::enderecoDaAba(caminho).toString(QUrl::FullyEncoded);
}

bool Controlador::ehHostDeDentro(const QString &urlStr) const {
    return regras::hostDeDentro(QUrl(urlStr).host());
}

QString Controlador::tratarNavegacao(const QString &urlStr, bool mainFrame) {
    const regras::DecisaoNavegacao decisao = regras::decidirNavegacao(QUrl(urlStr), mainFrame);
    switch (decisao.acao) {
    case regras::AcaoNavegacao::Permitir:
        return QStringLiteral("permitir");
    case regras::AcaoNavegacao::Cancelar:
        return QStringLiteral("cancelar");
    case regras::AcaoNavegacao::AbrirFora:
        abrirForaDoApp(decisao.urlDestino);
        return QStringLiteral("cancelar");
    case regras::AcaoNavegacao::Redirecionar:
        return QStringLiteral("redirecionar:") + decisao.urlDestino.toString(QUrl::FullyEncoded);
    }
    return QStringLiteral("permitir");
}

void Controlador::tratarNovaJanela(const QString &urlStr, const QString &abaCaminho) {
    const QUrl url(urlStr);
    if (!url.isValid() || url.isEmpty())
        return;

    const regras::DecisaoNavegacao decisao = regras::decidirNavegacao(url, true);
    if (decisao.acao == regras::AcaoNavegacao::AbrirFora) {
        abrirForaDoApp(decisao.urlDestino);
        return;
    }
    if (decisao.acao == regras::AcaoNavegacao::Redirecionar) {
        emit carregarUrlNaAba(abaCaminho, decisao.urlDestino.toString(QUrl::FullyEncoded));
        return;
    }
    if (regras::hostDeDentro(url.host())) {
        emit carregarUrlNaAba(abaCaminho, url.toString(QUrl::FullyEncoded));
    } else {
        abrirForaDoApp(url);
    }
}

void Controlador::aoCarregamentoConcluido(const QString &abaCaminho, const QString &urlAtual, bool sucesso) {
    // Limpa pedidos SPA pendentes dessa aba para evitar recarga duplicada no timer de fallback.
    for (auto it = m_pedidosSpa.begin(); it != m_pedidosSpa.end();) {
        if (it.value().abaCaminho == abaCaminho)
            it = m_pedidosSpa.erase(it);
        else
            ++it;
    }

    EstadoAba &estado = m_estadosAbas[abaCaminho];
    estado.carregando = false;
    if (!urlAtual.isEmpty())
        estado.urlAtual = QUrl(urlAtual);

    if (abaCaminho != QString::fromLatin1(regras::kAbaMusica))
        avisarAlturaDaBarra(true, abaCaminho);

    if (abaCaminho == m_abaAtual) {
        emit navegacaoEstadoChanged();
        if (m_modoCinema && !podeCinema())
            sairCinema();
        if (sucesso) {
            const QPointer<Controlador> guarda(this);
            for (const int atrasoMs : {1500, 5000}) {
                QTimer::singleShot(atrasoMs, this, [guarda]() {
                    if (guarda)
                        emit guarda->pedirExtrairAvatar(guarda->m_abaAtual);
                });
            }
        }
    }

    // Inscrições terminou a primeira carga: inicia o pré-carregamento sequencial das outras abas.
    if (!m_comecouPre && abaCaminho == QString::fromLatin1(regras::kAbaInicial)) {
        m_comecouPre = true;
        comecarPreCarregamento();
    } else if (abaCaminho == m_carregandoPre) {
        m_timerTimeoutPre.stop();
        m_carregandoPre.clear();
        proximaPre();
    }
}

void Controlador::aoUrlMudou(const QString &abaCaminho, const QString &urlAtual, bool podeVoltar, bool podeAvancar) {
    EstadoAba &estado = m_estadosAbas[abaCaminho];
    if (!urlAtual.isEmpty())
        estado.urlAtual = QUrl(urlAtual);
    estado.podeVoltar = podeVoltar;
    estado.podeAvancar = podeAvancar;

    if (abaCaminho == m_abaAtual) {
        emit navegacaoEstadoChanged();
        if (m_modoCinema && estado.urlAtual.path() != QStringLiteral("/watch"))
            sairCinema();
    }
}

void Controlador::aoProcessoTerminado(const QString &abaCaminho) {
    if (abaCaminho == m_abaAtual) {
        m_estadosAbas[abaCaminho].carregando = true;
        emit recarregarAba(abaCaminho);
    } else {
        m_caidas.insert(abaCaminho);
    }
}

void Controlador::aoRespostaCinema(const QString &abaCaminho, bool ativou) {
    if (!ativou)
        return;

    // Proteção de corrida (PR #2): se o usuário trocou de aba enquanto a página respondia,
    // desfaz o modo cinema na aba antiga e mantém a barra visível na nova aba.
    if (abaCaminho != m_abaAtual) {
        emit executarJsNaAba(abaCaminho, QStringLiteral("window.telaCinema && window.telaCinema(false)"));
        return;
    }

    m_modoCinema = true;
    m_controlesCinemaVisiveis = true;
    emit modoCinemaChanged();
    emit controlesCinemaVisiveisChanged();
    avisarAlturaDaBarra(false);
    emit pedirFocarAbaAtiva();
}

void Controlador::aoAvatarExtraido(const QString &resultado) {
    QString urlStr = resultado.trimmed();
    if (urlStr.isEmpty())
        return;

    if (urlStr == QStringLiteral("SAIU")) {
        m_fotoContaUrl.clear();
        m_ajustes.limparFotoConta();
        if (m_cacheAvatar)
            m_cacheAvatar->limpar();
        if (m_fotoContaRev != 0) {
            m_fotoContaRev = 0;
            emit fotoContaFonteChanged();
        }
        return;
    }

    if (urlStr.startsWith(QStringLiteral("//")))
        urlStr.prepend(QStringLiteral("https:"));

    if (urlStr == m_fotoContaUrl)
        return;

    const QUrl url(urlStr);
    if (!url.isValid()
        || (url.scheme().compare(QStringLiteral("https"), Qt::CaseInsensitive) != 0
            && url.scheme().compare(QStringLiteral("http"), Qt::CaseInsensitive) != 0)) {
        return;
    }

    QNetworkRequest req(url);
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);

    QNetworkReply *resp = m_rede.get(req);
    const QPointer<Controlador> guarda(this);
    connect(resp, &QNetworkReply::finished, this, [guarda, resp, urlStr]() {
        resp->deleteLater();
        if (!guarda)
            return;
        if (resp->error() != QNetworkReply::NoError)
            return;

        // Só grava e marca como baixada após HTTP 200 e decodificação válida (PR #2).
        const int codigoHttp = resp->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (codigoHttp != 200)
            return;

        const QByteArray dados = resp->readAll();
        const QImage img = QImage::fromData(dados);
        if (img.isNull())
            return;

        guarda->m_fotoContaUrl = urlStr;
        if (guarda->m_cacheAvatar)
            guarda->m_cacheAvatar->definir(img);
        guarda->m_ajustes.definirFotoConta(dados);
        ++guarda->m_fotoContaRev;
        emit guarda->fotoContaFonteChanged();
    });
}

void Controlador::aoResultadoJsDepurar(const QString &texto) {
    if (m_pastaDepurar.isEmpty())
        return;
    const QString destino = QDir(m_pastaDepurar).filePath(QStringLiteral("resultado.txt"));
    gravarArquivoAtomico(destino, texto.toUtf8());
}

void Controlador::aoFotoDepurarPronta(const QString &caminhoPng) {
    Q_UNUSED(caminhoPng);
}

void Controlador::aoEstadoDepurarColetado(const QString &destinoTxt, const QVariantList &snapshotsAbas) {
    if (destinoTxt.isEmpty())
        return;

    QStringList linhas;
    if (!snapshotsAbas.isEmpty()) {
        for (const QVariant &item : snapshotsAbas) {
            const QVariantMap m = item.toMap();
            const QString caminho = m.value(QStringLiteral("caminho")).toString();
            const bool carregando = m.value(QStringLiteral("carregando")).toBool();
            const QString url = m.value(QStringLiteral("url")).toString();
            const bool vista = m.value(QStringLiteral("vista")).toBool();
            const QString tema = m.value(QStringLiteral("tema")).toString();
            linhas.append(QStringLiteral("%1 | carregando=%2 | url=%3 | vista=%4 | tema=%5")
                              .arg(caminho,
                                   carregando ? QStringLiteral("true") : QStringLiteral("false"),
                                   url.isEmpty() ? QStringLiteral("-") : url,
                                   vista ? QStringLiteral("true") : QStringLiteral("false"),
                                   tema.isEmpty() ? QStringLiteral("escuro") : tema));
        }
    } else {
        for (const QString &c : std::as_const(m_abasInstanciadas)) {
            const EstadoAba e = m_estadosAbas.value(c);
            const bool escura = (c == QString::fromLatin1(regras::kAbaMusica)) || !m_temaClaro;
            const QString url = e.urlAtual.isValid() ? e.urlAtual.toString(QUrl::FullyEncoded) : QStringLiteral("-");
            linhas.append(QStringLiteral("%1 | carregando=%2 | url=%3 | vista=%4 | tema=%5")
                              .arg(c,
                                   e.carregando ? QStringLiteral("true") : QStringLiteral("false"),
                                   url,
                                   (c == m_abaAtual) ? QStringLiteral("true") : QStringLiteral("false"),
                                   escura ? QStringLiteral("escuro") : QStringLiteral("claro")));
        }
    }
    linhas.sort();

    const QString filaTexto = QLatin1Char('[') + m_filaPre.join(QStringLiteral(", ")) + QLatin1Char(']');
    QString conteudo = QStringLiteral("abaAtual=%1 frente=%2 modo=%3 fila=%4\n")
                           .arg(m_abaAtual, m_abaAtual, m_modoPreCarregar, filaTexto);
    conteudo += linhas.join(QLatin1Char('\n'));

    gravarArquivoAtomico(destinoTxt, conteudo.toUtf8());
}

void Controlador::notificarDimensoesConteudo(double larguraPx, double alturaBarraPx) {
    if (!std::isfinite(larguraPx) || larguraPx <= 0.0)
        return;
    m_ultimaLarguraPx = larguraPx;
    m_ultimaAlturaBarraPx = std::max(0.0, std::isfinite(alturaBarraPx) ? alturaBarraPx : 0.0);
    avisarAlturaDaBarra(false);
}

void Controlador::aoMovimentoTopoCinema() {
    if (!m_modoCinema)
        return;
    if (m_relogioTopoCinema.isValid() && m_relogioTopoCinema.elapsed() < 150)
        return;
    m_relogioTopoCinema.restart();
    emit executarJsNaAba(m_abaAtual, QStringLiteral("window.telaMostrarControles && window.telaMostrarControles()"));
}

QObject *Controlador::ponteDaAba(const QString &abaCaminho) {
    if (PonteWeb *existente = m_pontes.value(abaCaminho, nullptr))
        return existente;

    auto *ponte = new PonteWeb(abaCaminho, this);
    connect(ponte, &PonteWeb::mensagemRecebida, this, &Controlador::aoMensagemDaPonte);
    connect(ponte, &PonteWeb::navegacaoConcluida, this, &Controlador::aoNavegacaoSpaConcluida);
    m_pontes.insert(abaCaminho, ponte);
    return ponte;
}

int Controlador::iniciarNavegacaoSpa(const QString &abaCaminho, const QString &caminhoAlvo) {
    const int reqId = m_proximoReqSpa++;
    m_pedidosSpa.insert(reqId, PedidoSpa{abaCaminho, caminhoAlvo});

    const QPointer<Controlador> guarda(this);
    QTimer::singleShot(3000, this, [guarda, reqId]() {
        if (!guarda)
            return;
        const auto it = guarda->m_pedidosSpa.find(reqId);
        if (it == guarda->m_pedidosSpa.end())
            return;
        const PedidoSpa pedido = it.value();
        guarda->m_pedidosSpa.erase(it);
        emit guarda->carregarUrlNaAba(pedido.abaCaminho, guarda->urlInicialDaAba(pedido.caminhoAlvo));
    });

    return reqId;
}

void Controlador::abrirUrlInicialSeInterna(const QString &urlStr) {
    const QUrl url(urlStr);
    if (!url.isValid() || url.isEmpty())
        return;

    const regras::DecisaoNavegacao decisao = regras::decidirNavegacao(url, true);
    if (decisao.acao == regras::AcaoNavegacao::Redirecionar) {
        emit carregarUrlNaAba(m_abaAtual, decisao.urlDestino.toString(QUrl::FullyEncoded));
    } else if (decisao.acao == regras::AcaoNavegacao::Permitir && regras::hostDeDentro(url.host())) {
        if (url.host().compare(QStringLiteral("music.youtube.com"), Qt::CaseInsensitive) == 0)
            selecionarAba(QString::fromLatin1(regras::kAbaMusica));
        emit carregarUrlNaAba(m_abaAtual, url.toString(QUrl::FullyEncoded));
    }
}

void Controlador::atualizarScriptsPerfil() {
    if (m_perfilWeb)
        m_perfilWeb->atualizarScripts(m_temaClaro, m_semRecomendacoes, m_idiomaAtivo);
}

void Controlador::abrirForaDoApp(const QUrl &url) {
    // Regra de segurança PR #1: somente http, https e mailto saem para o desktop.
    if (!regras::esquemaExternoPermitido(url))
        return;
    QDesktopServices::openUrl(url);
}

void Controlador::voltarAoInicioDaAba(const QString &caminho) {
    const QUrl atual = m_estadosAbas.value(caminho).urlAtual;
    if (caminho == QString::fromLatin1(regras::kAbaMusica) || !regras::hostEhYouTube(atual.host())) {
        emit carregarUrlNaAba(caminho, urlInicialDaAba(caminho));
        return;
    }

    const int reqId = iniciarNavegacaoSpa(caminho, caminho);
    emit pedirVoltarInicioAba(caminho, reqId);
}

void Controlador::aoMensagemDaPonte(const QString &abaCaminho, const QVariantMap &msg) {
    if (abaCaminho != m_abaAtual)
        return;

    const QString acao = msg.value(QStringLiteral("acao")).toString();
    if (acao == QStringLiteral("sairCinema")) {
        if (m_modoCinema)
            sairCinema();
    } else if (acao == QStringLiteral("telaCheia")) {
        emit pedirAlternarTelaCheiaJanela();
    } else if (acao == QStringLiteral("controles")) {
        if (m_modoCinema) {
            const bool ver = msg.value(QStringLiteral("ver"), true).toBool();
            if (m_controlesCinemaVisiveis != ver) {
                m_controlesCinemaVisiveis = ver;
                emit controlesCinemaVisiveisChanged();
            }
        }
    }
}

void Controlador::aoNavegacaoSpaConcluida(const QString &abaCaminho, int reqId, bool ok) {
    const auto it = m_pedidosSpa.find(reqId);
    if (it == m_pedidosSpa.end())
        return;
    const PedidoSpa pedido = it.value();
    m_pedidosSpa.erase(it);

    if (!ok && pedido.abaCaminho == abaCaminho)
        emit carregarUrlNaAba(pedido.abaCaminho, urlInicialDaAba(pedido.caminhoAlvo));
}

void Controlador::comecarPreCarregamento() {
    m_filaPre.clear();
    const QStringList alvos = regras::abasParaPreCarregar(m_modoPreCarregar, m_abasOcultas);
    for (const QString &c : alvos) {
        if (!m_abasInstanciadas.contains(c))
            m_filaPre.append(c);
    }
    if (m_carregandoPre.isEmpty())
        proximaPre();
}

void Controlador::proximaPre() {
    while (!m_filaPre.isEmpty()) {
        const QString c = m_filaPre.takeFirst();
        if (!m_abasInstanciadas.contains(c)) {
            m_abasInstanciadas.append(c);
            m_estadosAbas.insert(c, EstadoAba{regras::enderecoDaAba(c), true, false, false});
            m_carregandoPre = c;
            emit abasInstanciadasChanged();
            m_timerTimeoutPre.start();
            return;
        }
    }
    m_carregandoPre.clear();
    m_timerTimeoutPre.stop();
}

void Controlador::descartarAba(const QString &caminho) {
    m_abasInstanciadas.removeAll(caminho);
    m_estadosAbas.remove(caminho);
    m_caidas.remove(caminho);
    if (m_carregandoPre == caminho) {
        m_carregandoPre.clear();
        m_timerTimeoutPre.stop();
    }
    if (PonteWeb *ponte = m_pontes.take(caminho))
        ponte->deleteLater();
}

void Controlador::atualizarAbasPorTras() {
    const QString musica = QString::fromLatin1(regras::kAbaMusica);
    for (const QString &c : std::as_const(m_abasInstanciadas)) {
        if (c == m_abaAtual || c == musica || m_caidas.contains(c))
            continue;
        const EstadoAba estado = m_estadosAbas.value(c);
        if (estado.carregando)
            continue;
        if (regras::caminhoRelativoDaUrl(estado.urlAtual) == c) {
            m_estadosAbas[c].carregando = true;
            emit recarregarAba(c);
        }
    }
}

void Controlador::avisarAlturaDaBarra(bool forcar, const QString &abaEspecifica) {
    const double barraEfetiva = m_modoCinema ? 0.0 : m_ultimaAlturaBarraPx;
    const int topoPx = regras::calcularTopoCssPx(barraEfetiva, m_zoom);
    const int colunas = regras::calcularColunasGrade(m_ultimaLarguraPx, m_zoom);
    const QString aviso = QStringLiteral("%1/%2").arg(topoPx).arg(colunas);

    if (!forcar && aviso == m_ultimoAvisoBarra)
        return;
    if (abaEspecifica.isEmpty())
        m_ultimoAvisoBarra = aviso;

    const QString js = QStringLiteral(
                           "(function(){var s=document.getElementById('tela-topo');"
                           "if(!s){s=document.createElement('style');s.id='tela-topo';"
                           "(document.head||document.documentElement).appendChild(s);}"
                           "s.textContent=':root{--tela-topo:%1px !important;--tela-colunas:%2 !important}';})()")
                           .arg(topoPx)
                           .arg(colunas);

    if (!abaEspecifica.isEmpty())
        emit executarJsNaAba(abaEspecifica, js);
    else
        emit executarJsEmTodas(js, false);
}

void Controlador::ligarDepuracao() {
    m_pastaDepurar = qEnvironmentVariable("YT_DEPURAR").trimmed();
    if (m_pastaDepurar.isEmpty())
        return;
    QDir().mkpath(m_pastaDepurar);
    m_timerDepurar.setInterval(1000);
    connect(&m_timerDepurar, &QTimer::timeout, this, &Controlador::verificarDepuracao);
    m_timerDepurar.start();
}

void Controlador::verificarDepuracao() {
    if (m_pastaDepurar.isEmpty())
        return;

    const QDir pasta(m_pastaDepurar);

    // 1. ir.txt: carrega URL na aba ativa.
    const QString arqIr = pasta.filePath(QStringLiteral("ir.txt"));
    if (QFile f(arqIr); f.exists() && f.open(QIODevice::ReadOnly)) {
        const QString url = QString::fromUtf8(f.readAll()).trimmed();
        f.close();
        QFile::remove(arqIr);
        if (!url.isEmpty())
            emit carregarUrlNaAba(m_abaAtual, url);
    }

    // 2. aba.txt: troca de aba como um clique na barra.
    const QString arqAba = pasta.filePath(QStringLiteral("aba.txt"));
    if (QFile f(arqAba); f.exists() && f.open(QIODevice::ReadOnly)) {
        const QString caminho = QString::fromUtf8(f.readAll()).trimmed();
        f.close();
        QFile::remove(arqAba);
        if (!caminho.isEmpty())
            selecionarAba(caminho);
    }

    // 3. estado: lista as páginas abertas em estado.txt.
    const QString arqEstado = pasta.filePath(QStringLiteral("estado"));
    if (QFile::exists(arqEstado)) {
        QFile::remove(arqEstado);
        emit pedirEstadoDepurar(pasta.filePath(QStringLiteral("estado.txt")));
    }

    // 4. comando.js: executa JS na aba ativa e grava resultado.txt.
    const QString arqCmd = pasta.filePath(QStringLiteral("comando.js"));
    if (QFile f(arqCmd); f.exists() && f.open(QIODevice::ReadOnly)) {
        const QString js = QString::fromUtf8(f.readAll());
        f.close();
        QFile::remove(arqCmd);
        emit pedirExecutarJsDepurar(js);
    }

    // 5. foto: salva captura da aba ativa em foto.png.
    const QString arqFoto = pasta.filePath(QStringLiteral("foto"));
    if (QFile::exists(arqFoto)) {
        QFile::remove(arqFoto);
        emit pedirFotoDepurar(pasta.filePath(QStringLiteral("foto.png")));
    }
}

bool Controlador::gravarArquivoAtomico(const QString &caminho, const QByteArray &conteudo) {
    QSaveFile arquivo(caminho);
    arquivo.setDirectWriteFallback(false);
    if (!arquivo.open(QIODevice::WriteOnly))
        return false;
    if (arquivo.write(conteudo) != conteudo.size()) {
        arquivo.cancelWriting();
        return false;
    }
    return arquivo.commit();
}

} // namespace brisa
