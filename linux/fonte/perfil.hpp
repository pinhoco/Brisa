#pragma once

#include "textos.hpp"

#include <QObject>
#include <QQuickWebEngineProfile>
#include <QString>
#include <QTimer>

#include <functional>

namespace brisa {

// Configura o QQuickWebEngineProfile persistente compartilhado por todas as abas:
// caminhos XDG, User-Agent e Client Hints sem o token QtWebEngine, user scripts
// (qwebchannel + shim webkit + web/estilo.css + web/tela.js + YouTube Music) e
// sincronização do cookie PREF (hl=) do YouTube.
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
    static QString montarScriptPonte();
    static QString montarScriptTela(bool temaClaro, bool semRecomendacoes, textos::Idioma idioma);
    static QString montarScriptMusica();
    static QString regiaoSistemaAtual();

    bool aplicarCookiePrefSeNecessario(const QString &valorExistente, const QString &idiomaSalvo);
    void concluirCallbackCookie();

    QQuickWebEngineProfile *m_perfil = nullptr;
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
