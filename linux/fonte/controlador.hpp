#pragma once

#include "ajustes.hpp"
#include "ponte.hpp"
#include "provedores.hpp"
#include "regras.hpp"
#include "textos.hpp"

#include <QElapsedTimer>
#include <QHash>
#include <QNetworkAccessManager>
#include <QObject>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QUrl>
#include <QVariantList>

#include <memory>

namespace brisa {

class PerfilWeb;

class Controlador : public QObject {
    Q_OBJECT

    Q_PROPERTY(QString abaAtual READ abaAtual NOTIFY abaAtualChanged)
    Q_PROPERTY(QVariantList todasAbas READ todasAbas NOTIFY abasChanged)
    Q_PROPERTY(QVariantList abasVisiveis READ abasVisiveis NOTIFY abasChanged)
    Q_PROPERTY(QStringList abasInstanciadas READ abasInstanciadas NOTIFY abasInstanciadasChanged)

    Q_PROPERTY(bool temaClaro READ temaClaro NOTIFY temaChanged)
    Q_PROPERTY(bool janelaEscura READ janelaEscura NOTIFY temaChanged)
    Q_PROPERTY(QString corFundoJanela READ corFundoJanela NOTIFY temaChanged)
    Q_PROPERTY(bool ehMusica READ ehMusica NOTIFY abaAtualChanged)

    Q_PROPERTY(bool semRecomendacoes READ semRecomendacoes NOTIFY semRecomendacoesChanged)
    Q_PROPERTY(double zoom READ zoom NOTIFY zoomChanged)
    Q_PROPERTY(int zoomPercentual READ zoomPercentual NOTIFY zoomChanged)

    Q_PROPERTY(QString modoPreCarregar READ modoPreCarregar NOTIFY modoPreCarregarChanged)
    Q_PROPERTY(QString idiomaSalvo READ idiomaSalvo NOTIFY idiomaChanged)
    Q_PROPERTY(QString idiomaAtivo READ idiomaAtivo NOTIFY idiomaChanged)
    Q_PROPERTY(int revisaoIdioma READ revisaoIdioma NOTIFY idiomaChanged)
    Q_PROPERTY(QString legendaPrincipais READ legendaPrincipais NOTIFY abasChanged)

    Q_PROPERTY(bool modoCinema READ modoCinema NOTIFY modoCinemaChanged)
    Q_PROPERTY(bool controlesCinemaVisiveis READ controlesCinemaVisiveis NOTIFY controlesCinemaVisiveisChanged)

    Q_PROPERTY(bool podeVoltar READ podeVoltar NOTIFY navegacaoEstadoChanged)
    Q_PROPERTY(bool podeAvancar READ podeAvancar NOTIFY navegacaoEstadoChanged)
    Q_PROPERTY(bool podeCinema READ podeCinema NOTIFY navegacaoEstadoChanged)

    Q_PROPERTY(QString fotoContaFonte READ fotoContaFonte NOTIFY fotoContaFonteChanged)

    Q_PROPERTY(bool semBordaCSD READ semBordaCSD NOTIFY ambienteChanged)
    Q_PROPERTY(bool mostrarBotoesJanela READ mostrarBotoesJanela NOTIFY ambienteChanged)
    Q_PROPERTY(bool semWebEngine READ semWebEngine NOTIFY ambienteChanged)

    Q_PROPERTY(int larguraSalva READ larguraSalva NOTIFY tamanhoJanelaChanged)
    Q_PROPERTY(int alturaSalva READ alturaSalva NOTIFY tamanhoJanelaChanged)
    Q_PROPERTY(QString versaoApp READ versaoApp NOTIFY ambienteChanged)

public:
    Controlador(Ajustes &ajustes,
                std::shared_ptr<CacheAvatar> cacheAvatar,
                PerfilWeb *perfilWeb,
                bool semWebEngine,
                QObject *parent = nullptr);

    QString abaAtual() const { return m_abaAtual; }
    QVariantList todasAbas() const;
    QVariantList abasVisiveis() const;
    QStringList abasInstanciadas() const { return m_abasInstanciadas; }

