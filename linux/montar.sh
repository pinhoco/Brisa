#!/usr/bin/env bash
# Monta e instala o Brisa no Linux (Qt 6 + CMake + Ninja).
#   ./linux/montar.sh                    compila, roda os testes e instala em ~/.local
#   ./linux/montar.sh --somente-compilar compila sem testar nem instalar
#   ./linux/montar.sh --testar           compila, roda os testes e o qmllint (se instalado)
#   ./linux/montar.sh --sistema          compila, testa e instala em /usr/local (ou $PREFIX)
#   ./linux/montar.sh --desinstalar      remove a instalação do usuário em ~/.local
#   ./linux/montar.sh --ajuda            mostra opções e dependências por distribuição
set -euo pipefail

AQUI="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
OBRA="$AQUI/build"

detectar_distro() {
  local id="" like=""
  if [[ -r /etc/os-release ]]; then
    # shellcheck disable=SC1091
    source /etc/os-release
    id="${ID:-}"
    like="${ID_LIKE:-}"
  fi
  local tudo=" ${id,,} ${like,,} "
  case "$tudo" in
    *" omarchy "*|*" arch "*) echo "arch" ;;
    *" ubuntu "*|*" debian "*) echo "debian" ;;
    *" fedora "*) echo "fedora" ;;
    *" opensuse"*|*" suse "*) echo "opensuse" ;;
    *) echo "desconhecida" ;;
  esac
}

imprimir_deps_distro() {
  case "$1" in
    arch)
      echo "Arch Linux / Omarchy:"
      echo "  sudo pacman -S --needed base-devel cmake ninja qt6-base qt6-declarative qt6-wayland qt6-svg qt6-webchannel qt6-webengine"
      ;;
    debian)
      echo "Ubuntu / Debian:"
      echo "  sudo apt update && sudo apt install -y build-essential cmake ninja-build pkg-config qt6-base-dev qt6-declarative-dev qt6-webengine-dev qt6-webchannel-dev qt6-svg-dev qml6-module-qtquick-controls qml6-module-qtquick-layouts qml6-module-qtquick-window qml6-module-qtwebengine qml6-module-qtwebchannel libqt6svg6 qt6-wayland"
      echo "  # No Ubuntu 24.10+ / Debian 13+ (Qt 6.5+), acrescente também: qml6-module-qtquick-effects"
      ;;
    fedora)
      echo "Fedora:"
      echo "  sudo dnf install -y gcc-c++ cmake ninja-build qt6-qtbase-devel qt6-qtdeclarative-devel qt6-qtwebengine-devel qt6-qtwebchannel-devel qt6-qtsvg-devel qt6-qtwayland"
      ;;
    opensuse)
      echo "openSUSE:"
      echo "  sudo zypper install -y gcc-c++ cmake ninja qt6-base-devel qt6-declarative-devel qt6-webengine-devel qt6-webchannel-devel qt6-svg-devel qt6-wayland"
      ;;
    *)
      imprimir_deps_distro arch
      echo
      imprimir_deps_distro debian
      echo
      imprimir_deps_distro fedora
      echo
      imprimir_deps_distro opensuse
      ;;
  esac
}

mostrar_ajuda() {
  cat <<'EOF'
Uso: ./linux/montar.sh [opção]

Opções:
  (sem opção)          compila, roda os testes e instala em ~/.local
  --somente-compilar   configura e compila em linux/build, sem instalar
  --testar             compila, roda os testes unitários (CTest) e qmllint
  --sistema            compila, testa e instala em /usr/local (ou $PREFIX)
  --desinstalar        remove o Brisa instalado em ~/.local (ou $PREFIX)
  --ajuda, -h          mostra esta ajuda e as dependências por distribuição

Variáveis úteis:
  BRISA_JOBS=N         paralelismo da compilação (padrão: 2)
  PREFIX=/caminho      prefixo de instalação (padrão: ~/.local ou /usr/local em --sistema)

Dependências por distribuição:
EOF
  echo
  imprimir_deps_distro todas
}

sugerir_instalacao() {
  local distro
  distro="$(detectar_distro)"
  echo >&2
  echo "Instale as dependências e tente de novo:" >&2
  imprimir_deps_distro "$distro" >&2
}

