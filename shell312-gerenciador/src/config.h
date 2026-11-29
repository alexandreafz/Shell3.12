// config.h - opções do programa (~/.config/shell312-gerenciador/shell312-gerenciador.ini)
#pragma once

#include <QColor>
#include <QString>

struct Config {
    // menu Opções do Gerenciador de Programas (estilo clássico)
    bool autoOrganizar = true;
    bool minimizarAoUsar = false;
    bool salvarAoSair = true;
    bool confirmarSair = true;
    bool focoMouse = false;         // Janela > Foco ao passar o mouse (KWin FocusFollowsMouse durante o modo)
    bool maximizarAcimaIcones = false; // Janela > Maximizar acima dos ícones (janelas maximizadas não cobrem o rodapé)      // aviso "Isto encerrará sua sessão do Shell 3.12"
    // extras
    bool ocultarPaineis = true;     // painéis do Plasma em ocultar automaticamente durante o modo Shell 3.12
    bool bordas312 = true;           // tema de bordas clássicas (Aurorae) no KWin durante o modo Shell 3.12
    QColor corFundo{0, 128, 128};
    QString papelParede;            // imagem (vazio = só a cor)
    int papelModo = 0;              // 0 centralizado, 1 lado a lado, 2 esticado

    static Config &instancia();
    void carregar();
    void salvar() const;
    static QString pasta();         // ~/.config/shell312-gerenciador
};
