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
    QString p = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + QStringLiteral("/shell312");
    QDir().mkpath(p);
    return p;
}

void Config::carregar() {
    QSettings s(pasta() + QStringLiteral("/shell312.ini"), QSettings::IniFormat);
    s.beginGroup(QStringLiteral("Opcoes"));
    autoOrganizar = s.value(QStringLiteral("AutoOrganizar"), autoOrganizar).toBool();
    minimizarAoUsar = s.value(QStringLiteral("MinimizarAoUsar"), minimizarAoUsar).toBool();
    salvarAoSair = s.value(QStringLiteral("SalvarAoSair"), salvarAoSair).toBool();
    confirmarSair = s.value(QStringLiteral("ConfirmarSair"), confirmarSair).toBool();
    focoMouse = s.value(QStringLiteral("FocoAoPassarMouse"), focoMouse).toBool();
    iconesAbertos = s.value(QStringLiteral("IconesProgramasAbertos"), iconesAbertos).toBool();
    rotulosArea = s.value(QStringLiteral("RotulosAreaTrabalho"), rotulosArea).toBool();
    maximizarAcimaIcones = s.value(QStringLiteral("MaximizarAcimaIcones"), maximizarAcimaIcones).toBool();
    ocultarPaineis = s.value(QStringLiteral("OcultarPaineis"), ocultarPaineis).toBool();
    bordas312 = s.value(QStringLiteral("Bordas312"), bordas312).toBool();
    avisoCanto = s.value(QStringLiteral("AvisoCanto"), avisoCanto).toBool();
    piscar = s.value(QStringLiteral("Piscar"), piscar).toBool();
    miniBandeja = s.value(QStringLiteral("MiniBandeja"), miniBandeja).toBool();
    miniRelogio = s.value(QStringLiteral("MiniRelogio"), miniRelogio).toBool();
    miniSom = s.value(QStringLiteral("MiniSom"), miniSom).toBool();
    miniMic = s.value(QStringLiteral("MiniMicrofone"), miniMic).toBool();
    miniRede = s.value(QStringLiteral("MiniRede"), miniRede).toBool();
    miniBateria = s.value(QStringLiteral("MiniBateria"), miniBateria).toBool();
    miniPos = s.value(QStringLiteral("MiniPosicao"), miniPos).toPoint();
    miniModo = qBound(0, s.value(QStringLiteral("MiniModo"), miniModo).toInt(), 3);
    miniTexto = s.value(QStringLiteral("MiniTexto"), miniTexto).toBool();
    bandejaNoRelogio = s.value(QStringLiteral("BandejaNoRelogio"), bandejaNoRelogio).toBool();
    miniTamanho = qBound(24, s.value(QStringLiteral("MiniTamanho"), miniTamanho).toInt(), 160);
    naoPerturbe = s.value(QStringLiteral("NaoPerturbe"), naoPerturbe).toBool();
    s.endGroup();
    s.beginGroup(QStringLiteral("AreaDeTrabalho"));
    corFundo = QColor(s.value(QStringLiteral("Cor"), corFundo.name()).toString());
    if (!corFundo.isValid()) corFundo = QColor(0, 128, 128);
    papelParede = s.value(QStringLiteral("PapelDeParede"), papelParede).toString();
    papelModo = s.value(QStringLiteral("Modo"), papelModo).toInt();
    s.endGroup();
}

void Config::salvar() const {
    QSettings s(pasta() + QStringLiteral("/shell312.ini"), QSettings::IniFormat);
    s.beginGroup(QStringLiteral("Opcoes"));
    s.setValue(QStringLiteral("AutoOrganizar"), autoOrganizar);
    s.setValue(QStringLiteral("MinimizarAoUsar"), minimizarAoUsar);
    s.setValue(QStringLiteral("SalvarAoSair"), salvarAoSair);
    s.setValue(QStringLiteral("ConfirmarSair"), confirmarSair);
    s.setValue(QStringLiteral("IconesProgramasAbertos"), iconesAbertos);
    s.setValue(QStringLiteral("RotulosAreaTrabalho"), rotulosArea);
    s.setValue(QStringLiteral("FocoAoPassarMouse"), focoMouse);
    s.setValue(QStringLiteral("MaximizarAcimaIcones"), maximizarAcimaIcones);
    s.setValue(QStringLiteral("OcultarPaineis"), ocultarPaineis);
    s.setValue(QStringLiteral("Bordas312"), bordas312);
    s.setValue(QStringLiteral("AvisoCanto"), avisoCanto);
    s.setValue(QStringLiteral("Piscar"), piscar);
    s.setValue(QStringLiteral("MiniBandeja"), miniBandeja);
    s.setValue(QStringLiteral("MiniRelogio"), miniRelogio);
    s.setValue(QStringLiteral("MiniSom"), miniSom);
    s.setValue(QStringLiteral("MiniMicrofone"), miniMic);
    s.setValue(QStringLiteral("MiniRede"), miniRede);
    s.setValue(QStringLiteral("MiniBateria"), miniBateria);
    s.setValue(QStringLiteral("MiniPosicao"), miniPos);
    s.setValue(QStringLiteral("MiniModo"), miniModo);
    s.setValue(QStringLiteral("MiniTamanho"), miniTamanho);
    s.setValue(QStringLiteral("MiniTexto"), miniTexto);
    s.setValue(QStringLiteral("BandejaNoRelogio"), bandejaNoRelogio);
    s.setValue(QStringLiteral("NaoPerturbe"), naoPerturbe);
    s.endGroup();
    s.beginGroup(QStringLiteral("AreaDeTrabalho"));
    s.setValue(QStringLiteral("Cor"), corFundo.name());
    s.setValue(QStringLiteral("PapelDeParede"), papelParede);
    s.setValue(QStringLiteral("Modo"), papelModo);
    s.endGroup();
}
