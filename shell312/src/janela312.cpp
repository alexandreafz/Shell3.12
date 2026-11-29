// janela312.cpp
#include "janela312.h"

#include "estilo.h"

#include <QApplication>
#include <QMouseEvent>
#include <QPainter>
#include <QTextLayout>
#include <QTimer>
#include <QtMath>

using namespace Estilo;

namespace {
constexpr int B = Estilo::borda;
constexpr int T = Estilo::altTitulo;
constexpr int CANTO = 22; // marcas dos cantos da borda (no estilo clássico)
constexpr int MIN_L = 120, MIN_A = 60;
} // namespace

// ============================================================== Janela312

Janela312::Janela312(const QString &titulo, QWidget *parent) : QWidget(parent), m_titulo(titulo) {
    setMouseTracking(true);
    setAttribute(Qt::WA_OpaquePaintEvent);
    setMinimumSize(MIN_L, MIN_A);
    m_timerMenu.setSingleShot(true);
    connect(&m_timerMenu, &QTimer::timeout, this, [this] {
        emit pedidoMenu(mapToGlobal(retMenu().bottomLeft() + QPoint(0, 1)));
        m_pressionado = Nada;
        update();
    });
}

void Janela312::setConteudo(QWidget *w) {
    m_conteudo = w;
    w->setParent(this);
    // seta normal dentro do grupo: sem isso o conteúdo herdava o cursor de redimensionar da borda
    // (entrando direto da borda para os ícones, ficava o ▲•▼)
    w->setCursor(Qt::ArrowCursor);
    w->setGeometry(retanguloConteudo());
    w->show();
}

void Janela312::setTitulo(const QString &t) {
    m_titulo = t;
    update();
}

void Janela312::setAtiva(bool a) {
    if (m_ativa == a) return;
    m_ativa = a;
    update();
    if (m_conteudo) m_conteudo->update();
}

void Janela312::setEstado(Estado e) {
    m_estado = e;
    if (m_conteudo) m_conteudo->setGeometry(retanguloConteudo());
    update();
}

QRect Janela312::retanguloConteudo() const {
    if (m_estado == Maximizada) return rect();
    return QRect(B, B + T + 1, width() - 2 * B, height() - 2 * B - T - 1);
}

QRect Janela312::retMenu() const { return QRect(B, B, T, T); }
QRect Janela312::retMax() const { return QRect(width() - B - T, B, T, T); }
QRect Janela312::retMin() const { return QRect(width() - B - 2 * T, B, T, T); }

void Janela312::paintEvent(QPaintEvent *) {
    QPainter p(this);
    if (m_estado == Maximizada) return; // o conteúdo cobre tudo
    const int w = width(), h = height();
    // borda
    p.fillRect(rect(), cor(m_ativa ? BordaAtiva : BordaInativa));
    p.setPen(preto);
    p.drawRect(0, 0, w - 1, h - 1);
    p.drawRect(B - 1, B - 1, w - 2 * B + 1, h - 2 * B + 1);
    // marcas dos cantos
    for (int x : {CANTO, w - CANTO - 1}) {
        p.drawLine(x, 0, x, B - 1);
        p.drawLine(x, h - B, x, h - 1);
    }
    for (int y : {CANTO, h - CANTO - 1}) {
        p.drawLine(0, y, B - 1, y);
        p.drawLine(w - B, y, w - 1, y);
    }
    // barra de título
    QRect titulo(B + T + 1, B, w - 2 * B - 3 * T - 1, T);
    p.fillRect(QRect(B, B, w - 2 * B, T), cor(m_ativa ? TituloAtivo : TituloInativo));
    p.fillRect(QRect(B, B + T, w - 2 * B, 1), preto);
    caixaMenuControle(p, retMenu(), m_pressionado == Menu && m_dentroBotao);
    p.fillRect(QRect(B + T, B, 1, T), preto);
    botaoTitulo(p, retMin().adjusted(0, 0, 0, 0), m_pressionado == BotaoMin && m_dentroBotao);
    botaoTitulo(p, retMax(), m_pressionado == BotaoMax && m_dentroBotao);
    {
        const bool pmin = m_pressionado == BotaoMin && m_dentroBotao;
        const bool pmax = m_pressionado == BotaoMax && m_dentroBotao;
        seta(p, retMin().center() + QPoint(pmin ? 1 : 0, pmin ? 1 : 0), false);
        seta(p, retMax().center() + QPoint(pmax ? 1 : 0, pmax ? 1 : 0), true);
    }
    p.setFont(fonteSistema());
    p.setPen(cor(m_ativa ? TextoTituloAtivo : TextoTituloInativo));
    const QString t = p.fontMetrics().elidedText(m_titulo, Qt::ElideRight, titulo.width() - 4);
    p.drawText(titulo, Qt::AlignCenter, t);
}

