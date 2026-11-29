// gerenciador.cpp
#include "gerenciador.h"
#include "traducao.h"

#include "cores.h"

#include "config.h"
#include "dialogos.h"
#include "estilo.h"
#include "grupo.h"
#include "janela312.h"
#include "sessao.h"

#include <algorithm>

#include <QAbstractButton>
#include <QApplication>
#include <QMouseEvent>
#include <QElapsedTimer>
#include <QCollator>
#include <QKeyEvent>
#include <QVBoxLayout>
#include <QPushButton>
#include <QListWidget>
#include <QLineEdit>
#include <QLabel>
#include <QCloseEvent>
#include <QDesktopServices>
#include <QUrl>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QMenu>
#include <QMenuBar>
#include <QPainter>
#include <QScreen>
#include <QShortcut>
#include <QTimer>

namespace {

/** Botões que aparecem na barra de menus quando um grupo está maximizado. */
class BotaoBarra : public QAbstractButton {
public:
    enum Tipo { MenuControle, Restaurar };
    BotaoBarra(Tipo t, QWidget *pai) : QAbstractButton(pai), m_tipo(t) {
        setFixedSize(Estilo::altTitulo + 2, Estilo::altTitulo + 2);
        setFocusPolicy(Qt::NoFocus);
    }

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        const QRect r = rect().adjusted(1, 1, -1, -1);
        if (m_tipo == MenuControle) {
            Estilo::caixaMenuControle(p, r, isDown());
            p.setPen(Estilo::preto);
            p.drawRect(r.adjusted(0, 0, -1, -1));
        } else {
            Estilo::botaoTitulo(p, r, isDown());
            const int d = isDown() ? 1 : 0;
            Estilo::seta(p, r.center() + QPoint(d, d - 4), true, 4);
            Estilo::seta(p, r.center() + QPoint(d, d + 4), false, 4);
        }
    }

private:
    Tipo m_tipo;
};

} // namespace

GerenciadorProgramas::GerenciadorProgramas(QWidget *parent) : QMainWindow(parent) {
    setWindowTitle(T("Gerenciador de Programas"));
    setWindowIcon(Estilo::iconeApp());
    m_area = new AreaMdi312(this);
    setCentralWidget(m_area);
    criarMenus();

    if (QScreen *s = QGuiApplication::primaryScreen()) {
        const QSize t = s->availableSize();
        resize(qMin(760, t.width() - 80), qMin(560, t.height() - 120));
    }

    connect(m_area, &AreaMdi312::maximizadaMudou, this, &GerenciadorProgramas::atualizarMaximizada);
    connect(m_area, &AreaMdi312::ativaMudou, this, [this] { atualizarMenuJanela(); });
    connect(m_area, &AreaMdi312::menuControle, this, &GerenciadorProgramas::menuControle);
    connect(m_area, &AreaMdi312::layoutMudou, this, &GerenciadorProgramas::agendarSalvar);

    // os grupos são carregados no primeiro showEvent, quando a área já tem o tamanho real

}

