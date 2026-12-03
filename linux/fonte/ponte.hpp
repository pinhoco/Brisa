#pragma once

#include <QObject>
#include <QString>
#include <QVariantMap>

namespace brisa {

// Objeto exposto ao QWebChannel de cada aba como "brisaPonte".
// Carrega o caminho da aba de origem para impedir que abas em segundo plano
// alterem o estado da janela (ex.: sair do modo cinema ou alternar controles).
class PonteWeb : public QObject {
    Q_OBJECT

public:
    explicit PonteWeb(QString abaCaminho, QObject *parent = nullptr);

    QString abaCaminho() const { return m_abaCaminho; }

    Q_INVOKABLE void enviar(const QVariantMap &msg);
    Q_INVOKABLE void navegarPronto(int reqId, bool ok);

signals:
    void mensagemRecebida(const QString &abaCaminho, const QVariantMap &msg);
    void navegacaoConcluida(const QString &abaCaminho, int reqId, bool ok);

private:
    QString m_abaCaminho;
};

} // namespace brisa
