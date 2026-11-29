// cores.cpp - janela "Cores": esquemas, prévia clicável e paleta de cores
#include "cores.h"
#include "traducao.h"

#include "config.h"
#include "dialogos.h"
#include "estilo.h"
#include "sessao.h"

#include <QColorDialog>
#include <QKeyEvent>
#include <functional>
#include <QComboBox>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QSettings>
#include <QVBoxLayout>

using namespace Estilo;

namespace Cores {

namespace {

QString arquivoIni() { return Config::pasta() + QStringLiteral("/shell312-gerenciador.ini"); }

QList<QColor> lista(std::initializer_list<const char *> hex) {
    QList<QColor> l;
    for (const char *h : hex) l << QColor(QString::fromLatin1(h));
    return l;
}

// ordem: área de trabalho, fundo do aplicativo, borda ativa, borda inativa, título ativo, texto do título
// ativo, título inativo, texto do título inativo, barra de menus, texto do menu, fundo da janela, texto da
// janela, realce, texto realçado, face do botão, texto do botão, texto desativado
const QList<Esquema> &padrao() {
    static const QList<Esquema> l = {
        {T("Padrão"),
         lista({"#008080", "#ffffff", "#c0c0c0", "#c0c0c0", "#000080", "#ffffff", "#ffffff", "#000000", "#ffffff",
                "#000000", "#ffffff", "#000000", "#000080", "#ffffff", "#c0c0c0", "#000000", "#808080"})},
        {T("Azul claro"),
         lista({"#a0a0a4", "#fffbf0", "#a6caf0", "#fffbf0", "#a6caf0", "#000000", "#ffffff", "#000000", "#ffffff",
                "#000000", "#ffffff", "#000000", "#a6caf0", "#000000", "#c0c0c0", "#000000", "#c0c0c0"})},
        {T("Deserto"),
         lista({"#804000", "#fffbf0", "#c08040", "#c0c0c0", "#008080", "#ffffff", "#c0c0c0", "#000000", "#fffbf0",
                "#000000", "#ffffff", "#000000", "#008080", "#ffffff", "#c0c0c0", "#000000", "#808080"})},
        {T("Oceano"),
         lista({"#004080", "#c0dcf0", "#0080c0", "#c0c0c0", "#004080", "#ffffff", "#c0c0c0", "#004080", "#ffffff",
                "#000000", "#ffffff", "#000000", "#0080c0", "#ffffff", "#c0c0c0", "#000000", "#808080"})},
        {T("Vinho"),
         lista({"#400000", "#fffbf0", "#c0c0c0", "#c0c0c0", "#800000", "#ffffff", "#ffffff", "#800000", "#ffffff",
                "#000000", "#ffffff", "#000000", "#800000", "#ffffff", "#c0c0c0", "#000000", "#808080"})},
        {T("Tons de cinza"),
         lista({"#808080", "#ffffff", "#c0c0c0", "#c0c0c0", "#000000", "#ffffff", "#c0c0c0", "#000000", "#ffffff",
                "#000000", "#ffffff", "#000000", "#000000", "#ffffff", "#c0c0c0", "#000000", "#808080"})},
    };
    return l;
}

QString paraTexto(const QList<QColor> &c) {
    QStringList s;
    for (const QColor &x : c) s << x.name();
    return s.join(QLatin1Char(','));
}

QList<QColor> deTexto(const QString &t) {
    QList<QColor> l;
    for (const QString &h : t.split(QLatin1Char(','), Qt::SkipEmptyParts)) l << QColor(h.trimmed());
    if (l.size() != NumElementos) return {};
    for (const QColor &c : l)
        if (!c.isValid()) return {};
    return l;
}

QList<QColor> coresAtuais() {
    QList<QColor> l;
    for (int i = 0; i < NumElementos; ++i) l << cor(Elemento(i));
    return l;
}

void salvarEsquemasProprios(const QList<Esquema> &todos) {
    QSettings s(arquivoIni(), QSettings::IniFormat);
    s.remove(QStringLiteral("EsquemasDeCores"));
    s.beginGroup(QStringLiteral("EsquemasDeCores"));
    int n = 0;
    for (const Esquema &e : todos) {
        if (!e.proprio) continue;
        s.setValue(QStringLiteral("%1/nome").arg(++n), e.nome);
        s.setValue(QStringLiteral("%1/cores").arg(n), paraTexto(e.cores));
    }
    s.endGroup();
}

// As 48 cores básicas da caixa de cores do Shell 3.12
const char *const BASICAS[48] = {
    "#ff8080", "#ffff80", "#80ff80", "#00ff80", "#80ffff", "#0080ff", "#ff80c0", "#ff80ff",
    "#ff0000", "#ffff00", "#80ff00", "#00ff40", "#00ffff", "#0080c0", "#8080c0", "#ff00ff",
    "#804040", "#ff8040", "#00ff00", "#008080", "#004080", "#8080ff", "#800040", "#ff0080",
    "#800000", "#ff8000", "#008000", "#008040", "#0000ff", "#0000a0", "#800080", "#8000ff",
    "#400000", "#804000", "#004000", "#004040", "#000080", "#000040", "#400040", "#400080",
    "#000000", "#808000", "#808040", "#808080", "#408080", "#c0c0c0", "#a6caf0", "#ffffff"};

// ============================================================ amostra de cor (paleta)

class Amostra : public QWidget {
public:
    QColor cor;
    bool marcada = false;
    std::function<void(Amostra *)> aoClicar;
    explicit Amostra(const QColor &c, QWidget *pai) : QWidget(pai), cor(c) {
        setFixedSize(22, 18);
        setFocusPolicy(Qt::StrongFocus);
    }

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        QRect r = rect().adjusted(2, 2, -3, -3);
        p.fillRect(r, cor);
        p.setPen(Qt::black);
        p.drawRect(r);
        if (marcada || hasFocus()) {
            p.setPen(QPen(Qt::black, 1, marcada ? Qt::SolidLine : Qt::DotLine));
            p.drawRect(rect().adjusted(0, 0, -1, -1));
        }
    }
    void mousePressEvent(QMouseEvent *) override {
        setFocus();
        if (aoClicar) aoClicar(this);
    }
    void keyPressEvent(QKeyEvent *e) override {
        if (e->key() == Qt::Key_Space || e->key() == Qt::Key_Return) {
            if (aoClicar) aoClicar(this);
            return;
        }
        QWidget::keyPressEvent(e);
    }
};

// ============================================================ prévia (clicável, no estilo clássico)

class Previa : public QWidget {
public:
    QList<QColor> c;
    std::function<void(int)> aoEscolher;
    explicit Previa(QWidget *pai) : QWidget(pai) {
        setMinimumSize(380, 170);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    }

protected:
    QList<QPair<QRect, int>> m_areas; // a última que contém o ponto ganha