void GerenciadorProgramas::criarMenus() {
    // Linha de menus: [caixa de controle] [menus] [restaurar]. As pontas só aparecem com um grupo
    // maximizado, no estilo clássico. (Os "cantos" do próprio QMenuBar ficavam por cima de "Arquivo".)
    auto *linha = new QWidget(this);
    linha->setObjectName(QStringLiteral("linhaMenus"));
    linha->setAttribute(Qt::WA_StyledBackground);
        auto *hl = new QHBoxLayout(linha);
    hl->setContentsMargins(0, 0, 0, 1);
    hl->setSpacing(0);
    auto *mb = new QMenuBar(linha);
    mb->setStyleSheet(QStringLiteral("QMenuBar { border: none; }"));
    auto *esq = new BotaoBarra(BotaoBarra::MenuControle, linha);
    auto *dir = new BotaoBarra(BotaoBarra::Restaurar, linha);
    esq->hide();
    dir->hide();
    hl->addWidget(esq, 0, Qt::AlignVCenter);
    hl->addWidget(mb, 1);
    hl->addWidget(dir, 0, Qt::AlignVCenter);
    setMenuWidget(linha);
    m_cantoEsq = esq;
    m_cantoDir = dir;
    connect(esq, &QAbstractButton::clicked, this, [this, esq] {
        if (m_maxima) menuControle(m_maxima, esq->mapToGlobal(QPoint(0, esq->height())));
    });
    connect(dir, &QAbstractButton::clicked, this, [this] {
        if (m_maxima) m_area->restaurar(m_maxima);
    });
    // ---- Arquivo
    QMenu *arq = mb->addMenu(T("&Arquivo"));
    arq->addAction(T("&Novo..."), this, &GerenciadorProgramas::novo);
    arq->addAction(T("A&brir\tEnter"), this, &GerenciadorProgramas::abrir);
    arq->addAction(T("&Mover...\tF7"), QKeySequence(Qt::Key_F7), this, [this] { moverOuCopiar(false); });
    arq->addAction(T("&Copiar...\tF8"), QKeySequence(Qt::Key_F8), this, [this] { moverOuCopiar(true); });
    arq->addAction(T("&Excluir\tDel"), QKeySequence(Qt::Key_Delete), this, &GerenciadorProgramas::excluir);
    arq->addAction(T("&Propriedades...\tAlt+Enter"), QKeySequence(Qt::ALT | Qt::Key_Return), this,
                   &GerenciadorProgramas::propriedades);
    arq->addSeparator();
    arq->addAction(T("E&xecutar..."), this, [this] { Dialogos::executar(this); });
    arq->addAction(T("Procu&rar programa...\tCtrl+F"), QKeySequence(Qt::CTRL | Qt::Key_F), this,
                   &GerenciadorProgramas::procurar);
    arq->addSeparator();
    arq->addAction(T("&Sair do Shell 3.12..."), this, [this] {
        if (Dialogos::sairDoShell(this)) emit sairPedido();
    });

    // ---- Opções
    Config &c = Config::instancia();
    QMenu *op = mb->addMenu(T("&Opções"));
    m_aAuto = op->addAction(T("&Organizar automaticamente"));
    m_aAuto->setCheckable(true);
    m_aAuto->setChecked(c.autoOrganizar);
    connect(m_aAuto, &QAction::toggled, this, [this](bool b) {
        Config::instancia().autoOrganizar = b;
        Config::instancia().salvar();
        for (VisaoGrupo *v : std::as_const(m_visoes)) v->setAutoOrganizar(b);
    });
    m_aMin = op->addAction(T("&Minimizar ao usar"));
    m_aMin->setCheckable(true);
    m_aMin->setChecked(c.minimizarAoUsar);
    connect(m_aMin, &QAction::toggled, this, [](bool b) {
        Config::instancia().minimizarAoUsar = b;
        Config::instancia().salvar();
    });
    m_aSalvar = op->addAction(T("&Salvar configurações ao sair"));
    m_aSalvar->setCheckable(true);
    m_aSalvar->setChecked(c.salvarAoSair);
    connect(m_aSalvar, &QAction::toggled, this, [](bool b) {
        Config::instancia().salvarAoSair = b;
        Config::instancia().salvar();
    });
    QAction *aConfirmar = op->addAction(T("&Confirmar ao sair do Shell 3.12"));
    aConfirmar->setCheckable(true);
    aConfirmar->setChecked(c.confirmarSair);
    connect(aConfirmar, &QAction::toggled, this, [](bool b) {
        Config::instancia().confirmarSair = b;
        Config::instancia().salvar();
    });
    op->addSeparator();
    op->addAction(T("Á&rea de trabalho..."), this, [this] {
        if (Dialogos::areaDeTrabalho(this)) emit areaTrabalhoMudou();
    });
    op->addAction(QIcon(QStringLiteral(":/ico/cores.svg")), T("C&ores..."), this, [this] {
        if (Cores::dialogo(this)) emit areaTrabalhoMudou();
    });
    op->addAction(T("&Atualizar lista de programas"), this, &GerenciadorProgramas::atualizarProgramas);

    // ---- Janela
    m_menuJanela = mb->addMenu(T("&Janela"));
    connect(m_menuJanela, &QMenu::aboutToShow, this, &GerenciadorProgramas::atualizarMenuJanela);
    atualizarMenuJanela();

    // ---- Ajuda
    QMenu *aj = mb->addMenu(T("Aj&uda"));
    aj->addAction(T("&Página do autor no GitHub"), this, [] {
        QDesktopServices::openUrl(QUrl(QStringLiteral("https://github.com/alexandreafz")));
    });
    aj->addSeparator();
    aj->addAction(T("&Sobre o Shell 3.12..."), this, [this] { Dialogos::sobre(this); });

    // atalhos sem item de menu
    auto *s1 = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_F6), this);
    connect(s1, &QShortcut::activated, m_area, &AreaMdi312::proxima);
    auto *s1b = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_Tab), this);
    connect(s1b, &QShortcut::activated, m_area, &AreaMdi312::proxima);
    auto *s2 = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_F4), this);
    connect(s2, &QShortcut::activated, this, [this] {
        if (Janela312 *j = m_area->ativa()) m_area->minimizar(j);
    });
    auto *s3 = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_Escape), this);
    s3->setContext(Qt::ApplicationShortcut);
    connect(s3, &QShortcut::activated, this, &GerenciadorProgramas::listaTarefasPedida);
}

