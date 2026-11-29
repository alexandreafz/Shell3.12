// estilo.cpp - aparência Shell 3.12 com fontes suavizadas e cores de 32 bits
#include "estilo.h"
#include "traducao.h"

#include "config.h"

#include <QApplication>
#include <QDialogButtonBox>
#include <QFontDatabase>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QStyleFactory>
#include <QStyleOption>
#include <QWidget>
#include <QtMath>

namespace Estilo {

namespace {
// cores do "Padrão" (posição AreaTrabalho não é usada: vem da Config)
QList<QColor> g_cores = {verdeAzulado, branco, cinza, cinza, azul, branco, branco, preto, branco, preto,
                         branco, preto, azul, branco, cinza, preto, cinzaEscuro};
} // namespace

QColor cor(Elemento e) {
    if (e == AreaTrabalho) return Config::instancia().corFundo;
    return g_cores.value(e);
}

QString nomeElemento(int e) {
    static const char *const nomes[NumElementos] = {
        "Área de trabalho", "Fundo do aplicativo", "Borda ativa", "Borda inativa", "Barra de título ativa",
        "Texto da barra de título ativa", "Barra de título inativa", "Texto da barra de título inativa",
        "Barra de menus", "Texto do menu", "Fundo da janela", "Texto da janela", "Realce", "Texto realçado",
        "Face do botão", "Texto do botão", "Texto desativado"};
    return (e >= 0 && e < NumElementos) ? T(nomes[e]) : QString();
}

void definirCores(const QList<QColor> &cores, bool reaplicar) {
    for (int i = 0; i < NumElementos && i < cores.size(); ++i)
        if (i != AreaTrabalho && cores[i].isValid()) g_cores[i] = cores[i];
    if (!reaplicar) return;
    aplicarCores();
    const QWidgetList todos = QApplication::allWidgets();
    for (QWidget *w : todos) w->update();
}

QFont fonteSistema() {
    QFont f = QFontDatabase::systemFont(QFontDatabase::GeneralFont);
    f.setBold(true);
    f.setStyleStrategy(QFont::PreferAntialias);
    return f;
}

QFont fonteIcone() {
    QFont f = QFontDatabase::systemFont(QFontDatabase::GeneralFont);
    f.setPointSizeF(f.pointSizeF() * 0.9);
    f.setStyleStrategy(QFont::PreferAntialias);
    return f;
}

namespace {
/** Tamanho de 1 pixel de tela em unidades lógicas (0,8 com escala de 125%). */
qreal pixelTela(const QPainter &p) {
    const qreal dpr = p.device() ? p.device()->devicePixelRatioF() : 1.0;
    return dpr > 0 ? 1.0 / dpr : 1.0;
}
/** Quantas linhas de tela correspondem a "n" pixels lógicos (sem frações: fica nítido). */
int linhasTela(const QPainter &p, int n) { return qMax(1, qFloor(n / pixelTela(p) + 0.01)); }
} // namespace

// As bordas são desenhadas em pixels de tela inteiros: com escala fracionária (125%) cada linha
// teria 1,25 px e sairia com espessuras desiguais.
static void relevoF(QPainter &p, const QRectF &q, bool afundado, int largura);
void relevo(QPainter &p, const QRect &r, bool afundado, int largura) { relevoF(p, QRectF(r), afundado, largura); }

static void relevoF(QPainter &p, const QRectF &q, bool afundado, int largura) {
    p.save();
    p.setRenderHint(QPainter::Antialiasing, false);
    const QColor claro = afundado ? cinzaEscuro : branco;
    const QColor escuro = afundado ? branco : cinzaEscuro;
    const qreal u = pixelTela(p);
    const int n = linhasTela(p, largura);
    for (int k = 0; k < n; ++k) {
        const qreal o = k * u;
        const qreal L = q.left() + o, T = q.top() + o, R = q.left() + q.width() - o, B = q.top() + q.height() - o;
        p.fillRect(QRectF(L, T, R - L - u, u), claro);
        p.fillRect(QRectF(L, T, u, B - T - u), claro);
        p.fillRect(QRectF(L + u, B - u, R - L - u, u), escuro);
        p.fillRect(QRectF(R - u, T + u, u, B - T - u), escuro);
    }
    p.restore();
}

void botao(QPainter &p, const QRect &r, bool pressionado, bool padrao) {
    p.save();
    p.setRenderHint(QPainter::Antialiasing, false);
    p.fillRect(r.adjusted(1, 1, -1, -1), cor(FaceBotao));
    const int g = padrao ? 2 : 1; // botão padrão: contorno mais grosso
    for (int i = 0; i < g; ++i) {
        QRect q = r.adjusted(i, i, -i, -i);
        // contorno com os cantos cortados
        p.fillRect(QRect(q.left() + 1, q.top(), q.width() - 2, 1), preto);
        p.fillRect(QRect(q.left() + 1, q.bottom(), q.width() - 2, 1), preto);
        p.fillRect(QRect(q.left(), q.top() + 1, 1, q.height() - 2), preto);
        p.fillRect(QRect(q.right(), q.top() + 1, 1, q.height() - 2), preto);
    }
    QRect dentro = r.adjusted(g, g, -g, -g);
    if (pressionado)
        p.fillRect(QRect(dentro.left(), dentro.top(), dentro.width(), 1), cinzaEscuro),
        p.fillRect(QRect(dentro.left(), dentro.top(), 1, dentro.height()), cinzaEscuro);
    else
        relevo(p, dentro, false, 2);
    p.restore();
}

void botaoTitulo(QPainter &p, const QRect &r, bool pressionado) {
    p.save();
    p.setRenderHint(QPainter::Antialiasing, false);
    const qreal u = pixelTela(p);
    const qreal c = linhasTela(p, 1) * u; // contorno preto: 1 pixel lógico em pixels de tela inteiros
    const QRectF q(r);
    p.fillRect(q, preto);
    const QRectF d = q.adjusted(c, c, -c, -c);
    p.fillRect(d, cor(FaceBotao));
    if (pressionado) {
        p.fillRect(QRectF(d.left(), d.top(), d.width(), u), cinzaEscuro);
        p.fillRect(QRectF(d.left(), d.top(), u, d.height()), cinzaEscuro);
    } else {
        relevoF(p, d, false, 2);
    }
    p.restore();
}

void seta(QPainter &p, QPoint c, bool cima, int tam) {
    // triângulo cheio e suavizado (base 2*tam-1, altura tam, nas setas clássicas)
    p.save();
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setPen(Qt::NoPen);
    p.setBrush(preto);
    const QPointF m = QPointF(c) + QPointF(0.5, 0.5);
    const qreal meia = tam - 0.5, h = tam;
    QPolygonF t;
    if (cima)
        t << QPointF(m.x(), m.y() - h / 2) << QPointF(m.x() + meia, m.y() + h / 2) << QPointF(m.x() - meia, m.y() + h / 2);
    else
        t << QPointF(m.x(), m.y() + h / 2) << QPointF(m.x() + meia, m.y() - h / 2) << QPointF(m.x() - meia, m.y() - h / 2);
    p.drawPolygon(t);
    p.restore();
}

void caixaMenuControle(QPainter &p, const QRect &r, bool pressionado) {
    p.save();
    p.setRenderHint(QPainter::Antialiasing, false);
    p.fillRect(r, pressionado ? cinzaEscuro : cor(FaceBotao));
    const int h = qMax(3, r.height() / 6);
    QRect barra(r.left() + 3, r.center().y() - h / 2, r.width() - 6, h);
    p.fillRect(barra.translated(1, 1), cinzaEscuro);
    p.fillRect(barra, branco);
    p.setPen(preto);
    p.drawRect(barra.adjusted(0, 0, -1, -1));
    p.restore();
}

// ---------------------------------------------------------------- ícones

static QPixmap desenharIcone(int s, bool grupo) {
    QPixmap px(s, s);
    px.fill(Qt::transparent);
    QPainter p(&px);
    p.setRenderHint(QPainter::Antialiasing, true);
    const qreal u = s / 32.0;
    auto R = [u](qreal x, qreal y, qreal w, qreal h) { return QRectF(x * u, y * u, w * u, h * u); };
    if (grupo) {
        // janelinha de grupo: título azul, quatro ícones coloridos
        p.fillRect(R(3, 4, 26, 24), cinza);
        p.setPen(QPen(preto, qMax<qreal>(1, u)));
        p.drawRect(R(3, 4, 26, 24));
        p.fillRect(R(4, 5, 24, 5), azul);
        p.fillRect(R(6, 12, 20, 14), branco);
        const QColor cores[4] = {QColor(255, 210, 0), QColor(0, 190, 255), QColor(230, 60, 200), QColor(40, 200, 80)};
        const QPointF pos[4] = {{8, 14}, {17, 14}, {8, 20}, {17, 20}};
        for (int i = 0; i < 4; ++i) {
            p.setBrush(cores[i]);
            p.drawRoundedRect(R(pos[i].x(), pos[i].y(), 7, 5), 1 * u, 1 * u);
        }
    } else {
        // ícone do programa: janela clássica com barra azul e três ícones
        QLinearGradient g(0, 0, 0, s);
        g.setColorAt(0, QColor(0, 150, 150));
        g.setColorAt(1, QColor(0, 100, 110));
        p.setPen(Qt::NoPen);
        p.setBrush(g);
        p.drawRoundedRect(R(1, 1, 30, 30), 4 * u, 4 * u);
        p.setPen(QPen(preto, qMax<qreal>(1, u)));
        p.setBrush(branco);
        p.drawRect(R(5, 6, 22, 20));
        p.fillRect(R(5.5, 6.5, 21, 5), azul);
        p.fillRect(R(5.5, 6.5, 5, 5), cinza);
        const QColor cores[3] = {QColor(255, 200, 0), QColor(220, 40, 40), QColor(40, 160, 255)};
        for (int i = 0; i < 3; ++i) {
            p.setBrush(cores[i]);
            p.drawRect(R(8 + i * 6.5, 15, 4.5, 4.5));
        }
        p.setPen(QPen(cinzaEscuro, qMax<qreal>(1, u * 0.8)));
        p.drawLine(QPointF(8 * u, 23 * u), QPointF(24 * u, 23 * u));
    }
    return px;
}

QIcon iconeApp() {
    static QIcon ic(QStringLiteral(":/ico/shell312-gerenciador.svg")); // o mesmo ícone do menu (res/ico/shell312-gerenciador.svg)
    return ic;
}

QIcon iconeGrupo() {
    static QIcon ic = [] {
        QIcon i;
        for (int s : {16, 32, 48, 64}) i.addPixmap(desenharIcone(s, true));
        return i;
    }();
    return ic;
}

// ---------------------------------------------------------------- estilo

Estilo312::Estilo312() : QProxyStyle(QStyleFactory::create(QStringLiteral("Fusion"))) {}

void Estilo312::drawPrimitive(PrimitiveElement pe, const QStyleOption *opt, QPainter *p, const QWidget *w) const {
    switch (pe) {
    case PE_PanelButtonCommand: {
        const bool press = opt->state & (State_Sunken | State_On);
        bool padrao = false;
        if (auto b = qstyleoption_cast<const QStyleOptionButton *>(opt))
            padrao = b->features & QStyleOptionButton::DefaultButton;
        botao(*p, opt->rect, press, padrao);
        return;
    }
    case PE_FrameDefaultButton:
        return;
    case PE_FrameFocusRect: {
        // retângulo pontilhado clássico
        p->save();
        QPen pen(preto, 1, Qt::DotLine);
        p->setPen(pen);
        p->setBrush(Qt::NoBrush);
        p->drawRect(opt->rect.adjusted(0, 0, -1, -1));
        p->restore();
        return;
    }
    case PE_FrameLineEdit:
    case PE_Frame:
    case PE_FrameGroupBox: {
        if (pe == PE_FrameGroupBox) {
            p->save();
            p->setPen(preto);
            p->drawRect(opt->rect.adjusted(0, 0, -1, -1));
            p->restore();
            return;
        }
        p->save();
        p->setPen(preto);
        p->drawRect(opt->rect.adjusted(0, 0, -1, -1));
        p->restore();
        return;
    }
    default:
        QProxyStyle::drawPrimitive(pe, opt, p, w);
    }
}

void Estilo312::drawControl(ControlElement ce, const QStyleOption *opt, QPainter *p, const QWidget *w) const {
    QProxyStyle::drawControl(ce, opt, p, w);
}

int Estilo312::styleHint(StyleHint sh, const QStyleOption *opt, const QWidget *w, QStyleHintReturn *ret) const {
    switch (sh) {
    case SH_UnderlineShortcut:
        return 1; // o estilo clássico sempre sublinha a tecla de atalho
    case SH_DialogButtonBox_ButtonsHaveIcons:
    case SH_Menu_FlashTriggeredItem:
        return 0;
    case SH_DialogButtonLayout:
        return QDialogButtonBox::WinLayout;
    default:
        return QProxyStyle::styleHint(sh, opt, w, ret);
    }
}

int Estilo312::pixelMetric(PixelMetric pm, const QStyleOption *opt, const QWidget *w) const {
    switch (pm) {
    case PM_ButtonShiftHorizontal:
    case PM_ButtonShiftVertical:
        return 1;
    case PM_DefaultFrameWidth:
        return 1;
    default:
        return QProxyStyle::pixelMetric(pm, opt, w);
    }
}

void aplicar(QApplication &app) {
    app.setStyle(new Estilo312);
    QFont f = QFontDatabase::systemFont(QFontDatabase::GeneralFont);
    f.setStyleStrategy(QFont::PreferAntialias);
    app.setFont(f);
    QFont negrito = fonteSistema();
    app.setFont(negrito, "QMenuBar");
    app.setFont(negrito, "QMenu");
    app.setFont(negrito, "QPushButton");
    app.setFont(negrito, "QLabel");
    app.setFont(negrito, "QRadioButton");
    app.setFont(negrito, "QCheckBox");
    app.setFont(negrito, "QGroupBox");
    aplicarCores();
}

void aplicarCores() {
    auto *app = qApp;
    if (!app) return;
    const QColor face = cor(FaceBotao), texto = cor(TextoJanela), desat = cor(TextoDesativado);
    QPalette pal;
    pal.setColor(QPalette::Window, face);
    pal.setColor(QPalette::WindowText, texto);
    pal.setColor(QPalette::Base, cor(FundoJanela));
    pal.setColor(QPalette::AlternateBase, cor(FundoJanela));
    pal.setColor(QPalette::Text, texto);
    pal.setColor(QPalette::Button, face);
    pal.setColor(QPalette::ButtonText, cor(TextoBotao));
    pal.setColor(QPalette::Highlight, cor(Realce));
    pal.setColor(QPalette::HighlightedText, cor(TextoRealcado));
    pal.setColor(QPalette::Light, branco);
    pal.setColor(QPalette::Midlight, face);
    pal.setColor(QPalette::Mid, cinzaEscuro);
    pal.setColor(QPalette::Dark, cinzaEscuro);
    pal.setColor(QPalette::Shadow, preto);
    pal.setColor(QPalette::ToolTipBase, QColor(255, 255, 225));
    pal.setColor(QPalette::ToolTipText, preto);
    pal.setColor(QPalette::PlaceholderText, desat);
    pal.setColor(QPalette::Disabled, QPalette::WindowText, desat);
    pal.setColor(QPalette::Disabled, QPalette::Text, desat);
    // botões desativados: sempre o cinza-escuro clássico (o "Texto desativado" pode ser igual à face do botão)
    pal.setColor(QPalette::Disabled, QPalette::ButtonText, cinzaEscuro);
    app->setPalette(pal);

    QString css = QStringLiteral(R"(
        QMenuBar, #linhaMenus { background: @menu; border-bottom: 1px solid black; padding: 0px; font-weight: bold; }
        QMenuBar::item { background: transparent; color: @tmenu; padding: 3px 8px; }
        QMenuBar::item:selected, QMenuBar::item:pressed { background: @realce; color: @trealce; }
        QMenu { background: @menu; border: 1px solid black; padding: 1px; font-weight: bold; }
        QMenu::item { color: @tmenu; padding: 3px 28px 3px 22px; }
        QMenu::item:selected { background: @realce; color: @trealce; }
        QMenu::item:disabled { color: @desat; }
        QMenu::item:disabled:selected { background: @realce; color: @desat; }
        QMenu::separator { height: 1px; background: black; margin: 3px 0px; }
        QMenu::indicator { width: 14px; height: 14px; left: 4px; }
        QPushButton { font-weight: bold; min-width: 70px; min-height: 22px; padding: 2px 10px; }
        QLineEdit, QSpinBox, QComboBox { background: @fundo; color: @texto; border: 1px solid black; padding: 2px; min-height: 18px; }
        QListWidget, QListView, QTreeView { background: @fundo; color: @texto; border: 1px solid black; }
        QLabel, QCheckBox, QRadioButton, QGroupBox { font-weight: bold; }
        QToolTip { border: 1px solid black; }
    )");
    // nomes mais longos primeiro (@trealce antes de @realce etc.)
    const QList<QPair<QString, Elemento>> troca = {
        {QStringLiteral("@trealce"), TextoRealcado}, {QStringLiteral("@realce"), Realce},
        {QStringLiteral("@tmenu"), TextoMenu},       {QStringLiteral("@menu"), BarraMenus},
        {QStringLiteral("@desat"), TextoDesativado}, {QStringLiteral("@fundo"), FundoJanela},
        {QStringLiteral("@texto"), TextoJanela}};
    for (const auto &t : troca) css.replace(t.first, cor(t.second).name());
    app->setStyleSheet(css);
}

} // namespace Estilo