    bool temaClaro() const { return m_temaClaro; }
    bool janelaEscura() const { return !m_temaClaro || ehMusica(); }
    QString corFundoJanela() const;
    bool ehMusica() const { return m_abaAtual == QString::fromLatin1(regras::kAbaMusica); }

    bool semRecomendacoes() const { return m_semRecomendacoes; }
    double zoom() const { return m_zoom; }
    int zoomPercentual() const;

    QString modoPreCarregar() const { return m_modoPreCarregar; }
    QString idiomaSalvo() const { return m_idiomaSalvo; }
    QString idiomaAtivo() const { return textos::codigoIdioma(m_idiomaAtivo); }
    int revisaoIdioma() const { return m_revisaoIdioma; }
    QString legendaPrincipais() const;

    bool modoCinema() const { return m_modoCinema; }
    bool controlesCinemaVisiveis() const { return m_controlesCinemaVisiveis; }

    bool podeVoltar() const;
    bool podeAvancar() const;
    bool podeCinema() const;

    QString fotoContaFonte() const;

    bool semBordaCSD() const { return m_semBordaCSD; }
    bool mostrarBotoesJanela() const { return m_mostrarBotoesJanela; }
    bool semWebEngine() const { return m_semWebEngine; }

    int larguraSalva() const { return m_larguraSalva; }
    int alturaSalva() const { return m_alturaSalva; }
    QString versaoApp() const;

    Q_INVOKABLE QString texto(const QString &chave, int rev = 0) const;
    Q_INVOKABLE void selecionarAba(const QString &caminho);
    Q_INVOKABLE void selecionarAbaPorIndice(int indice);
    Q_INVOKABLE void alternarAbaVisivel(const QString &caminho);
    Q_INVOKABLE void buscar(const QString &termo);
    Q_INVOKABLE void definirTemaClaro(bool claro);
    Q_INVOKABLE void alternarTema();
    Q_INVOKABLE void definirIdioma(const QString &codigo);
    Q_INVOKABLE void alternarRecomendacoes();
    Q_INVOKABLE void aumentarZoom();
    Q_INVOKABLE void diminuirZoom();
    Q_INVOKABLE void resetarZoom();
    Q_INVOKABLE void definirModoPreCarregar(const QString &modo);
    Q_INVOKABLE void alternarCinema();
    Q_INVOKABLE void entrarCinema();
    Q_INVOKABLE void sairCinema();
    Q_INVOKABLE void abrirAcaoConta(const QString &acao);
    Q_INVOKABLE void salvarTamanhoJanela(int largura, int altura);

    Q_INVOKABLE QString urlInicialDaAba(const QString &caminho) const;
    Q_INVOKABLE bool ehHostDeDentro(const QString &urlStr) const;
    Q_INVOKABLE QString tratarNavegacao(const QString &urlStr, bool mainFrame);
    Q_INVOKABLE void tratarNovaJanela(const QString &urlStr, const QString &abaCaminho);

    Q_INVOKABLE void aoCarregamentoConcluido(const QString &abaCaminho, const QString &urlAtual, bool sucesso);
    Q_INVOKABLE void aoUrlMudou(const QString &abaCaminho, const QString &urlAtual, bool podeVoltar, bool podeAvancar);
    Q_INVOKABLE void aoProcessoTerminado(const QString &abaCaminho);
    Q_INVOKABLE void aoRespostaCinema(const QString &abaCaminho, bool ativou);
    Q_INVOKABLE void aoAvatarExtraido(const QString &resultado);
    Q_INVOKABLE void aoResultadoJsDepurar(const QString &texto);
    Q_INVOKABLE void aoFotoDepurarPronta(const QString &caminhoPng);
    Q_INVOKABLE void aoEstadoDepurarColetado(const QString &destinoTxt, const QVariantList &snapshotsAbas);

    Q_INVOKABLE void notificarDimensoesConteudo(double larguraPx, double alturaBarraPx);
    Q_INVOKABLE void aoMovimentoTopoCinema();

    Q_INVOKABLE QObject *ponteDaAba(const QString &abaCaminho);
    Q_INVOKABLE int iniciarNavegacaoSpa(const QString &abaCaminho, const QString &caminhoAlvo);