    void area(const QRect &r, int e) { m_areas << qMakePair(r, e); }

    QColor k(int e) const { return c.value(e); }

    // moldura clássica com título; devolve a área de dentro
    QRect janela(QPainter &p, const QRect &r, bool ativa, const QString &titulo) {
        const int B = 4, T = 18;
        p.fillRect(r, k(ativa ? BordaAtiva : BordaInativa));
        p.setPen(Qt::black);
        p.drawRect(r.adjusted(0, 0, -1, -1));
        p.drawRect(r.adjusted(B - 1, B - 1, -B, -B));
        area(r, ativa ? BordaAtiva : BordaInativa);
        const QRect t(r.left() + B, r.top() + B, r.width() - 2 * B, T);
        p.fillRect(t, k(ativa ? TituloAtivo : TituloInativo));
        p.fillRect(QRect(t.left(), t.bottom() + 1, t.width(), 1), Qt::black);
        p.setFont(fonteSistema());
        p.setPen(k(ativa ? TextoTituloAtivo : TextoTituloInativo));
        const QRect rt = p.fontMetrics().boundingRect(t, Qt::AlignCenter, titulo);
        p.drawText(t, Qt::AlignCenter, titulo);
        area(t, ativa ? TituloAtivo : TituloInativo);
        area(rt, ativa ? TextoTituloAtivo : TextoTituloInativo);
        return QRect(t.left(), t.bottom() + 2, t.width(), r.bottom() - B - t.bottom() - 1);
    }

