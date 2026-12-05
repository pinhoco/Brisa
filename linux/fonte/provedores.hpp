#pragma once

#include <QImage>
#include <QMutex>
#include <QQuickImageProvider>
#include <QSize>
#include <QString>

#include <memory>

namespace brisa {

class CacheAvatar {
public:
    void definir(const QImage &imagemOriginal);
    void limpar();
    bool possuiImagem() const;
    QImage obter(const QSize &tamanhoSolicitado) const;

    static QImage criarCircular(const QImage &origem, int ladoPx = 96);

private:
    mutable QMutex m_mutex;
    QImage m_imagemCircular;
};

// Renderiza os ícones monocromáticos SVG em :/brisa/icones/<nome>.svg
// substituindo currentColor pela cor hex fornecida em image://icone/<nome>/<corHexSemHash>.
class ProvedorIcones : public QQuickImageProvider {
public:
    ProvedorIcones();

    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override;
};

// Entrega o avatar circular da conta do Google em image://avatar/<rev>.
class ProvedorAvatar : public QQuickImageProvider {
public:
    explicit ProvedorAvatar(std::shared_ptr<CacheAvatar> cache);

    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override;

private:
    std::shared_ptr<CacheAvatar> m_cache;
};

} // namespace brisa
