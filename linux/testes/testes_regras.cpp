#include "ajustes.hpp"
#include "regras.hpp"
#include "textos.hpp"

#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QtTest>

#include <cmath>
#include <limits>

using namespace brisa;

class TestesRegras : public QObject {
    Q_OBJECT

private slots:
    void hostDeDentroExato() {
        QVERIFY(regras::hostDeDentro(QStringLiteral("youtube.com")));
        QVERIFY(regras::hostDeDentro(QStringLiteral("www.youtube.com")));
        QVERIFY(regras::hostDeDentro(QStringLiteral("MUSIC.YOUTUBE.COM")));
        QVERIFY(regras::hostDeDentro(QStringLiteral("accounts.google.com")));
        QVERIFY(regras::hostDeDentro(QStringLiteral("google.com.br")));
        QVERIFY(regras::hostDeDentro(QStringLiteral("lh3.googleusercontent.com")));
        QVERIFY(regras::hostDeDentro(QStringLiteral("i.ytimg.com")));
        QVERIFY(regras::hostDeDentro(QStringLiteral("www.youtube-nocookie.com")));
        QVERIFY(regras::hostDeDentro(QStringLiteral("rr1---sn.googlevideo.com")));
        QVERIFY(regras::hostDeDentro(QStringLiteral("gg.google.com")));

        // PR #2: nunca aceitar sufixos falsos sem ponto separador
        QVERIFY(!regras::hostDeDentro(QStringLiteral("")));
        QVERIFY(!regras::hostDeDentro(QStringLiteral("evil-youtube.com")));
        QVERIFY(!regras::hostDeDentro(QStringLiteral("notyoutube.com")));
        QVERIFY(!regras::hostDeDentro(QStringLiteral("youtube.com.evil.com")));
        QVERIFY(!regras::hostDeDentro(QStringLiteral("fakegoogle.com")));
        QVERIFY(!regras::hostDeDentro(QStringLiteral("example.com")));

        QVERIFY(regras::hostEhYouTube(QStringLiteral("youtube.com")));
        QVERIFY(regras::hostEhYouTube(QStringLiteral("www.youtube.com")));
        QVERIFY(regras::hostEhYouTube(QStringLiteral("music.youtube.com")));
        QVERIFY(!regras::hostEhYouTube(QStringLiteral("evil-youtube.com")));
        QVERIFY(!regras::hostEhYouTube(QStringLiteral("google.com")));
    }

    void esquemaExternoSomenteWebEMailto() {
        // PR #1: somente http, https e mailto podem sair do app
        QVERIFY(regras::esquemaExternoPermitido(QUrl(QStringLiteral("https://example.com/artigo"))));
        QVERIFY(regras::esquemaExternoPermitido(QUrl(QStringLiteral("HTTP://EXAMPLE.COM"))));
        QVERIFY(regras::esquemaExternoPermitido(QUrl(QStringLiteral("mailto:oi@exemplo.com"))));

        QVERIFY(!regras::esquemaExternoPermitido(QUrl(QStringLiteral("file:///etc/passwd"))));
        QVERIFY(!regras::esquemaExternoPermitido(QUrl(QStringLiteral("javascript:alert(1)"))));
        QVERIFY(!regras::esquemaExternoPermitido(QUrl(QStringLiteral("data:text/html,<h1>x</h1>"))));
        QVERIFY(!regras::esquemaExternoPermitido(QUrl(QStringLiteral("ftp://example.com/arq"))));
        QVERIFY(!regras::esquemaExternoPermitido(QUrl(QStringLiteral("ssh://host"))));
        QVERIFY(!regras::esquemaExternoPermitido(QUrl(QStringLiteral("xdg-open:///bin/sh"))));
        QVERIFY(!regras::esquemaExternoPermitido(QUrl(QStringLiteral("http:///sem-host"))));
        QVERIFY(!regras::esquemaExternoPermitido(QUrl(QStringLiteral("/caminho/relativo"))));
        QVERIFY(!regras::esquemaExternoPermitido(QUrl()));
    }

