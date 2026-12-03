#include "provedores.hpp"

#include <QByteArray>
#include <QFile>
#include <QMutexLocker>
#include <QPainter>
#include <QPainterPath>
#include <QRegularExpression>
#include <QSvgRenderer>

#include <algorithm>

namespace brisa {

namespace {

bool nomeIconeValido(const QString &nome) {
    static const QRegularExpression kReNome(QStringLiteral("^[a-z0-9-]+$"));
    return kReNome.match(nome).hasMatch();
}

bool corHexValida(const QString &hex) {
    static const QRegularExpression kReCor(QStringLiteral("^([0-9a-fA-F]{3}|[0-9a-fA-F]{6}|[0-9a-fA-F]{8})$"));
    return kReCor.match(hex).hasMatch();
}

} // namespace

QImage CacheAvatar::criarCircular(const QImage &origem, int ladoPx) {
    if (origem.isNull() || ladoPx <= 0)
        return {};

    const int ladoCorte = std::min(origem.width(), origem.height());
    const int x = (origem.width() - ladoCorte) / 2;
    const int y = (origem.height() - ladoCorte) / 2;
    const QImage quadrado = origem.copy(x, y, ladoCorte, ladoCorte)
                                .scaled(ladoPx, ladoPx, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);

    QImage resultado(ladoPx, ladoPx, QImage::Format_ARGB32_Premultiplied);
    resultado.fill(Qt::transparent);

    QPainter pintor(&resultado);
    pintor.setRenderHint(QPainter::Antialiasing, true);
    pintor.setRenderHint(QPainter::SmoothPixmapTransform, true);

    QPainterPath recorte;
    recorte.addEllipse(0.0, 0.0, static_cast<qreal>(ladoPx), static_cast<qreal>(ladoPx));
    pintor.setClipPath(recorte);
    pintor.drawImage(0, 0, quadrado);
    return resultado;
}

void CacheAvatar::definir(const QImage &imagemOriginal) {
    const QImage circular = criarCircular(imagemOriginal, 96);
    QMutexLocker trava(&m_mutex);
    m_imagemCircular = circular;
}

void CacheAvatar::limpar() {
    QMutexLocker trava(&m_mutex);
    m_imagemCircular = {};
}

bool CacheAvatar::possuiImagem() const {
    QMutexLocker trava(&m_mutex);
    return !m_imagemCircular.isNull();
}

QImage CacheAvatar::obter(const QSize &tamanhoSolicitado) const {
    QMutexLocker trava(&m_mutex);
    if (m_imagemCircular.isNull())
        return {};

    if (tamanhoSolicitado.isValid() && tamanhoSolicitado.width() > 0 && tamanhoSolicitado.height() > 0) {
        const int lado = std::clamp(std::max(tamanhoSolicitado.width(), tamanhoSolicitado.height()), 16, 256);
        if (lado != m_imagemCircular.width()) {
            return m_imagemCircular.scaled(lado, lado, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        }
    }
    return m_imagemCircular;
}

ProvedorIcones::ProvedorIcones()
    : QQuickImageProvider(QQuickImageProvider::Image) {}

QImage ProvedorIcones::requestImage(const QString &id, QSize *size, const QSize &requestedSize) {
    const qsizetype barra = id.indexOf(QLatin1Char('/'));
    const QString nome = (barra >= 0) ? id.left(barra) : id;
    QString corHex = (barra >= 0) ? id.mid(barra + 1) : QStringLiteral("f5f5f7");
    if (corHex.startsWith(QLatin1Char('#')))
        corHex.remove(0, 1);
    if (!corHexValida(corHex))
        corHex = QStringLiteral("f5f5f7");

    int largura = (requestedSize.isValid() && requestedSize.width() > 0) ? requestedSize.width() : 32;
    int altura = (requestedSize.isValid() && requestedSize.height() > 0) ? requestedSize.height() : 32;
    largura = std::clamp(largura, 8, 512);
    altura = std::clamp(altura, 8, 512);

    QImage imagem(largura, altura, QImage::Format_ARGB32_Premultiplied);
    imagem.fill(Qt::transparent);

    if (nomeIconeValido(nome)) {
        QFile arquivo(QStringLiteral(":/brisa/icones/") + nome + QStringLiteral(".svg"));
        if (arquivo.open(QIODevice::ReadOnly)) {
            QByteArray svg = arquivo.readAll();
            svg.replace("currentColor", QByteArray("#") + corHex.toLatin1());

            QSvgRenderer renderizador(svg);
            if (renderizador.isValid()) {
                QPainter pintor(&imagem);
                pintor.setRenderHint(QPainter::Antialiasing, true);
                pintor.setRenderHint(QPainter::SmoothPixmapTransform, true);
                renderizador.render(&pintor, QRectF(0.0, 0.0, largura, altura));
            }
        }
    }

    if (size != nullptr)
        *size = imagem.size();
    return imagem;
}

ProvedorAvatar::ProvedorAvatar(std::shared_ptr<CacheAvatar> cache)
    : QQuickImageProvider(QQuickImageProvider::Image)
    , m_cache(std::move(cache)) {}

QImage ProvedorAvatar::requestImage(const QString &id, QSize *size, const QSize &requestedSize) {
    Q_UNUSED(id);
    QImage img = m_cache ? m_cache->obter(requestedSize) : QImage{};
    if (img.isNull()) {
        img = QImage(1, 1, QImage::Format_ARGB32_Premultiplied);
        img.fill(Qt::transparent);
    }
    if (size != nullptr)
        *size = img.size();
    return img;
}

} // namespace brisa
