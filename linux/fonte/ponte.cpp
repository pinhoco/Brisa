#include "ponte.hpp"

namespace brisa {

PonteWeb::PonteWeb(QString abaCaminho, QObject *parent)
    : QObject(parent)
    , m_abaCaminho(std::move(abaCaminho)) {
    setObjectName(QStringLiteral("brisaPonte"));
}

void PonteWeb::enviar(const QVariantMap &msg) {
    emit mensagemRecebida(m_abaCaminho, msg);
}

void PonteWeb::navegarPronto(int reqId, bool ok) {
    emit navegacaoConcluida(m_abaCaminho, reqId, ok);
}

} // namespace brisa