void Janela312::resizeEvent(QResizeEvent *) {
    if (m_conteudo) m_conteudo->setGeometry(retanguloConteudo());
}

Janela312::Parte Janela312::parteEm(QPoint p, Qt::Edges *bordas) const {
    if (m_estado == Maximizada) return Nada;
    if (retMenu().contains(p)) return Menu;
    if (retMin().contains(p)) return BotaoMin;
    if (retMax().contains(p)) return BotaoMax;
    Qt::Edges e;
    const int w = width(), h = height();
    const bool naBorda = p.x() < B || p.y() < B || p.x() >= w - B || p.y() >= h - B;
    if (naBorda) {
        // nos cantos (até a marca), redimensiona nas duas direções
        if (p.x() < CANTO) e |= Qt::LeftEdge;
        if (p.x() >= w - CANTO) e |= Qt::RightEdge;
        if (p.y() < CANTO) e |= Qt::TopEdge;
        if (p.y() >= h - CANTO) e |= Qt::BottomEdge;
        // no meio de um lado, só aquele lado
        if (p.x() >= B && p.x() < w - B) e &= ~(Qt::LeftEdge | Qt::RightEdge);
        if (p.y() >= B && p.y() < h - B) e &= ~(Qt::TopEdge | Qt::BottomEdge);
        if (p.x() < B && !(e & Qt::LeftEdge)) e |= Qt::LeftEdge;
        if (p.x() >= w - B && !(e & Qt::RightEdge)) e |= Qt::RightEdge;
        if (p.y() < B && !(e & Qt::TopEdge)) e |= Qt::TopEdge;
        if (p.y() >= h - B && !(e & Qt::BottomEdge)) e |= Qt::BottomEdge;
        if (bordas) *bordas = e;
        return Borda;
    }
    if (p.y() < B + T) return Titulo;
    return Nada;
}

void Janela312::atualizarCursor(QPoint p) {
    Qt::Edges e;
    if (parteEm(p, &e) != Borda) {
        unsetCursor();
        return;
    }
    const bool h = e & (Qt::LeftEdge | Qt::RightEdge), v = e & (Qt::TopEdge | Qt::BottomEdge);
    if (h && v)
        setCursor(((e & Qt::LeftEdge) && (e & Qt::TopEdge)) || ((e & Qt::RightEdge) && (e & Qt::BottomEdge))
                      ? Qt::SizeFDiagCursor
                      : Qt::SizeBDiagCursor);
    else
        setCursor(h ? Qt::SizeHorCursor : Qt::SizeVerCursor);
}

void Janela312::mousePressEvent(QMouseEvent *e) {
    emit pedidoAtivar();
    if (e->button() != Qt::LeftButton) {
        if (e->button() == Qt::RightButton && parteEm(e->position().toPoint()) == Titulo)
            emit pedidoMenu(e->globalPosition().toPoint());
        return;
    }
    m_pressionado = parteEm(e->position().toPoint(), &m_bordas);
    m_dentroBotao = true;
    m_origemGlobal = e->globalPosition().toPoint();
    m_geomInicial = geometry();
    if (m_pressionado == Menu) {
        update();
        // o menu de controle abre na hora (o duplo clique, que fecha, é visto pelo próprio menu:
        // GerenciadorProgramas::menuControle)
        m_timerMenu.start(0);
    } else if (m_pressionado == BotaoMin || m_pressionado == BotaoMax) {
        update();
    }
}

