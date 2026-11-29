// config.h - opções do programa (~/.config/shell312/shell312.ini)
#pragma once

#include <QColor>
#include <QPoint>
#include <QString>

struct Config {
    // menu Opções do Gerenciador de Programas (estilo clássico)
    bool autoOrganizar = true;
    bool minimizarAoUsar = false;
    bool salvarAoSair = true;
    bool confirmarSair = true;
    bool iconesAbertos = false;
    bool rotulosArea = true;        // Janela > Nomes embaixo dos ícones (área de trabalho)
    bool focoMouse = false;         // Janela > Foco ao passar o mouse (KWin FocusFollowsMouse durante o modo)     // Janela > Ícones dos programas abertos (não só dos minimizados)
    bool maximizarAcimaIcones = false; // Janela > Maximizar acima dos ícones (janelas maximizadas não cobrem o rodapé)      // aviso "Isto encerrará sua sessão do Shell 3.12"
    // extras
    bool ocultarPaineis = true;     // painéis do Plasma em ocultar automaticamente durante o modo Shell 3.12
    bool avisoCanto = true;         // Bandeja: aviso no canto da tela ao chegar notificação
    bool naoPerturbe = false;       // Bandeja: guarda as notificações sem aviso nem pisca-pisca
    bool piscar = true;
    // mini bandeja na área de trabalho (relógio, som, rede, bateria), configurada na própria Bandeja
    bool miniBandeja = false;      // desligada até o usuário ligar (Bandeja › Opções)
    bool miniRelogio = true, miniSom = true, miniMic = true, miniRede = true, miniBateria = true;
    QPoint miniPos{-1, -1};
    int miniTamanho = 32;
    bool miniTexto = true;          // data embaixo do relógio analógico (modo "só analógico"; o "analógico e digital" sempre mostra a hora)
    bool bandejaNoRelogio = false;  // esconde o ícone da Bandeja na área de trabalho; o clique no relógio abre a Bandeja           // tamanho do relógio da mini bandeja, em px (32 = um ícone)
    int miniModo = 0;               // 0 = itens escolhidos; 1 = só relógio digital; 2 = só analógico; 3 = analógico e digital         // -1 = canto inferior direito             // Bandeja: ícone minimizado pisca quando algo chega
    bool bordas312 = true;           // tema de bordas clássicas (Aurorae) no KWin durante o modo Shell 3.12
    QColor corFundo{0, 128, 128};
    QString papelParede;            // imagem (vazio = só a cor)
    int papelModo = 0;              // 0 centralizado, 1 lado a lado, 2 esticado

    static Config &instancia();
    void carregar();
    void salvar() const;
    static QString pasta();         // ~/.config/shell312
};