tem_qt6_cmake() {
  if [[ -n "${Qt6_DIR:-}" || -n "${CMAKE_PREFIX_PATH:-}" ]]; then
    return 0
  fi
  local d
  for d in \
    /usr/lib/cmake/Qt6 \
    /usr/lib64/cmake/Qt6 \
    /usr/local/lib/cmake/Qt6 \
    /usr/local/lib64/cmake/Qt6 \
    /usr/lib/*-linux-gnu/cmake/Qt6; do
    if [[ -f "$d/Qt6Config.cmake" ]]; then
      return 0
    fi
  done
  return 1
}

checar_dependencias() {
  local faltando=()
  command -v cmake >/dev/null 2>&1 || faltando+=("cmake")
  command -v ninja >/dev/null 2>&1 || faltando+=("ninja")
  if ! command -v c++ >/dev/null 2>&1 && ! command -v g++ >/dev/null 2>&1 && ! command -v clang++ >/dev/null 2>&1; then
    faltando+=("compilador C++")
  fi
  if ! tem_qt6_cmake; then
    faltando+=("Qt6 (arquivos de desenvolvimento)")
  fi

  if (( ${#faltando[@]} > 0 )); then
    echo "Faltam dependências para montar o Brisa: ${faltando[*]}." >&2
    sugerir_instalacao
    exit 1
  fi
}

eh_gravavel() {
  local alvo="$1"
  while [[ ! -e "$alvo" && "$alvo" != "/" ]]; do
    alvo="$(dirname "$alvo")"
  done
  [[ -w "$alvo" ]]
}

configurar_e_compilar() {
  checar_dependencias
  echo "Configurando o Brisa em $OBRA..."
  if ! cmake -S "$AQUI" -B "$OBRA" -G Ninja -DCMAKE_BUILD_TYPE=Release; then
    echo "Não foi possível configurar o CMake (verifique se todos os módulos Qt 6 estão instalados)." >&2
    sugerir_instalacao
    exit 1
  fi

  echo "Compilando o Brisa (jobs=${BRISA_JOBS:-2})..."
  CMAKE_BUILD_PARALLEL_LEVEL="${BRISA_JOBS:-2}" nice -n 10 cmake --build "$OBRA"
}

rodar_ctest() {
  echo "Rodando testes unitários..."
  ctest --test-dir "$OBRA" --output-on-failure
}

encontrar_qmllint() {
  local candidato
  for candidato in \
    "$(command -v qmllint 2>/dev/null || true)" \
    /usr/lib/qt6/bin/qmllint \
    /usr/lib64/qt6/bin/qmllint \
    /usr/lib/qt6/libexec/qmllint \
    /usr/lib/x86_64-linux-gnu/qt6/bin/qmllint \
    /usr/lib/aarch64-linux-gnu/qt6/bin/qmllint; do
    if [[ -n "$candidato" && -x "$candidato" ]]; then
      echo "$candidato"
      return 0
    fi
  done
  return 1
}

rodar_qmllint() {
  local qmllint_bin
  if ! qmllint_bin="$(encontrar_qmllint)"; then
    echo "qmllint não encontrado; pulando verificação dos arquivos QML."
    return 0
  fi

  local dir_qml tem_effects=0
  local args=()
  for dir_qml in \
    /usr/lib/qt6/qml \
    /usr/lib64/qt6/qml \
    /usr/lib/x86_64-linux-gnu/qt6/qml \
    /usr/lib/aarch64-linux-gnu/qt6/qml; do
    if [[ -d "$dir_qml" ]]; then
      args+=(-I "$dir_qml")
      [[ -d "$dir_qml/QtQuick/Effects" ]] && tem_effects=1
    fi
  done

  if [[ -n "${QML_IMPORT_PATH:-}" ]]; then
    local extra_dirs=()
    IFS=':' read -r -a extra_dirs <<< "$QML_IMPORT_PATH"
    for dir_qml in "${extra_dirs[@]}"; do
      if [[ -d "$dir_qml" ]]; then
        args+=(-I "$dir_qml")
        [[ -d "$dir_qml/QtQuick/Effects" ]] && tem_effects=1
      fi
    done
  fi

  local qml_dir="$AQUI/qml"
  local tmp_qml=""
  local arq
  if (( tem_effects == 0 )); then
    echo "QtQuick.Effects não encontrado (Qt 6.4); pulando VidroFundo.qml no qmllint."
    if [[ -f "$AQUI/qml/VidroFundoSimples.qml" ]]; then
      tmp_qml="$(mktemp -d)"
      for arq in "$AQUI"/qml/*.qml; do
        [[ -e "$arq" ]] || continue
        [[ "$(basename "$arq")" == "VidroFundo.qml" ]] && continue
        ln -s "$arq" "$tmp_qml/$(basename "$arq")"
      done
      ln -s "$AQUI/qml/VidroFundoSimples.qml" "$tmp_qml/VidroFundo.qml"
      qml_dir="$tmp_qml"
    fi
  fi

  local arquivos=()
  for arq in "$qml_dir"/*.qml; do
    [[ -e "$arq" ]] || continue
    if (( tem_effects == 0 )) && [[ "$(basename "$arq")" == "VidroFundo.qml" ]]; then
      continue
    fi
    arquivos+=("$arq")
  done

  if (( ${#arquivos[@]} == 0 )); then
    [[ -n "$tmp_qml" ]] && rm -rf "$tmp_qml"
    return 0
  fi

  echo "Verificando QML com $qmllint_bin..."
  local rc=0
  "$qmllint_bin" --unqualified disable -I "$qml_dir" "${args[@]}" "${arquivos[@]}" || rc=$?
  [[ -n "$tmp_qml" ]] && rm -rf "$tmp_qml"
  return "$rc"
}

atualizar_caches() {
  local prefixo="$1"
  local usar_sudo="$2"
  local cmd=()
  [[ "$usar_sudo" == "1" ]] && cmd=(sudo)

  if command -v update-desktop-database >/dev/null 2>&1 && [[ -d "$prefixo/share/applications" ]]; then
    "${cmd[@]}" update-desktop-database "$prefixo/share/applications" >/dev/null 2>&1 || true
  fi
  if command -v gtk-update-icon-cache >/dev/null 2>&1 && [[ -d "$prefixo/share/icons/hicolor" ]]; then
    "${cmd[@]}" gtk-update-icon-cache -f -t "$prefixo/share/icons/hicolor" >/dev/null 2>&1 || true
  fi
}

instalar() {
  local prefixo="$1"
  local permitir_sudo="$2"
  local usar_sudo="0"

  if ! eh_gravavel "$prefixo/bin" || ! eh_gravavel "$prefixo/share"; then
    if [[ "$permitir_sudo" == "1" ]]; then
      usar_sudo="1"
    else
      echo "Sem permissão de escrita em $prefixo. Use --sistema ou defina PREFIX." >&2
      exit 1
    fi
  fi

  echo "Instalando o Brisa em $prefixo..."
  if [[ "$usar_sudo" == "1" ]]; then
    sudo cmake --install "$OBRA" --prefix "$prefixo"
  else
    cmake --install "$OBRA" --prefix "$prefixo"
  fi

  atualizar_caches "$prefixo" "$usar_sudo"

  echo "Instalado:"
  echo "  $prefixo/bin/brisa"
  echo "  $prefixo/share/applications/app.brisa.Brisa.desktop"
  echo "  $prefixo/share/icons/hicolor/scalable/apps/app.brisa.Brisa.svg"
  echo "  $prefixo/share/metainfo/app.brisa.Brisa.metainfo.xml"

  case ":$PATH:" in
    *":$prefixo/bin:"*) ;;
    *)
      echo
      echo "Dica: $prefixo/bin não está no seu PATH. Você pode abrir o Brisa pelo menu de aplicativos ou rodar $prefixo/bin/brisa."
      ;;
  esac
}

desinstalar() {
  local prefixo="${PREFIX:-$HOME/.local}"
  local arquivos=(
    "$prefixo/bin/brisa"
    "$prefixo/share/applications/app.brisa.Brisa.desktop"
    "$prefixo/share/icons/hicolor/scalable/apps/app.brisa.Brisa.svg"
    "$prefixo/share/metainfo/app.brisa.Brisa.metainfo.xml"
  )
  local usar_sudo="0"
  if ! eh_gravavel "$prefixo/bin" || ! eh_gravavel "$prefixo/share"; then
    usar_sudo="1"
  fi

  local removidos=0 arq
  for arq in "${arquivos[@]}"; do
    if [[ -e "$arq" || -L "$arq" ]]; then
      if [[ "$usar_sudo" == "1" ]]; then
        sudo rm -f "$arq"
      else
        rm -f "$arq"
      fi
      echo "Removido: $arq"
      removidos=$((removidos + 1))
    fi
  done

  atualizar_caches "$prefixo" "$usar_sudo"

  if (( removidos == 0 )); then
    echo "Nenhum arquivo instalado do Brisa foi encontrado em $prefixo."
  else
    echo "Brisa removido de $prefixo."
    echo "Seus dados e ajustes (~/.local/share/brisa e ~/.config/brisa) foram preservados."
  fi
}

MODO="instalar"
if (( $# > 1 )); then
  echo "Passe apenas uma opção por vez. Use --ajuda para ver as opções." >&2
  exit 1
fi

if (( $# == 1 )); then
  case "$1" in
    --somente-compilar) MODO="compilar" ;;
    --testar) MODO="testar" ;;
    --sistema) MODO="sistema" ;;
    --desinstalar) MODO="desinstalar" ;;
    --ajuda|-h)
      mostrar_ajuda
      exit 0
      ;;
    *)
      echo "Opção desconhecida: $1" >&2
      echo "Use ./linux/montar.sh --ajuda para ver as opções disponíveis." >&2
      exit 1
      ;;
  esac
fi

case "$MODO" in
  compilar)
    configurar_e_compilar
    echo "Pronto: $OBRA/brisa"
    ;;
  testar)
    configurar_e_compilar
    rodar_ctest
    rodar_qmllint
    echo "Testes concluídos."
    ;;
  sistema)
    configurar_e_compilar
    rodar_ctest
    instalar "${PREFIX:-/usr/local}" 1
    ;;
  desinstalar)
    desinstalar
    ;;
  instalar)
    configurar_e_compilar
    rodar_ctest
    instalar "${PREFIX:-$HOME/.local}" 0
    ;;
esac