    void shortsValidacaoERedirecionamento() {
        QVERIFY(regras::idShortsValido(QStringLiteral("dQw4w9WgXcQ")));
        QVERIFY(regras::idShortsValido(QStringLiteral("aB_12-xyZ")));
        QVERIFY(!regras::idShortsValido(QStringLiteral("")));
        QVERIFY(!regras::idShortsValido(QStringLiteral("abc!@#")));
        QVERIFY(!regras::idShortsValido(QStringLiteral("áéíóú")));
        QVERIFY(!regras::idShortsValido(QStringLiteral("abc def")));
        QVERIFY(!regras::idShortsValido(QStringLiteral("..")));

        QCOMPARE(regras::extrairDestinoShorts(QStringLiteral("/shorts/dQw4w9WgXcQ")),
                 QStringLiteral("https://www.youtube.com/watch?v=dQw4w9WgXcQ"));
        QCOMPARE(regras::extrairDestinoShorts(QStringLiteral("/shorts/dQw4w9WgXcQ/extra")),
                 QStringLiteral("https://www.youtube.com/watch?v=dQw4w9WgXcQ"));
        QCOMPARE(regras::extrairDestinoShorts(QStringLiteral("/shorts/")),
                 QStringLiteral("https://www.youtube.com/feed/subscriptions"));
        QCOMPARE(regras::extrairDestinoShorts(QStringLiteral("/shorts/!!!")),
                 QStringLiteral("https://www.youtube.com/feed/subscriptions"));
        QCOMPARE(regras::extrairDestinoShorts(QStringLiteral("/shorts/vídeo")),
                 QStringLiteral("https://www.youtube.com/feed/subscriptions"));
    }

    void decidirNavegacaoCasos() {
        // Subframes passam sempre
        auto d = regras::decidirNavegacao(QUrl(QStringLiteral("https://example.com/embed")), false);
        QCOMPARE(d.acao, regras::AcaoNavegacao::Permitir);

        // Esquemas internos do navegador passam
        for (const QString &u : {QStringLiteral("about:blank"), QStringLiteral("blob:https://www.youtube.com/1"), QStringLiteral("data:text/plain,oi")}) {
            d = regras::decidirNavegacao(QUrl(u), true);
            QCOMPARE(d.acao, regras::AcaoNavegacao::Permitir);
        }

        // /redirect do YouTube abre destino fora do app (e file:// será barrado em abrirForaDoApp)
        d = regras::decidirNavegacao(
            QUrl(QStringLiteral("https://www.youtube.com/redirect?event=desc&q=https%3A%2F%2Fexample.com%2Fp%3Fa%3D1")),
            true);
        QCOMPARE(d.acao, regras::AcaoNavegacao::AbrirFora);
        QCOMPARE(d.urlDestino.toString(), QStringLiteral("https://example.com/p?a=1"));
        QVERIFY(regras::esquemaExternoPermitido(d.urlDestino));

        d = regras::decidirNavegacao(
            QUrl(QStringLiteral("https://www.youtube.com/redirect?q=file%3A%2F%2F%2Fetc%2Fpasswd")),
            true);
        QCOMPARE(d.acao, regras::AcaoNavegacao::AbrirFora);
        QVERIFY(!regras::esquemaExternoPermitido(d.urlDestino));

        // Shorts no frame principal redireciona para /watch ou /feed/subscriptions
        d = regras::decidirNavegacao(QUrl(QStringLiteral("https://www.youtube.com/shorts/abc123XYZ")), true);
        QCOMPARE(d.acao, regras::AcaoNavegacao::Redirecionar);
        QCOMPARE(d.urlDestino.toString(), QStringLiteral("https://www.youtube.com/watch?v=abc123XYZ"));

        d = regras::decidirNavegacao(QUrl(QStringLiteral("https://www.youtube.com/shorts/invalido$")), true);
        QCOMPARE(d.acao, regras::AcaoNavegacao::Redirecionar);
        QCOMPARE(d.urlDestino.toString(), QStringLiteral("https://www.youtube.com/feed/subscriptions"));

        // Host externo http/https sai do app
        d = regras::decidirNavegacao(QUrl(QStringLiteral("https://github.com/pinhoco/Brisa")), true);
        QCOMPARE(d.acao, regras::AcaoNavegacao::AbrirFora);
        QCOMPARE(d.urlDestino.toString(), QStringLiteral("https://github.com/pinhoco/Brisa"));

        // Hosts de dentro permanecem no app
        d = regras::decidirNavegacao(QUrl(QStringLiteral("https://music.youtube.com/")), true);
        QCOMPARE(d.acao, regras::AcaoNavegacao::Permitir);
        d = regras::decidirNavegacao(QUrl(QStringLiteral("https://accounts.google.com/ServiceLogin")), true);
        QCOMPARE(d.acao, regras::AcaoNavegacao::Permitir);
    }

