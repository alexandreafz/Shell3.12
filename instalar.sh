#!/usr/bin/env bash
#
# instalar.sh - compila e instala o Shell 3.12 em qualquer distribuição (sem .deb)
#               builds and installs Shell 3.12 on any distribution (no .deb needed)
#
# Uso / Usage:
#   ./instalar.sh                      instala os dois / installs both programs
#   ./instalar.sh shell312             só o shell / only the shell
#   ./instalar.sh shell312-gerenciador só o gerenciador / only the manager
#   ./instalar.sh --desinstalar        remove o que foi instalado / uninstalls
#   PREFIX=/usr/local ./instalar.sh    outro prefixo (padrão /usr) / other prefix
#
# O prefixo padrão é /usr porque o gerenciador de login só procura a sessão
# "Plasma (Shell 3.12)" em /usr/share/wayland-sessions.
# The default prefix is /usr because display managers only look for the
# "Plasma (Shell 3.12)" session in /usr/share/wayland-sessions.

set -euo pipefail

RAIZ="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PREFIX="${PREFIX:-/usr}"
TODOS=(shell312 shell312-gerenciador)
SUDO=""
[[ $(id -u) -eq 0 ]] || SUDO="sudo"

dependencias() {
    cat << 'EOF'
Faltam ferramentas ou bibliotecas para compilar. / Missing build tools or libraries.
Precisa de / Needs: CMake >= 3.19, um compilador C++17, Qt 6 (Widgets, DBus, Sql)
e KDE Frameworks 6 (KService, KIO, KConfig, Solid).

  Debian/Ubuntu: sudo apt install cmake g++ qt6-base-dev libkf6service-dev libkf6kio-dev \
                     libkf6config-dev libkf6solid-dev
  Fedora:        sudo dnf install cmake gcc-c++ qt6-qtbase-devel kf6-kservice-devel kf6-kio-devel \
                     kf6-kconfig-devel kf6-solid-devel
  Arch:          sudo pacman -S --needed cmake gcc qt6-base kservice kio kconfig solid
  openSUSE:      sudo zypper install cmake gcc-c++ qt6-base-devel kf6-kservice-devel kf6-kio-devel \
                     kf6-kconfig-devel kf6-solid-devel
EOF
    exit 1
}

desinstalar() {
    local feito=0
    for p in "${TODOS[@]}"; do
        local m="${RAIZ}/${p}/build-instalar/install_manifest.txt"
        [[ -f "$m" ]] || continue
        echo "-- Removendo / Removing ${p}"
        while IFS= read -r f; do
            [[ -n "$f" ]] && $SUDO rm -f -- "$f"
        done < "$m"
        feito=1
    done
    [[ $feito -eq 1 ]] || echo "Nada instalado por este script. / Nothing installed by this script."
    exit 0
}

[[ "${1:-}" == "--desinstalar" || "${1:-}" == "--uninstall" ]] && desinstalar

ALVOS=("$@")
[[ ${#ALVOS[@]} -gt 0 ]] || ALVOS=("${TODOS[@]}")
for p in "${ALVOS[@]}"; do
    [[ -d "${RAIZ}/${p}" ]] || { echo "Projeto desconhecido / unknown project: ${p}"; exit 1; }
done

command -v cmake > /dev/null || dependencias
command -v c++ > /dev/null || command -v g++ > /dev/null || command -v clang++ > /dev/null || dependencias

for p in "${ALVOS[@]}"; do
    B="${RAIZ}/${p}/build-instalar"
    echo "-- Compilando / Building ${p}"
    cmake -S "${RAIZ}/${p}" -B "$B" -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="${PREFIX}" > /dev/null || dependencias
    cmake --build "$B" -j "$(nproc 2> /dev/null || echo 2)"
    echo "-- Instalando / Installing ${p} em / into ${PREFIX}"
    $SUDO cmake --install "$B" > /dev/null
done

command -v update-desktop-database > /dev/null && $SUDO update-desktop-database -q "${PREFIX}/share/applications" 2> /dev/null || true
command -v gtk-update-icon-cache > /dev/null && $SUDO gtk-update-icon-cache -q -t "${PREFIX}/share/icons/hicolor" 2> /dev/null || true

cat << EOF

Pronto! / Done!
  shell312               -> Shell 3.12 (atalho / shortcut Meta+Alt+S); sessão / session "Plasma (Shell 3.12)"
  shell312-gerenciador   -> Shell 3.12 Gerenciador / Manager (atalho / shortcut Meta+Alt+G)
Para remover / To remove: ./instalar.sh --desinstalar
EOF