void Janela312::mouseMoveEvent(QMouseEvent *e) {
    const QPoint p = e->position().toPoint();
    if (!(e->buttons() & Qt::LeftButton) || m_pressionado == Nada) {
        atualizarCursor(p);
        return;
    }
    const QPoint d = e->globalPosition().toPoint() - m_origemGlobal;
    QWidget *pai = parentWidget();
    const QRect limite = pai ? pai->rect() : QRect(-10000, -10000, 20000, 20000);
    switch (m_pressionado) {
    case Titulo: {
        QRect g = m_geomInicial.translated(d);
        // não deixa a barra de título sumir da área
        g.moveTop(qBound(limite.top() - B, g.top(), limite.bottom() - B - T));
        g.moveLeft(qBound(limite.left() - g.width() + 40, g.left(), limite.right() - 40));
        setGeometry(g);
        break;
    }
    case Borda: {
        QRect g = m_geomInicial;
        if (m_bordas & Qt::LeftEdge) g.setLeft(qMin(g.left() + d.x(), g.right() - MIN_L));
        if (m_bordas & Qt::RightEdge) g.setRight(qMax(g.right() + d.x(), g.left() + MIN_L));
        if (m_bordas & Qt::TopEdge) g.setTop(qMin(g.top() + d.y(), g.bottom() - MIN_A));
        if (m_bordas & Qt::BottomEdge) g.setBottom(qMax(g.bottom() + d.y(), g.top() + MIN_A));
        setGeometry(g);
        break;
    }
    case BotaoMin:
    case BotaoMax: {
        const bool dentro = (m_pressionado == BotaoMin ? retMin() : retMax()).contains(p);
        if (dentro != m_dentroBotao) {
            m_dentroBotao = dentro;
            update();
        }
        break;
    }
    default:
        break;
    }
}

void Janela312::mouseReleaseEvent(QMouseEvent *e) {
    const Parte era = m_pressionado;
    const bool dentro = m_dentroBotao;
    m_pressionado = Nada;
    update();
    if (e->button() != Qt::LeftButton) return;
    if (era == BotaoMin && dentro) emit pedidoMinimizar();
    else if (era == BotaoMax && dentro) emit pedidoMaximizar();
    if (era == Titulo || era == Borda) m_geomNormal = geometry();
}

void Janela312::mouseDoubleClickEvent(QMouseEvent *e) {
    const Parte pt = parteEm(e->position().toPoint());
    if (pt == Menu) {
        m_timerMenu.stop();
        m_pressionado = Nada;
        update();
        emit pedidoFechar();
    }
    else if (pt == Titulo) emit pedidoMaximizar();
}

// ============================================================== IconeMinimizado

QSize IconeMinimizado::tamanho() { return QSize(84, 70); }

QSize IconeMinimizado::tamanhoUmaLinha() {
    // ícone (2 + 32), espaço (3), uma linha de texto, 3 de folga
    return QSize(84, 2 + tamIcone + 3 + QFontMetrics(fonteIcone()).lineSpacing() + 3);
}

void IconeMinimizado::setUmaLinha(bool b) {
    m_umaLinha = b;
    resize(b ? tamanhoUmaLinha() : tamanho());
    update();
}

IconeMinimizado::IconeMinimizado(const QIcon &icone, const QString &rotulo, QWidget *parent)
    : QWidget(parent), m_icone(icone), m_rotulo(rotulo) {
    resize(tamanho());
    setAttribute(Qt::WA_TranslucentBackground);
    m_timerClique.setSingleShot(true);
    connect(&m_timerClique, &QTimer::timeout, this, [this] { emit clicado(m_posClique); });
}

void IconeMinimizado::setRotulo(const QString &r) {
    m_rotulo = r;
    if (m_semRotulo) setToolTip(r);
    update();
}

void IconeMinimizado::setSemRotulo(bool b) {
    if (b == m_semRotulo) return;
    m_semRotulo = b;
    setToolTip(b ? m_rotulo : QString());
    update();
}

