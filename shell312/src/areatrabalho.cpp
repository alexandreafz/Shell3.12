// areatrabalho.cpp
#include "areatrabalho.h"
#include "traducao.h"

#include "bandeja.h"

#include "config.h"
#include "estilo.h"
#include "janela312.h"
#include "kwin.h"

#include <QCoreApplication>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QPainter>
#include <QPushButton>
#include <QGridLayout>
#include <QVBoxLayout>

using namespace Estilo;

// ============================================================== AreaTrabalho

AreaTrabalho::AreaTrabalho(QWidget *parent) : QWidget(parent) {
    setWindowTitle(KWin::tituloAreaTrabalho());
    setWindowIcon(iconeApp());
    setAttribute(Qt::WA_OpaquePaintEvent);
    setFocusPolicy(Qt::StrongFocus);
    recarregarAparencia();
    connect(&KWin::instancia(), &KWin::mudou, this, &AreaTrabalho::atualizarJanelas);
}

void AreaTrabalho::setBandeja(Bandeja *b) {
    m_bandeja = b;
    m_pisca = new QTimer(this);
    m_pisca->setInterval(650);
    connect(m_pisca, &QTimer::timeout, this, [this] {
        m_aceso = !m_aceso;
        atualizarIconeBandeja();
    });
    connect(b, &Bandeja::atencaoMudou, this, &AreaTrabalho::atualizarIconeBandeja);
    // mini bandeja (relógio, som, rede, bateria) no canto dos ícones
    m_mini = new MiniBandeja(b, this);
    connect(b, &Bandeja::miniMudou, this, [this] {
        m_mini->atualizar();
        posicionarMini();
        atualizarJanelas(); // mostra/esconde o ícone da Bandeja
    });
    connect(b, &Bandeja::resumoMudou, this, [this] { posicionarMini(); });
    posicionarMini();
}

void AreaTrabalho::posicionarMini() {
    if (!m_mini) return;
    const Config &c = Config::instancia();
    m_mini->setVisible(c.miniBandeja);
    if (!c.miniBandeja) return;
    QPoint p = c.miniPos;
    if (p.x() < 0) { // canto inferior direito, alinhada com a fileira de ícones
        const int margem = c.miniModo >= 2 ? 4 : 8; // o relógio analógico tem a altura de um ícone
        p = QPoint(width() - m_mini->width() - margem, height() - m_mini->height() - margem);
    }
    p.setX(qBound(0, p.x(), qMax(0, width() - m_mini->width())));
    p.setY(qBound(0, p.y(), qMax(0, height() - m_mini->height())));
    m_mini->move(p);
    m_mini->raise();
}

void AreaTrabalho::atualizarIconeBandeja() {
    if (!m_bandeja) return;
    const bool piscar = Config::instancia().piscar && m_bandeja->pedeAtencao() && m_icones.contains(m_idBandeja);
    if (piscar && !m_pisca->isActive()) m_pisca->start();
    if (!piscar && m_pisca->isActive()) {
        m_pisca->stop();
        m_aceso = false;
    }
    if (IconeMinimizado *i = m_icones.value(m_idBandeja)) {
        i->setIcone(m_bandeja->icone(piscar && m_aceso));
        static bool ultimo = false;
        if (qEnvironmentVariableIsSet("SHELL312_DEBUG") && piscar != ultimo)
            qInfo("shell312: %s", qPrintable(T("ícone da Bandeja na área de trabalho: \"%1\" piscando=%2").arg(i->rotulo()).arg(piscar)));
        ultimo = piscar;
    }
}

void AreaTrabalho::recarregarAparencia() {
    const Config &c = Config::instancia();
    m_papel = c.papelParede.isEmpty() ? QPixmap() : QPixmap(c.papelParede);
    update();
}