    void urlDeBuscaECodificacao() {
        QVERIFY(!regras::urlDeBusca(QStringLiteral("   \n\t "), QString::fromLatin1(regras::kAbaInicial)).isValid());

        const QUrl yt = regras::urlDeBusca(QStringLiteral("  a+b & c=d  "), QString::fromLatin1(regras::kAbaInicial));
        QVERIFY(yt.isValid());
        QCOMPARE(yt.toString(QUrl::FullyEncoded),
                 QStringLiteral("https://www.youtube.com/results?search_query=a%2Bb%20%26%20c%3Dd"));

        const QUrl music = regras::urlDeBusca(QStringLiteral("bossa nova & jazz"), QString::fromLatin1(regras::kAbaMusica));
        QVERIFY(music.isValid());
        QCOMPARE(music.toString(QUrl::FullyEncoded),
                 QStringLiteral("https://music.youtube.com/search?q=bossa%20nova%20%26%20jazz"));

        const QString entrar = regras::montarUrlEntrarGoogle();
        QVERIFY(entrar.startsWith(QStringLiteral("https://accounts.google.com/ServiceLogin?service=youtube&continue=")));
        QVERIFY(entrar.contains(QStringLiteral("youtube.com")));
        QVERIFY(regras::ehAbaValida(QString::fromLatin1(regras::kAbaInicial)));
        QVERIFY(regras::ehAbaValida(QString::fromLatin1(regras::kAbaMusica)));
        QVERIFY(!regras::ehAbaValida(QStringLiteral("/inexistente")));
        QCOMPARE(regras::enderecoDaAba(QString::fromLatin1(regras::kAbaInicial)).toString(),
                 QStringLiteral("https://www.youtube.com/feed/subscriptions"));
        QCOMPARE(regras::enderecoDaAba(QString::fromLatin1(regras::kAbaMusica)).toString(),
                 QStringLiteral("https://music.youtube.com/"));
    }

    void zoomEGrade() {
        QCOMPARE(regras::limitarZoom(0.1), 0.5);
        QCOMPARE(regras::limitarZoom(3.5), 2.0);
        QCOMPARE(regras::limitarZoom(1.14), 1.1);
        QCOMPARE(regras::limitarZoom(1.16), 1.2);
        QCOMPARE(regras::limitarZoom(std::numeric_limits<double>::quiet_NaN()), 1.0);
        QCOMPARE(regras::zoomInicial(0.0), 1.0);
        QCOMPARE(regras::zoomInicial(-1.0), 1.0);
        QCOMPARE(regras::zoomInicial(1.3), 1.3);

        // Calibração exata com docs/inscricoes.png (1435px @ 0.7 -> 4 colunas)
        QCOMPARE(regras::calcularColunasGrade(1435.0, 0.7), 4);
        QCOMPARE(regras::calcularColunasGrade(1440.0, 1.0), 3);
        QCOMPARE(regras::calcularColunasGrade(820.0, 1.0), 1);
        QCOMPARE(regras::calcularColunasGrade(4000.0, 1.0), 6);
        QCOMPARE(regras::calcularColunasGrade(100.0, 1.0), 1);

        QCOMPARE(regras::calcularTopoCssPx(52.0, 1.0), 52);
        QCOMPARE(regras::calcularTopoCssPx(52.0, 0.7), 74);
        QCOMPARE(regras::calcularTopoCssPx(0.0, 1.0), 0);
    }

