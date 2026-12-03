#include "ajustes.hpp"
#include "regras.hpp"

#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>

#include <algorithm>

namespace brisa {

namespace {

QString garantirPastaPai(const QString &arquivo) {
    const QFileInfo info(arquivo);
    QDir().mkpath(info.absolutePath());
    return arquivo;
}

} // namespace

Ajustes::Ajustes(const QString &caminhoArquivo)
    : m_cfg(garantirPastaPai(caminhoArquivo.isEmpty() ? caminhoConfigPadrao() : caminhoArquivo),
            QSettings::IniFormat) {}

QString Ajustes::caminhoArquivo() const {
    return m_cfg.fileName();
}

bool Ajustes::temaClaro() const {
    return m_cfg.value(QStringLiteral("temaClaro"), false).toBool();
}

void Ajustes::definirTemaClaro(bool claro) {
    m_cfg.setValue(QStringLiteral("temaClaro"), claro);
    m_cfg.sync();
}

bool Ajustes::semRecomendacoes() const {
    return m_cfg.value(QStringLiteral("semRecomendacoes"), false).toBool();
}

void Ajustes::definirSemRecomendacoes(bool sem) {
    m_cfg.setValue(QStringLiteral("semRecomendacoes"), sem);
    m_cfg.sync();
}

double Ajustes::zoom() const {
    return regras::zoomInicial(m_cfg.value(QStringLiteral("zoom"), 0.0).toDouble());
}

void Ajustes::definirZoom(double zoom) {
    m_cfg.setValue(QStringLiteral("zoom"), regras::limitarZoom(zoom));
    m_cfg.sync();
}

QString Ajustes::modoPreCarregar() const {
    const QString valor = m_cfg.value(QStringLiteral("preCarregar"), QStringLiteral("desligado")).toString();
    if (valor == QStringLiteral("desligado")
        || valor == QStringLiteral("principais")
        || valor == QStringLiteral("todas")) {
        return valor;
    }
    return QStringLiteral("desligado");
}

void Ajustes::definirModoPreCarregar(const QString &modo) {
    if (modo != QStringLiteral("desligado")
        && modo != QStringLiteral("principais")
        && modo != QStringLiteral("todas")) {
        return;
    }
    m_cfg.setValue(QStringLiteral("preCarregar"), modo);
    m_cfg.sync();
}

QStringList Ajustes::abasOcultas() const {
    return regras::normalizarAbasOcultas(m_cfg.value(QStringLiteral("abasOcultas")).toStringList());
}

void Ajustes::definirAbasOcultas(const QStringList &ocultas) {
    const QStringList norm = regras::normalizarAbasOcultas(ocultas);
    if (norm.isEmpty())
        m_cfg.remove(QStringLiteral("abasOcultas"));
    else
        m_cfg.setValue(QStringLiteral("abasOcultas"), norm);
    m_cfg.sync();
}

QString Ajustes::idioma() const {
    const QString valor = m_cfg.value(QStringLiteral("idioma")).toString();
    if (valor == QStringLiteral("pt")
        || valor == QStringLiteral("en")
        || valor == QStringLiteral("es")) {
        return valor;
    }
    return QStringLiteral("auto");
}

void Ajustes::definirIdioma(const QString &codigo) {
    if (codigo == QStringLiteral("pt")
        || codigo == QStringLiteral("en")
        || codigo == QStringLiteral("es")) {
        m_cfg.setValue(QStringLiteral("idioma"), codigo);
    } else {
        m_cfg.remove(QStringLiteral("idioma"));
    }
    m_cfg.sync();
}

QByteArray Ajustes::fotoConta() const {
    const QString b64 = m_cfg.value(QStringLiteral("fotoConta")).toString();
    if (b64.isEmpty())
        return {};
    return QByteArray::fromBase64(b64.toLatin1());
}

void Ajustes::definirFotoConta(const QByteArray &dados) {
    if (dados.isEmpty()) {
        limparFotoConta();
        return;
    }
    m_cfg.setValue(QStringLiteral("fotoConta"), QString::fromLatin1(dados.toBase64()));
    m_cfg.sync();
}

void Ajustes::limparFotoConta() {
    m_cfg.remove(QStringLiteral("fotoConta"));
    m_cfg.sync();
}

int Ajustes::larguraJanela() const {
    return std::max(820, m_cfg.value(QStringLiteral("janelaLargura"), 1440).toInt());
}

int Ajustes::alturaJanela() const {
    return std::max(560, m_cfg.value(QStringLiteral("janelaAltura"), 900).toInt());
}

void Ajustes::definirTamanhoJanela(int largura, int altura) {
    if (largura < 820 || altura < 560)
        return;
    m_cfg.setValue(QStringLiteral("janelaLargura"), largura);
    m_cfg.setValue(QStringLiteral("janelaAltura"), altura);
    m_cfg.sync();
}

QString Ajustes::caminhoConfigPadrao() {
    const QString base = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
    return base + QStringLiteral("/brisa/brisa.conf");
}

QString Ajustes::caminhoDadosPerfil() {
    const QString base = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
    return base + QStringLiteral("/brisa/perfil");
}

QString Ajustes::caminhoCacheWeb() {
    const QString base = QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation);
    return base + QStringLiteral("/brisa/web");
}

} // namespace brisa