void AreaTrabalho::paintEvent(QPaintEvent *) {
    QPainter p(this);
    const Config &c = Config::instancia();
    p.fillRect(rect(), c.corFundo);
    if (m_papel.isNull()) return;
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    QPixmap px = m_papel;
    px.setDevicePixelRatio(1.0);
    switch (c.papelModo) {
    case 1:
        p.drawTiledPixmap(rect(), px);
        break;
    case 2:
        p.drawPixmap(rect(), px);
        break;
    default:
        p.drawPixmap((width() - px.width()) / 2, (height() - px.height()) / 2, px);
    }
}

QPoint AreaTrabalho::proximaPosicao() const {
    const QSize s = IconeMinimizado::tamanhoUmaLinha();
    const int y0 = height() - s.height() - 4;
    for (int linha = 0; linha < 8; ++linha)
        for (int x = 4; x + s.width() <= width(); x += s.width()) {
            const QRect alvo(QPoint(x, y0 - linha * s.height()), s);
            bool livre = true;
            for (IconeMinimizado *i : m_icones)
                if (i->isVisible() && i->geometry().intersects(alvo)) livre = false;
            if (livre) return alvo.topLeft();
        }
    return QPoint(4, y0);
}

void AreaTrabalho::atualizarJanelas() {
    QSet<QString> vistos;
    // Janela > Ícones dos programas abertos: também os que não estão minimizados (clicar traz para a frente)
    const bool abertos = Config::instancia().iconesAbertos;
    for (const JanelaKWin &j : KWin::instancia().tarefas()) {
        if (!j.minimizada && !abertos) continue;
        vistos << j.id;
        const bool proprio = j.pid == QCoreApplication::applicationPid();
        const bool ehBandeja = proprio && m_bandeja && j.titulo.startsWith(Bandeja::tituloBase());
        if (ehBandeja) m_idBandeja = j.id;
        // opção "Esconder o ícone da Bandeja (abrir pelo relógio)": a mini bandeja faz as vezes do ícone
        if (ehBandeja && j.minimizada && Config::instancia().bandejaNoRelogio && Config::instancia().miniBandeja) {
            vistos.remove(j.id);
            continue;
        }
        QIcon ic = ehBandeja ? m_bandeja->icone(m_aceso) : proprio ? iconeApp() : j.icone();
        IconeMinimizado *i = m_icones.value(j.id);
        if (!i) {
            i = new IconeMinimizado(ic, j.titulo, this);
            i->setFundoRotulo(true);
            i->setUmaLinha(true);
            i->setCliqueAbre(true); // clique esquerdo abre/traz para a frente; menu no direito
            const QString id = j.id;
            connect(i, &IconeMinimizado::duploClique, this, [id] { KWin::instancia().alternar(id); });
            connect(i, &IconeMinimizado::clicado, this, [this, id, i](QPoint g) {
                for (IconeMinimizado *o : std::as_const(m_icones)) o->setSelecionado(o == i);
                menuIcone(id, g);
            });
            m_icones.insert(j.id, i);
            i->move(proximaPosicao());
            i->show();
        } else {
            i->setRotulo(j.titulo);
        }
        i->setSemRotulo(!Config::instancia().rotulosArea); // Janela > Nomes embaixo dos ícones
    }
    for (auto it = m_icones.begin(); it != m_icones.end();) {
        if (!vistos.contains(it.key())) {
            it.value()->deleteLater();
            it = m_icones.erase(it);
        } else {
            ++it;
        }
    }
    atualizarIconeBandeja();
}

void AreaTrabalho::organizarIcones() {
    const QSize s = IconeMinimizado::tamanhoUmaLinha();
    int x = 4, y = height() - s.height() - 4;
    for (IconeMinimizado *i : std::as_const(m_icones)) {
        if (x + s.width() > width()) {
            x = 4;
            y -= s.height();
        }
        i->move(x, y);
        i->setMovido(false);
        x += s.width();
    }
}