    void cookiePrefEIdiomaYouTube() {
        QCOMPARE(regras::codigoHlYouTube(QStringLiteral("auto"), QStringLiteral("BR")), QString());
        QCOMPARE(regras::codigoHlYouTube(QStringLiteral("pt"), QStringLiteral("US")), QStringLiteral("pt"));
        QCOMPARE(regras::codigoHlYouTube(QStringLiteral("en"), QStringLiteral("US")), QStringLiteral("en"));
        QCOMPARE(regras::codigoHlYouTube(QStringLiteral("en"), QStringLiteral("GB")), QStringLiteral("en-GB"));
        QCOMPARE(regras::codigoHlYouTube(QStringLiteral("es"), QStringLiteral("AR")), QStringLiteral("es-419"));
        QCOMPARE(regras::codigoHlYouTube(QStringLiteral("es"), QStringLiteral("ES")), QStringLiteral("es"));

        QCOMPARE(regras::atualizarValorCookiePref(QStringLiteral(""), QStringLiteral("pt")),
                 QStringLiteral("hl=pt"));
        QCOMPARE(regras::atualizarValorCookiePref(QStringLiteral("f6=400&hl=en&tz=America.Sao_Paulo"), QStringLiteral("pt")),
                 QStringLiteral("f6=400&tz=America.Sao_Paulo&hl=pt"));
        QCOMPARE(regras::atualizarValorCookiePref(QStringLiteral("f6=400&hl=pt&tz=America.Sao_Paulo"), QString()),
                 QStringLiteral("f6=400&tz=America.Sao_Paulo"));
        QCOMPARE(regras::atualizarValorCookiePref(QStringLiteral("hl=es-419"), QString()),
                 QString());

        // Regressão (#19): alternar idiomas preserva parâmetros existentes (f6, tz, f4) sem sobrescrever
        const QString base = QStringLiteral("f6=400&tz=America.Sao_Paulo&f4=4000000");
        const QString comPt = regras::atualizarValorCookiePref(base, QStringLiteral("pt"));
        QCOMPARE(comPt, QStringLiteral("f6=400&tz=America.Sao_Paulo&f4=4000000&hl=pt"));
        const QString comEnGb = regras::atualizarValorCookiePref(comPt, QStringLiteral("en-GB"));
        QCOMPARE(comEnGb, QStringLiteral("f6=400&tz=America.Sao_Paulo&f4=4000000&hl=en-GB"));
        const QString voltaAuto = regras::atualizarValorCookiePref(comEnGb, QString());
        QCOMPARE(voltaAuto, base);
    }

