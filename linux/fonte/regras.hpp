#pragma once

#include <QList>
#include <QString>
#include <QStringList>
#include <QUrl>

namespace brisa::regras {

inline constexpr const char *kSite = "https://www.youtube.com";
inline constexpr const char *kAbaInicial = "/feed/subscriptions";
inline constexpr const char *kAbaMusica = "https://music.youtube.com/";

struct Secao {
    QString nome;
    QString icone;
    QString caminho;
    bool fixa = false;
};

enum class AcaoNavegacao {
    Permitir,
    Cancelar,
    AbrirFora,
    Redirecionar,
};

struct DecisaoNavegacao {
    AcaoNavegacao acao = AcaoNavegacao::Permitir;
    QUrl urlDestino;
};

const QList<Secao> &secoes();
bool ehAbaValida(const QString &caminho);
QUrl enderecoDaAba(const QString &caminho);

// Hosts que permanecem dentro do app; o restante vai para o navegador padrão.
bool hostDeDentro(const QString &host);
bool hostEhYouTube(const QString &host);

// Apenas http, https e mailto podem ser abertos fora do app (correção de segurança PR #1).
bool esquemaExternoPermitido(const QUrl &url);

// Valida o ID de /shorts/<id> (ASCII [A-Za-z0-9_-]+) e devolve o destino seguro.
bool idShortsValido(const QString &id);
QString extrairDestinoShorts(const QString &caminhoUrl);

DecisaoNavegacao decidirNavegacao(const QUrl &url, bool mainFrame);

QUrl urlDeBusca(const QString &termoBruto, const QString &abaAtual);
QString montarUrlEntrarGoogle();

double limitarZoom(double zoom);
double zoomInicial(double zoomSalvo);
int calcularColunasGrade(double larguraPx, double zoom);
int calcularTopoCssPx(double alturaBarraPx, double zoom);

QString codigoHlYouTube(const QString &idiomaSalvo, const QString &regiaoSistema);
QString atualizarValorCookiePref(const QString &valorAtual, const QString &codigoHl);

QStringList normalizarAbasOcultas(const QStringList &ocultas);
QList<Secao> abasVisiveis(const QStringList &ocultas);
QList<Secao> secoesPrincipaisVisiveis(const QStringList &ocultas);
QStringList alternarAbaOculta(const QStringList &ocultas, const QString &caminho);
QStringList abasParaPreCarregar(const QString &modo, const QStringList &ocultas);

QString caminhoRelativoDaUrl(const QUrl &url);
QString limparUserAgent(const QString &uaOriginal);
QString scriptChromeApp();
bool ehAmbienteTiling(const QString &xdgCurrentDesktop,
                      const QString &hyprlandSig,
                      const QString &swaySock,
                      const QString &i3Sock);

} // namespace brisa::regras