void AreaTrabalho::menuIcone(const QString &id, QPoint global) {
    KWin &k = KWin::instancia();
    bool minimizada = true;
    for (const JanelaKWin &j : k.janelas())
        if (j.id == id) minimizada = j.minimizada;
    QMenu m(this);
    // programa aberto (Janela > Ícones dos programas abertos): o primeiro item traz para a frente
    m.addAction(minimizada ? T("&Restaurar") : T("Tra&zer para a frente"), this,
                [&k, id] { k.ativar(id); });
    m.addAction(T("&Mover"))->setEnabled(false);
    m.addAction(T("&Tamanho"))->setEnabled(false);
    m.addAction(T("Mi&nimizar"), this, [&k, id] { k.minimizar(id); })->setEnabled(!minimizada);
    m.addAction(T("Ma&ximizar"), this, [&k, id] { k.maximizar(id); });
    m.addSeparator();
    m.addAction(T("&Fechar\tAlt+F4"), this, [&k, id] { k.fechar(id); });
    m.addSeparator();
    m.addAction(T("&Alternar para...\tCtrl+Esc"), this, &AreaTrabalho::listaTarefasPedida);
    m.exec(global);
    for (IconeMinimizado *o : std::as_const(m_icones)) o->setSelecionado(false);
}

void AreaTrabalho::mouseDoubleClickEvent(QMouseEvent *e) {
    if (e->button() == Qt::LeftButton) emit listaTarefasPedida(); // no estilo clássico
}

void AreaTrabalho::mousePressEvent(QMouseEvent *e) {
    for (IconeMinimizado *o : std::as_const(m_icones)) o->setSelecionado(false);
    if (e->button() != Qt::RightButton) return;
    QMenu m(this);
    m.addAction(T("&Lista de Tarefas...\tCtrl+Esc"), this, &AreaTrabalho::listaTarefasPedida);
    m.addAction(T("&Organizar ícones"), this, &AreaTrabalho::organizarIcones);
    m.addAction(T("&Minimizar todas as janelas\tMeta+'"), this, [] { KWin::instancia().minimizarTodas(); });
    m.addAction(T("Á&rea de trabalho..."), this, &AreaTrabalho::areaTrabalhoPedida);
    m.addSeparator();
    // fecha os programas que estão como ícone na área de trabalho; a Bandeja e as janelas do próprio
    // shell312 (o Gerenciador de Programas minimizado) ficam
    QStringList fechar;
    for (const JanelaKWin &j : KWin::instancia().tarefas())
        if (j.minimizada && j.pid != QCoreApplication::applicationPid()) fechar << j.id;
    m.addAction(T("&Fechar programas minimizados"), this, [fechar] {
        for (const QString &id : fechar) KWin::instancia().fechar(id);
    })->setEnabled(!fechar.isEmpty());
    m.addAction(T("&Sair do Shell 3.12..."), this, &AreaTrabalho::sairPedido);
    m.addAction(T("&Desligar o computador..."), this, &AreaTrabalho::desligarPedido);
    m.exec(e->globalPosition().toPoint());
}

void AreaTrabalho::resizeEvent(QResizeEvent *) {
    posicionarMini();
    // ícones que nunca foram arrastados ficam no rodapé
    const QSize s = IconeMinimizado::tamanhoUmaLinha();
    int x = 4, y = height() - s.height() - 4;
    for (IconeMinimizado *i : std::as_const(m_icones)) {
        if (i->foiMovido()) continue;
        if (x + s.width() > width()) {
            x = 4;
            y -= s.height();
        }
        i->move(x, y);
        x += s.width();
    }
}

void AreaTrabalho::keyPressEvent(QKeyEvent *e) {
    if (e->key() == Qt::Key_Escape && (e->modifiers() & Qt::ControlModifier)) {
        emit listaTarefasPedida();
        return;
    }
    QWidget::keyPressEvent(e);
}

// ============================================================== ListaTarefas

