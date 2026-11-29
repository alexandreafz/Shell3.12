// main.qml - decoração de janelas do Shell 3.12 para o KWin (tema QML do Aurorae).
// Estilo clássico: caixa do menu de controle à esquerda (não o ícone do programa), ▼ ▲ à direita;
// caixas de diálogo (sem minimizar/maximizar) só com a caixa do menu.
import QtQuick
import org.kde.kwin.decoration

Decoration {
    id: root
    alpha: false
    Component.onCompleted: {
        borders.left = 4;
        borders.right = 4;
        borders.bottom = 4;
        borders.top = 4 + 18 + 1;
        maximizedBorders.left = 0;
        maximizedBorders.right = 0;
        maximizedBorders.bottom = 0;
        maximizedBorders.top = 18 + 1;
    }
    Moldura312 {
        anchors.fill: parent
        ativa: decoration.client.active
        titulo: decoration.client.caption
        maxi: decoration.client.maximized
        podeMin: decoration.client.minimizeable
        podeMax: decoration.client.maximizeable
        podeFechar: decoration.client.closeable
        onMenuClique: decoration.requestShowWindowMenu()
        onMenuDuploClique: decoration.requestClose()
        onMinimizar: decoration.requestMinimize()
        onFechar: decoration.requestClose()
        onMaximizar: (botao) => decoration.requestToggleMaximization(botao)
    }
    // área da barra de título que arrasta a janela (os botões ficam por cima)
    Item {
        id: areaTitulo
        x: decoration.client.maximized ? 0 : 4
        y: decoration.client.maximized ? 0 : 4
        width: root.width - 2 * x
        height: 18
        Component.onCompleted: decoration.installTitleItem(areaTitulo)
    }
}
