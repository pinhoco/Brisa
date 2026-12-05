#include "ajustes.hpp"
#include "controlador.hpp"
#include "perfil.hpp"
#include "provedores.hpp"

#include <QCoreApplication>
#include <QGuiApplication>
#include <QIcon>
#include <QKeySequence>
#include <QMetaObject>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTimer>
#include <QUrl>
#include <QVariantList>
#include <QtWebEngineQuick/qtwebenginequickglobal.h>

#include <cstring>
#include <iostream>
#include <memory>

namespace {

bool atalhoCorresponde(QObject *atalho, const QKeySequence &alvo) {
    if (!atalho->property("enabled").toBool())
        return false;
    const QVariant seqProp = atalho->property("sequence");
    if (seqProp.isValid() && !seqProp.toString().isEmpty() && QKeySequence(seqProp.toString()) == alvo)
        return true;
    const QVariantList seqs = atalho->property("sequences").toList();
    for (const QVariant &item : seqs) {
        if (QKeySequence(item.toString()) == alvo)
            return true;
    }
    return false;
}

} // namespace

int main(int argc, char *argv[]) {
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--version") == 0 || std::strcmp(argv[i], "-v") == 0) {
            std::cout << "Brisa " << BRISA_VERSAO << '\n';
            return 0;
        }
    }

    const bool semWebEngine = (qEnvironmentVariable("BRISA_SEM_WEBENGINE").trimmed() == QStringLiteral("1"));

#if QT_VERSION < QT_VERSION_CHECK(6, 12, 0)
    if (!semWebEngine)
        QtWebEngineQuick::initialize();
#endif

    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("brisa"));
    app.setApplicationDisplayName(QStringLiteral("Brisa"));
    app.setOrganizationName(QStringLiteral("Brisa"));
    app.setApplicationVersion(QStringLiteral(BRISA_VERSAO));
    app.setDesktopFileName(QStringLiteral("app.brisa.Brisa"));
    app.setWindowIcon(QIcon::fromTheme(QStringLiteral("app.brisa.Brisa"), QIcon(QStringLiteral(":/brisa/icone.svg"))));

    QQuickStyle::setStyle(QStringLiteral("Basic"));

    brisa::Ajustes ajustes;
    auto cacheAvatar = std::make_shared<brisa::CacheAvatar>();
    std::unique_ptr<brisa::PerfilWeb> perfilWeb;
    if (!semWebEngine) {
        perfilWeb = std::make_unique<brisa::PerfilWeb>(
            brisa::Ajustes::caminhoDadosPerfil(),
            brisa::Ajustes::caminhoCacheWeb());
    }

    brisa::Controlador controlador(ajustes, cacheAvatar, perfilWeb.get(), semWebEngine);

    QQmlApplicationEngine engine;
    engine.addImageProvider(QStringLiteral("icone"), new brisa::ProvedorIcones());
    engine.addImageProvider(QStringLiteral("avatar"), new brisa::ProvedorAvatar(cacheAvatar));
    engine.rootContext()->setContextProperty(QStringLiteral("controlador"), &controlador);
    engine.rootContext()->setContextProperty(
        QStringLiteral("perfilWeb"),
        perfilWeb ? static_cast<QObject *>(perfilWeb->perfil()) : nullptr);

    engine.load(QUrl(QStringLiteral("qrc:/brisa/qml/Principal.qml")));
    if (engine.rootObjects().isEmpty())
        return 1;

    // Aceita uma URL opcional na linha de comando (ex.: Exec=brisa %u).
    const QStringList args = app.arguments();
    if (args.size() > 1) {
        const QString candidato = args[1].trimmed();
        if (candidato.startsWith(QStringLiteral("https://")) || candidato.startsWith(QStringLiteral("http://"))) {
            QTimer::singleShot(0, &controlador, [&controlador, candidato]() {
                controlador.abrirUrlInicialSeInterna(candidato);
            });
        }
    }

    // Gancho de captura offscreen compatível com `omarchy agent look app`
    // (OMARCHY_LOOK_SCREENSHOT, OMARCHY_LOOK_SIZE, OMARCHY_LOOK_KEYS, OMARCHY_LOOK_DELAY_MS).
    if (const QString destinoFoto = qEnvironmentVariable("OMARCHY_LOOK_SCREENSHOT"); !destinoFoto.isEmpty()) {
        const QStringList dim = qEnvironmentVariable("OMARCHY_LOOK_SIZE").split(QLatin1Char('x'));
        if (auto *janela = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst());
            janela && dim.size() == 2) {
            const int w = dim[0].toInt();
            const int h = dim[1].toInt();
            if (w > 0 && h > 0)
                janela->resize(w, h);
        }

        const QStringList teclas = qEnvironmentVariable("OMARCHY_LOOK_KEYS").split(QLatin1Char(' '), Qt::SkipEmptyParts);
        for (int i = 0; i < teclas.size(); ++i) {
            QTimer::singleShot(800 + i * 300, &app, [&engine, seq = QKeySequence(teclas[i])]() {
                if (engine.rootObjects().isEmpty())
                    return;
                for (QObject *atalho : engine.rootObjects().constFirst()->findChildren<QObject *>()) {
                    if (std::strcmp(atalho->metaObject()->className(), "QQuickShortcut") == 0
                        && atalhoCorresponde(atalho, seq)) {
                        QMetaObject::invokeMethod(atalho, "activated");
                        break;
                    }
                }
            });
        }

        const int atraso = qEnvironmentVariableIsSet("OMARCHY_LOOK_DELAY_MS")
            ? qEnvironmentVariableIntValue("OMARCHY_LOOK_DELAY_MS")
            : 1500;
        QTimer::singleShot(800 + static_cast<int>(teclas.size()) * 300 + atraso, &app, [&engine, destinoFoto]() {
            if (!engine.rootObjects().isEmpty()) {
                if (auto *janela = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst()))
                    janela->grabWindow().save(destinoFoto);
            }
            QCoreApplication::quit();
        });
    }

    return app.exec();
}
