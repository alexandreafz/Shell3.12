#!/usr/bin/env bash
#
# build-deb.sh - gera o pacote Debian do shell312-gerenciador (área de trabalho do Shell 3.12)
#
# Instala em /usr (binário, entrada .desktop, ícone e tema Aurorae). Não mexe
# nas configurações do usuário (~/.config/shell312-gerenciador/).
#
# Uso:  packaging/build-deb.sh            -> dist/shell312g_<versão>-<revisão>_<arq>.deb
#       REVISION=2 packaging/build-deb.sh
#
# Instalar:    sudo apt install ./dist/shell312g_<versão>-<revisão>_<arq>.deb
# Desinstalar: sudo apt remove shell312-gerenciador

set -euo pipefail
umask 022   # o dpkg-deb exige 0755 nas pastas do pacote

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD="${ROOT}/build-deb"
STAGE="${BUILD}/stage"
DIST="${ROOT}/dist"
PKG="shell312-gerenciador"
VERSION="$(sed -n 's/^project(shell312-gerenciador VERSION \([^ ]*\) .*/\1/p' "${ROOT}/CMakeLists.txt")"
REVISION="${REVISION:-1}"
ARCH="$(dpkg --print-architecture)"
DEBVERSION="${VERSION}-${REVISION}"
DEBFILE="${DIST}/${PKG}_${DEBVERSION}_${ARCH}.deb"

echo "-- Compilando ${PKG} ${DEBVERSION} (${ARCH})"
cmake -S "${ROOT}" -B "${BUILD}" -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr > /dev/null
cmake --build "${BUILD}" -j "$(nproc)"
# teste rápido: desenha a tela fora da tela, com configuração temporária
TESTE="$(mktemp -d)"
QT_QPA_PLATFORM=offscreen XDG_CONFIG_HOME="${TESTE}" timeout 60 "${BUILD}/shell312-gerenciador" --captura "${TESTE}/captura.png" 2> /dev/null
[[ -s "${TESTE}/captura.png" ]] || { echo "erro: a captura de teste falhou"; exit 1; }
rm -rf "${TESTE}"

echo "-- Montando"
rm -rf "${STAGE}"
DESTDIR="${STAGE}" cmake --install "${BUILD}" > /dev/null
strip --strip-unneeded "${STAGE}/usr/bin/shell312-gerenciador"

DOC="${STAGE}/usr/share/doc/${PKG}"
mkdir -p "${DOC}"
cp "${ROOT}/README.md" "${DOC}/"
cat > "${DOC}/copyright" << EOF
Format: https://www.debian.org/doc/packaging-manuals/copyright-format/1.0/
Upstream-Name: shell312-gerenciador

Files: *
Copyright: $(date +%Y) Alexandre Ferreira <alexandreafz@users.noreply.github.com>
License: MIT


License: MIT
 Permission is hereby granted, free of charge, to any person obtaining a copy
 of this software and associated documentation files (the "Software"), to deal
 in the Software without restriction, including without limitation the rights
 to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 copies of the Software, and to permit persons to whom the Software is
 furnished to do so, subject to the following conditions:
 .
 The above copyright notice and this permission notice shall be included in all
 copies or substantial portions of the Software.
 .
 THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.
EOF
gzip -9n -c > "${DOC}/changelog.gz" << EOF
${PKG} (${DEBVERSION}) unstable; urgency=low

  * Pacote gerado por packaging/build-deb.sh.

 -- Alexandre Ferreira <alexandreafz@users.noreply.github.com>  $(date -R)
EOF

# dependências das bibliotecas compartilhadas
SHLIBDIR="$(mktemp -d)"
mkdir -p "${SHLIBDIR}/debian"
printf "Source: %s\n\nPackage: %s\nArchitecture: any\n" "${PKG}" "${PKG}" > "${SHLIBDIR}/debian/control"
DEPENDS="$(cd "${SHLIBDIR}" && dpkg-shlibdeps -O "${STAGE}/usr/bin/shell312-gerenciador" 2>/dev/null | \
             sed -n 's/^shlibs:Depends=//p')"
rm -rf "${SHLIBDIR}"
[[ -n "${DEPENDS}" ]] || { echo "erro: dpkg-shlibdeps não achou as dependências"; exit 1; }

INSTALLED_SIZE="$(du -sk --exclude=DEBIAN "${STAGE}" | cut -f1)"
mkdir -p "${STAGE}/DEBIAN"
cat > "${STAGE}/DEBIAN/control" << EOF
Package: ${PKG}
Version: ${DEBVERSION}
Architecture: ${ARCH}
Maintainer: Alexandre Ferreira <alexandreafz@users.noreply.github.com>
Section: x11
Priority: optional
Installed-Size: ${INSTALLED_SIZE}
Depends: ${DEPENDS}
Recommends: qt6-wayland, kwin-wayland | kwin-x11
Description: Retro full-screen desktop for KDE Plasma
 Shell 3.12 Manager opens a full-screen retro desktop on top of the normal
 Plasma session: program groups built from the installed programs, minimized
 programs as desktop icons, window list (Ctrl+Esc) and classic window borders
 in all programs (KWin decoration, only while the mode is open).
 .
 Global shortcut to open and close (default Meta+Alt+G). On exit the Plasma
 borders and panels go back to how they were. Interface in English or
 Brazilian Portuguese.
EOF

mkdir -p "${DIST}"
dpkg-deb --root-owner-group -Zxz --build "${STAGE}" "${DEBFILE}" > /dev/null
echo "-- Pacote: ${DEBFILE}"
dpkg-deb --info "${DEBFILE}" | sed -n '/Package:/,/Description:/p'
echo
echo "Instalar:    sudo apt install ${DEBFILE}"
echo "Desinstalar: sudo apt remove ${PKG}"
