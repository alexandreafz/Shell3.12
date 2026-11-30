// dialogos.cpp
#include "dialogos.h"
#include "traducao.h"

#include "atalho.h"
#include "config.h"
#include "estilo.h"
#include "janela312.h"

#include <KService>
#include <QButtonGroup>
#include <QCheckBox>
#include <QColorDialog>
#include <QComboBox>
#include <QFile>
#include <QFileDialog>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QKeySequenceEdit>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPushButton>
#include <QRadioButton>
#include <QScreen>
#include <QScrollArea>
#include <QScrollBar>
#include <QGuiApplication>
#include <QStyle>
#include <QSysInfo>
#include <QVBoxLayout>

Dialogo312::Dialogo312(QWidget *pai, const QString &titulo) : QDialog(pai) {
    setWindowTitle(titulo);
    setModal(true);
    setWindowFlag(Qt::WindowContextHelpButtonHint, false);
    // no estilo clássico: fundo da janela (branco no esquema padrão), botões cinza
    setAutoFillBackground(true);
    QPalette pal = palette();
    pal.setColor(QPalette::Window, Estilo::cor(Estilo::FundoJanela));
    pal.setColor(QPalette::WindowText, Estilo::cor(Estilo::TextoJanela));
    setPalette(pal);
}

namespace {

/** Coluna de botões à direita (OK, Cancelar, ...). */
QVBoxLayout *colunaBotoes(QDialog *d, bool cancelar = true) {
    auto *v = new QVBoxLayout;
    auto *ok = new QPushButton(QStringLiteral("OK"), d);
    ok->setDefault(true);
    QObject::connect(ok, &QPushButton::clicked, d, &QDialog::accept);
    v->addWidget(ok);
    if (cancelar) {
        auto *c = new QPushButton(T("Cancelar"), d);
        QObject::connect(c, &QPushButton::clicked, d, &QDialog::reject);
        v->addWidget(c);
    }
    return v;
}

QLabel *rotulo(const QString &t, QWidget *buddy, QWidget *pai) {
    auto *l = new QLabel(t, pai);
    l->setBuddy(buddy);
    return l;
}

QString execDoDesktop(const QString &id) {
    KService::Ptr s = KService::serviceByStorageId(id);
    if (!s) return {};
    QString e = s->exec();
    static const QStringList codigos = {QStringLiteral(" %f"), QStringLiteral(" %F"), QStringLiteral(" %u"),
                                        QStringLiteral(" %U"), QStringLiteral(" %i"), QStringLiteral(" %c"),
                                        QStringLiteral(" %k"), QStringLiteral(" %d"), QStringLiteral(" %D"),
                                        QStringLiteral(" %n"), QStringLiteral(" %N")};
    for (const QString &c : codigos) e.remove(c);
    return e.trimmed();
}

/** Ícone grande do "i" / "?" / "!" desenhado no estilo clássico. */
QLabel *iconeAviso(QWidget *pai, bool pergunta) {
    auto *l = new QLabel(pai);
    const QIcon ic = QIcon::fromTheme(pergunta ? QStringLiteral("dialog-question") : QStringLiteral("dialog-information"));
    l->setPixmap(ic.pixmap(32, 32));
    l->setAlignment(Qt::AlignTop);
    return l;
}

} // namespace