void GerenciadorProgramas::atualizarMenuJanela() {
    if (!m_menuJanela) return;
    m_menuJanela->clear();
    m_menuJanela->addAction(T("&Em cascata\tShift+F5"), QKeySequence(Qt::SHIFT | Qt::Key_F5), m_area,
                            &AreaMdi312::emCascata);
    m_menuJanela->addAction(T("&Lado a lado\tShift+F4"), QKeySequence(Qt::SHIFT | Qt::Key_F4), m_area,
                            &AreaMdi312::ladoALado);
    m_menuJanela->addAction(T("&Organizar ícones"), m_area, &AreaMdi312::organizarIcones);
    QAction *aAbertos = m_menuJanela->addAction(T("Ícones dos programas a&bertos"));
    aAbertos->setCheckable(true);
    aAbertos->setChecked(Config::instancia().iconesAbertos);
    connect(aAbertos, &QAction::toggled, this, [this](bool b) {
        Config::instancia().iconesAbertos = b;
        Config::instancia().salvar();
        emit iconesAbertosMudou();
    });
    QAction *aNomes = m_menuJanela->addAction(T("&Nomes embaixo dos ícones"));
    aNomes->setCheckable(true);
    aNomes->setChecked(Config::instancia().rotulosArea);
    aNomes->setToolTip(T("Mostra o nome embaixo dos ícones da área de trabalho (desligado: o nome aparece ao parar o mouse)"));
    connect(aNomes, &QAction::toggled, this, [this](bool b) {
        Config::instancia().rotulosArea = b;
        Config::instancia().salvar();
        emit iconesAbertosMudou(); // a área de trabalho relê as opções dos ícones
    });
    QAction *aFoco = m_menuJanela->addAction(T("&Foco ao passar o mouse"));
    aFoco->setCheckable(true);
    aFoco->setChecked(Config::instancia().focoMouse);
    connect(aFoco, &QAction::toggled, this, [](bool b) {
        Config::instancia().focoMouse = b;
        Config::instancia().salvar();
        Sessao::aplicarFoco(b);
    });
    QAction *aLimite = m_menuJanela->addAction(T("&Maximizar acima dos ícones"));
    aLimite->setCheckable(true);
    aLimite->setChecked(Config::instancia().maximizarAcimaIcones);
    connect(aLimite, &QAction::toggled, this, [this](bool b) {
        Config::instancia().maximizarAcimaIcones = b;
        Config::instancia().salvar();
        emit limiteMaximizarMudou();
    });
    m_menuJanela->addSeparator();
    m_menuJanela->addAction(T("&Bandeja (programas e notificações)"), this, &GerenciadorProgramas::bandejaPedida);
    m_menuJanela->addSeparator();
    int n = 1;
    for (Janela312 *j : std::as_const(m_ordem)) {
        QString rot = n <= 9 ? QStringLiteral("&%1 %2").arg(n).arg(j->titulo()) : j->titulo();
        rot.replace(QStringLiteral("&&"), QStringLiteral("&"));
        QAction *a = m_menuJanela->addAction(rot, this, [this, j] {
            if (j->estado() == Janela312::Minimizada) m_area->restaurar(j);
            else m_area->ativar(j);
        });
        a->setCheckable(true);
        a->setChecked(j == m_area->ativa());
        ++n;
    }
}

QStringList GerenciadorProgramas::nomesGrupos() const {
    QStringList l;
    for (Janela312 *j : m_ordem) l << j->titulo();
    return l;
}

