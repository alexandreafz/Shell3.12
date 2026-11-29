// Botao312.qml - botão quadrado da barra de título clássica (contorno preto, relevo, setas pretas)
import QtQuick

Item {
    id: bt
    property int tamanho: 18
    property color face: "#c0c0c0"
    property var setas: [true]      // true = ▲, false = ▼ (duas = restaurar)
    property bool maximizar: false
    property bool apertado: false
    signal clicado()
    signal clicadoBotao(int botao)
    width: tamanho; height: tamanho

    Rectangle { anchors.fill: parent; color: "black" }
    Rectangle { x: 1; y: 1; width: bt.width - 2; height: bt.height - 2; color: bt.face }
    // relevo: claro em cima/esquerda, escuro embaixo/direita (2 px); apertado: só a sombra em cima
    Rectangle { visible: !bt.apertado; x: 1; y: 1; width: bt.width - 3; height: 2; color: "white" }
    Rectangle { visible: !bt.apertado; x: 1; y: 1; width: 2; height: bt.height - 3; color: "white" }
    Rectangle { visible: !bt.apertado; x: 2; y: bt.height - 3; width: bt.width - 3; height: 2; color: "#808080" }
    Rectangle { visible: !bt.apertado; x: bt.width - 3; y: 2; width: 2; height: bt.height - 3; color: "#808080" }
    Rectangle { visible: bt.apertado; x: 1; y: 1; width: bt.width - 2; height: 1; color: "#808080" }
    Rectangle { visible: bt.apertado; x: 1; y: 1; width: 1; height: bt.height - 2; color: "#808080" }

    Canvas {
        id: desenho
        anchors.fill: parent
        property var lista: bt.setas
        property bool ap: bt.apertado
        onListaChanged: requestPaint()
        onApChanged: requestPaint()
        onPaint: {
            const c = getContext("2d");
            c.reset();
            c.fillStyle = "black";
            const d = bt.apertado ? 1 : 0;
            const cx = bt.width / 2 + d - 0.5, meia = 3.5, h = 4;
            const n = bt.setas.length;
            for (let i = 0; i < n; ++i) {
                const cima = bt.setas[i];
                // uma seta: centro; duas: uma em cima da outra
                const cy = (n === 1 ? bt.height / 2 : (i === 0 ? bt.height / 2 - 3 : bt.height / 2 + 3)) + d - 0.5;
                c.beginPath();
                if (cima) {
                    c.moveTo(cx, cy - h / 2); c.lineTo(cx + meia, cy + h / 2); c.lineTo(cx - meia, cy + h / 2);
                } else {
                    c.moveTo(cx, cy + h / 2); c.lineTo(cx + meia, cy - h / 2); c.lineTo(cx - meia, cy - h / 2);
                }
                c.closePath();
                c.fill();
            }
        }
    }
    MouseArea {
        anchors.fill: parent
        acceptedButtons: bt.maximizar ? (Qt.LeftButton | Qt.RightButton | Qt.MiddleButton) : Qt.LeftButton
        onPressed: bt.apertado = true
        onReleased: bt.apertado = false
        onCanceled: bt.apertado = false
        onClicked: (ev) => { bt.clicado(); bt.clicadoBotao(ev.button); }
    }
}