namespace Dialogos {

bool mensagem(QWidget *pai, const QString &titulo, const QString &texto, bool pergunta) {
    Dialogo312 d(pai, titulo);
    auto *g = new QGridLayout(&d);
    g->setContentsMargins(16, 16, 16, 12);
    g->setHorizontalSpacing(16);
    g->addWidget(iconeAviso(&d, pergunta), 0, 0);
    auto *l = new QLabel(texto, &d);
    l->setWordWrap(true);
    l->setMinimumWidth(260);
    g->addWidget(l, 0, 1);
    auto *h = new QHBoxLayout;
    h->addStretch();
    auto *ok = new QPushButton(QStringLiteral("OK"), &d);
    ok->setDefault(true);
    QObject::connect(ok, &QPushButton::clicked, &d, &QDialog::accept);
    h->addWidget(ok);
    if (pergunta) {
        auto *c = new QPushButton(T("Cancelar"), &d);
        QObject::connect(c, &QPushButton::clicked, &d, &QDialog::reject);
        h->addWidget(c);
    }
    h->addStretch();
    g->addLayout(h, 1, 0, 1, 2);
    return d.exec() == QDialog::Accepted;
}

int novo(QWidget *pai, bool itemPadrao) {
    Dialogo312 d(pai, T("Novo objeto de programa"));
    auto *h = new QHBoxLayout(&d);
    auto *box = new QGroupBox(T("Novo"), &d);
    auto *v = new QVBoxLayout(box);
    auto *rg = new QRadioButton(T("&Grupo de programas"), box);
    auto *ri = new QRadioButton(T("&Item de programa"), box);
    v->addWidget(rg);
    v->addWidget(ri);
    (itemPadrao ? ri : rg)->setChecked(true);
    h->addWidget(box);
    h->addLayout(colunaBotoes(&d));
    if (d.exec() != QDialog::Accepted) return -1;
    return ri->isChecked() ? 1 : 0;
}

bool propriedadesGrupo(QWidget *pai, QString &nome, bool novo) {
    Dialogo312 d(pai, novo ? T("Propriedades do grupo de programas")
                          : T("Propriedades do grupo de programas"));
    auto *h = new QHBoxLayout(&d);
    auto *f = new QFormLayout;
    auto *e = new QLineEdit(nome, &d);
    e->setMinimumWidth(240);
    f->addRow(rotulo(T("&Descrição:"), e, &d), e);
    h->addLayout(f);
    h->addLayout(colunaBotoes(&d));
    if (d.exec() != QDialog::Accepted || e->text().trimmed().isEmpty()) return false;
    nome = e->text().trimmed();
    return true;
}

bool propriedadesItem(QWidget *pai, ItemPrograma &it, bool novo) {
    Dialogo312 d(pai, T("Propriedades do item de programa"));
    auto *h = new QHBoxLayout(&d);
    auto *f = new QFormLayout;
    auto *eNome = new QLineEdit(it.nome, &d);
    const QString execOriginal = it.desktop.isEmpty() ? QString() : execDoDesktop(it.desktop);
    auto *eCmd = new QLineEdit(it.comando.isEmpty() ? execOriginal : it.comando, &d);
    auto *ePasta = new QLineEdit(it.pasta, &d);
    auto *eIcone = new QLineEdit(it.icone, &d);
    eNome->setMinimumWidth(300);
    f->addRow(rotulo(T("&Descrição:"), eNome, &d), eNome);
    f->addRow(rotulo(T("&Linha de comando:"), eCmd, &d), eCmd);
    f->addRow(rotulo(T("&Pasta de trabalho:"), ePasta, &d), ePasta);
    f->addRow(rotulo(T("Í&cone:"), eIcone, &d), eIcone);
    if (!it.desktop.isEmpty()) {
        auto *l = new QLabel(T("Programa: %1").arg(it.desktop), &d);
        l->setFont(QFont());
        f->addRow(QString(), l);
    }
    auto *previa = new QLabel(&d);
    previa->setFixedSize(40, 40);
    previa->setAlignment(Qt::AlignCenter);
    auto atualizarPrevia = [&] {
        ItemPrograma t = it;
        t.icone = eIcone->text().trimmed();
        previa->setPixmap(t.iconeQt().pixmap(32, 32));
    };
    QObject::connect(eIcone, &QLineEdit::textChanged, &d, atualizarPrevia);
    atualizarPrevia();
    f->addRow(QString(), previa);

    auto *v = colunaBotoes(&d);
    auto *procurar = new QPushButton(T("&Procurar..."), &d);
    QObject::connect(procurar, &QPushButton::clicked, &d, [&] {
        const QString a = QFileDialog::getOpenFileName(&d, T("Procurar"), QStringLiteral("/usr/bin"));
        if (!a.isEmpty()) {
            eCmd->setText(QStringLiteral("\"%1\"").arg(a));
            if (eNome->text().isEmpty()) eNome->setText(QFileInfo(a).baseName());
        }
    });
    auto *icone = new QPushButton(T("&Alterar ícone..."), &d);
    QObject::connect(icone, &QPushButton::clicked, &d, [&] {
        const QString a = QFileDialog::getOpenFileName(&d, T("Alterar ícone"), QStringLiteral("/usr/share/icons"),
                                                       T("Imagens (*.png *.svg *.svgz *.xpm *.ico)"));
        if (!a.isEmpty()) eIcone->setText(a);
    });
    v->addSpacing(8);
    v->addWidget(procurar);
    v->addWidget(icone);
    v->addStretch();
    h->addLayout(f);
    h->addLayout(v);
    if (novo) eNome->setFocus();

    while (d.exec() == QDialog::Accepted) {
        const QString cmd = eCmd->text().trimmed();
        if (cmd.isEmpty() && it.desktop.isEmpty()) {
            mensagem(&d, T("Gerenciador de Programas"), T("Digite uma linha de comando."));
            continue;
        }
        it.nome = eNome->text().trimmed().isEmpty() ? (it.nome.isEmpty() ? cmd : it.nome) : eNome->text().trimmed();
        it.comando = (cmd == execOriginal) ? QString() : cmd;
        it.pasta = ePasta->text().trimmed();
        it.icone = eIcone->text().trimmed();
        return true;
    }
    return false;
}

int escolherGrupo(QWidget *pai, const QString &titulo, const QString &item, const QString &grupoAtual,
                  const QStringList &grupos) {
    Dialogo312 d(pai, titulo);
    auto *h = new QHBoxLayout(&d);
    auto *f = new QFormLayout;
    f->addRow(new QLabel(T("Item:"), &d), new QLabel(item, &d));
    f->addRow(new QLabel(T("Do grupo:"), &d), new QLabel(grupoAtual, &d));
    auto *c = new QComboBox(&d);
    c->addItems(grupos);
    c->setCurrentText(grupoAtual);
    f->addRow(rotulo(T("&Para o grupo:"), c, &d), c);
    h->addLayout(f);
    h->addLayout(colunaBotoes(&d));
    if (d.exec() != QDialog::Accepted) return -1;
    return c->currentIndex();
}

void executar(QWidget *pai) {
    Dialogo312 d(pai, T("Executar"));
    auto *h = new QHBoxLayout(&d);
    auto *v = new QVBoxLayout;
    auto *e = new QLineEdit(&d);
    e->setMinimumWidth(280);
    v->addWidget(rotulo(T("&Linha de comando:"), e, &d));
    v->addWidget(e);
    v->addStretch();
    h->addLayout(v);
    auto *b = colunaBotoes(&d);
    auto *procurar = new QPushButton(T("&Procurar..."), &d);
    QObject::connect(procurar, &QPushButton::clicked, &d, [&] {
        const QString a = QFileDialog::getOpenFileName(&d, T("Procurar"), QStringLiteral("/usr/bin"));
        if (!a.isEmpty()) e->setText(QStringLiteral("\"%1\"").arg(a));
    });
    b->addWidget(procurar);
    b->addStretch();
    h->addLayout(b);
    while (d.exec() == QDialog::Accepted) {
        const QString erro = Programas::executarComando(e->text());
        if (erro.isEmpty()) return;
        mensagem(&d, T("Executar"), erro);
    }
}

/** O "i" clássico: círculo azul-escuro com a letra branca. */
static QPixmap iconeInfo312(int tam, qreal dpr) {
    QPixmap px(QSize(tam, tam) * dpr);
    px.setDevicePixelRatio(dpr);
    px.fill(Qt::transparent);
    QPainter p(&px);
    p.setRenderHint(QPainter::Antialiasing, true);
    const qreal u = tam / 32.0;
    p.setPen(QPen(Qt::black, 1.2 * u));
    p.setBrush(QColor(0, 0, 128));
    p.drawEllipse(QRectF(1.5 * u, 1.5 * u, 29 * u, 29 * u));
    p.setPen(Qt::NoPen);
    p.setBrush(Qt::white);
    p.drawEllipse(QRectF(13.6 * u, 6 * u, 4.8 * u, 4.8 * u));            // pingo
    p.drawRect(QRectF(13.8 * u, 13 * u, 4.4 * u, 11 * u));               // haste
    p.drawRect(QRectF(11.5 * u, 13 * u, 6.7 * u, 2.4 * u));              // serifa de cima
    p.drawRect(QRectF(11.5 * u, 23.2 * u, 9 * u, 2.6 * u));              // base
    return px;
}

/** Caixa clássica (fundo da janela, o "i" azul, uma linha de texto, OK e Cancelar espaçados). */
static bool caixaInfo312(QWidget *pai, const QString &titulo, const QString &texto) {
    Dialogo312 d(pai, titulo);
    d.setAutoFillBackground(true);
    QPalette pal = d.palette();
    pal.setColor(QPalette::Window, Estilo::cor(Estilo::FundoJanela));
    pal.setColor(QPalette::WindowText, Estilo::cor(Estilo::TextoJanela));
    d.setPalette(pal);
    auto *g = new QGridLayout(&d);
    g->setContentsMargins(20, 18, 20, 14);
    g->setHorizontalSpacing(18);
    g->setVerticalSpacing(16);
    auto *ic = new QLabel(&d);
    ic->setPixmap(iconeInfo312(32, d.devicePixelRatioF()));
    g->addWidget(ic, 0, 0, Qt::AlignVCenter);
    auto *l = new QLabel(texto, &d);
    g->addWidget(l, 0, 1, Qt::AlignVCenter);
    auto *h = new QHBoxLayout;
    auto *ok = new QPushButton(QStringLiteral("OK"), &d);
    ok->setDefault(true);
    ok->setMinimumWidth(80);
    auto *c = new QPushButton(T("Cancelar"), &d);
    c->setMinimumWidth(80);
    QObject::connect(ok, &QPushButton::clicked, &d, &QDialog::accept);
    QObject::connect(c, &QPushButton::clicked, &d, &QDialog::reject);
    h->addStretch(2);
    h->addWidget(ok);
    h->addStretch(3);
    h->addWidget(c);
    h->addStretch(2);
    g->addLayout(h, 1, 0, 1, 2);
    ok->setFocus();
    return d.exec() == QDialog::Accepted;
}

bool sairDoShell(QWidget *pai) {
    if (!Config::instancia().confirmarSair) return true; // Opções > Confirmar ao sair do Shell 3.12
    return caixaInfo312(pai, T("Sair do Shell 3.12"), T("Esta sessão do Shell 3.12 será finalizada."));
}

bool desligarComputador(QWidget *pai) {
    return caixaInfo312(pai, T("Desligar o computador"), T("Este computador será desligado."));
}

static QString memoriaLivre() {
    QFile f(QStringLiteral("/proc/meminfo"));
    qint64 total = 0, livre = 0;
    if (f.open(QIODevice::ReadOnly)) {
        for (const QByteArray &l : f.readAll().split('\n')) {
            const QList<QByteArray> p = l.simplified().split(' ');
            if (p.size() < 2) continue;
            if (p[0] == "MemTotal:") total = p[1].toLongLong();
            if (p[0] == "MemAvailable:") livre = p[1].toLongLong();
        }
    }
    const QLocale br = Traducao::local();
    return QStringLiteral("%1 KB|%2%").arg(br.toString(livre)).arg(total ? livre * 100 / total : 0);
}

void sobre(QWidget *pai) {
    Dialogo312 d(pai, T("Sobre o Shell 3.12 Gerenciador"));
    auto *g = new QGridLayout(&d);
    g->setContentsMargins(16, 16, 16, 12);
    g->setHorizontalSpacing(16);
    auto *ic = new QLabel(&d);
    ic->setPixmap(Estilo::iconeApp().pixmap(48, 48));
    ic->setAlignment(Qt::AlignTop);
    g->addWidget(ic, 0, 0, 4, 1);
    auto *titulo = new QLabel(T("Shell 3.12 Gerenciador\nVersão %1").arg(QStringLiteral(SHELL312G_VERSAO)), &d);
    g->addWidget(titulo, 0, 1);
    auto *copy = new QLabel(T("Um shell retrô para o KDE Plasma, feito em C++/Qt6."), &d);
    copy->setFont(QFont());
    g->addWidget(copy, 1, 1);
    const QString perfil = QStringLiteral("https://github.com/alexandreafz/alexandreafz");
    const QString site = QStringLiteral("https://github.com/alexandreafz/Shell3.12");
    const QString a = QStringLiteral("<a href=\"%1\">%1</a>");
    auto *link = new QLabel(T("Autor: Alexandre Ferreira · Licença MIT<br>GitHub: %1<br>Página do projeto: %2")
                                .arg(a.arg(perfil), a.arg(site)),
                            &d);
    link->setFont(QFont());
    link->setTextFormat(Qt::RichText);
    link->setTextInteractionFlags(Qt::TextBrowserInteraction);
    link->setOpenExternalLinks(true);
    g->addWidget(link, 2, 1);
    const QStringList mem = memoriaLivre().split(QLatin1Char('|'));
    auto *linha = new QFrame(&d);
    linha->setFrameShape(QFrame::HLine);
    g->addWidget(linha, 3, 1);
    auto *info = new QLabel(T("Sistema: %1\nMemória livre:\t%2 (%3)")
                                .arg(QSysInfo::prettyProductName(), mem.value(0), mem.value(1)),
                            &d);
    g->addWidget(info, 4, 1);
    auto *ok = new QPushButton(QStringLiteral("OK"), &d);
    ok->setDefault(true);
    QObject::connect(ok, &QPushButton::clicked, &d, &QDialog::accept);
    g->addWidget(ok, 0, 2, Qt::AlignTop);
    d.exec();
}

// ---------------------------------------------------------------- Ajuda

QPixmap ilustracaoFechar() {
    constexpr int B = Estilo::borda, AT = Estilo::altTitulo;
    Janela312 j(QStringLiteral("Konsole"));
    auto *conteudo = new QWidget;
    conteudo->setAutoFillBackground(true);
    QPalette pal = conteudo->palette();
    pal.setColor(QPalette::Window, Estilo::cor(Estilo::FundoJanela));
    conteudo->setPalette(pal);
    j.setConteudo(conteudo);
    j.setAtiva(true);
    j.resize(330, 2 * B + AT + 1 + 44);
    QPixmap px = j.grab();
    QPainter p(&px);
    p.setRenderHint(QPainter::Antialiasing);
    // a área oculta: três botões logo à esquerda do ▼ (o mesmo que o tema do KWin faz)
    const QRect zona(j.width() - B - 2 * AT - 3 * AT, B, 3 * AT, AT);
    const QColor vermelho(210, 0, 0);
    p.setPen(QPen(vermelho, 2, Qt::DashLine));
    p.drawRect(QRectF(zona).adjusted(1, 1, -1, -1));
    // seta para cima e o texto embaixo, dentro da janela
    const int cx = zona.center().x(), y0 = B + AT + 4;
    p.setPen(QPen(vermelho, 2));
    p.drawLine(cx, y0 + 16, cx, y0 + 2);
    p.setBrush(vermelho);
    p.drawPolygon(QPolygon({QPoint(cx - 5, y0 + 8), QPoint(cx + 5, y0 + 8), QPoint(cx, y0 + 1)}));
    QFont f = Estilo::fonteSistema();
    p.setFont(f);
    const QString txt = T("clique aqui para fechar");
    const int lt = QFontMetrics(f).horizontalAdvance(txt);
    p.drawText(QRect(qMin(cx - lt / 2, j.width() - B - lt - 6), y0 + 18, lt + 4, 20), Qt::AlignLeft | Qt::AlignVCenter, txt);
    return px;
}

namespace {
QString textoFechar() {
    return QStringLiteral("<p style=\"margin: 0px 0px 7px 0px;\">%1</p><p style=\"margin: 0px 0px 7px 0px;\">%2</p><p>%3</p>")
        .arg(T("As janelas mostram só ▼ e ▲ na barra de título, como no estilo clássico, mas o botão de "
               "fechar continua lá, <b>oculto</b>: o espaço vazio logo à esquerda do ▼ (da largura de três "
               "botões) fecha a janela com um clique, como o X."),
             T("Numa janela <b>maximizada</b>, esse espaço fica no <b>topo da tela</b>, no canto direito, logo "
               "à esquerda do ▼."),
             T("Outros jeitos de fechar: <b>Alt+F4</b> ou <b>Fechar</b> no menu de controle (a caixa no canto "
               "esquerdo da barra de título)."));
}

/** Janela de ajuda no estilo clássico: área branca com rolagem, título grande, seções em negrito. */
void janelaAjuda(QWidget *pai, const QString &titulo, const QList<QWidget *> &partes) {
    Dialogo312 d(pai, titulo);
    auto *v = new QVBoxLayout(&d);
    v->setContentsMargins(0, 0, 0, 8);
    v->setSpacing(8);
    auto *rolagem = new QScrollArea(&d);
    rolagem->setFrameShape(QFrame::NoFrame);
    rolagem->setWidgetResizable(true);
    rolagem->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    rolagem->viewport()->setAutoFillBackground(true);
    rolagem->viewport()->setPalette(d.palette()); // branco também ao lado do texto, sem rolagem
    auto *corpo = new QWidget;
    corpo->setAutoFillBackground(true);
    corpo->setPalette(d.palette());
    auto *c = new QVBoxLayout(corpo);
    c->setContentsMargins(24, 18, 24, 18);
    c->setSpacing(0);
    for (QWidget *w : partes) {
        w->setParent(corpo);
        c->addWidget(w);
    }
    c->addStretch(1);
    rolagem->setWidget(corpo);
    v->addWidget(rolagem, 1);
    auto *h = new QHBoxLayout;
    h->addStretch(1);
    auto *ok = new QPushButton(QStringLiteral("OK"), &d);
    ok->setDefault(true);
    QObject::connect(ok, &QPushButton::clicked, &d, &QDialog::accept);
    h->addWidget(ok);
    h->addSpacing(12);
    v->addLayout(h);
    // largura fixa; a altura acompanha o texto, sem passar da tela
    constexpr int LARG = 600;
    corpo->setFixedWidth(LARG);
    const int altTexto = corpo->sizeHint().height();
    corpo->setMaximumWidth(QWIDGETSIZE_MAX); // sem rolagem, o texto ocupa também o lugar da barra
    const QRect tela = (pai ? pai->screen() : QGuiApplication::primaryScreen())->availableGeometry();
    d.resize(LARG + rolagem->verticalScrollBar()->sizeHint().width(),
             qMin(altTexto + ok->sizeHint().height() + 16, tela.height() - 80));
    d.exec();
}
} // namespace

void ajuda(QWidget *pai) {
    const auto rotulo = [](const QString &html, int antes = 0, qreal escala = 1.0) {
        auto *l = new QLabel(html);
        QFont f; // como na ajuda clássica: texto normal, só os títulos das seções em negrito
        f.setBold(false);
        if (escala != 1.0) f.setPointSizeF(f.pointSizeF() * escala);
        l->setFont(f);
        l->setStyleSheet(QStringLiteral("font-weight: normal;")); // a folha de estilo põe QLabel em negrito
        l->setTextFormat(Qt::RichText);
        l->setWordWrap(true);
        l->setAlignment(Qt::AlignLeft | Qt::AlignTop);
        l->setContentsMargins(0, antes, 0, 0);
        return l;
    };
    const auto item = [](const QString &nome, const QString &onde, const QString &txt) {
        return QStringLiteral("<p style=\"margin: 0px 0px 7px 0px;\"><b>%1</b> (%2): %3</p>").arg(nome, onde, txt);
    };
    QList<QWidget *> partes;
    partes << rotulo(T("Ajuda rápida"), 0, 1.5);
    partes << rotulo(QStringLiteral("<p>%1</p>").arg(T("Para abrir esta ajuda de novo, pressione F1.")), 6);

    partes << rotulo(QStringLiteral("<p style=\"margin: 0px 0px 4px 0px;\"><b>%1</b></p>").arg(T("Botão de fechar oculto")), 14, 1.1);
    partes << rotulo(textoFechar());
    auto *figura = new QLabel;
    figura->setPixmap(ilustracaoFechar());
    figura->setAlignment(Qt::AlignLeft);
    figura->setContentsMargins(0, 10, 0, 0);
    partes << figura;

    QString h;
    h += item(T("Desligar o computador"), T("botão direito na área de trabalho"),
              T("clique com o botão direito do mouse na área de trabalho e escolha <i>Desligar o computador</i>."));
    h += item(T("Procurar programa"), T("Arquivo, Ctrl+F"),
              T("digite parte do nome e tecle Enter para abrir; <i>Mostrar no grupo</i> mostra onde ele está."));
#ifndef SHELL312G_VERSAO
    h += item(T("Bandeja"), T("Janela"),
              T("relógio, volume, rede, bateria, dispositivos, os programas da bandeja do sistema e as "
                "notificações agrupadas por programa."));
#endif
    h += item(T("Ícones dos programas abertos"), T("Janela"),
              T("os programas abertos aparecem como ícones na área de trabalho; um clique alterna entre eles."));
    h += item(T("Foco ao passar o mouse"), T("Janela"), T("a janela embaixo do mouse recebe o foco, sem clicar."));
    h += item(T("Maximizar acima dos ícones"), T("Janela"),
              T("janelas maximizadas não cobrem a fileira de ícones da área de trabalho."));
    h += item(T("Lista de Tarefas"), QStringLiteral("Ctrl+Esc"),
              T("alterna entre os programas abertos, em cascata ou lado a lado."));
    h += item(T("Cores e Área de trabalho"), T("Opções"),
              T("esquemas de cores, papel de parede e o atalho global."));
    h += item(T("Atualizar lista de programas"), T("Opções"),
              T("depois de instalar ou remover programas, os grupos se atualizam."));
#ifndef SHELL312G_VERSAO
    h += item(T("Teclas"), QStringLiteral("Meta"),
              T("Meta mostra o Gerenciador de Programas; Meta+D e Meta+' minimizam e devolvem as janelas; "
                "Meta+1…4 trocam de área de trabalho."));
#endif
    partes << rotulo(QStringLiteral("<p style=\"margin: 0px 0px 4px 0px;\"><b>%1</b></p>").arg(T("Recursos modernos")), 16, 1.1);
    partes << rotulo(h);
    janelaAjuda(pai, T("Ajuda do Gerenciador de Programas"), partes);
}

bool areaDeTrabalho(QWidget *pai) {
    Config &c = Config::instancia();
    Dialogo312 d(pai, T("Área de trabalho"));
    auto *h = new QHBoxLayout(&d);
    auto *v = new QVBoxLayout;

    // cor
    auto *bCor = new QGroupBox(T("Padrão"), &d);
    auto *hc = new QHBoxLayout(bCor);
    QColor cor = c.corFundo;
    auto *amostra = new QLabel(bCor);
    amostra->setFixedSize(48, 22);
    auto pintar = [&] { amostra->setStyleSheet(QStringLiteral("background:%1; border:1px solid black;").arg(cor.name())); };
    pintar();
    auto *bEscolher = new QPushButton(T("&Cor..."), bCor);
    auto *bPadrao = new QPushButton(T("&Padrão"), bCor);
    QObject::connect(bEscolher, &QPushButton::clicked, &d, [&] {
        QColor n = QColorDialog::getColor(cor, &d, T("Cor da área de trabalho"));
        if (n.isValid()) {
            cor = n;
            pintar();
        }
    });
    QObject::connect(bPadrao, &QPushButton::clicked, &d, [&] {
        cor = Estilo::verdeAzulado;
        pintar();
    });
    hc->addWidget(new QLabel(T("Cor:"), bCor));
    hc->addWidget(amostra);
    hc->addWidget(bEscolher);
    hc->addWidget(bPadrao);
    hc->addStretch();
    v->addWidget(bCor);

    // papel de parede
    auto *bPapel = new QGroupBox(T("Papel de parede"), &d);
    auto *fp = new QFormLayout(bPapel);
    auto *ePapel = new QLineEdit(c.papelParede, bPapel);
    auto *bProc = new QPushButton(T("P&rocurar..."), bPapel);
    QObject::connect(bProc, &QPushButton::clicked, &d, [&] {
        const QString a = QFileDialog::getOpenFileName(&d, T("Papel de parede"), QString(),
                                                       T("Imagens (*.png *.jpg *.jpeg *.bmp *.gif *.webp *.svg)"));
        if (!a.isEmpty()) ePapel->setText(a);
    });
    auto *hp = new QHBoxLayout;
    hp->addWidget(ePapel);
    hp->addWidget(bProc);
    fp->addRow(rotulo(T("&Arquivo:"), ePapel, bPapel), hp);
    auto *modo = new QComboBox(bPapel);
    modo->addItems({T("Centralizado"), T("Lado a lado"), T("Esticado")});
    modo->setCurrentIndex(c.papelModo);
    fp->addRow(rotulo(T("&Modo:"), modo, bPapel), modo);
    v->addWidget(bPapel);

    // Plasma
    auto *bPlasma = new QGroupBox(QStringLiteral("Plasma"), &d);
    auto *vp = new QVBoxLayout(bPlasma);
    auto *cBordas = new QCheckBox(T("&Bordas de janela clássicas em todos os programas"), bPlasma);
    cBordas->setChecked(c.bordas312);
    auto *cPaineis = new QCheckBox(T("&Ocultar os painéis do Plasma"), bPlasma);
    cPaineis->setChecked(c.ocultarPaineis);
    auto *obs = new QLabel(T("Vale na próxima vez que o modo Shell 3.12 for aberto."), bPlasma);
    obs->setFont(QFont());
    vp->addWidget(cBordas);
    vp->addWidget(cPaineis);
    vp->addWidget(obs);
    v->addWidget(bPlasma);

    // atalho
    auto *bAtalho = new QGroupBox(T("Atalho global (abrir/fechar o modo Shell 3.12)"), &d);
    auto *ha = new QHBoxLayout(bAtalho);
    auto *tecla = new QKeySequenceEdit(Atalho::atual(), bAtalho);
    tecla->setMaximumSequenceLength(1);
    tecla->setClearButtonEnabled(true);
    ha->addWidget(tecla);
    v->addWidget(bAtalho);

    h->addLayout(v);
    auto *b = colunaBotoes(&d);
    b->addStretch();
    h->addLayout(b);

    while (d.exec() == QDialog::Accepted) {
        if (tecla->keySequence() != Atalho::atual()) {
            const QString erro = Atalho::definir(tecla->keySequence());
            if (!erro.isEmpty()) {
                mensagem(&d, T("Atalho"), erro);
                continue;
            }
        }
        c.corFundo = cor;
        c.papelParede = ePapel->text().trimmed();
        c.papelModo = modo->currentIndex();
        c.bordas312 = cBordas->isChecked();
        c.ocultarPaineis = cPaineis->isChecked();
        c.salvar();
        return true;
    }
    return false;
}

} // namespace Dialogos