Janela312 *GerenciadorProgramas::criarGrupo(const GrupoProgramas &g) {
    auto *j = new Janela312(g.nome);
    auto *v = new VisaoGrupo;
    v->carregar(g.itens, !Config::instancia().autoOrganizar);
    v->setAutoOrganizar(Config::instancia().autoOrganizar);
    j->setConteudo(v);
    if (!g.geometria.isEmpty()) j->setGeometriaNormal(g.geometria);
    m_area->adicionar(j, Estilo::iconeGrupo());
    m_ordem << j;
    m_visoes.insert(j, v);
    if (g.favoritos) m_favoritos = j;
    connect(v, &VisaoGrupo::alterado, this, &GerenciadorProgramas::agendarSalvar);
    connect(v, &VisaoGrupo::executar, this, &GerenciadorProgramas::executarItem);
    if (g.posIcone.x() >= 0) {
        IconeMinimizado *ic = m_area->iconeDe(j);
        ic->move(g.posIcone);
        ic->setMovido(true);
    }
    return j;
}

void GerenciadorProgramas::carregarGrupos() {
    bool existia = false;
    QList<GrupoProgramas> grupos = Programas::carregar(&existia);
    if (!existia) grupos = Programas::gruposPadrao();
    // grupo "Favoritos": os favoritos do menu do Plasma, atualizados a cada vez que o Gerenciador abre
    {
        const QList<ItemPrograma> favs = Programas::favoritosPlasma();
        bool achou = false;
        for (GrupoProgramas &g : grupos)
            if (g.favoritos) {
                g.itens = favs;
                achou = true;
            }
        if (!achou && !favs.isEmpty()) {
            GrupoProgramas f;
            f.nome = T("Favoritos");
            f.itens = favs;
            f.favoritos = true;
            f.estado = 1; // começa minimizado, como os outros grupos
            grupos.insert(qMin(1, int(grupos.size())), f);
        }
    }
    Janela312 *maxima = nullptr;
    for (const GrupoProgramas &g : grupos) {
        Janela312 *j = criarGrupo(g);
        if (g.estado == 1) m_area->minimizar(j);
        else if (g.estado == 2) maxima = j;
    }
    if (!existia) {
        // primeira vez: Principal em cima, Acessórios embaixo à direita (no estilo clássico)
        m_area->organizarIcones();
        const QRect a = m_area->rect();
        const int altIcones = IconeMinimizado::tamanho().height() * 2;
        int i = 0;
        for (Janela312 *j : std::as_const(m_ordem)) {
            if (j->estado() == Janela312::Minimizada) continue;
            QRect g = i == 0 ? QRect(4, 4, a.width() * 3 / 5, (a.height() - altIcones) / 2 - 4)
                             : QRect(a.width() / 3, (a.height() - altIcones) / 2 + 4, a.width() * 2 / 3 - 4,
                                     (a.height() - altIcones) / 2 - 4);
            j->setGeometry(g);
            j->setGeometriaNormal(g);
            ++i;
        }
        Programas::salvar(grupos);
    }
    m_area->manterVisiveis();
    if (maxima) m_area->maximizar(maxima);
    // ativa o primeiro grupo aberto
    if (!maxima)
        for (Janela312 *j : std::as_const(m_ordem))
            if (j->estado() == Janela312::Normal) {
                m_area->ativar(j);
                break;
            }
    atualizarMenuJanela();
    if (!existia) salvar(true);
}

void GerenciadorProgramas::agendarSalvar() {
    if (m_salvarAgendado) return;
    m_salvarAgendado = true;
    QTimer::singleShot(400, this, [this] {
        m_salvarAgendado = false;
        salvar(Config::instancia().salvarAoSair);
    });
}

void GerenciadorProgramas::salvar(bool layout) {
    // sem "salvar ao sair", a disposição das janelas fica como estava no arquivo
    QList<GrupoProgramas> antigos = Programas::carregar();
    QList<GrupoProgramas> l;
    for (int i = 0; i < m_ordem.size(); ++i) {
        Janela312 *j = m_ordem[i];
        GrupoProgramas g;
        g.nome = j->titulo();
        g.itens = m_visoes.value(j)->itens();
        g.favoritos = (j == m_favoritos);
        if (layout || i >= antigos.size()) {
            g.geometria = j->estado() == Janela312::Normal ? j->geometry() : j->geometriaNormal();
            g.estado = j->estado() == Janela312::Minimizada ? 1 : j->estado() == Janela312::Maximizada ? 2 : 0;
            IconeMinimizado *ic = m_area->iconeDe(j);
            g.posIcone = (ic && ic->foiMovido()) ? ic->pos() : QPoint(-1, -1);
        } else {
            g.geometria = antigos[i].geometria;
            g.estado = antigos[i].estado;
            g.posIcone = antigos[i].posIcone;
        }
        l << g;
    }
    Programas::salvar(l);
}