    void abasVisibilidadeEPreCarregar() {
        QCOMPARE(regras::secoes().size(), 7);
        QCOMPARE(regras::secoes().first().caminho, QString::fromLatin1(regras::kAbaInicial));
        QVERIFY(regras::secoes().first().fixa);

        // Não permite ocultar Inscrições
        const QStringList tentouOcultarFixa = regras::alternarAbaOculta({}, QString::fromLatin1(regras::kAbaInicial));
        QVERIFY(tentouOcultarFixa.isEmpty());

        const QStringList ocultas = regras::alternarAbaOculta({}, QStringLiteral("/feed/history"));
        QCOMPARE(ocultas, QStringList{QStringLiteral("/feed/history")});
        QCOMPARE(regras::abasVisiveis(ocultas).size(), 6);

        const QStringList reexibida = regras::alternarAbaOculta(ocultas, QStringLiteral("/feed/history"));
        QVERIFY(reexibida.isEmpty());

        QCOMPARE(regras::abasParaPreCarregar(QStringLiteral("desligado"), {}),
                 QStringList{QString::fromLatin1(regras::kAbaInicial)});
        QCOMPARE(regras::abasParaPreCarregar(QStringLiteral("principais"), {}),
                 QStringList({QStringLiteral("/feed/subscriptions"),
                              QStringLiteral("/playlist?list=WL"),
                              QStringLiteral("/"),
                              QStringLiteral("/feed/history")}));
        QCOMPARE(regras::abasParaPreCarregar(QStringLiteral("principais"), ocultas),
                 QStringList({QStringLiteral("/feed/subscriptions"),
                              QStringLiteral("/playlist?list=WL"),
                              QStringLiteral("/")}));
        QCOMPARE(regras::abasParaPreCarregar(QStringLiteral("todas"), ocultas).size(), 6);

        // Regressão (#19): ocultar Indicações não pode fazer legendaPrincipais incluir Playlists
        const QStringList semIndicacoes = {QStringLiteral("/")};
        const QList<regras::Secao> principaisSemInd = regras::secoesPrincipaisVisiveis(semIndicacoes);
        const QStringList caminhosPre = regras::abasParaPreCarregar(QStringLiteral("principais"), semIndicacoes);
        QCOMPARE(principaisSemInd.size(), 3);
        QCOMPARE(caminhosPre.size(), 3);
        QStringList nomesPt;
        QStringList nomesEn;
        for (qsizetype i = 0; i < principaisSemInd.size(); ++i) {
            QCOMPARE(principaisSemInd[i].caminho, caminhosPre[i]);
            QVERIFY(principaisSemInd[i].caminho != QStringLiteral("/feed/playlists"));
            nomesPt.append(textos::traduzir(principaisSemInd[i].nome, textos::Idioma::Pt));
            nomesEn.append(textos::traduzir(principaisSemInd[i].nome, textos::Idioma::En));
        }
        QCOMPARE(textos::formatarLegendaPrincipais(nomesPt, textos::Idioma::Pt),
                 QStringLiteral("Principais (Inscrições, Assistir mais tarde e Histórico)"));
        QCOMPARE(textos::formatarLegendaPrincipais(nomesEn, textos::Idioma::En),
                 QStringLiteral("Main tabs (Subscriptions, Watch later and History)"));

        // Ocultar todas as 3 abas principais opcionais deixa apenas Inscrições
        const QStringList soFixa = {QStringLiteral("/playlist?list=WL"), QStringLiteral("/"), QStringLiteral("/feed/history")};
        const QList<regras::Secao> principaisSoFixa = regras::secoesPrincipaisVisiveis(soFixa);
        QCOMPARE(principaisSoFixa.size(), 1);
        QCOMPARE(principaisSoFixa.first().caminho, QString::fromLatin1(regras::kAbaInicial));
        QCOMPARE(regras::abasParaPreCarregar(QStringLiteral("principais"), soFixa),
                 QStringList{QString::fromLatin1(regras::kAbaInicial)});

        // Música nunca bate com caminhoRelativoDaUrl no refresh de 10 min
        QCOMPARE(regras::caminhoRelativoDaUrl(QUrl(QStringLiteral("https://www.youtube.com/playlist?list=WL"))),
                 QStringLiteral("/playlist?list=WL"));
        QVERIFY(regras::caminhoRelativoDaUrl(QUrl(QString::fromLatin1(regras::kAbaMusica)))
                != QString::fromLatin1(regras::kAbaMusica));
    }