void IconeMinimizado::setSelecionado(bool s) {
    m_sel = s;
    update();
}

void IconeMinimizado::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    const QSize is(tamIcone, tamIcone);
    m_icone.paint(&p, QRect(QPoint((width() - is.width()) / 2, 2), is));
    if (m_semRotulo) { // só o ícone; selecionado ganha um contorno pontilhado
        if (m_sel) {
            p.setPen(QPen(preto, 1, Qt::DotLine));
            p.drawRect(QRect(QPoint((width() - is.width()) / 2 - 2, 0), is + QSize(3, 3)));
        }
        return;
    }
    p.setFont(fonteIcone());
    const QFontMetrics fm = p.fontMetrics();
    const int larg = width() - 4;
    int quebra = Qt::AlignHCenter | Qt::TextWordWrap;
    for (const QString &palavra : m_rotulo.split(QLatin1Char(' ')))
        if (fm.horizontalAdvance(palavra) > larg) quebra = Qt::AlignHCenter | Qt::TextWrapAnywhere;
    // até duas linhas, quebrando por palavra (ou uma só, cortada)
    QString texto = m_umaLinha ? fm.elidedText(m_rotulo, Qt::ElideRight, larg) : m_rotulo;
    if (m_umaLinha) quebra = Qt::AlignHCenter;
    QRect r = fm.boundingRect(QRect(0, 0, larg, 1000), quebra, texto);
    if (!m_umaLinha && r.height() > fm.lineSpacing() * 2) {
        texto = fm.elidedText(texto, Qt::ElideRight, larg * 2 - fm.horizontalAdvance(QStringLiteral("...")));
        r = fm.boundingRect(QRect(0, 0, larg, 1000), quebra, texto);
        r.setHeight(qMin(r.height(), fm.lineSpacing() * 2));
    }
    r.moveTop(2 + tamIcone + 3);
    r.moveLeft((width() - r.width()) / 2);
    QRect fundo = r.adjusted(-2, 0, 2, 1);
    if (m_sel) p.fillRect(fundo, cor(Realce));
    else if (m_fundoRotulo) p.fillRect(fundo, branco);
    p.setPen(m_sel ? cor(TextoRealcado) : preto);
    p.drawText(r, quebra, texto);
}

void IconeMinimizado::mousePressEvent(QMouseEvent *e) {
    raise();
    m_arrastando = false;
    m_inicio = e->globalPosition().toPoint();
    m_posInicial = pos();
}

void IconeMinimizado::mouseMoveEvent(QMouseEvent *e) {
    if (!(e->buttons() & Qt::LeftButton)) return;
    const QPoint d = e->globalPosition().toPoint() - m_inicio;
    if (!m_arrastando && d.manhattanLength() < QApplication::startDragDistance()) return;
    m_arrastando = true;
    QPoint np = m_posInicial + d;
    if (QWidget *pai = parentWidget()) {
        np.setX(qBound(0, np.x(), pai->width() - width()));
        np.setY(qBound(0, np.y(), pai->height() - height()));
    }
    move(np);
}

void IconeMinimizado::mouseReleaseEvent(QMouseEvent *e) {
    if (m_arrastando) {
        m_arrastando = false;
        m_movido = true;
        emit movido();
        return;
    }
    if (m_cliqueAbre && e->button() == Qt::LeftButton) {
        emit duploClique();
        return;
    }
    if (e->button() == Qt::LeftButton || e->button() == Qt::RightButton) {
        // espera o tempo do duplo clique: no estilo clássico, um clique abre o menu de controle
        m_posClique = e->globalPosition().toPoint();
        m_timerClique.start(e->button() == Qt::RightButton ? 0 : QApplication::doubleClickInterval());
    }
}

void IconeMinimizado::mouseDoubleClickEvent(QMouseEvent *) {
    m_timerClique.stop();
    if (m_cliqueAbre) return; // o primeiro clique já abriu
    emit duploClique();
}

// ============================================================== AreaMdi312