Janela312 *GerenciadorProgramas::iconeSelecionado() const {
    for (Janela312 *j : m_ordem)
        if (j->estado() == Janela312::Minimizada && m_area->iconeDe(j)->selecionado()) return j;
    return nullptr;
}

Janela312 *GerenciadorProgramas::grupoAtual() const {
    if (Janela312 *j = iconeSelecionado()) return j;
    return m_area->ativa();
}

void GerenciadorProgramas::executarItem(const ItemPrograma &it) {
    if (it.comando == COMANDO_CORES) { // item "Cores" do grupo Principal
        if (Cores::dialogo(this)) emit areaTrabalhoMudou();
        return;
    }
    const QString erro = it.executar();
    if (!erro.isEmpty()) {
        Dialogos::mensagem(this, T("Gerenciador de Programas"), erro);
        return;
    }
    if (Config::instancia().minimizarAoUsar) showMinimized();
}

void GerenciadorProgramas::abrir() {
    if (Janela312 *j = iconeSelecionado()) {
        m_area->restaurar(j);
        return;
    }
    Janela312 *j = m_area->ativa();
    if (!j) return;
    VisaoGrupo *v = visao(j);
    if (v->currentRow() >= 0) executarItem(v->item(v->currentRow()));
}

void GerenciadorProgramas::novo() {
    Janela312 *atual = m_area->ativa();
    const int tipo = Dialogos::novo(this, atual != nullptr);
    if (tipo < 0) return;
    if (tipo == 0) {
        QString nome;
        if (!Dialogos::propriedadesGrupo(this, nome, true)) return;
        GrupoProgramas g;
        g.nome = nome;
        Janela312 *j = criarGrupo(g);
        m_area->ativar(j);
        atualizarMenuJanela();
        salvar(true);
        return;
    }
    if (!atual) {
        Dialogos::mensagem(this, T("Gerenciador de Programas"),
                           T("Abra (restaure) um grupo de programas antes de criar um item."));
        return;
    }
    ItemPrograma it;
    if (!Dialogos::propriedadesItem(this, it, true)) return;
    visao(atual)->adicionarItem(it);
    salvar(true);
}

void GerenciadorProgramas::moverOuCopiar(bool copiar) {
    Janela312 *j = m_area->ativa();
    if (!j || iconeSelecionado()) return;
    VisaoGrupo *v = visao(j);
    const int linha = v->currentRow();
    if (linha < 0) return;
    const ItemPrograma it = v->item(linha);
    const int destino = Dialogos::escolherGrupo(this, copiar ? T("Copiar item de programa")
                                                             : T("Mover item de programa"),
                                                it.nome, j->titulo(), nomesGrupos());
    if (destino < 0 || m_ordem.value(destino) == j) return;
    ItemPrograma novo = it;
    novo.pos = QPoint(-1, -1);
    visao(m_ordem[destino])->adicionarItem(novo);
    if (!copiar) delete v->takeItem(linha);
    salvar(true);
}

void GerenciadorProgramas::excluir() {
    Janela312 *j = grupoAtual();
    if (!j) return;
    VisaoGrupo *v = visao(j);
    if (j->estado() != Janela312::Minimizada && v->currentRow() >= 0 && v->hasFocus()) {
        const ItemPrograma it = v->item(v->currentRow());
        if (Dialogos::mensagem(this, T("Excluir"),
                               T("Tem certeza de que deseja excluir o item “%1”?").arg(it.nome), true)) {
            delete v->takeItem(v->currentRow());
            salvar(true);
        }
        return;
    }
    if (!Dialogos::mensagem(this, T("Excluir"),
                            T("Tem certeza de que deseja excluir o grupo “%1”?").arg(j->titulo()), true))
        return;
    if (v->count() > 0 &&
        !Dialogos::mensagem(this, T("Excluir"),
                            T("O grupo “%1” tem %2 item(ns). Excluir mesmo assim?").arg(j->titulo()).arg(v->count()),
                            true))
        return;
    m_ordem.removeAll(j);
    m_visoes.remove(j);
    m_area->remover(j);
    atualizarMenuJanela();
    salvar(true);
}