    void userAgentEAmbienteTiling() {
        const QString ua = QStringLiteral(
            "Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36 (KHTML, like Gecko) "
            "QtWebEngine/6.140.0 Chrome/140.0.7339.264 Safari/537.36");
        QCOMPARE(regras::limparUserAgent(ua),
                 QStringLiteral("Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36 (KHTML, like Gecko) "
                                "Chrome/140.0.7339.264 Safari/537.36"));

        QVERIFY(regras::ehAmbienteTiling(QStringLiteral("Hyprland"), {}, {}, {}));
        QVERIFY(regras::ehAmbienteTiling(QStringLiteral("ubuntu:sway"), {}, {}, {}));
        QVERIFY(regras::ehAmbienteTiling(QStringLiteral(""), QStringLiteral("sig"), {}, {}));
        QVERIFY(regras::ehAmbienteTiling(QStringLiteral("i3"), {}, {}, {}));
        QVERIFY(!regras::ehAmbienteTiling(QStringLiteral("GNOME"), {}, {}, {}));
        QVERIFY(!regras::ehAmbienteTiling(QStringLiteral("KDE"), {}, {}, {}));
        QVERIFY(!regras::ehAmbienteTiling(QStringLiteral("XFCE"), {}, {}, {}));
    }

    void scriptChromeAppParaLoginGoogle() {
        const QString js = regras::scriptChromeApp();
        QVERIFY(js.contains(QStringLiteral("window.chrome")));
        QVERIFY(js.contains(QStringLiteral("chrome.app")));
        QVERIFY(js.contains(QStringLiteral("isInstalled: false")));
        QVERIFY(js.contains(QStringLiteral("NOT_INSTALLED")));
        QVERIFY(js.contains(QStringLiteral("getDetails")));
        QVERIFY(js.contains(QStringLiteral("runningState")));
        // Não sobrescreve se o engine já fornecer chrome.app
        QVERIFY(js.contains(QStringLiteral("if (chrome.app)")));
    }

