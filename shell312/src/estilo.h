// estilo.h - cores, fontes e desenhos do Shell 3.12 (bevel, botões, setas, moldura)
#pragma once

#include <QColor>
#include <QFont>
#include <QIcon>
#include <QProxyStyle>
#include <QRect>

class QApplication;
class QPainter;

namespace Estilo {

inline const QColor preto{0, 0, 0};
inline const QColor branco{255, 255, 255};
inline const QColor cinza{192, 192, 192};
inline const QColor cinzaEscuro{128, 128, 128};
inline const QColor azul{0, 0, 128};          // barra de título ativa / seleção
inline const QColor verdeAzulado{0, 128, 128}; // fundo padrão da área de trabalho

/** Elementos da tela do esquema de cores (Opções > Cores), na ordem clássica. */
enum Elemento {
    AreaTrabalho, FundoAplicativo, BordaAtiva, BordaInativa, TituloAtivo, TextoTituloAtivo,
    TituloInativo, TextoTituloInativo, BarraMenus, TextoMenu, FundoJanela, TextoJanela,
    Realce, TextoRealcado, FaceBotao, TextoBotao, TextoDesativado, NumElementos
};
/** Cor atual de um elemento (AreaTrabalho fica na Config: corFundo). */
QColor cor(Elemento e);
/** Troca as cores (sem AreaTrabalho) e reaplica paleta/folha de estilo; repinta tudo. */
void definirCores(const QList<QColor> &cores, bool reaplicar = true);
/** Nome do elemento ("Barra de título ativa"...). */
QString nomeElemento(int e);

constexpr int borda = 4;        // borda das janelas
constexpr int altTitulo = 18;   // barra de título
constexpr int tamIcone = 32;    // ícones dos programas

/** Fonte clássica (negrito), mas com a fonte do Plasma e suavização. */
QFont fonteSistema();
/** Fonte dos rótulos de ícones. */
QFont fonteIcone();

/** Relevo 3D: claro em cima/esquerda, escuro embaixo/direita (ou o contrário). */
void relevo(QPainter &p, const QRect &r, bool afundado = false, int largura = 2);
/** Botão clássico: contorno preto com cantos cortados + relevo. */
void botao(QPainter &p, const QRect &r, bool pressionado, bool padrao = false);
/** Botão quadrado da barra de título (sem cantos cortados). */
void botaoTitulo(QPainter &p, const QRect &r, bool pressionado);
/** Triângulo preto (▲/▼) centrado em c. */
void seta(QPainter &p, QPoint c, bool cima, int tam = 4);
/** Caixa do menu de controle (a "barra" branca da esquerda do título). */
void caixaMenuControle(QPainter &p, const QRect &r, bool pressionado);

/** Aplica paleta, estilo e folha de estilo clássicos à aplicação. */
void aplicar(QApplication &app);
/** Só paleta e folha de estilo (depois de mudar o esquema de cores). */
void aplicarCores();

/** Ícone do programa (janela com quatro vidros coloridos). */
QIcon iconeApp();
/** Ícone de grupo de programas (para o grupo minimizado). */
QIcon iconeGrupo();

/** QProxyStyle que desenha botões, molduras e caixas de seleção no estilo clássico. */
class Estilo312 : public QProxyStyle {
public:
    Estilo312();
    void drawPrimitive(PrimitiveElement pe, const QStyleOption *opt, QPainter *p,
                       const QWidget *w = nullptr) const override;
    void drawControl(ControlElement ce, const QStyleOption *opt, QPainter *p,
                     const QWidget *w = nullptr) const override;
    int styleHint(StyleHint sh, const QStyleOption *opt = nullptr, const QWidget *w = nullptr,
                  QStyleHintReturn *ret = nullptr) const override;
    int pixelMetric(PixelMetric pm, const QStyleOption *opt = nullptr, const QWidget *w = nullptr) const override;
};

} // namespace Estilo