void GerenciadorProgramas::propriedades() {
    Janela312 *j = grupoAtual();
    if (!j) return;
    VisaoGrupo *v = visao(j);
    if (j->estado() != Janela312::Minimizada && v->currentRow() >= 0 && v->hasFocus()) {
        ItemPrograma it = v->item(v->currentRow());
        if (Dialogos::propriedadesItem(this, it, false)) v->definirItem(v->currentRow(), it);
        return;
    }
    QString nome = j->titulo();
    if (Dialogos::propriedadesGrupo(this, nome, false)) {
        j->setTitulo(nome);
        m_area->iconeDe(j)->setRotulo(nome);
        if (j->estado() == Janela312::Maximizada) atualizarMaximizada(j);
        atualizarMenuJanela();
        salvar(true);
    }
}

void GerenciadorProgramas::atualizarProgramas() {
    // os favoritos do Plasma também são relidos
    if (m_favoritos) m_visoes.value(m_favoritos)->carregar(Programas::favoritosPlasma(), false);
    const auto novos = Programas::novosProgramas([this] {
        QList<GrupoProgramas> l;
        for (Janela312 *j : std::as_const(m_ordem)) {
            GrupoProgramas g;
            g.itens = m_visoes.value(j)->itens();
            l << g;
        }
        return l;
    }());
    if (novos.isEmpty()) {
        Dialogos::mensagem(this, T("Atualizar lista de programas"),
                           T("Nenhum programa novo foi encontrado."));
        return;
    }
    QStringList nomes;
    for (const auto &p : novos) {
        Janela312 *destino = nullptr;
        for (Janela312 *j : std::as_const(m_ordem))
            if (j->titulo() == p.first) destino = j;
        if (!destino) {
            GrupoProgramas g;
            g.nome = p.first;
            destino = criarGrupo(g);
            m_area->minimizar(destino);
        }
        visao(destino)->adicionarItem(p.second);
        nomes << QStringLiteral("%1 → %2").arg(p.second.nome, p.first);
    }
    atualizarMenuJanela();
    salvar(true);
    Dialogos::mensagem(this, T("Atualizar lista de programas"),
                       T("Programas adicionados:\n\n%1").arg(nomes.mid(0, 25).join(QLatin1Char('\n')) +
                                                                          (nomes.size() > 25 ? QStringLiteral("\n...") : QString())));
}

void GerenciadorProgramas::menuControle(Janela312 *j, QPoint global) {
    QMenu m(this);
    const auto est = j->estado();
    QAction *rest = m.addAction(T("&Restaurar"), this, [this, j] { m_area->restaurar(j); });
    rest->setEnabled(est != Janela312::Normal);
    m.addAction(T("&Mover"))->setEnabled(false);
    m.addAction(T("&Tamanho"))->setEnabled(false);
    m.addAction(T("Mi&nimizar"), this, [this, j] { m_area->minimizar(j); })->setEnabled(est != Janela312::Minimizada);
    m.addAction(T("Ma&ximizar"), this, [this, j] { m_area->maximizar(j); })->setEnabled(est != Janela312::Maximizada);
    m.addSeparator();
    m.addAction(T("&Fechar\tCtrl+F4"), this, [this, j] { m_area->minimizar(j); })->setEnabled(est != Janela312::Minimizada);
    m.addSeparator();
    m.addAction(T("&Próxima\tCtrl+F6"), m_area, &AreaMdi312::proxima);
    // O menu abre no primeiro clique; um segundo clique logo em seguida na caixa (que fica logo acima
    // do menu) fecha o grupo, como o duplo clique clássico.
    struct DuploNaCaixa : QObject {
        QRect caixa;
        QElapsedTimer tempo;
        bool fechar = false;
        bool eventFilter(QObject *o, QEvent *e) override {
            if (e->type() != QEvent::MouseButtonPress) return false;
            auto *me = static_cast<QMouseEvent *>(e);
            if (me->button() == Qt::LeftButton && caixa.contains(me->globalPosition().toPoint()) &&
                tempo.elapsed() < QApplication::doubleClickInterval()) {
                fechar = true;
                static_cast<QMenu *>(o)->close();
                return true;
            }
            return false;
        }
    } duplo;
    const int t = Estilo::altTitulo;
    duplo.caixa = QRect(global.x() - 2, global.y() - t - 3, t + 4, t + 4);
    duplo.tempo.start();
    m.installEventFilter(&duplo);
    m.exec(global);
    m.removeEventFilter(&duplo);
    if (duplo.fechar && est != Janela312::Minimizada) m_area->minimizar(j); // "Fechar" de um grupo = minimizar
}