    void paintEvent(QPaintEvent *) override {
        m_areas.clear();
        QPainter p(this);
        const QRect R = rect();
        p.fillRect(R, k(AreaTrabalho));
        p.setPen(Qt::black);
        p.drawRect(R.adjusted(0, 0, -1, -1));
        area(R, AreaTrabalho);

        // janela inativa por trás, com o fundo do aplicativo
        const QRect ri(16, 10, R.width() - 32, R.height() - 26);
        QRect di = janela(p, ri, false, T("Inativa"));
        p.fillRect(di, k(FundoAplicativo));
        area(di, FundoAplicativo);

        // janela ativa
        const QRect ra(ri.left() + 14, ri.top() + 30, ri.width() - 28, R.height() - ri.top() - 30 - 8);
        QRect da = janela(p, ra, true, T("Ativa"));
        // barra de menus
        p.setFont(fonteSistema());
        const int hm = p.fontMetrics().height() + 4;
        const QRect menu(da.left(), da.top(), da.width(), hm);
        p.fillRect(menu, k(BarraMenus));
        p.fillRect(QRect(menu.left(), menu.bottom() + 1, menu.width(), 1), Qt::black);
        area(menu, BarraMenus);
        p.setPen(k(TextoMenu));
        const QString m1 = T("Arquivo"), m2 = T("Editar");
        const int w1 = p.fontMetrics().horizontalAdvance(m1), w2 = p.fontMetrics().horizontalAdvance(m2);
        p.drawText(QRect(menu.left() + 6, menu.top(), w1, hm), Qt::AlignVCenter, m1);
        p.drawText(QRect(menu.left() + 18 + w1, menu.top(), w2, hm), Qt::AlignVCenter, m2);
        area(QRect(menu.left() + 6, menu.top(), w1 + w2 + 12, hm), TextoMenu);
        // fundo da janela
        const QRect corpo(da.left(), menu.bottom() + 2, da.width(), da.bottom() - menu.bottom() - 1);
        p.fillRect(corpo, k(FundoJanela));
        area(corpo, FundoJanela);
        // menu aberto: "Desativado" e "Realçado"
        const QString t1 = T("Desativado"), t2 = T("Realçado");
        const int wm = qMax(p.fontMetrics().horizontalAdvance(t1), p.fontMetrics().horizontalAdvance(t2)) + 16;
        const QRect caixa(corpo.left(), corpo.top(), wm, 2 * hm + 2);
        p.fillRect(caixa, k(BarraMenus));
        p.setPen(Qt::black);
        p.drawRect(caixa.adjusted(0, -1, -1, -1));
        area(caixa, BarraMenus);
        const QRect l1(caixa.left() + 1, caixa.top() + 1, caixa.width() - 2, hm);
        const QRect l2(caixa.left() + 1, l1.bottom() + 1, caixa.width() - 2, hm);
        p.setPen(k(TextoDesativado));
        p.drawText(l1.adjusted(6, 0, 0, 0), Qt::AlignVCenter, t1);
        area(l1, TextoDesativado);
        p.fillRect(l2, k(Realce));
        area(l2, Realce);
        p.setPen(k(TextoRealcado));
        p.drawText(l2.adjusted(6, 0, 0, 0), Qt::AlignVCenter, t2);
        area(l2.adjusted(4, 2, -4, -2), TextoRealcado);
        // barra de rolagem à direita
        const int sw = 16;
        const QRect rol(corpo.right() - sw + 1, corpo.top(), sw, corpo.height());
        p.fillRect(rol, k(FaceBotao).lighter(108));
        p.setPen(Qt::black);
        p.drawLine(rol.topLeft(), rol.bottomLeft());
        for (bool cima : {true, false}) {
            QRect b(rol.left() + 1, cima ? rol.top() : rol.bottom() - sw + 1, sw - 1, sw);
            botaoTitulo(p, b, false);
            seta(p, b.center(), cima, 3);
        }
        // caixa de mensagem com "Texto da janela" e botão OK
        const int xm = caixa.right() + 12, ym = corpo.top() + 6;
        const QRect msg(xm, ym, rol.left() - xm - 10, corpo.bottom() - ym - 5);
        p.fillRect(msg, k(FundoJanela));
        p.setPen(Qt::black);
        p.drawRect(msg.adjusted(0, 0, -1, -1));
        area(msg, FundoJanela);
        p.setPen(k(TextoJanela));
        const int ht = p.fontMetrics().height();
        const QRect rtx(msg.left(), msg.top() + 3, msg.width(), ht * 2);
        p.drawText(rtx, Qt::AlignHCenter | Qt::AlignTop | Qt::TextWordWrap, T("Texto da\njanela"));
        area(rtx.adjusted(6, 0, -6, 0), TextoJanela);
        const QRect ok(msg.center().x() - 26, rtx.bottom() + 4, 52, qMin(24, msg.bottom() - rtx.bottom() - 7));
        if (ok.height() > 12) {
            botao(p, ok, false, false);
            p.setPen(k(TextoBotao));
            p.drawText(ok, Qt::AlignCenter, QStringLiteral("OK"));
            area(ok, FaceBotao);
            area(p.fontMetrics().boundingRect(ok, Qt::AlignCenter, QStringLiteral("OK")), TextoBotao);
        }
    }