    void abrirUrlInicialSeInterna(const QString &urlStr);

signals:
    void abaAtualChanged();
    void abasChanged();
    void abasInstanciadasChanged();
    void temaChanged();
    void semRecomendacoesChanged();
    void zoomChanged();
    void modoPreCarregarChanged();
    void idiomaChanged();
    void modoCinemaChanged();
    void controlesCinemaVisiveisChanged();
    void navegacaoEstadoChanged();
    void fotoContaFonteChanged();
    void ambienteChanged();
    void tamanhoJanelaChanged();

    void carregarUrlNaAba(const QString &abaCaminho, const QString &url);
    void recarregarAba(const QString &abaCaminho);
    void executarJsNaAba(const QString &abaCaminho, const QString &js);
    void executarJsEmTodas(const QString &js, bool incluirMusica);
    void pedirVoltarNaAba(const QString &abaCaminho);
    void pedirAvancarNaAba(const QString &abaCaminho);
    void pedirEntrarCinemaNaAba(const QString &abaCaminho);
    void pedirVoltarInicioAba(const QString &abaCaminho, int reqId);
    void pedirExtrairAvatar(const QString &abaCaminho);
    void pedirAlternarTelaCheiaJanela();
    void pedirFocarAbaAtiva();
    void pedirExecutarJsDepurar(const QString &js);
    void pedirFotoDepurar(const QString &destinoPng);
    void pedirEstadoDepurar(const QString &destinoTxt);

private:
    struct EstadoAba {
        QUrl urlAtual;
        bool carregando = true;
        bool podeVoltar = false;
        bool podeAvancar = false;
    };

    struct PedidoSpa {
        QString abaCaminho;
        QString caminhoAlvo;
    };

    void aplicarZoom(double novoZoom);
    void atualizarScriptsPerfil();
    void abrirForaDoApp(const QUrl &url);
    void voltarAoInicioDaAba(const QString &caminho);
    void aoMensagemDaPonte(const QString &abaCaminho, const QVariantMap &msg);
    void aoNavegacaoSpaConcluida(const QString &abaCaminho, int reqId, bool ok);

    void comecarPreCarregamento();
    void proximaPre();
    void descartarAba(const QString &caminho);
    void atualizarAbasPorTras();
    void avisarAlturaDaBarra(bool forcar, const QString &abaEspecifica = {});

    void ligarDepuracao();
    void verificarDepuracao();
    static bool gravarArquivoAtomico(const QString &caminho, const QByteArray &conteudo);

    Ajustes &m_ajustes;
    std::shared_ptr<CacheAvatar> m_cacheAvatar;
    PerfilWeb *m_perfilWeb = nullptr;
    QNetworkAccessManager m_rede;

    QString m_abaAtual;
    QStringList m_abasOcultas;
    QStringList m_abasInstanciadas;
    QHash<QString, EstadoAba> m_estadosAbas;
    QHash<QString, PonteWeb *> m_pontes;
    QSet<QString> m_caidas;

    QStringList m_filaPre;
    QString m_carregandoPre;
    bool m_comecouPre = false;
    QTimer m_timerTimeoutPre;
    QTimer m_timerAtualizarPorTras;

    bool m_temaClaro = false;
    bool m_semRecomendacoes = false;
    double m_zoom = 1.0;
    QString m_modoPreCarregar;
    QString m_idiomaSalvo;
    textos::Idioma m_idiomaAtivo = textos::Idioma::Pt;
    int m_revisaoIdioma = 0;

    bool m_modoCinema = false;
    bool m_controlesCinemaVisiveis = true;
    QElapsedTimer m_relogioTopoCinema;

    QString m_fotoContaUrl;
    int m_fotoContaRev = 0;

    bool m_semBordaCSD = true;
    bool m_mostrarBotoesJanela = false;
    bool m_semWebEngine = false;
    int m_larguraSalva = 1440;
    int m_alturaSalva = 900;

    double m_ultimaLarguraPx = 1440.0;
    double m_ultimaAlturaBarraPx = 52.0;
    QString m_ultimoAvisoBarra;

    int m_proximoReqSpa = 1;
    QHash<int, PedidoSpa> m_pedidosSpa;

    QString m_pastaDepurar;
    QTimer m_timerDepurar;
};

} // namespace brisa