void GerenciadorProgramas::atualizarMaximizada(Janela312 *j) {
    m_maxima = j;
    m_cantoEsq->setVisible(j != nullptr);
    m_cantoDir->setVisible(j != nullptr);
    setWindowTitle(j ? T("Gerenciador de Programas - [%1]").arg(j->titulo())
                     : T("Gerenciador de Programas"));
}

void GerenciadorProgramas::showEvent(QShowEvent *e) {
    QMainWindow::showEvent(e);
    if (m_carregado) return;
    m_carregado = true;
    // espera o compositor dar o tamanho definitivo
    QTimer::singleShot(100, this, &GerenciadorProgramas::carregarGrupos);
}

void GerenciadorProgramas::closeEvent(QCloseEvent *e) {
    if (m_saindo) {
        e->accept();
        return;
    }
    e->ignore();
    // no estilo clássico, fechar o Gerenciador de Programas é sair do Shell 3.12
    if (Dialogos::sairDoShell(this)) emit sairPedido();
}

// ---------------------------------------------------------------- Arquivo > Procurar programa

namespace {
/** Minúsculas e sem acentos ("Calculadora" == "calculadora", "Edição" == "edicao"). */
QString simples(const QString &t) {
    const QString n = t.normalized(QString::NormalizationForm_D);
    QString r;
    r.reserve(n.size());
    for (QChar c : n)
        if (c.category() != QChar::Mark_NonSpacing) r += c.toLower();
    return r;
}
/** Nota da busca: 0 = não serve; maior = mais parecido. */
int nota(const QString &nome, const QString &busca) {
    if (busca.isEmpty()) return 1;
    if (nome.startsWith(busca)) return 4;
    for (const QString &palavra : nome.split(QLatin1Char(' '), Qt::SkipEmptyParts))
        if (palavra.startsWith(busca)) return 3;
    if (nome.contains(busca)) return 2;
    // letras na ordem, com outras no meio ("ltoff" acha "LibreOffice")
    int k = 0;
    for (QChar c : nome)
        if (k < busca.size() && c == busca.at(k)) ++k;
    return k == busca.size() && busca.size() >= 3 ? 1 : 0;
}
struct Achado {
    Janela312 *grupo;
    int linha;
    ItemPrograma item;
    QString nomeGrupo;
};
} // namespace

