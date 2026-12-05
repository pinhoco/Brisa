#pragma once

#include <QHash>
#include <QString>
#include <QStringList>
#include <QVariantMap>

namespace brisa::textos {

enum class Idioma {
    Pt,
    En,
    Es,
};

struct EntradaTraducao {
    QString en;
    QString es;
};

QString codigoIdioma(Idioma idioma);
QString nomeNativoIdioma(Idioma idioma);

Idioma resolverIdioma(const QString &escolhaSalva, const QStringList &preferidosSistema);
QStringList idiomasPreferidosDoSistema(const QString &caminhoIdiomaOmarchy = {});

const QHash<QString, EntradaTraducao> &catalogoTraducoes();
QString traduzir(const QString &chavePt, Idioma idioma);

QVariantMap textosDaPagina(Idioma idioma);
QString textosDaPaginaJson(Idioma idioma);
QString citarStringJs(const QString &texto);

QString formatarLegendaPrincipais(const QStringList &nomesPrincipais, Idioma idioma);

} // namespace brisa::textos