AreaMdi312::AreaMdi312(QWidget *parent) : QWidget(parent) {
    setAutoFillBackground(false);
    connect(qApp, &QApplication::focusChanged, this, [this](QWidget *, QWidget *agora) {
        for (QWidget *w = agora; w; w = w->parentWidget()) {
            if (auto *j = qobject_cast<Janela312 *>(w)) {
                if (j->parentWidget() == this && j != m_ativa) ativar(j);
                return;
            }
        }
    });
}

void AreaMdi312::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.fillRect(rect(), cor(FundoAplicativo));
}

void AreaMdi312::mousePressEvent(QMouseEvent *) {
    for (IconeMinimizado *i : std::as_const(m_icones)) i->setSelecionado(false);
}

void AreaMdi312::adicionar(Janela312 *j, const QIcon &iconeMin) {
    j->setParent(this);
    m_janelas << j;
    m_criacao << j;
    auto *ic = new IconeMinimizado(iconeMin, j->titulo(), this);
    ic->hide();
    m_icones.insert(j, ic);
    connect(ic, &IconeMinimizado::duploClique, this, [this, j] { restaurar(j); });
    connect(ic, &IconeMinimizado::clicado, this, [this, j, ic](QPoint g) {
        for (IconeMinimizado *o : std::as_const(m_icones)) o->setSelecionado(o == ic);
        emit menuControle(j, g);
    });
    connect(ic, &IconeMinimizado::movido, this, &AreaMdi312::layoutMudou);
    connect(j, &Janela312::pedidoAtivar, this, [this, j] { ativar(j); });
    connect(j, &Janela312::pedidoMinimizar, this, [this, j] { minimizar(j); });
    connect(j, &Janela312::pedidoMaximizar, this, [this, j] {
        if (j->estado() == Janela312::Maximizada) restaurar(j);
        else maximizar(j);
    });
    connect(j, &Janela312::pedidoFechar, this, [this, j] { minimizar(j); }); // grupos não fecham: minimizam
    connect(j, &Janela312::pedidoMenu, this, [this, j](QPoint g) { emit menuControle(j, g); });

    if (j->geometriaNormal().isEmpty()) {
        const int passo = Estilo::altTitulo + Estilo::borda + 2;
        const int w = qMax(300, width() * 2 / 3), h = qMax(180, height() / 2);
        QRect g(m_cascata * passo, m_cascata * passo, w, h);
        if (g.bottom() > height() - 80) {
            m_cascata = 0;
            g.moveTopLeft(QPoint(0, 0));
        }
        ++m_cascata;
        j->setGeometriaNormal(g);
    }
    j->setGeometry(j->geometriaNormal());
    j->show();
}

void AreaMdi312::remover(Janela312 *j) {
    m_janelas.removeAll(j);
    m_criacao.removeAll(j);
    if (auto *ic = m_icones.take(j)) ic->deleteLater();
    const bool eraMax = j->estado() == Janela312::Maximizada;
    j->deleteLater();
    if (m_ativa == j) {
        m_ativa = nullptr;
        for (int i = m_janelas.size() - 1; i >= 0; --i)
            if (m_janelas[i]->estado() != Janela312::Minimizada) {
                ativar(m_janelas[i]);
                break;
            }
    }
    if (eraMax) emit maximizadaMudou(nullptr);
    emit layoutMudou();
}

Janela312 *AreaMdi312::maximizada() const {
    for (Janela312 *j : m_janelas)
        if (j->estado() == Janela312::Maximizada) return j;
    return nullptr;
}

IconeMinimizado *AreaMdi312::iconeDe(Janela312 *j) const { return m_icones.value(j); }

void AreaMdi312::ativar(Janela312 *j) {
    if (!j) return;
    if (j->estado() == Janela312::Minimizada) {
        // ativar um minimizado só seleciona o ícone
        for (auto it = m_icones.begin(); it != m_icones.end(); ++it) it.value()->setSelecionado(it.key() == j);
        return;
    }
    for (Janela312 *o : std::as_const(m_janelas)) o->setAtiva(o == j);
    for (IconeMinimizado *i : std::as_const(m_icones)) i->setSelecionado(false);
    j->raise();
    m_janelas.removeAll(j);
    m_janelas << j; // ordem de empilhamento
    if (m_ativa != j) {
        m_ativa = j;
        if (j->conteudo() && !j->conteudo()->hasFocus() && !j->isAncestorOf(QApplication::focusWidget()))
            j->conteudo()->setFocus();
        emit ativaMudou(j);
    }
}