    void mousePressEvent(QMouseEvent *e) override {
        const QPoint pt = e->position().toPoint();
        int achado = -1;
        for (const auto &a : std::as_const(m_areas))
            if (a.first.contains(pt)) achado = a.second;
        if (achado >= 0 && aoEscolher) aoEscolher(achado);
    }
};

// ============================================================ a janela

class JanelaCores : public Dialogo312 {
public:
    QList<QColor> cores;
    QString nomeEsquema;

    explicit JanelaCores(QWidget *pai) : Dialogo312(pai, T("Cores")) {
        cores = coresAtuais();
        m_esquemas = esquemas();
        QSettings s(arquivoIni(), QSettings::IniFormat);
        nomeEsquema = s.value(QStringLiteral("Cores/Esquema"), T("Padrão")).toString();
        QList<QColor> pers = deTextoLivre(s.value(QStringLiteral("Cores/Personalizadas")).toString());

        auto *h = new QHBoxLayout(this);
        h->setSizeConstraint(QLayout::SetFixedSize);
        auto *esq = new QVBoxLayout;
        h->addLayout(esq);

        // esquemas
        auto *gEsq = new QGroupBox(T("&Esquemas de cores"), this);
        auto *ve = new QVBoxLayout(gEsq);
        m_combo = new QComboBox(gEsq);
        ve->addWidget(m_combo);
        auto *hb = new QHBoxLayout;
        m_salvar = new QPushButton(T("&Salvar esquema"), gEsq);
        m_remover = new QPushButton(T("&Remover esquema"), gEsq);
        hb->addWidget(m_salvar);
        hb->addWidget(m_remover);
        ve->addLayout(hb);
        esq->addWidget(gEsq);

        // prévia
        m_previa = new Previa(this);
        m_previa->c = cores;
        m_previa->aoEscolher = [this](int e) {
            m_elemento->setCurrentIndex(e);
        };
        esq->addWidget(m_previa);

        m_bPaleta = new QPushButton(T("&Paleta de cores >>"), this);
        esq->addWidget(m_bPaleta);

        auto *hok = new QHBoxLayout;
        auto *ok = new QPushButton(QStringLiteral("OK"), this);
        ok->setDefault(true);
        auto *cancelar = new QPushButton(T("Cancelar"), this);
        auto *ajuda = new QPushButton(T("Aj&uda"), this);
        hok->addWidget(ok);
        hok->addStretch();
        hok->addWidget(cancelar);
        hok->addStretch();
        hok->addWidget(ajuda);
        esq->addLayout(hok);
        connect(ok, &QPushButton::clicked, this, &QDialog::accept);
        connect(cancelar, &QPushButton::clicked, this, &QDialog::reject);
        connect(ajuda, &QPushButton::clicked, this, [this] {
            Dialogos::mensagem(this, T("Ajuda de Cores"),
                               T("Escolha um esquema na lista, ou crie o seu:\n\n"
                                              "1. Clique em Paleta de cores >>.\n"
                                              "2. Escolha o elemento da tela na lista (ou clique nele na prévia).\n"
                                              "3. Clique numa cor básica ou personalizada.\n\n"
                                              "Salvar esquema guarda as cores com um nome. As bordas de todas as "
                                              "janelas mudam junto (quando as bordas clássicas estão ligadas)."));
        });

        // paleta (escondida até clicar em "Paleta de cores >>")
        m_paleta = new QWidget(this);
        auto *vp = new QVBoxLayout(m_paleta);
        vp->setContentsMargins(8, 0, 0, 0);
        m_elemento = new QComboBox(m_paleta);
        for (int i = 0; i < NumElementos; ++i) m_elemento->addItem(nomeElemento(i));
        auto *lEl = new QLabel(T("E&lemento da tela:"), m_paleta);
        lEl->setBuddy(m_elemento);
        vp->addWidget(lEl);
        vp->addWidget(m_elemento);
        vp->addSpacing(6);
        auto *lBas = new QLabel(T("Cores &básicas:"), m_paleta);
        vp->addWidget(lBas);
        auto *gb = new QGridLayout;
        gb->setSpacing(1);
        for (int i = 0; i < 48; ++i) {
            auto *a = new Amostra(QColor(QString::fromLatin1(BASICAS[i])), m_paleta);
            a->aoClicar = [this](Amostra *x) { escolherCor(x); };
            m_amostras << a;
            if (i == 0) lBas->setBuddy(a);
            gb->addWidget(a, i / 8, i % 8);
        }
        vp->addLayout(gb);
        vp->addSpacing(6);
        auto *lPers = new QLabel(T("Cores pe&rsonalizadas:"), m_paleta);
        vp->addWidget(lPers);
        auto *gp = new QGridLayout;
        gp->setSpacing(1);
        for (int i = 0; i < 16; ++i) {
            QColor c = pers.value(i, i == 0 ? QColor(0xa6, 0xca, 0xf0) : i == 1 ? QColor(0xff, 0xfb, 0xf0) : QColor(Qt::white));
            auto *a = new Amostra(c, m_paleta);
            a->aoClicar = [this](Amostra *x) { escolherCor(x); };
            m_amostras << a;
            m_pers << a;
            if (i == 0) lPers->setBuddy(a);
            gp->addWidget(a, i / 8, i % 8);
        }
        vp->addLayout(gp);
        vp->addStretch();
        auto *bDef = new QPushButton(T("&Definir cores personalizadas..."), m_paleta);
        vp->addWidget(bDef);
        connect(bDef, &QPushButton::clicked, this, [this] { definirPersonalizada(); });
        h->addWidget(m_paleta);
        m_paleta->hide();
        connect(m_bPaleta, &QPushButton::clicked, this, [this] {
            m_paleta->show();
            m_bPaleta->setEnabled(false);
        });
        connect(m_elemento, &QComboBox::currentIndexChanged, this, [this] { marcarAmostra(); });

        // esquemas
        recarregarCombo();
        connect(m_combo, &QComboBox::activated, this, [this](int i) {
            const Esquema &e = m_esquemas[i];
            cores = e.cores;
            nomeEsquema = e.nome;
            atualizar();
        });
        connect(m_salvar, &QPushButton::clicked, this, [this] { salvarEsquema(); });
        connect(m_remover, &QPushButton::clicked, this, [this] { removerEsquema(); });
        atualizar();
    }

