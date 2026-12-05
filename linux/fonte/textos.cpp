#include "textos.hpp"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>

namespace brisa::textos {

QString codigoIdioma(Idioma idioma) {
    switch (idioma) {
    case Idioma::Pt: return QStringLiteral("pt");
    case Idioma::En: return QStringLiteral("en");
    case Idioma::Es: return QStringLiteral("es");
    }
    return QStringLiteral("en");
}

QString nomeNativoIdioma(Idioma idioma) {
    switch (idioma) {
    case Idioma::Pt: return QStringLiteral("Português");
    case Idioma::En: return QStringLiteral("English");
    case Idioma::Es: return QStringLiteral("Español");
    }
    return QStringLiteral("English");
}

Idioma resolverIdioma(const QString &escolhaSalva, const QStringList &preferidosSistema) {
    if (escolhaSalva == QStringLiteral("pt"))
        return Idioma::Pt;
    if (escolhaSalva == QStringLiteral("en"))
        return Idioma::En;
    if (escolhaSalva == QStringLiteral("es"))
        return Idioma::Es;

    for (const QString &item : preferidosSistema) {
        const QString limpo = item.trimmed().toLower();
        if (limpo.isEmpty() || limpo == QStringLiteral("c") || limpo == QStringLiteral("posix"))
            continue;
        if (limpo.startsWith(QStringLiteral("pt")))
            return Idioma::Pt;
        if (limpo.startsWith(QStringLiteral("es")))
            return Idioma::Es;
        return Idioma::En;
    }
    return Idioma::En;
}

QStringList idiomasPreferidosDoSistema(const QString &caminhoIdiomaOmarchy) {
    QStringList lista;

    const QString caminho = caminhoIdiomaOmarchy.isEmpty()
        ? QDir::homePath() + QStringLiteral("/.config/omarchy/language")
        : caminhoIdiomaOmarchy;
    if (QFile arquivo(caminho); arquivo.open(QIODevice::ReadOnly | QIODevice::Text)) {
        const QString linha = QString::fromUtf8(arquivo.readLine()).trimmed();
        if (!linha.isEmpty())
            lista.append(linha);
    }

    for (const QString &env : {qEnvironmentVariable("LC_ALL"), qEnvironmentVariable("LANG")}) {
        const QString limpo = env.section(QLatin1Char('.'), 0, 0).trimmed();
        if (!limpo.isEmpty() && !lista.contains(limpo))
            lista.append(limpo);
    }

    for (const QString &uiLang : QLocale::system().uiLanguages()) {
        const QString limpo = uiLang.trimmed();
        if (!limpo.isEmpty() && !lista.contains(limpo))
            lista.append(limpo);
    }
    return lista;
}

const QHash<QString, EntradaTraducao> &catalogoTraducoes() {
    static const QHash<QString, EntradaTraducao> kCatalogo = {
        // abas (1:1 com fonte/Textos.swift)
        {QStringLiteral("Inscrições"), {QStringLiteral("Subscriptions"), QStringLiteral("Suscripciones")}},
        {QStringLiteral("Assistir mais tarde"), {QStringLiteral("Watch later"), QStringLiteral("Ver más tarde")}},
        {QStringLiteral("Indicações"), {QStringLiteral("Recommended"), QStringLiteral("Recomendados")}},
        {QStringLiteral("Histórico"), {QStringLiteral("History"), QStringLiteral("Historial")}},
        {QStringLiteral("Playlists"), {QStringLiteral("Playlists"), QStringLiteral("Listas")}},
        {QStringLiteral("Canais"), {QStringLiteral("Channels"), QStringLiteral("Canales")}},
        {QStringLiteral("Música"), {QStringLiteral("Music"), QStringLiteral("Música")}},
        {QStringLiteral("Inscrições fica sempre na barra"),
         {QStringLiteral("Subscriptions always stays in the bar"), QStringLiteral("Suscripciones siempre queda en la barra")}},

        // barra de cima
        {QStringLiteral("Voltar"), {QStringLiteral("Back"), QStringLiteral("Atrás")}},
        {QStringLiteral("Avançar"), {QStringLiteral("Forward"), QStringLiteral("Adelante")}},
        {QStringLiteral("Navegar"), {QStringLiteral("Navigate"), QStringLiteral("Navegar")}},
        {QStringLiteral("Seções"), {QStringLiteral("Sections"), QStringLiteral("Secciones")}},
        {QStringLiteral("Buscar no YouTube"), {QStringLiteral("Search YouTube"), QStringLiteral("Buscar en YouTube")}},
        {QStringLiteral("Buscar no YouTube Music"), {QStringLiteral("Search YouTube Music"), QStringLiteral("Buscar en YouTube Music")}},
        {QStringLiteral("Modo cinema"), {QStringLiteral("Cinema mode"), QStringLiteral("Modo cine")}},
        {QStringLiteral("Modo cinema: só o vídeo na janela (⌘⇧C)"),
         {QStringLiteral("Cinema mode: just the video in the window (⌘⇧C)"),
          QStringLiteral("Modo cine: solo el video en la ventana (⌘⇧C)")}},
        {QStringLiteral("Modo cinema: só o vídeo na janela (Ctrl+Shift+C)"),
         {QStringLiteral("Cinema mode: video only in the window (Ctrl+Shift+C)"),
          QStringLiteral("Modo cine: solo el video en la ventana (Ctrl+Shift+C)")}},
        {QStringLiteral("Tema"), {QStringLiteral("Theme"), QStringLiteral("Tema")}},
        {QStringLiteral("Alternar modo claro e escuro"),
         {QStringLiteral("Switch between light and dark mode"), QStringLiteral("Cambiar entre modo claro y oscuro")}},
        {QStringLiteral("Conta"), {QStringLiteral("Account"), QStringLiteral("Cuenta")}},

        // menu da conta
        {QStringLiteral("Conta do YouTube"), {QStringLiteral("YouTube account"), QStringLiteral("Cuenta de YouTube")}},
        {QStringLiteral("Entrar na conta do Google"), {QStringLiteral("Sign in with Google"), QStringLiteral("Iniciar sesión con Google")}},
        {QStringLiteral("Trocar de conta"), {QStringLiteral("Switch account"), QStringLiteral("Cambiar de cuenta")}},
        {QStringLiteral("Notificações"), {QStringLiteral("Notifications"), QStringLiteral("Notificaciones")}},
        {QStringLiteral("Configurações do YouTube"), {QStringLiteral("YouTube settings"), QStringLiteral("Configuración de YouTube")}},
        {QStringLiteral("Sair da conta"), {QStringLiteral("Sign out"), QStringLiteral("Cerrar sesión")}},

        // ajustes do app
        {QStringLiteral("Ajustes do app"), {QStringLiteral("App settings"), QStringLiteral("Ajustes de la app")}},
        {QStringLiteral("Abas na barra"), {QStringLiteral("Tabs in the bar"), QStringLiteral("Pestañas en la barra")}},
        {QStringLiteral("Escuro"), {QStringLiteral("Dark"), QStringLiteral("Oscuro")}},
        {QStringLiteral("Claro"), {QStringLiteral("Light"), QStringLiteral("Claro")}},
        {QStringLiteral("Recomendações ao lado dos comentários"),
         {QStringLiteral("Recommendations next to comments"), QStringLiteral("Recomendaciones junto a los comentarios")}},
        {QStringLiteral("Tamanho: %d%%"), {QStringLiteral("Size: %d%%"), QStringLiteral("Tamaño: %d%%")}},
        {QStringLiteral("Tamanho: %1%"), {QStringLiteral("Size: %1%"), QStringLiteral("Tamaño: %1%")}},
        {QStringLiteral("Aumentar"), {QStringLiteral("Zoom In"), QStringLiteral("Ampliar")}},
        {QStringLiteral("Diminuir"), {QStringLiteral("Zoom Out"), QStringLiteral("Reducir")}},
        {QStringLiteral("Tamanho normal"), {QStringLiteral("Actual Size"), QStringLiteral("Tamaño real")}},
        {QStringLiteral("Tamanho da interface"), {QStringLiteral("Interface size"), QStringLiteral("Tamaño de la interfaz")}},
        {QStringLiteral("Desligado (carrega ao clicar)"),
         {QStringLiteral("Off (loads when clicked)"), QStringLiteral("Desactivado (carga al hacer clic)")}},
        {QStringLiteral("Principais"), {QStringLiteral("Main tabs"), QStringLiteral("Principales")}},
        {QStringLiteral("e"), {QStringLiteral("and"), QStringLiteral("y")}},
        {QStringLiteral("Todas as abas"), {QStringLiteral("All tabs"), QStringLiteral("Todas las pestañas")}},
        {QStringLiteral("Cada aba carregada usa uns 400 a 650 MB de memória"),
         {QStringLiteral("Each loaded tab uses about 400 to 650 MB of memory"),
          QStringLiteral("Cada pestaña cargada usa unos 400 a 650 MB de memoria")}},
        {QStringLiteral("Pré-carregar abas"), {QStringLiteral("Preload tabs"), QStringLiteral("Precargar pestañas")}},
        {QStringLiteral("Idioma"), {QStringLiteral("Language"), QStringLiteral("Idioma")}},
        {QStringLiteral("Automático (do Mac)"),
         {QStringLiteral("Automatic (Mac language)"), QStringLiteral("Automático (idioma del Mac)")}},
        {QStringLiteral("Automático (do sistema)"),
         {QStringLiteral("Automatic (system)"), QStringLiteral("Automático (del sistema)")}},

        // menus de cima (mantidos do Textos.swift) + controles de janela no Linux
        {QStringLiteral("Sobre o Brisa"), {QStringLiteral("About Brisa"), QStringLiteral("Acerca de Brisa")}},
        {QStringLiteral("Ocultar Brisa"), {QStringLiteral("Hide Brisa"), QStringLiteral("Ocultar Brisa")}},
        {QStringLiteral("Ocultar Outros"), {QStringLiteral("Hide Others"), QStringLiteral("Ocultar otros")}},
        {QStringLiteral("Encerrar Brisa"), {QStringLiteral("Quit Brisa"), QStringLiteral("Salir de Brisa")}},
        {QStringLiteral("Editar"), {QStringLiteral("Edit"), QStringLiteral("Edición")}},
        {QStringLiteral("Desfazer"), {QStringLiteral("Undo"), QStringLiteral("Deshacer")}},
        {QStringLiteral("Refazer"), {QStringLiteral("Redo"), QStringLiteral("Rehacer")}},
        {QStringLiteral("Recortar"), {QStringLiteral("Cut"), QStringLiteral("Cortar")}},
        {QStringLiteral("Copiar"), {QStringLiteral("Copy"), QStringLiteral("Copiar")}},
        {QStringLiteral("Colar"), {QStringLiteral("Paste"), QStringLiteral("Pegar")}},
        {QStringLiteral("Selecionar Tudo"), {QStringLiteral("Select All"), QStringLiteral("Seleccionar todo")}},
        {QStringLiteral("Visualizar"), {QStringLiteral("View"), QStringLiteral("Visualización")}},
        {QStringLiteral("Abas na Barra"), {QStringLiteral("Tabs in Bar"), QStringLiteral("Pestañas en la barra")}},
        {QStringLiteral("Modo Cinema"), {QStringLiteral("Cinema Mode"), QStringLiteral("Modo cine")}},
        {QStringLiteral("Tamanho Real"), {QStringLiteral("Actual Size"), QStringLiteral("Tamaño real")}},
        {QStringLiteral("Recarregar"), {QStringLiteral("Reload"), QStringLiteral("Volver a cargar")}},
        {QStringLiteral("Tela Cheia"), {QStringLiteral("Enter Full Screen"), QStringLiteral("Pantalla completa")}},
        {QStringLiteral("Janela"), {QStringLiteral("Window"), QStringLiteral("Ventana")}},
        {QStringLiteral("Minimizar"), {QStringLiteral("Minimize"), QStringLiteral("Minimizar")}},
        {QStringLiteral("Maximizar"), {QStringLiteral("Maximize"), QStringLiteral("Maximizar")}},
        {QStringLiteral("Restaurar"), {QStringLiteral("Restore"), QStringLiteral("Restaurar")}},
        {QStringLiteral("Fechar"), {QStringLiteral("Close"), QStringLiteral("Cerrar")}},
        {QStringLiteral("Limpar"), {QStringLiteral("Clear"), QStringLiteral("Limpiar")}},
        {QStringLiteral("Zoom"), {QStringLiteral("Zoom"), QStringLiteral("Zoom")}},
    };
    return kCatalogo;
}

QString traduzir(const QString &chavePt, Idioma idioma) {
    if (idioma == Idioma::Pt)
        return chavePt;
    const auto &catalogo = catalogoTraducoes();
    const auto it = catalogo.constFind(chavePt);
    if (it == catalogo.constEnd())
        return chavePt;
    return idioma == Idioma::En ? it->en : it->es;
}

QVariantMap textosDaPagina(Idioma idioma) {
    switch (idioma) {
    case Idioma::Pt:
        return {
            {QStringLiteral("aSeguir"), QStringLiteral("A seguir")},
            {QStringLiteral("avancar"), QStringLiteral("Avançar 10 segundos (→)")},
            {QStringLiteral("sair"), QStringLiteral("Sair do modo cinema (Esc)")},
            {QStringLiteral("tocar"), QStringLiteral("Tocar ou pausar (espaço)")},
            {QStringLiteral("voltar"), QStringLiteral("Voltar 10 segundos (←)")},
        };
    case Idioma::En:
        return {
            {QStringLiteral("aSeguir"), QStringLiteral("Up next")},
            {QStringLiteral("avancar"), QStringLiteral("Forward 10 seconds (→)")},
            {QStringLiteral("sair"), QStringLiteral("Exit cinema mode (Esc)")},
            {QStringLiteral("tocar"), QStringLiteral("Play or pause (space)")},
            {QStringLiteral("voltar"), QStringLiteral("Back 10 seconds (←)")},
        };
    case Idioma::Es:
        return {
            {QStringLiteral("aSeguir"), QStringLiteral("A continuación")},
            {QStringLiteral("avancar"), QStringLiteral("Adelante 10 segundos (→)")},
            {QStringLiteral("sair"), QStringLiteral("Salir del modo cine (Esc)")},
            {QStringLiteral("tocar"), QStringLiteral("Reproducir o pausar (espacio)")},
            {QStringLiteral("voltar"), QStringLiteral("Atrás 10 segundos (←)")},
        };
    }
    return {};
}

QString textosDaPaginaJson(Idioma idioma) {
    const QJsonObject obj = QJsonObject::fromVariantMap(textosDaPagina(idioma));
    return QString::fromUtf8(QJsonDocument(obj).toJson(QJsonDocument::Compact));
}

QString citarStringJs(const QString &texto) {
    const QJsonArray arr{texto};
    QString json = QString::fromUtf8(QJsonDocument(arr).toJson(QJsonDocument::Compact));
    if (json.size() >= 2 && json.front() == QLatin1Char('[') && json.back() == QLatin1Char(']'))
        json = json.mid(1, json.size() - 2);
    // Escapa separadores de linha Unicode para segurança em parsers JS estritos.
    json.replace(QChar(0x2028), QStringLiteral("\\u2028"));
    json.replace(QChar(0x2029), QStringLiteral("\\u2029"));
    return json;
}

QString formatarLegendaPrincipais(const QStringList &nomesPrincipais, Idioma idioma) {
    const QString titulo = traduzir(QStringLiteral("Principais"), idioma);
    if (nomesPrincipais.isEmpty())
        return titulo;
    if (nomesPrincipais.size() == 1)
        return titulo + QStringLiteral(" (") + nomesPrincipais.first() + QLatin1Char(')');

    const QStringList inicio = nomesPrincipais.mid(0, nomesPrincipais.size() - 1);
    return titulo + QStringLiteral(" (") + inicio.join(QStringLiteral(", "))
        + QLatin1Char(' ') + traduzir(QStringLiteral("e"), idioma) + QLatin1Char(' ')
        + nomesPrincipais.last() + QLatin1Char(')');
}

} // namespace brisa::textos
