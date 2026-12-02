#!/bin/sh
# Roda os testes das regras (fonte/Regras.swift). Só precisa do Swift: funciona no macOS e no Linux.
set -e
AQUI="$(cd "$(dirname "$0")" && pwd)"
SAIDA="$(mktemp -d)"
trap 'rm -rf "$SAIDA"' EXIT
swiftc -swift-version 5 "$AQUI/fonte/Regras.swift" "$AQUI/testes/main.swift" -o "$SAIDA/testes"
"$SAIDA/testes"
