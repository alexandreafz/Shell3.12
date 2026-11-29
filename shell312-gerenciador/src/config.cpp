// config.cpp
#include "config.h"

#include <QDir>
#include <QSettings>
#include <QStandardPaths>

Config &Config::instancia() {
    static Config c;
    return c;
}

QString Config::pasta() {
    QString p = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + QStringLiteral("/shell312-gerenciador");
    QDir().mkpath(p);
    return p;
}

void Config::carregar() {
    QSettings s(pasta() + QStringLiteral("/shell312-gerenciador.ini"), QSettings::IniFormat);
    s.beginGroup(QStringLiteral("Opcoes"));
    autoOrganizar = s.value(QStringLiteral("AutoOrganizar"), autoOrganizar).toBool();
    minimizarAoUsar = s.value(QStringLiteral("MinimizarAoUsar"), minimizarAoUsar).toBool();
    salvarAoSair = s.value(QStringLiteral("SalvarAoSair"), salvarAoSair).toBool();
    confirmarSair = s.value(QStringLiteral("ConfirmarSair"), confirmarSair).toBool();
    focoMouse = s.value(QStringLiteral("FocoAoPassarMouse"), focoMouse).toBool();
    maximizarAcimaIcones = s.value(QStringLiteral("MaximizarAcimaIcones"), maximizarAcimaIcones).toBool();
    ocultarPaineis = s.value(QStringLiteral("OcultarPaineis"), ocultarPaineis).toBool();
    bordas312 = s.value(QStringLiteral("Bordas312"), bordas312).toBool();
    s.endGroup();
    s.beginGroup(QStringLiteral("AreaDeTrabalho"));
    corFundo = QColor(s.value(QStringLiteral("Cor"), corFundo.name()).toString());
    if (!corFundo.isValid()) corFundo = QColor(0, 128, 128);
    papelParede = s.value(QStringLiteral("PapelDeParede"), papelParede).toString();
    papelModo = s.value(QStringLiteral("Modo"), papelModo).toInt();
    s.endGroup();
}

void Config::salvar() const {
    QSettings s(pasta() + QStringLiteral("/shell312-gerenciador.ini"), QSettings::IniFormat);
    s.beginGroup(QStringLiteral("Opcoes"));
    s.setValue(QStringLiteral("AutoOrganizar"), autoOrganizar);
    s.setValue(QStringLiteral("MinimizarAoUsar"), minimizarAoUsar);
    s.setValue(QStringLiteral("SalvarAoSair"), salvarAoSair);
    s.setValue(QStringLiteral("ConfirmarSair"), confirmarSair);
    s.setValue(QStringLiteral("FocoAoPassarMouse"), focoMouse);
    s.setValue(QStringLiteral("MaximizarAcimaIcones"), maximizarAcimaIcones);
    s.setValue(QStringLiteral("OcultarPaineis"), ocultarPaineis);
    s.setValue(QStringLiteral("Bordas312"), bordas312);
    s.endGroup();
    s.beginGroup(QStringLiteral("AreaDeTrabalho"));
    s.setValue(QStringLiteral("Cor"), corFundo.name());
    s.setValue(QStringLiteral("PapelDeParede"), papelParede);
    s.setValue(QStringLiteral("Modo"), papelModo);
    s.endGroup();
}
