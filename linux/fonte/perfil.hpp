#pragma once

#include "textos.hpp"

#include <QObject>
#include <QQuickWebEngineProfile>
#include <QString>
#include <QTimer>

#include <functional>

namespace brisa {

// Configura o QQuickWebEngineProfile persistente compartilhado por todas as abas:
// caminhos XDG, identidade nativa consistente do QtWebEngine para login Google
// (sem spoofing conflitante com Sec-CH-UA), user scripts (window.chrome.app,
// qwebchannel isolado em ApplicationWorld, shim webkit só em youtube.com,
// web/estilo.css, web/tela.js e YouTube Music) e sincronização do cookie PREF (hl=).
class PerfilWeb : public QObject {
    Q_OBJECT

public:
    explicit PerfilWeb(const QString &caminhoDados,
                       const QString &caminhoCache,
                       QObject *parent = nullptr);

    QQuickWebEngineProfile *perfil() const { return m_perfil; }

    void atualizarScripts(bool temaClaro, bool semRecomendacoes, textos::Idioma idioma);
    void atualizarIdiomaHttp(const QString &idiomaSalvo);
    void sincronizarCookieIdioma(const QString &idiomaSalvo, std::function<void()> aoConcluir = {});

private:
    static QString lerRecursoTexto(const QString &caminhoQrc);
    static QString montarScriptPonteCanal(const QString &tokenPonte);
    static QString montarScriptPonteMundo(const QString &tokenPonte);
    static QString montarScriptTela(bool temaClaro, bool semRecomendacoes, textos::Idioma idioma);
    static QString montarScriptMusica();
    static QString regiaoSistemaAtual();

    bool aplicarCookiePrefSeNecessario(const QString &valorExistente, const QString &idiomaSalvo);
    void concluirCallbackCookie();

    QQuickWebEngineProfile *m_perfil = nullptr;
    QString m_tokenPonte;
    QString m_valorPrefAtual;
    QString m_idiomaCookieAlvo = QStringLiteral("auto");
    bool m_cookiesIniciaisProntos = false;
    bool m_sincronizacaoInicialPendente = false;
    bool m_aguardandoCommitCookie = false;
    QString m_valorPrefEsperado;
    std::function<void()> m_callbackCookiePendente;
    QTimer m_timerCookiesIniciais;
    QTimer m_timerCommitCookie;
};

} // namespace brisa
