// Teste visual do tema de bordas, fora do KWin:
//   QT_QPA_PLATFORM=offscreen python3 tools/testar_moldura.py SAIDA.png
import QtQuick
import QtQuick.Window
import "../res/kwin/contents/ui"

Window {
    width: 760; height: 300; visible: true; color: "#008080"
    Item {
        id: tudo
        anchors.fill: parent
        Moldura312 { x: 10; y: 10; width: 360; height: 120; titulo: "Gerenciador de Programas"; ativa: true }
        Moldura312 { x: 390; y: 10; width: 360; height: 120; titulo: "Konsole (inativa)"; ativa: false }
        Moldura312 { x: 10; y: 150; width: 360; height: 120; titulo: "Executar"; podeMin: false; podeMax: false }
        Moldura312 { x: 390; y: 150; width: 360; height: 60; titulo: "Maximizada"; maxi: true }
        Moldura312 { x: 390; y: 220; width: 360; height: 60; titulo: "Azul claro"; corTituloAtivo: "#a6caf0"; corTextoAtivo: "black"; corBordaAtiva: "#a6caf0" }
    }
}