    QList<QColor> personalizadas() const {
        QList<QColor> l;
        for (Amostra *a : m_pers) l << a->cor;
        return l;
    }

private:
    QList<Esquema> m_esquemas;
    QComboBox *m_combo, *m_elemento;
    QPushButton *m_salvar, *m_remover, *m_bPaleta;
    Previa *m_previa;
    QWidget *m_paleta;
    QList<Amostra *> m_amostras, m_pers;

    static QList<QColor> deTextoLivre(const QString &t) {
        QList<QColor> l;
        for (const QString &h : t.split(QLatin1Char(','), Qt::SkipEmptyParts)) l << QColor(h.trimmed());
        return l;
    }

    int indiceEsquema(const QString &nome) const {
        for (int i = 0; i < m_esquemas.size(); ++i)
            if (m_esquemas[i].nome == nome) return i;
        return -1;
    }

    void recarregarCombo() {
        m_combo->clear();
        for (const Esquema &e : std::as_const(m_esquemas)) m_combo->addItem(e.nome);
    }

    void atualizar() {
        const int i = indiceEsquema(nomeEsquema);
        if (i >= 0) m_combo->setCurrentIndex(i);
        const bool igual = i >= 0 && m_esquemas[i].cores == cores;
        if (i < 0 || !igual) {
            // cores mudadas: a lista mostra o nome em branco, no estilo clássico
            m_combo->setCurrentIndex(-1);
            m_combo->setEditText(QString());
        }
        m_salvar->setEnabled(!igual);
        m_remover->setEnabled(igual && m_esquemas[i].proprio);
        m_previa->c = cores;
        m_previa->update();
        marcarAmostra();
    }

