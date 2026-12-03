#pragma once

#include <QByteArray>
#include <QSettings>
#include <QString>
#include <QStringList>

namespace brisa {

class Ajustes {
public:
    explicit Ajustes(const QString &caminhoArquivo = {});

    QString caminhoArquivo() const;

    bool temaClaro() const;
    void definirTemaClaro(bool claro);

    bool semRecomendacoes() const;
    void definirSemRecomendacoes(bool sem);

    double zoom() const;
    void definirZoom(double zoom);

    QString modoPreCarregar() const;
    void definirModoPreCarregar(const QString &modo);

    QStringList abasOcultas() const;
    void definirAbasOcultas(const QStringList &ocultas);

    QString idioma() const;
    void definirIdioma(const QString &codigo);

    QByteArray fotoConta() const;
    void definirFotoConta(const QByteArray &dados);
    void limparFotoConta();

    int larguraJanela() const;
    int alturaJanela() const;
    void definirTamanhoJanela(int largura, int altura);

    static QString caminhoConfigPadrao();
    static QString caminhoDadosPerfil();
    static QString caminhoCacheWeb();

private:
    QSettings m_cfg;
};

} // namespace brisa
