// Moldura312.qml - bordas e barra de título do Shell 3.12 (desenho; os cliques viram sinais).
// Separado do main.qml para poder ser testado fora do KWin (tools/testar_moldura.qml).
// As cores "cor..." são trocadas pelo programa pelas do esquema de cores (Opções > Cores).
import QtQuick

Item {
    id: m
    property bool ativa: true
    property string titulo: ""
    property bool maxi: false
    property bool podeMin: true
    property bool podeMax: true
    property bool podeFechar: true

    property color corTituloAtivo: "#000080"
    property color corTextoAtivo: "#ffffff"
    property color corTituloInativo: "#ffffff"
    property color corTextoInativo: "#000000"
    property color corBordaAtiva: "#c0c0c0"
    property color corBordaInativa: "#c0c0c0"
    property color corFace: "#c0c0c0"

    signal menuClique()
    signal menuDuploClique()
    signal minimizar()
    signal maximizar(int botao)
    signal fechar()

    readonly property int b: maxi ? 0 : 4   // borda
    readonly property int t: 18             // barra de título
    readonly property int canto: 22         // marcas dos cantos

    // ---- borda (preto, cor da borda, preto) com as marcas dos cantos
    Rectangle {
        anchors.fill: parent
        visible: !m.maxi
        color: m.ativa ? m.corBordaAtiva : m.corBordaInativa
        border.color: "black"
        border.width: 1
    }
    Rectangle {
        visible: !m.maxi
        x: 3; y: 3; width: parent.width - 6; height: parent.height - 6
        color: "transparent"
        border.color: "black"
        border.width: 1
    }
    Repeater {
        model: m.maxi ? [] : [
            [m.canto, 0, 1, 4], [m.width - m.canto - 1, 0, 1, 4],
            [m.canto, m.height - 4, 1, 4], [m.width - m.canto - 1, m.height - 4, 1, 4],
            [0, m.canto, 4, 1], [0, m.height - m.canto - 1, 4, 1],
            [m.width - 4, m.canto, 4, 1], [m.width - 4, m.height - m.canto - 1, 4, 1]]
        Rectangle {
            x: modelData[0]; y: modelData[1]; width: modelData[2]; height: modelData[3]
            color: "black"
        }
    }

    // ---- barra de título
    Item {
        id: barra
        x: m.b; y: m.b
        width: m.width - 2 * m.b
        height: m.t
        Rectangle {
            anchors.fill: parent
            color: m.ativa ? m.corTituloAtivo : m.corTituloInativo
        }
        Rectangle { // linha preta embaixo do título
            x: 0; y: m.t; width: parent.width; height: 1
            color: "black"
        }

        // caixa do menu de controle (a "barra" branca); um clique abre o menu, dois fecham
        Item {
            id: caixa
            width: m.t; height: m.t
            property bool apertada: false
            Rectangle { anchors.fill: parent; color: caixa.apertada ? "#808080" : m.corFace }
            Rectangle { // sombra
                x: 4; y: Math.round(m.t / 2) - 1; width: m.t - 6; height: 3
                color: "#808080"
            }
            Rectangle {
                x: 3; y: Math.round(m.t / 2) - 2; width: m.t - 6; height: 3
                color: "white"
                border.color: "black"
                border.width: 1
            }
            MouseArea {
                // no estilo clássico o menu abre na hora, no primeiro clique. (O duplo clique para fechar só
                // funciona se o KWin deixar o segundo clique chegar aqui; senão, Fechar no menu ou Alt+F4.)
                anchors.fill: parent
                acceptedButtons: Qt.LeftButton | Qt.RightButton
                onPressed: {
                    caixa.apertada = true;
                    m.menuClique();
                }
                onReleased: caixa.apertada = false
                onCanceled: caixa.apertada = false
                onDoubleClicked: (ev) => { if (ev.button === Qt.LeftButton) m.menuDuploClique(); }
            }
        }
        Rectangle { // separador da caixa
            x: m.t; y: 0; width: 1; height: m.t
            color: "black"
        }

        // botões ▼ e ▲ (ou ▲▼ para restaurar)
        Row {
            id: botoes
            anchors.right: parent.right
            // botão de fechar oculto (pedido do usuário): não desenha nada; ocupa a largura de três
            // botões logo à esquerda do ▼ e um clique ali fecha a janela, como o X
            Item {
                visible: m.podeMin && m.podeFechar
                width: 3 * m.t; height: m.t
                MouseArea {
                    anchors.fill: parent
                    onClicked: m.fechar()
                }
            }
            Botao312 {
                visible: m.podeMin
                tamanho: m.t; face: m.corFace
                setas: [false]
                onClicado: m.minimizar()
            }
            Botao312 {
                visible: m.podeMax
                tamanho: m.t; face: m.corFace
                setas: m.maxi ? [true, false] : [true]
                maximizar: true
                onClicadoBotao: (botao) => m.maximizar(botao)
            }
        }

        Text {
            anchors.left: caixa.right
            anchors.leftMargin: 3
            anchors.right: botoes.left
            anchors.rightMargin: 2
            height: m.t
            verticalAlignment: Text.AlignVCenter
            horizontalAlignment: Text.AlignHCenter
            elide: Text.ElideRight
            text: m.titulo
            font.bold: true
            color: m.ativa ? m.corTextoAtivo : m.corTextoInativo
            renderType: Text.NativeRendering
        }
    }
}