    void marcarAmostra() {
        const QColor atual = cores.value(m_elemento->currentIndex());
        bool uma = false;
        for (Amostra *a : std::as_const(m_amostras)) {
            a->marcada = !uma && a->cor == atual;
            uma = uma || a->marcada;
            a->update();
        }
    }

    void escolherCor(Amostra *a) {
        cores[m_elemento->currentIndex()] = a->cor;
        if (indiceEsquema(nomeEsquema) >= 0 && m_esquemas[indiceEsquema(nomeEsquema)].cores != cores) nomeEsquema.clear();
        atualizar();
    }

    void definirPersonalizada() {
        const QColor c = QColorDialog::getColor(cores.value(m_elemento->currentIndex()), this,
                                                T("Definir cores personalizadas"));
        if (!c.isValid()) return;
        // vai para a primeira casa branca das personalizadas (ou a última, se estiverem todas ocupadas)
        Amostra *alvo = m_pers.last();
        for (Amostra *a : std::as_const(m_pers))
            if (a->cor == QColor(Qt::white)) {
                alvo = a;
                break;
            }
        alvo->cor = c;
        escolherCor(alvo);
    }

    void salvarEsquema() {
        Dialogo312 d(this, T("Salvar esquema"));
        auto *hp = new QHBoxLayout(&d);
        auto *v = new QVBoxLayout;
        hp->addLayout(v);
        auto *e = new QLineEdit(&d);
        e->setMinimumWidth(240);
        auto *l = new QLabel(T("&Salvar esquema como:"), &d);
        l->setBuddy(e);
        v->addWidget(l);
        v->addWidget(e);
        v->addStretch();
        auto *hb = new QVBoxLayout; // botões à direita, no estilo clássico
        auto *ok = new QPushButton(QStringLiteral("OK"), &d);
        ok->setDefault(true);
        auto *c = new QPushButton(T("Cancelar"), &d);
        hb->addWidget(ok);
        hb->addWidget(c);
        hb->addStretch();
        hp->addLayout(hb);
        connect(ok, &QPushButton::clicked, &d, &QDialog::accept);
        connect(c, &QPushButton::clicked, &d, &QDialog::reject);
        while (d.exec() == QDialog::Accepted) {
            const QString nome = e->text().trimmed();
            if (nome.isEmpty()) continue;
            const int i = indiceEsquema(nome);
            if (i >= 0 && !m_esquemas[i].proprio) {
                Dialogos::mensagem(&d, T("Salvar esquema"),
                                   T("“%1” é um esquema do programa. Escolha outro nome.").arg(nome));
                continue;
            }
            if (i >= 0)
                m_esquemas[i].cores = cores;
            else
                m_esquemas << Esquema{nome, cores, true};
            salvarEsquemasProprios(m_esquemas);
            nomeEsquema = nome;
            recarregarCombo();
            atualizar();
            return;
        }
    }

