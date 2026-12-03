cmake_minimum_required(VERSION 3.22)

# Lê a versão diretamente do Info.plist do macOS pra não divergir entre plataformas.
get_filename_component(BRISA_RAIZ "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)
set(BRISA_VERSAO "1.2.1")
if(EXISTS "${BRISA_RAIZ}/Info.plist")
    file(READ "${BRISA_RAIZ}/Info.plist" BRISA_PLIST_CONTEUDO)
    if(BRISA_PLIST_CONTEUDO MATCHES "<key>CFBundleShortVersionString</key>[ \t\r\n]*<string>([^<]+)</string>")
        set(BRISA_VERSAO "${CMAKE_MATCH_1}")
    endif()
endif()

project(brisa VERSION "${BRISA_VERSAO}" LANGUAGES CXX)

include(GNUInstallDirs)
include(CTest)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)

option(BRISA_WERROR "Tratar avisos do compilador como erro" OFF)

find_package(Qt6 6.4 REQUIRED COMPONENTS
    Core
    Gui
    Qml
    Quick
    QuickControls2
    WebEngineQuick
    WebChannel
    Svg
    Network
)

if(BUILD_TESTING)
    find_package(Qt6 6.4 REQUIRED COMPONENTS Test)
endif()

function(brisa_aplicar_avisos alvo)
    target_compile_options(${alvo} PRIVATE
        -Wall
        -Wextra
        -Wpedantic
    )
    if(BRISA_WERROR)
        target_compile_options(${alvo} PRIVATE -Werror)
    endif()
endfunction()

# Núcleo puro (sem WebEngine nem GUI): usado pelo app e pelos testes unitários.
add_library(brisa_nucleo STATIC
    fonte/regras.hpp
    fonte/regras.cpp
    fonte/textos.hpp
    fonte/textos.cpp
    fonte/ajustes.hpp
    fonte/ajustes.cpp
)
target_include_directories(brisa_nucleo PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/fonte")
target_link_libraries(brisa_nucleo PUBLIC Qt6::Core)
target_compile_definitions(brisa_nucleo PRIVATE BRISA_VERSAO="${BRISA_VERSAO}")
brisa_aplicar_avisos(brisa_nucleo)

# Qt 6.5+ inclui QtQuick.Effects (MultiEffect) pra blur ao vivo na barra de vidro.
# No Qt 6.4 (Ubuntu 24.04 / Debian 12), cai no VidroFundoSimples com o mesmo alias.
if(Qt6_VERSION VERSION_GREATER_EQUAL "6.5.0")
    set(BRISA_QML_VIDRO "${CMAKE_CURRENT_SOURCE_DIR}/qml/VidroFundo.qml")
else()
    set(BRISA_QML_VIDRO "${CMAKE_CURRENT_SOURCE_DIR}/qml/VidroFundoSimples.qml")
endif()

set(BRISA_ICONES
    voltar
    avancar
    cinema
    busca
    lua
    sol
    conta
    entrar
    pessoas
    sino
    engrenagem
    sair
    abas
    tema
    globo
    recomendacoes
    tamanho
    raio
    check
    seta-menu
    minimizar
    maximizar
    fechar
    limpar
    aba-inscricoes
    aba-tarde
    aba-indicacoes
    aba-historico
    aba-playlists
    aba-canais
    aba-musica
)

set(BRISA_QRC_LINHAS "")
foreach(icone IN LISTS BRISA_ICONES)
    string(APPEND BRISA_QRC_LINHAS
        "        <file alias=\"icones/${icone}.svg\">${CMAKE_CURRENT_SOURCE_DIR}/icones/${icone}.svg</file>\n"
    )
endforeach()

set(BRISA_QRC_ARQUIVO "${CMAKE_CURRENT_BINARY_DIR}/brisa_recursos.qrc")
file(CONFIGURE
    OUTPUT "${BRISA_QRC_ARQUIVO}"
    CONTENT "<RCC>
    <qresource prefix=\"/brisa\">
        <file alias=\"qml/Principal.qml\">${CMAKE_CURRENT_SOURCE_DIR}/qml/Principal.qml</file>
        <file alias=\"qml/BarraTopo.qml\">${CMAKE_CURRENT_SOURCE_DIR}/qml/BarraTopo.qml</file>
        <file alias=\"qml/MenuConta.qml\">${CMAKE_CURRENT_SOURCE_DIR}/qml/MenuConta.qml</file>
        <file alias=\"qml/PaginaAba.qml\">${CMAKE_CURRENT_SOURCE_DIR}/qml/PaginaAba.qml</file>
        <file alias=\"qml/VidroFundo.qml\">${BRISA_QML_VIDRO}</file>
        <file alias=\"web/estilo.css\">${BRISA_RAIZ}/web/estilo.css</file>
        <file alias=\"web/tela.js\">${BRISA_RAIZ}/web/tela.js</file>
        <file alias=\"icone.svg\">${BRISA_RAIZ}/icone.svg</file>
${BRISA_QRC_LINHAS}    </qresource>
</RCC>
"
)

qt_add_resources(BRISA_RECURSOS_FONTES "${BRISA_QRC_ARQUIVO}")

add_executable(brisa
    fonte/main.cpp
    fonte/ponte.hpp
    fonte/ponte.cpp
    fonte/perfil.hpp
    fonte/perfil.cpp
    fonte/provedores.hpp
    fonte/provedores.cpp
    fonte/controlador.hpp
    fonte/controlador.cpp
    ${BRISA_RECURSOS_FONTES}
)
target_link_libraries(brisa PRIVATE
    brisa_nucleo
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::WebEngineQuick
    Qt6::WebChannel
    Qt6::Svg
    Qt6::Network
)
target_compile_definitions(brisa PRIVATE BRISA_VERSAO="${BRISA_VERSAO}")
brisa_aplicar_avisos(brisa)

if(BUILD_TESTING)
    add_executable(testes_regras
        testes/testes_regras.cpp
    )
    target_link_libraries(testes_regras PRIVATE
        brisa_nucleo
        Qt6::Core
        Qt6::Test
    )
    brisa_aplicar_avisos(testes_regras)
    add_test(NAME testes_regras COMMAND testes_regras)
endif()

install(TARGETS brisa
    RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
)
install(FILES dados/app.brisa.Brisa.desktop
    DESTINATION "${CMAKE_INSTALL_DATADIR}/applications"
)
install(FILES dados/app.brisa.Brisa.metainfo.xml
    DESTINATION "${CMAKE_INSTALL_DATADIR}/metainfo"
)
install(FILES "${BRISA_RAIZ}/icone.svg"
    DESTINATION "${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps"
    RENAME "app.brisa.Brisa.svg"
)