void AreaMdi312::minimizar(Janela312 *j) {
    const bool eraMax = j->estado() == Janela312::Maximizada;
    if (j->estado() == Janela312::Normal) j->setGeometriaNormal(j->geometry());
    j->setEstado(Janela312::Minimizada);
    j->hide();
    IconeMinimizado *ic = m_icones.value(j);
    ic->setRotulo(j->titulo());
    if (!ic->foiMovido() || ic->pos().y() > height()) ic->move(proximaPosicaoIcone());
    ic->show();
    ic->raise();
    if (eraMax) emit maximizadaMudou(nullptr);
    if (m_ativa == j) {
        m_ativa = nullptr;
        j->setAtiva(false);
        for (int i = m_janelas.size() - 1; i >= 0; --i)
            if (m_janelas[i]->estado() != Janela312::Minimizada) {
                ativar(m_janelas[i]);
                break;
            }
        if (!m_ativa) emit ativaMudou(nullptr);
    }
    emit layoutMudou();
}

void AreaMdi312::maximizar(Janela312 *j) {
    Janela312 *antes = maximizada();
    if (antes && antes != j) restaurar(antes);
    if (j->estado() == Janela312::Normal) j->setGeometriaNormal(j->geometry());
    m_icones.value(j)->hide();
    j->setEstado(Janela312::Maximizada);
    j->setGeometry(rect());
    j->show();
    ativar(j);
    emit maximizadaMudou(j);
    emit layoutMudou();
}

void AreaMdi312::restaurar(Janela312 *j) {
    const bool eraMax = j->estado() == Janela312::Maximizada;
    m_icones.value(j)->hide();
    j->setEstado(Janela312::Normal);
    j->setGeometry(j->geometriaNormal());
    manterVisiveis();
    j->show();
    ativar(j);
    if (eraMax) emit maximizadaMudou(nullptr);
    emit layoutMudou();
}

void AreaMdi312::proxima() {
    if (m_janelas.isEmpty()) return;
    // Ctrl+F6: vai para a janela de baixo da pilha (inclui minimizadas, no estilo clássico)
    Janela312 *j = m_janelas.first();
    if (j->estado() == Janela312::Minimizada) {
        m_janelas.removeAll(j);
        m_janelas << j;
        ativar(j);
        if (QWidget *f = m_icones.value(j)) f->setFocus();
        return;
    }
    ativar(j);
}

void AreaMdi312::emCascata() {
    if (Janela312 *m = maximizada()) restaurar(m);
    const int passo = Estilo::altTitulo + Estilo::borda + 1;
    int i = 0;
    const int altIcones = std::any_of(m_janelas.begin(), m_janelas.end(),
                                      [](Janela312 *j) { return j->estado() == Janela312::Minimizada; })
                              ? IconeMinimizado::tamanho().height()
                              : 0;
    for (Janela312 *j : std::as_const(m_janelas)) {
        if (j->estado() == Janela312::Minimizada) continue;
        const int w = qMax(220, width() - 6 * passo), h = qMax(140, height() - altIcones - 6 * passo);
        QRect g(i * passo, i * passo, w, h);
        if (g.right() > width() || g.bottom() > height() - altIcones) {
            i = 0;
            g.moveTopLeft(QPoint(0, 0));
        }
        j->setGeometry(g);
        j->setGeometriaNormal(g);
        j->raise();
        ++i;
    }
    if (m_ativa) m_ativa->raise();
    emit layoutMudou();
}

