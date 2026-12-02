cmake_minimum_required(VERSION 3.19)
project(shell312 VERSION 1.0.10 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets DBus Sql)
find_package(KF6Service REQUIRED)
find_package(KF6KIO REQUIRED)
find_package(KF6Config REQUIRED)
find_package(KF6Solid REQUIRED)

add_executable(shell312
    src/main.cpp
    src/traducao.cpp
    src/estilo.cpp
    src/config.cpp
    src/kwin.cpp
    src/sessao.cpp
    src/programas.cpp
    src/janela312.cpp
    src/grupo.cpp
    src/dialogos.cpp
    src/atalho.cpp
    src/gerenciador.cpp
    src/areatrabalho.cpp
    src/cores.cpp
    src/areas.cpp
    src/dispositivos.cpp
    src/sni.cpp
    src/notificacoes.cpp
    src/bandeja.cpp
    src/indicador.cpp
    res/shell312.qrc
)

target_compile_definitions(shell312 PRIVATE SHELL312_VERSAO="${PROJECT_VERSION}")
target_link_libraries(shell312 PRIVATE Qt6::Widgets Qt6::DBus Qt6::Sql KF6::Service KF6::KIOGui KF6::ConfigCore KF6::Solid)

include(GNUInstallDirs)
install(TARGETS shell312 RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
# liga/desliga a barra de título do sistema no Firefox e no Chrome
install(PROGRAMS packaging/shell312-barra-navegadores DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES packaging/shell312.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES res/ico/shell312.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
# sessão "Plasma (Shell 3.12)": o shell312 no lugar do plasmashell
set(SHELL312_LIBEXEC "${CMAKE_INSTALL_FULL_LIBDIR}/shell312")
configure_file(packaging/sessao/shell312-wayland.desktop.in ${CMAKE_CURRENT_BINARY_DIR}/sessao/shell312.desktop @ONLY)
configure_file(packaging/sessao/shell312-autostart.desktop.in ${CMAKE_CURRENT_BINARY_DIR}/autostart/shell312.desktop @ONLY)
install(PROGRAMS packaging/sessao/shell312-sessao packaging/sessao/shell312-laco DESTINATION ${CMAKE_INSTALL_LIBDIR}/shell312)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/sessao/shell312.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/wayland-sessions)
# o início automático vai sempre para /etc/xdg/autostart (é onde o Plasma procura)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/autostart/shell312.desktop DESTINATION /etc/xdg/autostart)