void GerenciadorProgramas::procurar() {
    QList<Achado> todos;
    for (Janela312 *j : std::as_const(m_ordem)) {
        VisaoGrupo *v = visao(j);
        if (!v) continue;
        const QList<ItemPrograma> l = v->itens();
        for (int i = 0; i < l.size(); ++i) todos << Achado{j, i, l[i], j->titulo()};
    }

    Dialogo312 d(this, T("Procurar programa"));
    // nos diálogos clássicos: campos à esquerda, coluna de botões à direita
    auto *hp = new QHBoxLayout(&d);
    auto *v = new QVBoxLayout;
    hp->addLayout(v, 1);
    auto *e = new QLineEdit(&d);
    auto *l = new QLabel(T("&Nome do programa:"), &d);
    l->setBuddy(e);
    v->addWidget(l);
    v->addWidget(e);
    auto *lista = new QListWidget(&d);
    lista->setIconSize(QSize(24, 24));
    lista->setMinimumSize(420, 300);
    lista->setUniformItemSizes(true);
    v->addWidget(lista);
    auto *contagem = new QLabel(&d);
    contagem->setFont(QFont());
    v->addWidget(contagem);
    auto *h = new QVBoxLayout;
    auto *abrir = new QPushButton(T("A&brir"), &d);
    abrir->setDefault(true);
    auto *mostrar = new QPushButton(T("&Mostrar no grupo"), &d);
    auto *cancelar = new QPushButton(T("Cancelar"), &d);
    h->addSpacing(l->sizeHint().height() + 4);
    h->addWidget(abrir);
    h->addWidget(cancelar);
    h->addSpacing(10);
    h->addWidget(mostrar);
    h->addStretch();
    hp->addLayout(h);
    // coluna de botões da mesma largura, com folga para o texto em negrito
    int larg = 0;
    for (QPushButton *b : {abrir, cancelar, mostrar})
        larg = qMax(larg, QFontMetrics(Estilo::fonteSistema()).horizontalAdvance(b->text().remove(QLatin1Char('&'))) + 28);
    // (a folha de estilo do programa põe "min-width" nos botões; por isso a largura vai por ela)
    for (QPushButton *b : {abrir, cancelar, mostrar}) b->setStyleSheet(QStringLiteral("min-width: %1px;").arg(larg - 20));

    QList<int> mostrados; // índice em "todos" de cada linha da lista
    auto filtrar = [&] {
        const QString b = simples(e->text().trimmed());
        QList<QPair<int, int>> notas; // (nota, índice)
        for (int i = 0; i < todos.size(); ++i)
            if (const int n = nota(simples(todos[i].item.nome), b)) notas << qMakePair(n, i);
        // letras soltas na ordem só valem quando nada contém o que foi digitado
        const bool temBoas = std::any_of(notas.cbegin(), notas.cend(), [](const QPair<int, int> &n) { return n.first >= 2; });
        if (temBoas) notas.erase(std::remove_if(notas.begin(), notas.end(), [](const QPair<int, int> &n) { return n.first < 2; }),
                                 notas.end());
        QCollator col(Traducao::local());
        col.setCaseSensitivity(Qt::CaseInsensitive);
        std::stable_sort(notas.begin(), notas.end(), [&](const QPair<int, int> &a, const QPair<int, int> &x) {
            if (a.first != x.first) return a.first > x.first;
            return col.compare(todos[a.second].item.nome, todos[x.second].item.nome) < 0;
        });
        lista->clear();
        mostrados.clear();
        for (const auto &n : std::as_const(notas)) {
            const Achado &a = todos[n.second];
            auto *it = new QListWidgetItem(a.item.iconeQt(), QStringLiteral("%1   —   %2").arg(a.item.nome, a.nomeGrupo), lista);
            it->setToolTip(T("Grupo: %1").arg(a.nomeGrupo));
            mostrados << n.second;
        }
        if (lista->count()) lista->setCurrentRow(0);
        contagem->setText(lista->count() == 1 ? T("1 programa")
                                              : T("%1 programas").arg(lista->count()));
        abrir->setEnabled(lista->count() > 0);
        mostrar->setEnabled(lista->count() > 0);
    };
    filtrar();
    connect(e, &QLineEdit::textChanged, &d, filtrar);

    // setas no campo de texto andam pela lista
    struct Setas : QObject {
        QListWidget *lista;
        explicit Setas(QListWidget *l) : QObject(l), lista(l) {}
        bool eventFilter(QObject *, QEvent *ev) override {
            if (ev->type() != QEvent::KeyPress) return false;
            const int k = static_cast<QKeyEvent *>(ev)->key();
            if (k != Qt::Key_Down && k != Qt::Key_Up && k != Qt::Key_PageDown && k != Qt::Key_PageUp) return false;
            QCoreApplication::sendEvent(lista, ev);
            return true;
        }
    };
    e->installEventFilter(new Setas(lista));

    int escolha = -1; // 0 abrir, 1 mostrar
    connect(abrir, &QPushButton::clicked, &d, [&] { escolha = 0; d.accept(); });
    connect(mostrar, &QPushButton::clicked, &d, [&] { escolha = 1; d.accept(); });
    connect(cancelar, &QPushButton::clicked, &d, &QDialog::reject);
    connect(lista, &QListWidget::itemActivated, &d, [&] { escolha = 0; d.accept(); });
    e->setFocus();
    if (d.exec() != QDialog::Accepted || escolha < 0) return;
    const int linha = lista->currentRow();
    if (linha < 0 || linha >= mostrados.size()) return;
    const Achado a = todos[mostrados[linha]];
    if (!m_ordem.contains(a.grupo)) return;
    if (escolha == 0) {
        executarItem(a.item);
        return;
    }
    // mostra o grupo e seleciona o programa
    if (a.grupo->estado() == Janela312::Minimizada) m_area->restaurar(a.grupo);
    m_area->ativar(a.grupo);
    if (VisaoGrupo *vg = visao(a.grupo)) {
        vg->setCurrentRow(a.linha);
        vg->scrollToItem(vg->QListWidget::item(a.linha));
        vg->setFocus();
    }
}