ListaTarefas::ListaTarefas(QWidget *parent) : QWidget(parent, Qt::Dialog) {
    setWindowTitle(T("Lista de Tarefas"));
    setWindowIcon(iconeApp());
    setAutoFillBackground(true);
    auto *g = new QGridLayout(this);
    g->setContentsMargins(10, 10, 10, 10);
    m_lista = new QListWidget(this);
    m_lista->setMinimumSize(340, 150);
    m_lista->setIconSize(QSize(16, 16));
    g->addWidget(m_lista, 0, 0, 1, 3);

    auto botao = [this](const QString &t) {
        auto *b = new QPushButton(t, this);
        b->setFocusPolicy(Qt::TabFocus);
        return b;
    };
    QPushButton *alternar = botao(T("&Alternar para"));
    QPushButton *finalizar = botao(T("&Finalizar tarefa"));
    QPushButton *cancelar = botao(T("Cancelar"));
    QPushButton *cascata = botao(T("Em &cascata"));
    QPushButton *lado = botao(T("&Lado a lado"));
    QPushButton *icones = botao(T("&Organizar ícones"));
    alternar->setDefault(true);
    g->addWidget(alternar, 1, 0);
    g->addWidget(finalizar, 1, 1);
    g->addWidget(cancelar, 1, 2);
    g->addWidget(cascata, 2, 0);
    g->addWidget(lado, 2, 1);
    g->addWidget(icones, 2, 2);

    KWin &k = KWin::instancia();
    auto alternarPara = [this, &k] {
        const QString id = idAtual();
        hide();
        if (!id.isEmpty()) k.ativar(id);
    };
    connect(alternar, &QPushButton::clicked, this, alternarPara);
    connect(m_lista, &QListWidget::itemActivated, this, alternarPara);
    connect(finalizar, &QPushButton::clicked, this, [this, &k] {
        const QString id = idAtual();
        hide();
        if (!id.isEmpty()) k.fechar(id);
    });
    connect(cancelar, &QPushButton::clicked, this, &QWidget::hide);
    connect(cascata, &QPushButton::clicked, this, [this, &k] {
        hide();
        k.emCascata();
    });
    connect(lado, &QPushButton::clicked, this, [this, &k] {
        hide();
        k.ladoALado();
    });
    connect(icones, &QPushButton::clicked, this, [this] {
        hide();
        emit organizarIconesPedido();
    });
    connect(&k, &KWin::mudou, this, [this] {
        if (isVisible()) preencher();
    });
}

void ListaTarefas::preencher() {
    const QString antes = idAtual();
    m_lista->clear();
    const qint64 eu = QCoreApplication::applicationPid();
    int sel = 0;
    for (const JanelaKWin &j : KWin::instancia().tarefas()) {
        auto *i = new QListWidgetItem(j.pid == eu ? iconeApp() : j.icone(), j.titulo, m_lista);
        i->setData(Qt::UserRole, j.id);
        if (j.id == antes || (antes.isEmpty() && j.ativa)) sel = m_lista->count() - 1;
    }
    if (m_lista->count()) m_lista->setCurrentRow(sel);
}

QString ListaTarefas::idAtual() const {
    const QListWidgetItem *i = m_lista->currentItem();
    return i ? i->data(Qt::UserRole).toString() : QString();
}

void ListaTarefas::abrir() {
    m_lista->clear();
    preencher();
    show();
    raise();
    activateWindow();
    m_lista->setFocus();
}

void ListaTarefas::keyPressEvent(QKeyEvent *e) {
    if (e->key() == Qt::Key_Escape) {
        hide();
        return;
    }
    QWidget::keyPressEvent(e);
}

void ListaTarefas::changeEvent(QEvent *e) {
    // no estilo clássico, a lista some quando perde o foco
    if (e->type() == QEvent::ActivationChange && !isActiveWindow() && isVisible()) hide();
    QWidget::changeEvent(e);
}