    void removerEsquema() {
        const int i = indiceEsquema(nomeEsquema);
        if (i < 0 || !m_esquemas[i].proprio) return;
        if (!Dialogos::mensagem(this, T("Cores"),
                                T("Remover o esquema “%1”?").arg(nomeEsquema), true))
            return;
        m_esquemas.removeAt(i);
        salvarEsquemasProprios(m_esquemas);
        recarregarCombo();
        atualizar();
    }
};

} // namespace

QList<Esquema> esquemasPadrao() { return padrao(); }

QList<Esquema> esquemas() {
    QList<Esquema> l = padrao();
    QSettings s(arquivoIni(), QSettings::IniFormat);
    s.beginGroup(QStringLiteral("EsquemasDeCores"));
    QStringList chaves = s.childGroups();
    std::sort(chaves.begin(), chaves.end(), [](const QString &a, const QString &b) { return a.toInt() < b.toInt(); });
    for (const QString &k : chaves) {
        const QString nome = s.value(k + QStringLiteral("/nome")).toString();
        const QList<QColor> c = deTexto(s.value(k + QStringLiteral("/cores")).toString());
        if (!nome.isEmpty() && !c.isEmpty()) l << Esquema{nome, c, true};
    }
    return l;
}

void carregar() {
    QSettings s(arquivoIni(), QSettings::IniFormat);
    const QList<QColor> c = deTexto(s.value(QStringLiteral("Cores/Atuais")).toString());
    if (!c.isEmpty()) definirCores(c, false); // a área de trabalho continua vindo de AreaDeTrabalho/Cor
}

bool dialogo(QWidget *pai) {
    JanelaCores d(pai);
    if (d.exec() != QDialog::Accepted) return false;
    const QList<QColor> antes = coresAtuais();
    {
        QSettings s(arquivoIni(), QSettings::IniFormat);
        s.setValue(QStringLiteral("Cores/Personalizadas"), paraTexto(d.personalizadas()));
        s.setValue(QStringLiteral("Cores/Esquema"), d.nomeEsquema);
    }
    if (d.cores == antes) return false;
    Config &c = Config::instancia();
    c.corFundo = d.cores.value(AreaTrabalho);
    c.salvar();
    {
        QSettings s(arquivoIni(), QSettings::IniFormat);
        s.setValue(QStringLiteral("Cores/Atuais"), paraTexto(d.cores));
    }
    definirCores(d.cores);
    Sessao::atualizarCores();
    return true;
}

} // namespace Cores