void AreaMdi312::ladoALado() {
    if (Janela312 *m = maximizada()) restaurar(m);
    QList<Janela312 *> abertas;
    for (Janela312 *j : std::as_const(m_janelas))
        if (j->estado() != Janela312::Minimizada) abertas << j;
    const int n = abertas.size();
    if (!n) return;
    const bool temIcones = abertas.size() != m_janelas.size();
    const int alt = height() - (temIcones ? IconeMinimizado::tamanho().height() : 0);
    const int colunas = qCeil(qSqrt(n));
    const int linhas = qCeil(double(n) / colunas);
    for (int k = 0; k < n; ++k) {
        const int c = k % colunas, l = k / colunas;
        const int nesta = (l == linhas - 1) ? n - l * colunas : colunas;
        const int lw = width() / nesta, lh = alt / linhas;
        QRect g(c * lw, l * lh, lw, lh);
        abertas[k]->setGeometry(g);
        abertas[k]->setGeometriaNormal(g);
    }
    emit layoutMudou();
}

QPoint AreaMdi312::proximaPosicaoIcone() const {
    const QSize s = IconeMinimizado::tamanho();
    const int y0 = height() - s.height();
    for (int linha = 0; linha < 10; ++linha) {
        for (int x = 0; x + s.width() <= qMax(width(), s.width()); x += s.width()) {
            const QRect alvo(QPoint(x, y0 - linha * s.height()), s);
            bool livre = true;
            for (IconeMinimizado *i : m_icones)
                if (i->isVisible() && i->geometry().intersects(alvo)) livre = false;
            if (livre) return alvo.topLeft();
        }
    }
    return QPoint(0, y0);
}

void AreaMdi312::organizarIcones() {
    const QSize s = IconeMinimizado::tamanho();
    int x = 0, y = height() - s.height();
    for (Janela312 *j : std::as_const(m_janelas)) {
        if (j->estado() != Janela312::Minimizada) continue;
        IconeMinimizado *ic = m_icones.value(j);
        if (x + s.width() > width() && x > 0) {
            x = 0;
            y -= s.height();
        }
        ic->move(x, y);
        ic->setMovido(false);
        x += s.width();
    }
    emit layoutMudou();
}

void AreaMdi312::resizeEvent(QResizeEvent *) {
    if (Janela312 *m = maximizada()) m->setGeometry(rect());
    reorganizarIcones();
    manterVisiveis();
}

void AreaMdi312::reorganizarIcones() {
    // ícones que nunca foram arrastados ficam enfileirados no rodapé, na ordem dos grupos
    const QSize s = IconeMinimizado::tamanho();
    int x = 0, y = height() - s.height();
    for (Janela312 *j : std::as_const(m_criacao)) {
        if (j->estado() != Janela312::Minimizada) continue;
        IconeMinimizado *ic = m_icones.value(j);
        if (!ic || ic->foiMovido()) continue;
        if (x + s.width() > width() && x > 0) {
            x = 0;
            y -= s.height();
        }
        ic->move(x, y);
        x += s.width();
    }
    // arrastados que ficaram fora da área voltam para dentro
    for (IconeMinimizado *ic : std::as_const(m_icones)) {
        if (!ic->foiMovido()) continue;
        ic->move(qBound(0, ic->x(), qMax(0, width() - ic->width())), qBound(0, ic->y(), qMax(0, height() - ic->height())));
    }
}

void AreaMdi312::manterVisiveis() {
    // a barra de título de cada grupo tem de ficar ao alcance do mouse
    if (width() < 100 || height() < 60) return;
    bool mudou = false;
    for (Janela312 *j : std::as_const(m_janelas)) {
        if (j->estado() != Janela312::Normal) continue;
        QRect g = j->geometry();
        g.setWidth(qMin(g.width(), width()));
        g.setHeight(qMin(g.height(), height()));
        if (g.top() < 0) g.moveTop(0);
        if (g.top() > height() - 40) g.moveTop(qMax(0, height() - g.height()));
        if (g.left() > width() - 60) g.moveLeft(qMax(0, width() - g.width()));
        if (g.right() < 60) g.moveLeft(0);
        if (g != j->geometry()) {
            j->setGeometry(g);
            j->setGeometriaNormal(g);
            mudou = true;
        }
    }
    if (mudou) emit layoutMudou();
}