    void textosParidadeCompleta() {
        // Todas as 68 chaves de fonte/Textos.swift + chaves adaptadas para Linux
        const QStringList chavesObrigatorias = {
            QStringLiteral("Inscrições"),
            QStringLiteral("Assistir mais tarde"),
            QStringLiteral("Indicações"),
            QStringLiteral("Histórico"),
            QStringLiteral("Playlists"),
            QStringLiteral("Canais"),
            QStringLiteral("Música"),
            QStringLiteral("Inscrições fica sempre na barra"),
            QStringLiteral("Voltar"),
            QStringLiteral("Avançar"),
            QStringLiteral("Navegar"),
            QStringLiteral("Seções"),
            QStringLiteral("Buscar no YouTube"),
            QStringLiteral("Modo cinema"),
            QStringLiteral("Modo cinema: só o vídeo na janela (⌘⇧C)"),
            QStringLiteral("Modo cinema: só o vídeo na janela (Ctrl+Shift+C)"),
            QStringLiteral("Tema"),
            QStringLiteral("Alternar modo claro e escuro"),
            QStringLiteral("Conta"),
            QStringLiteral("Conta do YouTube"),
            QStringLiteral("Entrar na conta do Google"),
            QStringLiteral("Trocar de conta"),
            QStringLiteral("Notificações"),
            QStringLiteral("Configurações do YouTube"),
            QStringLiteral("Sair da conta"),
            QStringLiteral("Ajustes do app"),
            QStringLiteral("Abas na barra"),
            QStringLiteral("Escuro"),
            QStringLiteral("Claro"),
            QStringLiteral("Recomendações ao lado dos comentários"),
            QStringLiteral("Tamanho: %d%%"),
            QStringLiteral("Aumentar"),
            QStringLiteral("Diminuir"),
            QStringLiteral("Tamanho normal"),
            QStringLiteral("Tamanho da interface"),
            QStringLiteral("Desligado (carrega ao clicar)"),
            QStringLiteral("Principais"),
            QStringLiteral("e"),
            QStringLiteral("Todas as abas"),
            QStringLiteral("Cada aba carregada usa uns 400 a 650 MB de memória"),
            QStringLiteral("Pré-carregar abas"),
            QStringLiteral("Idioma"),
            QStringLiteral("Automático (do Mac)"),
            QStringLiteral("Automático (do sistema)"),
            QStringLiteral("Sobre o Brisa"),
            QStringLiteral("Ocultar Brisa"),
            QStringLiteral("Ocultar Outros"),
            QStringLiteral("Encerrar Brisa"),
            QStringLiteral("Editar"),
            QStringLiteral("Desfazer"),
            QStringLiteral("Refazer"),
            QStringLiteral("Recortar"),
            QStringLiteral("Copiar"),
            QStringLiteral("Colar"),
            QStringLiteral("Selecionar Tudo"),
            QStringLiteral("Visualizar"),
            QStringLiteral("Abas na Barra"),
            QStringLiteral("Modo Cinema"),
            QStringLiteral("Tamanho Real"),
            QStringLiteral("Recarregar"),
            QStringLiteral("Tela Cheia"),
            QStringLiteral("Janela"),
            QStringLiteral("Minimizar"),
            QStringLiteral("Zoom"),
        };

        const auto &cat = textos::catalogoTraducoes();
        for (const QString &chave : chavesObrigatorias) {
            QVERIFY2(cat.contains(chave), qPrintable(QStringLiteral("Chave ausente: ") + chave));
            QVERIFY2(!cat.value(chave).en.isEmpty(), qPrintable(QStringLiteral("EN vazio: ") + chave));
            QVERIFY2(!cat.value(chave).es.isEmpty(), qPrintable(QStringLiteral("ES vazio: ") + chave));
            QCOMPARE(textos::traduzir(chave, textos::Idioma::Pt), chave);
        }

        // Chaves Linux travadas no contrato com ui-qml
        QCOMPARE(textos::traduzir(QStringLiteral("Automático (do sistema)"), textos::Idioma::En),
                 QStringLiteral("Automatic (system)"));
        QCOMPARE(textos::traduzir(QStringLiteral("Automático (do sistema)"), textos::Idioma::Es),
                 QStringLiteral("Automático (del sistema)"));
        QCOMPARE(textos::traduzir(QStringLiteral("Modo cinema: só o vídeo na janela (Ctrl+Shift+C)"), textos::Idioma::En),
                 QStringLiteral("Cinema mode: video only in the window (Ctrl+Shift+C)"));

        // Resolução automática de idioma
        QCOMPARE(textos::resolverIdioma(QStringLiteral("es"), {QStringLiteral("pt-BR")}), textos::Idioma::Es);
        QCOMPARE(textos::resolverIdioma(QStringLiteral("auto"), {QStringLiteral("pt-BR")}), textos::Idioma::Pt);
        QCOMPARE(textos::resolverIdioma(QStringLiteral("auto"), {QStringLiteral("es-AR")}), textos::Idioma::Es);
        QCOMPARE(textos::resolverIdioma(QStringLiteral("auto"), {QStringLiteral("fr-FR")}), textos::Idioma::En);
        QCOMPARE(textos::resolverIdioma(QStringLiteral("auto"), {QStringLiteral("C"), QStringLiteral("pt_BR")}),
                 textos::Idioma::Pt);

        // Leitura de ~/.config/omarchy/language em pasta temporária
        QTemporaryDir dirTemp;
        QVERIFY(dirTemp.isValid());
        const QString arqOmarchy = dirTemp.filePath(QStringLiteral("language"));
        QFile f(arqOmarchy);
        QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Text));
        f.write("es-ES\n");
        f.close();
        const QStringList pref = textos::idiomasPreferidosDoSistema(arqOmarchy);
        QVERIFY(!pref.isEmpty());
        QCOMPARE(pref.first(), QStringLiteral("es-ES"));
        QCOMPARE(textos::resolverIdioma(QStringLiteral("auto"), pref), textos::Idioma::Es);

        // JSON entregue ao tela.js
        for (const auto idi : {textos::Idioma::Pt, textos::Idioma::En, textos::Idioma::Es}) {
            const QJsonDocument doc = QJsonDocument::fromJson(textos::textosDaPaginaJson(idi).toUtf8());
            QVERIFY(doc.isObject());
            const QJsonObject obj = doc.object();
            for (const QString &k : {QStringLiteral("aSeguir"), QStringLiteral("sair"),
                                     QStringLiteral("voltar"), QStringLiteral("tocar"), QStringLiteral("avancar")}) {
                QVERIFY(!obj.value(k).toString().isEmpty());
            }
        }

        // Legenda Principais
        QCOMPARE(textos::formatarLegendaPrincipais(
                     {QStringLiteral("Inscrições"), QStringLiteral("Assistir mais tarde"),
                      QStringLiteral("Indicações"), QStringLiteral("Histórico")},
                     textos::Idioma::Pt),
                 QStringLiteral("Principais (Inscrições, Assistir mais tarde, Indicações e Histórico)"));
        QCOMPARE(textos::formatarLegendaPrincipais({QStringLiteral("Subscriptions")}, textos::Idioma::En),
                 QStringLiteral("Main tabs (Subscriptions)"));

        // Escape seguro de string JS
        const QString citado = textos::citarStringJs(QStringLiteral("linha1\n\"aspas\"\\fim"));
        QVERIFY(citado.startsWith(QLatin1Char('"')));
        QVERIFY(citado.endsWith(QLatin1Char('"')));
        QVERIFY(citado.contains(QStringLiteral("\\n")));
        QVERIFY(citado.contains(QStringLiteral("\\\"")));
    }

    void ajustesPersistencia() {
        QTemporaryDir dirTemp;
        QVERIFY(dirTemp.isValid());
        const QString caminho = dirTemp.filePath(QStringLiteral("brisa/brisa.conf"));

        {
            Ajustes a(caminho);
            QCOMPARE(a.temaClaro(), false);
            QCOMPARE(a.semRecomendacoes(), false);
            QCOMPARE(a.zoom(), 1.0);
            QCOMPARE(a.modoPreCarregar(), QStringLiteral("desligado"));
            QCOMPARE(a.idioma(), QStringLiteral("auto"));
            QVERIFY(a.abasOcultas().isEmpty());
            QVERIFY(a.fotoConta().isEmpty());
            QCOMPARE(a.larguraJanela(), 1440);
            QCOMPARE(a.alturaJanela(), 900);

            a.definirTemaClaro(true);
            a.definirSemRecomendacoes(true);
            a.definirZoom(1.4);
            a.definirModoPreCarregar(QStringLiteral("principais"));
            a.definirIdioma(QStringLiteral("es"));
            a.definirAbasOcultas({QStringLiteral("/feed/subscriptions"), QStringLiteral("/feed/channels")});
            a.definirFotoConta(QByteArrayLiteral("\x89PNG\r\n\x1a\nFAKE"));
            a.definirTamanhoJanela(1280, 720);
            a.definirTamanhoJanela(400, 300); // abaixo do mínimo: ignorado
        }

        {
            Ajustes b(caminho);
            QCOMPARE(b.temaClaro(), true);
            QCOMPARE(b.semRecomendacoes(), true);
            QCOMPARE(b.zoom(), 1.4);
            QCOMPARE(b.modoPreCarregar(), QStringLiteral("principais"));
            QCOMPARE(b.idioma(), QStringLiteral("es"));
            QCOMPARE(b.abasOcultas(), QStringList{QStringLiteral("/feed/channels")});
            QCOMPARE(b.fotoConta(), QByteArrayLiteral("\x89PNG\r\n\x1a\nFAKE"));
            QCOMPARE(b.larguraJanela(), 1280);
            QCOMPARE(b.alturaJanela(), 720);

            b.definirIdioma(QStringLiteral("auto"));
            b.limparFotoConta();
            b.definirAbasOcultas({});
        }

        {
            Ajustes c(caminho);
            QCOMPARE(c.idioma(), QStringLiteral("auto"));
            QVERIFY(c.fotoConta().isEmpty());
            QVERIFY(c.abasOcultas().isEmpty());
        }
    }
};

QTEST_GUILESS_MAIN(TestesRegras)
#include "testes_regras.moc"
