cmake_minimum_required(VERSION 3.19)
project(shell312-gerenciador VERSION 1.0.10 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets DBus Sql)
find_package(KF6Service REQUIRED)
find_package(KF6KIO REQUIRED)
find_package(KF6Config REQUIRED)

add_executable(shell312-gerenciador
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
    res/shell312-gerenciador.qrc
)

target_compile_definitions(shell312-gerenciador PRIVATE SHELL312G_VERSAO="${PROJECT_VERSION}")
target_link_libraries(shell312-gerenciador PRIVATE Qt6::Widgets Qt6::DBus Qt6::Sql KF6::Service KF6::KIOGui KF6::ConfigCore)

include(GNUInstallDirs)
install(TARGETS shell312-gerenciador RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES packaging/shell312-gerenciador.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES res/ico/shell312-gerenciador.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
