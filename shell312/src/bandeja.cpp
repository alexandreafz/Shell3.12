// bandeja.cpp
#include "bandeja.h"
#include "traducao.h"

#include "areas.h"
#include "dispositivos.h"

#include "config.h"
#include "dialogos.h"
#include "estilo.h"
#include "grupo.h"
#include "janela312.h"
#include "kwin.h"
#include "sni.h"

#include <KService>
#include <QApplication>
#include <QCalendarWidget>
#include <QCheckBox>
#include <QCloseEvent>
#include <QDate>
#include <QDBusInterface>
#include <QDBusReply>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QMouseEvent>
#include <QPainter>
#include <QProcess>
#include <QPushButton>
#include <QScrollBar>
#include <QSlider>
#include <QTime>
#include <QToolButton>
#include <QVBoxLayout>
#include <QtMath>
#include <fcntl.h>
#include <linux/rfkill.h>
#include <unistd.h>
#include <QActionGroup>
#include <QSignalBlocker>
#include <functional>

using namespace Estilo;

namespace {

QLocale br() { return Traducao::local(); }

ResumoEstado g_vazio;

// ============================================================ ícone "quadradinho" (opção B)

/** Janelinha branca com barra azul (ícone genérico de programa).
 *  estado 0: sem novidade (linhas de texto); 1: envelope amarelo; 2: envelope claro (pisca). */
QPixmap quadradinho(int s, int estado) {
    QPixmap px(s, s);
    px.fill(Qt::transparent);
    QPainter p(&px);
    p.setRenderHint(QPainter::Antialiasing, false);
    const qreal u = s / 32.0;
    auto R = [u](qreal x, qreal y, qreal w, qreal h) { return QRectF(x * u, y * u, w * u, h * u); };
    const qreal lw = qMax<qreal>(1, u);
    p.fillRect(R(3, 4, 28, 26), cinzaEscuro); // sombra
    p.setPen(QPen(preto, lw));
    p.setBrush(branco);
    p.drawRect(R(2, 3, 27, 25));
    p.setBrush(azul);
    p.drawRect(R(2, 3, 27, 5));
    p.setBrush(cinza);
    p.drawRect(R(2, 3, 5, 5));
    if (estado == 0) {
        p.setPen(QPen(cinza, 2 * u));
        for (int k = 0; k < 3; ++k) p.drawLine(QPointF(7 * u, (13 + k * 5) * u), QPointF((25 - k * 4) * u, (13 + k * 5) * u));
    } else {
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setPen(QPen(preto, lw));
        p.setBrush(estado == 1 ? QColor(255, 220, 0) : QColor(255, 255, 160));
        const QRectF env = R(8, 13, 16, 11);
        p.drawRect(env);
        p.drawLine(env.topLeft(), QPointF(env.center().x(), env.top() + env.height() * 0.55));
        p.drawLine(env.topRight(), QPointF(env.center().x(), env.top() + env.height() * 0.55));
    }
    return px;
}

QIcon iconeQuadradinho(int estado) {
    QIcon ic;
    for (int s : {16, 22, 32, 48, 64}) ic.addPixmap(quadradinho(s, estado));
    return ic;
}

/** Bolinha vermelha (programa da bandeja pedindo atenção). */
QIcon comBolinha(const QIcon &base) {
    QPixmap px = base.pixmap(64, 64);
    QPainter p(&px);
    p.setRenderHint(QPainter::Antialiasing);
    p.setBrush(QColor(205, 0, 0));
    p.setPen(QPen(branco, 4));
    p.drawEllipse(QRectF(40, 2, 22, 22));
    return QIcon(px);
}

// ============================================================ relógio de ponteiros

/** Relógio de ponteiros (o da Bandeja e o da mini bandeja). */
void desenharRelogio(QPainter &p, const QRectF &area) {
    p.save();
    p.setRenderHint(QPainter::Antialiasing);
    const QPointF c = area.center();
    const qreal r = qMin(area.width(), area.height()) / 2.0 - 3;
    const qreal f = r / 45.0; // espessuras proporcionais ao tamanho
    p.setPen(QPen(preto, qMax<qreal>(1, 1.2 * f)));
    p.setBrush(branco);
    p.drawEllipse(c, r, r);
    for (int k = 0; k < 12; ++k) {
        const qreal a = qDegreesToRadians(k * 30.0);
        const bool grande = k % 3 == 0;
        p.setPen(QPen(grande ? azul : cinzaEscuro, qMax<qreal>(1, (grande ? 2.5 : 1.2) * f)));
        p.drawLine(c + QPointF(qSin(a), -qCos(a)) * r * 0.80, c + QPointF(qSin(a), -qCos(a)) * r * 0.94);
    }
    const QTime t = QTime::currentTime();
    const qreal am = qDegreesToRadians(t.minute() * 6.0 + t.second() * 0.1);
    const qreal ah = qDegreesToRadians((t.hour() % 12) * 30.0 + t.minute() * 0.5);
    const qreal as = qDegreesToRadians(t.second() * 6.0);
    p.setPen(QPen(preto, qMax<qreal>(1.5, 3.5 * f), Qt::SolidLine, Qt::RoundCap));
    p.drawLine(c, c + QPointF(qSin(ah), -qCos(ah)) * r * 0.5);
    p.setPen(QPen(preto, qMax<qreal>(1.2, 2.2 * f), Qt::SolidLine, Qt::RoundCap));
    p.drawLine(c, c + QPointF(qSin(am), -qCos(am)) * r * 0.75);
    p.setPen(QPen(QColor(205, 0, 0), 1));
    p.drawLine(c, c + QPointF(qSin(as), -qCos(as)) * r * 0.82);
    p.setBrush(QColor(205, 0, 0));
    p.setPen(Qt::NoPen);
    p.drawEllipse(c, qMax<qreal>(1.5, 2.5 * f), qMax<qreal>(1.5, 2.5 * f));
    p.restore();
}

class Relogio : public QWidget {
public:
    explicit Relogio(QWidget *pai) : QWidget(pai) { setFixedSize(96, 96); }

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        desenharRelogio(p, QRectF(rect()).translated(0.5, 0.5));
    }
};

// ============================================================ notificação (cartão) e cabeçalho de grupo

class Cartao : public QWidget {
public:
    std::function<void()> aoClicar, aoDuploClique;
    Cartao(const Notificacao &n, bool naoLida, QWidget *pai) : QWidget(pai) {
        setAttribute(Qt::WA_StyledBackground);
        auto *g = new QGridLayout(this);
        g->setContentsMargins(8, 6, 10, 8);
        g->setHorizontalSpacing(6);
        g->setVerticalSpacing(2);
        m_ponto = new QLabel(this);
        m_ponto->setFixedSize(8, 8);
        m_ponto->setVisible(naoLida);
        g->addWidget(m_ponto, 0, 0, Qt::AlignVCenter);
        m_titulo = new QLabel(n.titulo.isEmpty() ? n.programa : n.titulo, this);
        QFont fb = fonteIcone();
        fb.setBold(true);
        m_titulo->setFont(fb);
        g->addWidget(m_titulo, 0, 1);
        const QString hora = n.hora.date() == QDate::currentDate() ? br().toString(n.hora.time(), QStringLiteral("HH:mm"))
                                                                  : br().toString(n.hora, T("dd/MM HH:mm"));
        m_hora = new QLabel(hora, this);
        m_hora->setFont(fonteIcone());
        g->addWidget(m_hora, 0, 2, Qt::AlignRight);
        m_corpo = new QLabel(n.textoCorpo(), this);
        m_corpo->setFont(fonteIcone());
        m_corpo->setWordWrap(true);
        m_corpo->setStyleSheet(QStringLiteral("font-weight: normal;"));
        m_corpo->setVisible(!m_corpo->text().isEmpty());
        g->addWidget(m_corpo, 1, 1, 1, 2);
        g->setColumnStretch(1, 1);
        m_botoes = new QHBoxLayout;
        m_botoes->setSpacing(6);
        g->addLayout(m_botoes, 2, 1, 1, 2);
        setSelecionado(false);
    }
    QHBoxLayout *botoes() const { return m_botoes; }
    void setNaoLida(bool b) { m_ponto->setVisible(b); }
    void setSelecionado(bool s) {
        setStyleSheet(s ? QStringLiteral("Cartao, QLabel { background: #000080; color: white; }")
                        : QStringLiteral("Cartao { background: white; border-bottom: 1px solid #c0c0c0; } "
                                         "QLabel { background: transparent; color: black; }"));
        m_hora->setStyleSheet(s ? QStringLiteral("color: #c0c0c0; font-weight: normal;")
                                : QStringLiteral("color: #808080; font-weight: normal;"));
        m_ponto->setStyleSheet(s ? QStringLiteral("background: white;") : QStringLiteral("background: #0078ff;"));
    }

protected:
    void mousePressEvent(QMouseEvent *) override {
        if (aoClicar) aoClicar();
    }
    void mouseDoubleClickEvent(QMouseEvent *) override {
        if (aoDuploClique) aoDuploClique();
    }

private:
    QLabel *m_ponto, *m_titulo, *m_hora, *m_corpo;
    QHBoxLayout *m_botoes;
};

class Cabecalho : public QWidget {
public:
    std::function<void()> aoRecolher, aoLimpar;
    Cabecalho(const QIcon &ic, const QString &nome, int n, bool recolhido, QWidget *pai) : QWidget(pai) {
        setAttribute(Qt::WA_StyledBackground);
        setStyleSheet(QStringLiteral("Cabecalho { background: #e0e0e0; border-bottom: 1px solid #808080; }"));
        auto *h = new QHBoxLayout(this);
        h->setContentsMargins(8, 3, 6, 3);
        auto *i = new QLabel(this);
        i->setPixmap(ic.pixmap(18, 18));
        h->addWidget(i);
        auto *t = new QLabel(QStringLiteral("%1  (%2)").arg(nome).arg(n), this);
        QFont fb = fonteIcone();
        fb.setBold(true);
        t->setFont(fb);
        h->addWidget(t, 1);
        auto *limpar = new QToolButton(this);
        limpar->setText(T("Limpar ×"));
        limpar->setAutoRaise(true);
        limpar->setFont(fonteIcone());
        limpar->setStyleSheet(QStringLiteral("QToolButton { color: #606060; border: none; background: transparent; }"
                                             "QToolButton:hover { color: #000080; text-decoration: underline; }"));
        connect(limpar, &QToolButton::clicked, this, [this] {
            if (aoLimpar) aoLimpar();
        });
        h->addWidget(limpar);
        auto *seta = new QToolButton(this);
        seta->setArrowType(recolhido ? Qt::RightArrow : Qt::DownArrow);
        seta->setAutoRaise(true);
        seta->setStyleSheet(QStringLiteral("QToolButton { border: none; background: transparent; }"));
        connect(seta, &QToolButton::clicked, this, [this] {
            if (aoRecolher) aoRecolher();
        });
        h->addWidget(seta);
    }

protected:
    void mousePressEvent(QMouseEvent *) override {
        if (aoRecolher) aoRecolher();
    }
};

QIcon iconeSistema(const QString &nome) { return QIcon::fromTheme(nome); }

} // namespace

// ============================================================ painel de cima: relógio, volume, Wi-Fi, bateria

class PainelEstado : public QWidget {
    friend class Bandeja; // mostrarCalendario (clique no relógio da mini bandeja)
public:
    explicit PainelEstado(QWidget *pai) : QWidget(pai) {
        setAttribute(Qt::WA_StyledBackground);
        setObjectName(QStringLiteral("painelEstado"));
        setStyleSheet(QStringLiteral("#painelEstado { background: white; border: 1px solid black; }"
                                     "QLabel { background: transparent; }"));
        auto *h = new QHBoxLayout(this);
        h->setContentsMargins(10, 8, 12, 8);
        h->setSpacing(14);
        m_relogio = new Relogio(this);
        h->addWidget(m_relogio, 0, Qt::AlignVCenter);

        auto *v = new QVBoxLayout;
        v->setSpacing(2);
        m_hora = new QLabel(this);
        QFont fh = fonteSistema();
        fh.setPointSizeF(fh.pointSizeF() * 2.4);
        m_hora->setFont(fh);
        m_hora->setStyleSheet(QStringLiteral("color: #000080;"));
        v->addWidget(m_hora);
        m_data = new QLabel(this);
        m_data->setFont(fonteIcone());
        m_data->setStyleSheet(QStringLiteral("font-weight: normal;"));
        v->addWidget(m_data);
        auto *cal = new QLabel(T("<a href=\"#\" style=\"color:#000080; font-weight:bold;\">Calendário »</a>"), this);
        cal->setFont(fonteIcone());
        connect(cal, &QLabel::linkActivated, this, [this] { mostrarCalendario(); });
        v->addWidget(cal);
        v->addStretch();
        h->addLayout(v, 1);

        auto *g = new QGridLayout;
        g->setHorizontalSpacing(6);
        g->setVerticalSpacing(8);
        m_iconeVolume = new QToolButton(this);
        m_iconeVolume->setAutoRaise(true);
        m_iconeVolume->setToolTip(T("Clique para tirar/pôr o som"));
        m_iconeVolume->setStyleSheet(QStringLiteral("QToolButton { border: none; background: transparent; }"));
        connect(m_iconeVolume, &QToolButton::clicked, this, [this] {
            QProcess::startDetached(QStringLiteral("wpctl"), {QStringLiteral("set-mute"), QStringLiteral("@DEFAULT_AUDIO_SINK@"),
                                                              QStringLiteral("toggle")});
            QTimer::singleShot(200, this, [this] { lerVolume(); });
        });
        g->addWidget(m_iconeVolume, 0, 0);
        m_rotVolume = new QLabel(this);
        m_rotVolume->setFont(fonteIcone());
        m_rotVolume->setStyleSheet(QStringLiteral("font-weight: normal;"));
        g->addWidget(m_rotVolume, 0, 1);
        m_volume = new QSlider(Qt::Horizontal, this);
        m_volume->setRange(0, 100);
        m_volume->setFixedWidth(130);
        m_volume->setStyleSheet(QStringLiteral(
            "QSlider::groove:horizontal { height: 6px; background: white; border: 1px solid black; }"
            "QSlider::sub-page:horizontal { background: #000080; border: 1px solid black; }"
            "QSlider::handle:horizontal { width: 9px; margin: -7px 0; background: #c0c0c0;"
            " border: 1px solid black; border-top-color: white; border-left-color: white; }"));
        connect(m_volume, &QSlider::valueChanged, this, [this](int v) {
            m_rotVolume->setText(T("Volume %1%").arg(v));
            if (m_lendo) return;
            QProcess::startDetached(QStringLiteral("wpctl"), {QStringLiteral("set-volume"), QStringLiteral("@DEFAULT_AUDIO_SINK@"),
                                                              QStringLiteral("%1%").arg(v)});
        });
        g->addWidget(m_volume, 0, 2);
        m_iconeMic = new QToolButton(this);
        m_iconeMic->setAutoRaise(true);
        m_iconeMic->setToolTip(T("Clique para desligar/ligar o microfone"));
        m_iconeMic->setStyleSheet(QStringLiteral("QToolButton { border: none; background: transparent; }"));
        connect(m_iconeMic, &QToolButton::clicked, this, [this] {
            QProcess::startDetached(QStringLiteral("wpctl"), {QStringLiteral("set-mute"), QStringLiteral("@DEFAULT_AUDIO_SOURCE@"),
                                                              QStringLiteral("toggle")});
            QTimer::singleShot(200, this, [this] { lerMicrofone(); });
        });
        g->addWidget(m_iconeMic, 1, 0);
        m_rotMic = new QLabel(this);
        m_rotMic->setFont(fonteIcone());
        m_rotMic->setStyleSheet(QStringLiteral("font-weight: normal;"));
        g->addWidget(m_rotMic, 1, 1);
        m_mic = new QSlider(Qt::Horizontal, this);
        m_mic->setRange(0, 100);
        m_mic->setFixedWidth(130);
        m_mic->setStyleSheet(m_volume->styleSheet());
        connect(m_mic, &QSlider::valueChanged, this, [this](int v) {
            m_rotMic->setText(T("Microfone %1%").arg(v));
            if (m_lendo) return;
            QProcess::startDetached(QStringLiteral("wpctl"), {QStringLiteral("set-volume"), QStringLiteral("@DEFAULT_AUDIO_SOURCE@"),
                                                              QStringLiteral("%1%").arg(v)});
        });
        g->addWidget(m_mic, 1, 2);
        m_iconeRede = new QLabel(this);
        m_iconeRede->setCursor(Qt::PointingHandCursor);
        m_iconeRede->installEventFilter(this);
        g->addWidget(m_iconeRede, 2, 0);
        m_rede = new QLabel(this);
        m_rede->setFont(fonteIcone());
        // clique na rede: abre "Conexões" das Configurações do Sistema do KDE
        m_rede->setCursor(Qt::PointingHandCursor);
        m_rede->setToolTip(T("Clique para abrir as configurações de rede do KDE"));
        m_rede->installEventFilter(this);
        m_rede->setStyleSheet(QStringLiteral("font-weight: normal;"));
        g->addWidget(m_rede, 2, 1);
        m_botaoRede = new QPushButton(T("Desligar"), this);
        m_botaoRede->setFocusPolicy(Qt::NoFocus);
        m_botaoRede->setStyleSheet(QStringLiteral("QPushButton { min-width: 60px; min-height: 16px; padding: 0px 6px; }"));
        connect(m_botaoRede, &QPushButton::clicked, this, [this] {
            ligarRede(!resumo.redeLigada);
            QTimer::singleShot(1500, this, [this] { lerRede(); });
        });
        g->addWidget(m_botaoRede, 2, 2, Qt::AlignLeft);
        m_iconeBateria = new QLabel(this);
        g->addWidget(m_iconeBateria, 3, 0);
        m_bateria = new QLabel(this);
        m_bateria->setFont(fonteIcone());
        m_bateria->setStyleSheet(QStringLiteral("font-weight: normal;"));
        g->addWidget(m_bateria, 3, 1, 1, 2);
        // áreas de trabalho: um botão por área (a atual fica afundada); Meta+1..4 também trocam
        auto *iconeAreas = new QLabel(this);
        iconeAreas->setPixmap(QIcon::fromTheme(QStringLiteral("virtual-desktops"),
                                               QIcon::fromTheme(QStringLiteral("preferences-desktop-virtual")))
                                  .pixmap(22, 22));
        iconeAreas->setToolTip(T("Áreas de trabalho (Meta+1 a Meta+4)"));
        g->addWidget(iconeAreas, 4, 0);
        m_linhaAreas = new QHBoxLayout;
        m_linhaAreas->setSpacing(3);
        g->addLayout(m_linhaAreas, 4, 1, 1, 2);
        // Bluetooth: estado, ligar/desligar e "Dispositivos..." (a tela do KDE para parear e conectar)
        m_iconeBt = new QLabel(this);
        g->addWidget(m_iconeBt, 5, 0);
        m_bt = new QLabel(QStringLiteral("Bluetooth"), this);
        m_bt->setFont(fonteIcone());
        m_bt->setStyleSheet(QStringLiteral("font-weight: normal;"));
        g->addWidget(m_bt, 5, 1);
        m_botaoBt = new QPushButton(T("Ligar"), this);
        m_botaoBt->setFocusPolicy(Qt::NoFocus);
        m_botaoBt->setStyleSheet(QStringLiteral("QPushButton { min-width: 60px; min-height: 16px; padding: 0px 6px; }"));
        connect(m_botaoBt, &QPushButton::clicked, this, [this] { ligarBluetooth(!m_btLigado); });
        g->addWidget(m_botaoBt, 5, 2, Qt::AlignLeft);
        // embaixo: Parear... e Dispositivos...
        auto *linhaBt = new QHBoxLayout;
        linhaBt->setSpacing(6);
        auto *parear = new QPushButton(T("Parear..."), this);
        parear->setFocusPolicy(Qt::NoFocus);
        parear->setToolTip(T("Assistente do Plasma para conectar um aparelho novo (bluedevil-wizard)"));
        parear->setStyleSheet(QStringLiteral("QPushButton { min-width: %1px; min-height: 16px; padding: 0px 6px; }")
                                  .arg(QFontMetrics(fonteSistema()).horizontalAdvance(parear->text()) + 4));
        connect(parear, &QPushButton::clicked, this, [this] {
            if (!m_btLigado) ligarBluetooth(true);
            QProcess::startDetached(QStringLiteral("bluedevil-wizard"), {});
        });
        linhaBt->addWidget(parear);
        auto *disp = new QPushButton(T("Dispositivos..."), this);
        disp->setFocusPolicy(Qt::NoFocus);
        disp->setToolTip(T("Abre o Bluetooth das Configurações do Sistema do KDE (kcmshell6 kcm_bluetooth)"));
        disp->setStyleSheet(QStringLiteral("QPushButton { min-width: %1px; min-height: 16px; padding: 0px 6px; }")
                                .arg(QFontMetrics(fonteSistema()).horizontalAdvance(disp->text()) + 4));
        connect(disp, &QPushButton::clicked, this, [] {
            QProcess::startDetached(QStringLiteral("kcmshell6"), {QStringLiteral("kcm_bluetooth")});
        });
        linhaBt->addWidget(disp);
        linhaBt->addStretch();
        g->addLayout(linhaBt, 6, 1, 1, 2);
        // "Não desligar a tela": o mesmo que "Bloquear manualmente a suspensão e o bloqueio de tela"
        // do applet de bateria do Plasma (inibição no PowerDevil; acaba ao desmarcar ou ao sair)
        m_iconeTela = new QLabel(this);
        m_iconeTela->setPixmap(iconeSistema(QStringLiteral("system-suspend-uninhibited")).pixmap(18, 18));
        g->addWidget(m_iconeTela, 7, 0);
        m_naoDesligar = new QCheckBox(T("Não desligar a tela nem suspender"), this);
        m_naoDesligar->setFont(fonteIcone());
        m_naoDesligar->setStyleSheet(QStringLiteral("font-weight: normal;"));
        m_naoDesligar->setFocusPolicy(Qt::NoFocus);
        m_naoDesligar->setToolTip(T("Impede que a tela apague, bloqueie ou que o computador suspenda\n"
                                                 "(como no applet de bateria do Plasma). Vale até desmarcar ou sair do Shell 3.12."));
        connect(m_naoDesligar, &QCheckBox::toggled, this, [this](bool b) { inibir(b); });
        g->addWidget(m_naoDesligar, 7, 1, 1, 2);
        auto *obs = new Areas::Observador(this);
        connect(obs, &Areas::Observador::mudou, this, [this] { lerAreas(); });
        h->addLayout(g);

        auto *seg = new QTimer(this);
        connect(seg, &QTimer::timeout, this, [this] { tic(); });
        seg->start(1000);
        auto *lento = new QTimer(this);
        connect(lento, &QTimer::timeout, this, [this] { lerEstado(); });
        lento->start(15000);
        tic();
        lerEstado();
        lerAreas();
    }

    void lerAreas() {
        const QList<Areas::Area> l = Areas::lista();
        const QString atual = Areas::atual();
        while (QLayoutItem *it = m_linhaAreas->takeAt(0)) {
            delete it->widget();
            delete it;
        }
        for (int i = 0; i < l.size(); ++i) {
            auto *b = new QPushButton(QString::number(i + 1), this);
            b->setCheckable(true);
            b->setChecked(l[i].id == atual);
            b->setFocusPolicy(Qt::NoFocus);
            b->setToolTip(i < 4 ? QStringLiteral("%1 (Meta+%2)").arg(l[i].nome).arg(i + 1) : l[i].nome);
            // tamanho pela folha de estilo (a global põe min-width e padding nos botões)
            b->setStyleSheet(QStringLiteral("QPushButton { min-width: 20px; max-width: 20px; min-height: 18px;"
                                            " max-height: 18px; padding: 0px; }"));
            connect(b, &QPushButton::clicked, this, [this, i] {
                Areas::irPara(i);
                QTimer::singleShot(150, this, [this] { lerAreas(); });
            });
            m_linhaAreas->addWidget(b);
        }
        auto *nome = new QLabel(this);
        nome->setFont(fonteIcone());
        nome->setStyleSheet(QStringLiteral("font-weight: normal;"));
        for (const Areas::Area &a : l)
            if (a.id == atual) nome->setText(a.nome);
        m_linhaAreas->addWidget(nome);
        m_linhaAreas->addStretch();
    }

    void lerEstado() {
        lerBluetooth();
        lerVolume();
        lerMicrofone();
        lerRede();
        lerBateria();
    }

protected:
    bool eventFilter(QObject *o, QEvent *e) override {
        if ((o == m_rede || o == m_iconeRede) && e->type() == QEvent::MouseButtonRelease) {
            QProcess::startDetached(QStringLiteral("systemsettings"), {QStringLiteral("kcm_networkmanagement")});
            return true;
        }
        return QWidget::eventFilter(o, e);
    }

private:
    void tic() {
        const QDateTime agora = QDateTime::currentDateTime();
        const QString hora = br().toString(agora.time(), QStringLiteral("HH:mm"));
        m_hora->setText(hora);
        if (hora != resumo.hora) {
            resumo.hora = hora;
            mudou();
        }
        QString d = br().toString(agora.date(), T("dddd, d 'de' MMMM 'de' yyyy"));
        m_data->setText(d);
        if (isVisible()) m_relogio->update();
    }

    void lerVolume() {
        auto *p = new QProcess(this);
        connect(p, &QProcess::finished, this, [this, p] {
            const QString s = QString::fromUtf8(p->readAllStandardOutput()); // "Volume: 0.40 [MUTED]"
            p->deleteLater();
            const QStringList partes = s.simplified().split(QLatin1Char(' '));
            if (partes.size() < 2) {
                m_rotVolume->setText(T("Volume —"));
                return;
            }
            const int v = qRound(partes.value(1).toDouble() * 100);
            const bool mudo = s.contains(QLatin1String("MUTED"));
            m_lendo = true;
            if (!m_volume->isSliderDown()) m_volume->setValue(qBound(0, v, 100));
            m_lendo = false;
            m_rotVolume->setText(mudo ? T("Sem som") : T("Volume %1%").arg(v));
            const QString nome = mudo ? QStringLiteral("audio-volume-muted")
                                 : v > 66 ? QStringLiteral("audio-volume-high")
                                 : v > 33 ? QStringLiteral("audio-volume-medium")
                                          : QStringLiteral("audio-volume-low");
            m_iconeVolume->setIcon(iconeSistema(nome));
            resumo.iconeSom = iconeSistema(nome);
            resumo.som = mudo ? QStringLiteral("mudo") : QStringLiteral("%1%").arg(v);
            mudou();
        });
        p->start(QStringLiteral("wpctl"), {QStringLiteral("get-volume"), QStringLiteral("@DEFAULT_AUDIO_SINK@")});
    }

    /** Estado do Bluetooth pelo bluetoothctl (adaptador ligado? dispositivos conectados). */
    void lerBluetooth() {
        auto *p = new QProcess(this);
        connect(p, &QProcess::finished, this, [this, p] {
            const QString show = QString::fromUtf8(p->readAllStandardOutput());
            p->deleteLater();
            if (!show.contains(QLatin1String("Controller"))) { // sem adaptador (ou bluetoothd parado)
                m_btLigado = false;
                m_bt->setText(T("Bluetooth: sem adaptador"));
                m_botaoBt->setEnabled(false);
                m_iconeBt->setPixmap(iconeSistema(QStringLiteral("network-bluetooth-inactive")).pixmap(18, 18));
                return;
            }
            m_botaoBt->setEnabled(true);
            m_btLigado = show.contains(QLatin1String("Powered: yes")) && !show.contains(QLatin1String("PowerState: off-blocked"));
            if (!m_btLigado) {
                m_bt->setText(T("Bluetooth desligado"));
                m_botaoBt->setText(T("Ligar"));
                m_iconeBt->setPixmap(iconeSistema(QStringLiteral("network-bluetooth-inactive")).pixmap(18, 18));
                return;
            }
            m_botaoBt->setText(T("Desligar"));
            // conectados: "Device AA:BB:... Nome"
            auto *q = new QProcess(this);
            connect(q, &QProcess::finished, this, [this, q] {
                QStringList nomes;
                for (const QString &l : QString::fromUtf8(q->readAllStandardOutput()).split(QLatin1Char('\n')))
                    if (l.startsWith(QLatin1String("Device "))) nomes << l.section(QLatin1Char(' '), 2);
                q->deleteLater();
                m_bt->setText(nomes.isEmpty() ? T("Bluetooth ligado")
                                              : QStringLiteral("Bluetooth: %1").arg(nomes.join(QStringLiteral(", "))));
                m_iconeBt->setPixmap(iconeSistema(nomes.isEmpty() ? QStringLiteral("network-bluetooth")
                                                                  : QStringLiteral("network-bluetooth-activated"))
                                         .pixmap(18, 18));
            });
            q->start(QStringLiteral("bluetoothctl"), {QStringLiteral("devices"), QStringLiteral("Connected")});
        });
        p->start(QStringLiteral("bluetoothctl"), {QStringLiteral("show")});
    }

    /** Bloqueia/desbloqueia o Bluetooth no rfkill (como o applet do Plasma). O usuário da sessão pode
     *  escrever em /dev/rfkill; o comando "rfkill" nem sempre está instalado. */
    static bool bloquearBluetooth(bool bloquear) {
        const int fd = ::open("/dev/rfkill", O_WRONLY | O_CLOEXEC);
        if (fd < 0) return false;
        struct rfkill_event ev {};
        ev.type = RFKILL_TYPE_BLUETOOTH;
        ev.op = RFKILL_OP_CHANGE_ALL;
        ev.soft = bloquear ? 1 : 0;
        const bool ok = ::write(fd, &ev, sizeof(ev)) == ssize_t(sizeof(ev));
        ::close(fd);
        return ok;
    }

    void ligarBluetooth(bool ligar) {
        if (!ligar) { // desligar: power off e bloqueia no rfkill, como o Plasma
            QProcess::execute(QStringLiteral("bluetoothctl"), {QStringLiteral("power"), QStringLiteral("off")});
            bloquearBluetooth(true);
            QTimer::singleShot(600, this, [this] { lerBluetooth(); });
            return;
        }
        // ligar: desbloqueia no rfkill e espera o adaptador voltar antes do power on
        bloquearBluetooth(false);
        m_bt->setText(T("Ligando o Bluetooth..."));
        QTimer::singleShot(1200, this, [this] { ligarBluetoothDepois(true, 3); });
    }

    void ligarBluetoothDepois(bool ligar, int tentativas) {
        auto *p = new QProcess(this);
        connect(p, &QProcess::finished, this, [this, p, ligar, tentativas] {
            const QString saida = QString::fromUtf8(p->readAllStandardOutput() + p->readAllStandardError());
            p->deleteLater();
            if (ligar && !saida.contains(QLatin1String("succeeded"))) {
                if (tentativas > 1) { // o adaptador demora um pouco a aparecer depois do desbloqueio
                    QTimer::singleShot(800, this, [this, ligar, tentativas] { ligarBluetoothDepois(ligar, tentativas - 1); });
                    return;
                }
                m_bt->setText(T("Não foi possível ligar o Bluetooth"));
            }
            QTimer::singleShot(800, this, [this] { lerBluetooth(); });
        });
        p->start(QStringLiteral("bluetoothctl"), {QStringLiteral("power"), ligar ? QStringLiteral("on") : QStringLiteral("off")});
    }

    void lerRede() {
        auto *p = new QProcess(this);
        connect(p, &QProcess::finished, this, [this, p] {
            const QStringList linhas = QString::fromUtf8(p->readAllStandardOutput()).split(QLatin1Char('\n'));
            p->deleteLater();
            QString texto = T("Sem rede"), icone = QStringLiteral("network-disconnect");
            for (const QString &l : linhas) {
                const QStringList c = l.split(QLatin1Char(':'));
                if (c.size() < 3 || c[1] != QLatin1String("connected")) continue;
                if (c[0] == QLatin1String("wifi")) {
                    texto = QStringLiteral("Wi-Fi: %1").arg(c[2]);
                    icone = QStringLiteral("network-wireless");
                    break;
                }
                if (c[0] == QLatin1String("ethernet")) {
                    texto = T("Cabo: %1").arg(c[2]);
                    icone = QStringLiteral("network-wired");
                }
            }
            // rede desligada (nmcli networking off): mostra isso e o botão vira "Ligar"
            QProcess q;
            q.start(QStringLiteral("nmcli"), {QStringLiteral("networking")});
            q.waitForFinished(1500);
            const bool ligada = !QString::fromUtf8(q.readAllStandardOutput()).trimmed().startsWith(QLatin1String("disabled"));
            if (!ligada) {
                texto = T("Rede desligada");
                icone = QStringLiteral("network-offline");
            }
            if (m_botaoRede) {
                m_botaoRede->setText(ligada ? T("Desligar") : T("Ligar"));
                m_botaoRede->setToolTip(ligada ? T("Desligar a rede (nmcli networking off)")
                                               : T("Ligar a rede (nmcli networking on)"));
            }
            m_rede->setText(texto);
            m_iconeRede->setPixmap(iconeSistema(icone).pixmap(18, 18));
            resumo.rede = texto;
            resumo.redeLigada = ligada;
            resumo.iconeRede = iconeSistema(icone);
            mudou();
        });
        p->start(QStringLiteral("nmcli"), {QStringLiteral("-t"), QStringLiteral("-f"), QStringLiteral("TYPE,STATE,CONNECTION"),
                                           QStringLiteral("dev")});
    }

    void lerBateria() {
        const QStringList bats = QDir(QStringLiteral("/sys/class/power_supply")).entryList({QStringLiteral("BAT*")});
        if (bats.isEmpty()) {
            m_bateria->setText(T("Na tomada"));
            m_iconeBateria->setPixmap(iconeSistema(QStringLiteral("battery-ac-adapter")).pixmap(18, 18));
            resumo.iconeBateria = iconeSistema(QStringLiteral("battery-ac-adapter"));
            resumo.bateria.clear();
            resumo.bateriaLonga = T("Na tomada");
            mudou();
            return;
        }
        const QString base = QStringLiteral("/sys/class/power_supply/") + bats.first() + QLatin1Char('/');
        auto ler = [&](const char *f) {
            QFile a(base + QLatin1String(f));
            return a.open(QIODevice::ReadOnly) ? QString::fromLatin1(a.readAll()).trimmed() : QString();
        };
        const int cap = ler("capacity").toInt();
        const QString st = ler("status");
        const double agora = ler("energy_now").toDouble(), cheio = ler("energy_full").toDouble(), pot = ler("power_now").toDouble();
        QString extra;
        if (pot > 0 && st == QLatin1String("Discharging")) {
            const int min = int(agora / pot * 60);
            extra = QStringLiteral(" (%1h%2)").arg(min / 60).arg(min % 60, 2, 10, QLatin1Char('0'));
        } else if (pot > 0 && st == QLatin1String("Charging") && cheio > agora) {
            const int min = int((cheio - agora) / pot * 60);
            extra = T(" (carregando, falta %1h%2)").arg(min / 60).arg(min % 60, 2, 10, QLatin1Char('0'));
        } else if (st == QLatin1String("Not charging") || st == QLatin1String("Full")) {
            extra = T(" (na tomada)");
        }
        m_bateria->setText(T("Bateria: %1%%2").arg(cap).arg(extra));
        const int nivel = qBound(0, (cap + 5) / 10 * 10, 100);
        QString nome = QStringLiteral("battery-%1").arg(nivel, 3, 10, QLatin1Char('0'));
        if (st == QLatin1String("Charging")) nome += QStringLiteral("-charging");
        QIcon ic = iconeSistema(nome);
        if (ic.isNull()) ic = iconeSistema(QStringLiteral("battery"));
        m_iconeBateria->setPixmap(ic.pixmap(18, 18));
        resumo.iconeBateria = ic;
        resumo.bateria = QStringLiteral("%1%").arg(cap);
        resumo.bateriaLonga = m_bateria->text();
        mudou();
    }

    void mostrarCalendario() {
        Dialogo312 d(window(), T("Calendário"));
        auto *v = new QVBoxLayout(&d);
        auto *c = new QCalendarWidget(&d);
        c->setLocale(br());
        c->setGridVisible(true);
        c->setVerticalHeaderFormat(QCalendarWidget::NoVerticalHeader);
        v->addWidget(c);
        auto *ok = new QPushButton(QStringLiteral("OK"), &d);
        ok->setDefault(true);
        connect(ok, &QPushButton::clicked, &d, &QDialog::accept);
        v->addWidget(ok, 0, Qt::AlignRight);
        d.exec();
    }

public:
    ResumoEstado resumo;
    std::function<void()> aoMudar;
    void mudou() { if (aoMudar) aoMudar(); }

    /** Volume e microfone (depois de Fn+F1..F4 ou de outro programa mudar o som). */
    void lerSom() {
        lerVolume();
        lerMicrofone();
    }

    void lerMicrofone() {
        auto *p = new QProcess(this);
        connect(p, &QProcess::finished, this, [this, p] {
            const QString s = QString::fromUtf8(p->readAllStandardOutput()); // "Volume: 0.40 [MUTED]"
            p->deleteLater();
            const QStringList partes = s.simplified().split(QLatin1Char(' '));
            if (partes.size() < 2) { // sem microfone
                m_rotMic->setText(T("Sem microfone"));
                m_iconeMic->setIcon(iconeSistema(QStringLiteral("microphone-sensitivity-muted")));
                m_mic->setEnabled(false);
                resumo.iconeMic = QIcon();
                resumo.mic.clear();
                mudou();
                return;
            }
            m_mic->setEnabled(true);
            const int v = qRound(partes.value(1).toDouble() * 100);
            const bool mudo = s.contains(QLatin1String("MUTED"));
            m_lendo = true;
            if (!m_mic->isSliderDown()) m_mic->setValue(qBound(0, v, 100));
            m_lendo = false;
            m_rotMic->setText(mudo ? T("Microfone desligado") : T("Microfone %1%").arg(v));
            const QString nome = mudo ? QStringLiteral("microphone-sensitivity-muted")
                                 : v > 66 ? QStringLiteral("microphone-sensitivity-high")
                                 : v > 33 ? QStringLiteral("microphone-sensitivity-medium")
                                          : QStringLiteral("microphone-sensitivity-low");
            m_iconeMic->setIcon(iconeSistema(nome));
            resumo.iconeMic = iconeSistema(nome);
            resumo.mic = mudo ? QStringLiteral("off") : QStringLiteral("%1%").arg(v);
            mudou();
        });
        p->start(QStringLiteral("wpctl"), {QStringLiteral("get-volume"), QStringLiteral("@DEFAULT_AUDIO_SOURCE@")});
    }

    /** Liga/desliga a inibição de suspensão e de tela no PowerDevil (InterruptSession | ChangeScreenSettings). */
    void inibir(bool ligar) {
        QDBusInterface pa(QStringLiteral("org.kde.Solid.PowerManagement"), QStringLiteral("/org/kde/Solid/PowerManagement/PolicyAgent"),
                          QStringLiteral("org.kde.Solid.PowerManagement.PolicyAgent"));
        if (ligar && !m_cookie) {
            QDBusReply<uint> r = pa.call(QStringLiteral("AddInhibition"), uint(1 | 4), QStringLiteral("Shell 3.12"),
                                         T("Não desligar a tela (Bandeja do Shell 3.12)"));
            if (r.isValid()) m_cookie = r.value();
            else {
                QSignalBlocker b(m_naoDesligar);
                m_naoDesligar->setChecked(false);
            }
        } else if (!ligar && m_cookie) {
            pa.call(QStringLiteral("ReleaseInhibition"), m_cookie);
            m_cookie = 0;
        }
        m_iconeTela->setPixmap(iconeSistema(m_cookie ? QStringLiteral("system-suspend-inhibited")
                                                     : QStringLiteral("system-suspend-uninhibited"))
                                   .pixmap(18, 18));
    }

private:
    Relogio *m_relogio;
    QPushButton *m_botaoRede = nullptr;
    QPushButton *m_botaoBt = nullptr;
    QLabel *m_bt = nullptr, *m_iconeBt = nullptr;
    bool m_btLigado = false;
    QLabel *m_hora, *m_data, *m_rotVolume, *m_rede, *m_bateria, *m_iconeRede, *m_iconeBateria;
    QHBoxLayout *m_linhaAreas = nullptr;
    QToolButton *m_iconeVolume;
    QSlider *m_volume;
    QToolButton *m_iconeMic = nullptr;
    QLabel *m_rotMic = nullptr;
    QSlider *m_mic = nullptr;
    QLabel *m_iconeTela = nullptr;
    QCheckBox *m_naoDesligar = nullptr;
    uint m_cookie = 0;
    bool m_lendo = false;
};

// ============================================================ Bandeja

Bandeja::Bandeja(QWidget *parent) : QWidget(parent, Qt::Window) {
    setWindowTitle(tituloBase());
    setWindowIcon(iconeQuadradinho(0));
    setAutoFillBackground(true);
    resize(640, 760);

    auto *v = new QVBoxLayout(this);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(0);

    // ---- menus
    auto *mb = new QMenuBar(this);
    QMenu *mn = mb->addMenu(T("&Notificações"));
    mn->addAction(T("&Abrir\tEnter"), this, [this] { abrirNotificacao(idAtual()); });
    mn->addAction(T("&Excluir\tDel"), this, [this] {
        if (uint id = idAtual()) m_servidor->descartar(id);
    });
    mn->addAction(T("&Limpar todas"), this, [this] { m_servidor->limpar(); });
    mn->addSeparator();
    mn->addAction(T("&Minimizar"), this, &QWidget::showMinimized);
    QMenu *mo = mb->addMenu(T("&Opções"));
    QAction *aAviso = mo->addAction(T("&Aviso no canto da tela ao chegar notificação"));
    aAviso->setCheckable(true);
    aAviso->setChecked(Config::instancia().avisoCanto);
    connect(aAviso, &QAction::toggled, this, [](bool b) {
        Config::instancia().avisoCanto = b;
        Config::instancia().salvar();
    });
    QAction *aPiscar = mo->addAction(T("&Piscar o ícone minimizado quando algo chegar"));
    aPiscar->setCheckable(true);
    aPiscar->setChecked(Config::instancia().piscar);
    connect(aPiscar, &QAction::toggled, this, [this](bool b) {
        Config::instancia().piscar = b;
        Config::instancia().salvar();
        emit atencaoMudou();
    });
    mo->addSeparator();
    QMenu *mMini = mo->addMenu(T("&Mini bandeja na área de trabalho"));
    connect(mMini, &QMenu::aboutToShow, this, [this, mMini] {
        mMini->clear();
        preencherMenuMini(mMini);
    });
    QAction *aRede = mo->addAction(T("&Rede ligada"));
    aRede->setCheckable(true);
    connect(mo, &QMenu::aboutToShow, this, [this, aRede] {
        const QSignalBlocker b(aRede);
        aRede->setChecked(resumo().redeLigada);
    });
    connect(aRede, &QAction::toggled, this, [this](bool b) {
        ligarRede(b);
        QTimer::singleShot(1500, this, [this] { m_painel->lerEstado(); });
    });
    QMenu *ma = mb->addMenu(T("Aj&uda"));
    ma->addAction(T("&Sobre a Bandeja..."), this, [this] {
        Dialogos::mensagem(this, T("Sobre a Bandeja"),
                           T("Relógio, volume, rede e bateria; os programas da bandeja do sistema e as "
                                          "notificações. Minimizada, mostra um envelope quando chega algo.\n\n"
                                          "Shell 3.12 — Autor: Alexandre Ferreira\nGitHub: https://github.com/alexandreafz/alexandreafz\n"
                                          "Página do projeto: https://github.com/alexandreafz/Shell3.12"));
    });
    ma->addAction(T("&Ajuda rápida..."), this, [this] { Dialogos::ajuda(this); });
    v->setMenuBar(mb);

    auto *corpo = new QWidget(this);
    auto *c = new QVBoxLayout(corpo);
    c->setContentsMargins(8, 8, 8, 8);
    c->setSpacing(4);

    // ---- 1. relógio e estado
    m_painel = new PainelEstado(corpo);
    m_painel->aoMudar = [this] { emit resumoMudou(); };
    c->addWidget(m_painel);

    // ---- 2. programas da bandeja
    c->addSpacing(6);
    c->addWidget(new QLabel(T("Programas na bandeja"), corpo));
    m_itens = new QListWidget(corpo);
    m_itens->setViewMode(QListView::IconMode);
    m_itens->setMovement(QListView::Static);
    m_itens->setResizeMode(QListView::Adjust);
    m_itens->setGridSize(DelegadoIcone::celula());
    m_itens->setItemDelegate(new DelegadoIcone(m_itens));
    m_itens->setWordWrap(true);
    m_itens->setUniformItemSizes(true);
    m_itens->setSelectionMode(QAbstractItemView::NoSelection);
    m_itens->setFixedHeight(DelegadoIcone::celula().height() + 8);
    m_itens->viewport()->installEventFilter(this);
    c->addWidget(m_itens);

    // ---- 2b. dispositivos (pendrives, HDs externos, celulares, câmeras)
    c->addSpacing(6);
    c->addWidget(new QLabel(T("Dispositivos"), corpo));
    auto *quadroDisp = new QWidget(corpo);
    quadroDisp->setObjectName(QStringLiteral("quadroDisp"));
    quadroDisp->setAttribute(Qt::WA_StyledBackground);
    quadroDisp->setStyleSheet(QStringLiteral("#quadroDisp { background: white; border: 1px solid black; }"
                                             "QLabel { background: transparent; }"));
    auto *vd = new QVBoxLayout(quadroDisp);
    vd->setContentsMargins(8, 6, 8, 6);
    m_disp = new PainelDispositivos(nullptr, quadroDisp); // notificações ligadas mais abaixo
    vd->addWidget(m_disp);
    c->addWidget(quadroDisp);

    // ---- 3. notificações agrupadas por programa
    c->addSpacing(6);
    c->addWidget(new QLabel(T("Notificações"), corpo));
    m_aviso = new QLabel(corpo);
    m_aviso->setWordWrap(true);
    m_aviso->setFont(fonteIcone());
    m_aviso->hide();
    c->addWidget(m_aviso);
    m_notifs = new QListWidget(corpo);
    m_notifs->setSelectionMode(QAbstractItemView::NoSelection);
    m_notifs->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_notifs->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_notifs->setSpacing(0);
    m_notifs->viewport()->installEventFilter(this);
    c->addWidget(m_notifs, 1);

    // ---- 4. rodapé
    auto *rodape = new QHBoxLayout;
    m_naoPerturbe = new QCheckBox(T("&Não perturbe"), corpo);
    m_naoPerturbe->setChecked(Config::instancia().naoPerturbe);
    m_naoPerturbe->setToolTip(T("Guarda as notificações sem aviso no canto e sem piscar"));
    connect(m_naoPerturbe, &QCheckBox::toggled, this, [this](bool b) {
        Config::instancia().naoPerturbe = b;
        Config::instancia().salvar();
        emit atencaoMudou();
    });
    rodape->addWidget(m_naoPerturbe);
    rodape->addSpacing(10);
    m_contagem = new QLabel(corpo);
    m_contagem->setFont(fonteIcone());
    m_contagem->setStyleSheet(QStringLiteral("color: #606060; font-weight: normal;"));
    rodape->addWidget(m_contagem, 1);
    auto *bExcluir = new QPushButton(T("&Excluir"), corpo);
    auto *bLimpar = new QPushButton(T("&Limpar todas"), corpo);
    rodape->addWidget(bExcluir);
    rodape->addWidget(bLimpar);
    c->addLayout(rodape);
    v->addWidget(corpo, 1);

    connect(bExcluir, &QPushButton::clicked, this, [this] {
        if (uint id = idAtual()) m_servidor->descartar(id);
    });
    connect(bLimpar, &QPushButton::clicked, this, [this] { m_servidor->limpar(); });

    // ---- serviços
    m_hosp = new HospedeiroSni(this);
    connect(m_hosp, &HospedeiroSni::itensMudaram, this, &Bandeja::preencherItens);
    connect(m_hosp, &HospedeiroSni::atencaoMudou, this, [this] {
        preencherItens();
        atualizarTitulo();
        emit atencaoMudou();
    });
    m_hosp->iniciar();

    m_servidor = new ServidorNotificacoes(this);
    m_disp->setNotificacoes(m_servidor);
    if (!m_servidor->registrar()) {
        m_aviso->setText(T("As notificações estão sendo mostradas pelo Plasma (o plasmashell está aberto)."));
        m_aviso->show();
    }
    connect(m_servidor, &ServidorNotificacoes::listaMudou, this, &Bandeja::preencherNotificacoes);
    connect(m_servidor, &ServidorNotificacoes::chegou, this, &Bandeja::chegou);
    preencherItens();
    preencherNotificacoes();
}

bool Bandeja::eventFilter(QObject *o, QEvent *e) {
    // programas da bandeja: esquerdo ativa, direito abre o menu, meio = ação secundária
    if (o == m_itens->viewport() && e->type() == QEvent::MouseButtonRelease) {
        auto *me = static_cast<QMouseEvent *>(e);
        QListWidgetItem *it = m_itens->itemAt(me->position().toPoint());
        if (!it) return false;
        const int k = it->data(Qt::UserRole).toInt();
        const QList<ItemSni *> l = m_hosp->itens();
        if (k < 0 || k >= l.size()) return false;
        const QPoint g = me->globalPosition().toPoint();
        if (me->button() == Qt::LeftButton) l[k]->ativar(g);
        else if (me->button() == Qt::RightButton) l[k]->menu(g);
        else if (me->button() == Qt::MiddleButton) l[k]->ativarSecundario(g);
        return true;
    }
    if (o == m_notifs->viewport() && e->type() == QEvent::Resize) QTimer::singleShot(0, this, &Bandeja::ajustarAlturas);
    return QWidget::eventFilter(o, e);
}

void Bandeja::preencherItens() {
    m_itens->clear();
    const QList<ItemSni *> l = m_hosp->itens();
    for (int k = 0; k < l.size(); ++k) {
        ItemSni *s = l[k];
        if (s->passivo() && !s->pedeAtencao()) continue; // itens "passivos" ficam escondidos, como no Plasma
        auto *i = new QListWidgetItem(s->pedeAtencao() ? comBolinha(s->icone()) : s->icone(), s->titulo(), m_itens);
        i->setData(Qt::UserRole, k);
        i->setToolTip(s->dica());
        i->setFlags(Qt::ItemIsEnabled);
        if (qEnvironmentVariableIsSet("SHELL312_DEBUG")) {
            qInfo("shell312: %s", qPrintable(T("item da bandeja \"%1\" atenção=%2 ícone=%3").arg(s->titulo()).arg(s->pedeAtencao()).arg(!s->icone().isNull())));
            if (qEnvironmentVariableIsSet("SHELL312_TESTE_MENU")) QTimer::singleShot(300, s, [s] { s->menu(QPoint(10, 10)); });
        }
    }
}

QIcon Bandeja::iconeNotificacao(const Notificacao &n) const {
    if (!n.imagem.isNull()) return QIcon(QPixmap::fromImage(n.imagem));
    QIcon ic;
    if (!n.icone.isEmpty()) ic = QFileInfo(n.icone).isAbsolute() ? QIcon(n.icone) : QIcon::fromTheme(n.icone);
    if (ic.isNull() && !n.desktop.isEmpty()) {
        if (KService::Ptr s = KService::serviceByDesktopName(n.desktop)) ic = QIcon::fromTheme(s->icon());
    }
    if (ic.isNull()) ic = QIcon::fromTheme(n.urgencia >= 2 ? QStringLiteral("dialog-warning") : QStringLiteral("dialog-information"));
    return ic;
}

void Bandeja::preencherNotificacoes() {
    const int rolagem = m_notifs->verticalScrollBar()->value();
    m_notifs->clear();
    // agrupa por programa, na ordem da notificação mais recente de cada um
    QStringList ordem;
    QHash<QString, QList<Notificacao>> grupos;
    for (const Notificacao &n : m_servidor->lista()) {
        const QString g = n.programa.isEmpty() ? T("Sistema") : n.programa;
        if (!grupos.contains(g)) ordem << g;
        grupos[g] << n;
    }
    bool selecionadaExiste = false;
    for (const QString &g : std::as_const(ordem)) {
        const QList<Notificacao> &l = grupos[g];
        const bool recolhido = m_recolhidos.contains(g);
        auto *cab = new Cabecalho(iconeNotificacao(l.first()), g, l.size(), recolhido, m_notifs);
        cab->aoRecolher = [this, g] {
            if (m_recolhidos.contains(g)) m_recolhidos.remove(g);
            else m_recolhidos.insert(g);
            QTimer::singleShot(0, this, &Bandeja::preencherNotificacoes);
        };
        QList<uint> ids;
        for (const Notificacao &n : l) ids << n.id;
        cab->aoLimpar = [this, ids] {
            for (uint id : ids) m_servidor->descartar(id);
        };
        auto *it = new QListWidgetItem(m_notifs);
        it->setFlags(Qt::ItemIsEnabled);
        m_notifs->setItemWidget(it, cab);
        if (recolhido) continue;
        for (const Notificacao &n : l) {
            auto *cartao = new Cartao(n, m_naoLidas.contains(n.id), m_notifs);
            const uint id = n.id;
            if (id == m_selecionada) {
                cartao->setSelecionado(true);
                selecionadaExiste = true;
            }
            for (int k = 0; k + 1 < n.acoes.size(); k += 2) {
                if (n.acoes[k] == QLatin1String("default")) continue;
                auto *b = new QPushButton(n.acoes[k + 1], cartao);
                const QString chave = n.acoes[k];
                connect(b, &QPushButton::clicked, this, [this, id, chave] { m_servidor->invocar(id, chave); });
                cartao->botoes()->addWidget(b);
            }
            if (n.acoes.contains(QStringLiteral("default")) && n.rotulosAcoes().isEmpty()) {
                auto *b = new QPushButton(T("Abrir"), cartao);
                connect(b, &QPushButton::clicked, this, [this, id] { abrirNotificacao(id); });
                cartao->botoes()->addWidget(b);
            }
            cartao->botoes()->addStretch();
            cartao->aoClicar = [this, id] { selecionar(id); };
            cartao->aoDuploClique = [this, id] { abrirNotificacao(id); };
            auto *ic = new QListWidgetItem(m_notifs);
            ic->setFlags(Qt::ItemIsEnabled);
            ic->setData(Qt::UserRole, id);
            m_notifs->setItemWidget(ic, cartao);
        }
    }
    if (!selecionadaExiste) m_selecionada = 0;
    // não lidas que sumiram da lista deixam de contar
    QSet<uint> existentes;
    for (const Notificacao &n : m_servidor->lista()) existentes << n.id;
    m_naoLidas.intersect(existentes);
    ajustarAlturas();
    m_notifs->verticalScrollBar()->setValue(rolagem);
    atualizarTitulo();
    atualizarRodape();
}

void Bandeja::ajustarAlturas() {
    const int w = m_notifs->viewport()->width();
    for (int r = 0; r < m_notifs->count(); ++r) {
        QListWidgetItem *it = m_notifs->item(r);
        QWidget *wid = m_notifs->itemWidget(it);
        if (!wid) continue;
        const int h = wid->hasHeightForWidth() ? wid->heightForWidth(w) : wid->sizeHint().height();
        it->setSizeHint(QSize(w, qMax(h, wid->minimumSizeHint().height())));
    }
}

void Bandeja::selecionar(uint id) {
    m_selecionada = id;
    for (int r = 0; r < m_notifs->count(); ++r) {
        QListWidgetItem *it = m_notifs->item(r);
        if (auto *c = dynamic_cast<Cartao *>(m_notifs->itemWidget(it))) c->setSelecionado(it->data(Qt::UserRole).toUInt() == id);
    }
}

void Bandeja::abrirNotificacao(uint id) {
    if (!id) return;
    for (const Notificacao &n : m_servidor->lista()) {
        if (n.id != id) continue;
        if (n.acoes.contains(QStringLiteral("default"))) {
            m_servidor->invocar(id, QStringLiteral("default"));
            return;
        }
        // sem ação padrão: traz a janela do programa, se estiver aberta
        for (const JanelaKWin &j : KWin::instancia().janelas()) {
            if (!n.desktop.isEmpty() && (j.desktop == n.desktop || j.classe.compare(n.desktop, Qt::CaseInsensitive) == 0)) {
                KWin::instancia().ativar(j.id);
                return;
            }
        }
        return;
    }
}

void Bandeja::chegou(const Notificacao &n) {
    if (qEnvironmentVariableIsSet("SHELL312_DEBUG"))
        qInfo("shell312: %s", qPrintable(T("notificação \"%1\" de %2 (ações: %3)").arg(n.titulo, n.programa, n.acoes.join(QLatin1Char(',')))));
    const bool olhando = isVisible() && !isMinimized() && isActiveWindow();
    if (!olhando) {
        m_naoLidas.insert(n.id);
        preencherNotificacoes(); // pontinho azul
        emit atencaoMudou();
    }
    if (Config::instancia().avisoCanto && !Config::instancia().naoPerturbe && !olhando) {
        if (m_toast) m_toast->close();
        auto *a = new Aviso(n, iconeNotificacao(n));
        connect(a, &Aviso::clicado, this, [this](uint id) {
            abrir();
            selecionar(id);
        });
        connect(a, &Aviso::acao, this, [this](uint id, const QString &chave) { m_servidor->invocar(id, chave); });
        m_toast = a;
        a->show();
    }
}

void Bandeja::marcarLidas() {
    if (m_naoLidas.isEmpty()) return;
    m_naoLidas.clear();
    for (int r = 0; r < m_notifs->count(); ++r)
        if (auto *c = dynamic_cast<Cartao *>(m_notifs->itemWidget(m_notifs->item(r)))) c->setNaoLida(false);
    atualizarTitulo();
    atualizarRodape();
    emit atencaoMudou();
}

bool Bandeja::temNovidade() const { return !m_naoLidas.isEmpty() || m_hosp->alguemPedeAtencao(); }

void Bandeja::atualizarTitulo() {
    setWindowTitle(m_naoLidas.isEmpty() ? tituloBase() : QStringLiteral("%1 (%2)").arg(tituloBase()).arg(m_naoLidas.size()));
    setWindowIcon(icone(false));
}

void Bandeja::atualizarRodape() {
    const int total = m_servidor->lista().size();
    m_contagem->setText(total == 0 ? T("Nenhuma notificação")
                                   : T("%1 não lida(s) · %2 no total").arg(m_naoLidas.size()).arg(total));
}

bool Bandeja::pedeAtencao() const { return !Config::instancia().naoPerturbe && temNovidade(); }

QIcon Bandeja::icone(bool aceso) const {
    if (!temNovidade()) return iconeQuadradinho(0);
    return iconeQuadradinho(aceso ? 2 : 1);
}

void Bandeja::abrir() {
    showNormal();
    raise();
    activateWindow();
    // pelo KWin também (no Wayland, um programa não pode se trazer para a frente sozinho)
    for (const JanelaKWin &j : KWin::instancia().janelas())
        if (j.pid == QCoreApplication::applicationPid() && j.titulo.startsWith(tituloBase())) KWin::instancia().ativar(j.id);
}

void Bandeja::iniciarMinimizada() { showMinimized(); }

void Bandeja::changeEvent(QEvent *e) {
    if ((e->type() == QEvent::ActivationChange || e->type() == QEvent::WindowStateChange) && isActiveWindow() &&
        !isMinimized()) {
        // abriu a Bandeja: o que chegou foi visto (os pontinhos azuis somem daqui a pouco)
        QTimer::singleShot(1500, this, [this] {
            if (isActiveWindow() && !isMinimized()) marcarLidas();
        });
        if (m_toast) m_toast->close();
        m_painel->lerEstado();
    }
    QWidget::changeEvent(e);
}

void Bandeja::closeEvent(QCloseEvent *e) {
    // a Bandeja faz parte do sistema: fechar = minimizar (sair é pelo Gerenciador de Programas)
    if (QCoreApplication::closingDown() || property("saindo").toBool()) {
        e->accept();
        return;
    }
    e->ignore();
    showMinimized();
}

void Bandeja::keyPressEvent(QKeyEvent *e) {
    if (e->key() == Qt::Key_Delete) {
        if (uint id = idAtual()) m_servidor->descartar(id);
        return;
    }
    if (e->key() == Qt::Key_Return || e->key() == Qt::Key_Enter) {
        abrirNotificacao(idAtual());
        return;
    }
    QWidget::keyPressEvent(e);
}

// ============================================================ Aviso

Aviso::Aviso(const Notificacao &n, const QIcon &icone)
    : QWidget(nullptr, Qt::Window | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::WindowDoesNotAcceptFocus),
      m_id(n.id), m_programa(n.programa), m_titulo(n.titulo), m_corpo(n.textoCorpo()), m_icone(icone) {
    setWindowTitle(tituloJanela());
    setAttribute(Qt::WA_ShowWithoutActivating);
    setAttribute(Qt::WA_DeleteOnClose);
    const bool temAcoes = !n.rotulosAcoes().isEmpty();
    setFixedSize(360, temAcoes ? 132 : 104);
    if (temAcoes) {
        // botões das ações, embaixo do texto
        int x = 58;
        for (int k = 0; k + 1 < n.acoes.size() && x < width() - 60; k += 2) {
            if (n.acoes[k] == QLatin1String("default")) continue;
            auto *b = new QPushButton(n.acoes[k + 1], this);
            b->adjustSize();
            b->move(x, height() - b->height() - 10);
            x += b->width() + 6;
            const QString chave = n.acoes[k];
            connect(b, &QPushButton::clicked, this, [this, chave] {
                emit acao(m_id, chave);
                close();
            });
        }
    }
    // críticas ficam até clicar; as outras somem sozinhas
    if (n.urgencia < 2) QTimer::singleShot(n.validade > 0 ? qBound(3000, n.validade, 20000) : 8000, this, &QWidget::close);
}

void Aviso::paintEvent(QPaintEvent *) {
    QPainter p(this);
    const QRect r = rect();
    p.fillRect(r, cinza);
    p.setPen(preto);
    p.drawRect(r.adjusted(0, 0, -1, -1));
    relevo(p, r.adjusted(1, 1, -1, -1), false, 1);
    const QRect barra(4, 4, width() - 8, altTitulo);
    p.fillRect(barra, azul);
    m_icone.paint(&p, QRect(barra.left() + 3, barra.top() + 2, altTitulo - 4, altTitulo - 4));
    p.setFont(fonteSistema());
    p.setPen(branco);
    p.drawText(barra.adjusted(altTitulo + 4, 0, -24, 0), Qt::AlignLeft | Qt::AlignVCenter,
               p.fontMetrics().elidedText(m_programa.isEmpty() ? T("Notificação") : m_programa, Qt::ElideRight,
                                          barra.width() - altTitulo - 30));
    p.drawText(QRect(barra.right() - 20, barra.top(), 18, barra.height()), Qt::AlignCenter, QStringLiteral("×"));
    const QRect area(4, barra.bottom() + 2, width() - 8, height() - barra.bottom() - 6);
    p.fillRect(area, branco);
    p.setPen(preto);
    p.drawRect(area.adjusted(0, 0, -1, -1));
    m_icone.paint(&p, QRect(area.left() + 10, area.top() + 10, 32, 32));
    const QRect t(area.left() + 54, area.top() + 6, area.width() - 62, area.height() - 10);
    QFont neg = fonteIcone();
    neg.setBold(true);
    p.setFont(neg);
    p.drawText(QRect(t.left(), t.top(), t.width(), QFontMetrics(neg).lineSpacing()), Qt::AlignLeft,
               QFontMetrics(neg).elidedText(m_titulo, Qt::ElideRight, t.width()));
    p.setFont(fonteIcone());
    p.drawText(QRect(t.left(), t.top() + QFontMetrics(neg).lineSpacing() + 2, t.width(), QFontMetrics(fonteIcone()).lineSpacing() * 2),
               Qt::TextWordWrap, m_corpo);
}

void Aviso::mousePressEvent(QMouseEvent *) {
    emit clicado(m_id);
    close();
}

// ============================================================ rede e mini bandeja

void ligarRede(bool ligar) {
    QProcess::startDetached(QStringLiteral("nmcli"), {QStringLiteral("networking"), ligar ? QStringLiteral("on") : QStringLiteral("off")});
}

void Bandeja::mostrarCalendario() { m_painel->mostrarCalendario(); }
void Bandeja::atualizarSom() { m_painel->lerSom(); }

void Bandeja::ajustarTamanhoMini() {
    // régua com o tamanho em pixels; a mini bandeja muda na hora; OK salva, Cancelar volta ao anterior
    Config &c = Config::instancia();
    const int antes = c.miniTamanho;
    Dialogo312 d(this, T("Tamanho do relógio"));
    auto *h = new QHBoxLayout(&d);
    auto *v = new QVBoxLayout;
    auto *rot = new QLabel(&d);
    auto *regua = new QSlider(Qt::Horizontal, &d);
    regua->setRange(24, 160);
    regua->setValue(antes);
    regua->setMinimumWidth(240);
    auto mostrar = [rot](int x) {
        rot->setText(x == 32 ? T("&Tamanho: %1 px (um ícone)").arg(x) : T("&Tamanho: %1 px").arg(x));
    };
    mostrar(antes);
    rot->setBuddy(regua);
    v->addWidget(rot);
    v->addWidget(regua);
    auto *icone = new QPushButton(T("Do tamanho de um í&cone"), &d);
    v->addWidget(icone, 0, Qt::AlignLeft);
    v->addStretch();
    h->addLayout(v);
    auto *b = new QVBoxLayout;
    auto *ok = new QPushButton(QStringLiteral("OK"), &d);
    ok->setDefault(true);
    auto *cancelar = new QPushButton(T("Cancelar"), &d);
    b->addWidget(ok);
    b->addWidget(cancelar);
    b->addStretch();
    h->addLayout(b);
    connect(regua, &QSlider::valueChanged, this, [this, mostrar](int x) {
        mostrar(x);
        Config::instancia().miniTamanho = x;
        emit miniMudou();
    });
    connect(icone, &QPushButton::clicked, regua, [regua] { regua->setValue(32); });
    connect(ok, &QPushButton::clicked, &d, &QDialog::accept);
    connect(cancelar, &QPushButton::clicked, &d, &QDialog::reject);
    if (d.exec() != QDialog::Accepted) c.miniTamanho = antes;
    c.salvar();
    emit miniMudou();
}

const ResumoEstado &Bandeja::resumo() const { return m_painel ? m_painel->resumo : g_vazio; }

void Bandeja::preencherMenuMini(QMenu *m) {
    Config &c = Config::instancia();
    auto opcao = [this, m](const QString &texto, bool &valor) {
        QAction *a = m->addAction(texto);
        a->setCheckable(true);
        a->setChecked(valor);
        connect(a, &QAction::toggled, this, [this, &valor](bool b) {
            valor = b;
            Config::instancia().salvar();
            emit miniMudou();
        });
    };
    opcao(T("&Mostrar na área de trabalho"), c.miniBandeja);
    m->addSeparator();
    // o que mostrar: os itens escolhidos abaixo, ou só um relógio
    auto *grupo = new QActionGroup(m);
    const QStringList modos = {T("&Itens escolhidos abaixo"), T("Só relógio &digital"),
                               T("Só relógio &analógico"), T("Relógio analógico &e digital")};
    for (int i = 0; i < modos.size(); ++i) {
        QAction *a = m->addAction(modos[i]);
        a->setCheckable(true);
        a->setChecked(c.miniModo == i);
        grupo->addAction(a);
        connect(a, &QAction::triggered, this, [this, i] {
            Config::instancia().miniModo = i;
            Config::instancia().salvar();
            emit miniMudou();
        });
    }
    opcao(T("Da&ta abaixo do relógio analógico"), c.miniTexto);
    m->addSeparator();
    opcao(T("R&elógio"), c.miniRelogio);
    opcao(T("&Som"), c.miniSom);
    opcao(T("&Microfone"), c.miniMic);
    opcao(T("&Rede"), c.miniRede);
    opcao(T("&Bateria"), c.miniBateria);
    m->addSeparator();
    {
        QAction *a = m->addAction(T("Esconder o ícone da Bandeja (abrir pelo relógio)"));
        a->setCheckable(true);
        a->setChecked(c.bandejaNoRelogio);
        connect(a, &QAction::toggled, this, [this](bool b) {
            Config &cf = Config::instancia();
            cf.bandejaNoRelogio = b;
            if (b) cf.miniBandeja = true; // sem o relógio não haveria como abrir a Bandeja pela área de trabalho
            cf.salvar();
            emit miniMudou();
        });
    }
    m->addAction(T("&Tamanho do relógio..."), this, [this] { ajustarTamanhoMini(); });
    m->addAction(T("&Voltar para o canto"), this, [this] {
        Config::instancia().miniPos = QPoint(-1, -1);
        Config::instancia().salvar();
        emit miniMudou();
    });
}

MiniBandeja::MiniBandeja(Bandeja *b, QWidget *pai) : QWidget(pai), m_bandeja(b) {
    setCursor(Qt::ArrowCursor);
    setAttribute(Qt::WA_TranslucentBackground);
    connect(b, &Bandeja::resumoMudou, this, &MiniBandeja::atualizar);
    connect(b, &Bandeja::atencaoMudou, this, qOverload<>(&QWidget::update)); // bolinha de não lidas
    // relógio analógico: ponteiro dos segundos
    auto *seg = new QTimer(this);
    connect(seg, &QTimer::timeout, this, [this] {
        if (isVisible() && Config::instancia().miniModo >= 2) update();
    });
    seg->start(1000);
    atualizar();
}

QList<QPair<QIcon, QString>> MiniBandeja::partes() const {
    QList<QPair<QIcon, QString>> l;
    if (!m_bandeja) return l;
    const Config &c = Config::instancia();
    const ResumoEstado &r = m_bandeja->resumo();
    if (c.miniRelogio) l << qMakePair(QIcon(), r.hora);
    if (c.miniSom) l << qMakePair(r.iconeSom, r.som);
    if (c.miniMic && !r.iconeMic.isNull()) l << qMakePair(r.iconeMic, r.mic); // some se não houver microfone
    if (c.miniRede) l << qMakePair(r.iconeRede, r.redeLigada ? QString() : QStringLiteral("off"));
    if (c.miniBateria) l << qMakePair(r.iconeBateria, r.bateria);
    return l;
}

void MiniBandeja::atualizar() {
    const int modo = Config::instancia().miniModo;
    const qreal escala = Config::instancia().miniTamanho / 32.0; // "Tamanho do relógio..."
    if (modo == 1) { // só relógio digital: hora maior, numa caixinha
        QFont f = fonteSistema();
        f.setPointSizeF(f.pointSizeF() * 1.6 * escala);
        const QFontMetrics fm(f);
        resize(fm.horizontalAdvance(QStringLiteral("00:00")) + 18, fm.height() + 10);
        setToolTip(T("Clique: abre a Bandeja. Botão direito: opções."));
        update();
        return;
    }
    if (modo >= 2) { // analógico: como um ícone da área de trabalho (32 px), com rótulo embaixo
        const int t = Config::instancia().miniTamanho;
        const QSize ic = IconeMinimizado::tamanhoUmaLinha();
        const bool texto = modo == 3 || Config::instancia().miniTexto; // "analógico e digital": sempre a hora
        resize(qMax(texto ? ic.width() : 0, t + 8), texto ? ic.height() - tamIcone + t : t + 6);
        setToolTip(T("Clique: abre a Bandeja. Botão direito: opções."));
        update();
        return;
    }
    const QFontMetrics fm(fonteSistema());
    int w = 8;
    for (const auto &p : partes()) {
        if (!p.first.isNull()) w += 18;
        if (!p.second.isEmpty()) w += fm.horizontalAdvance(p.second) + 2;
        w += 8;
    }
    resize(qMax(w, 24), qMax(fm.height(), 16) + 10);
    if (m_bandeja) {
        const ResumoEstado &r = m_bandeja->resumo();
        const QString mic = r.mic.isEmpty() ? QStringLiteral("nenhum") : r.mic == QLatin1String("off") ? QStringLiteral("desligado") : r.mic;
        setToolTip(T("%1\nSom: %2\nMicrofone: %3\n%4\n%5\n\nClique: abre a Bandeja. Botão direito: opções.")
                       .arg(Traducao::local().toString(QDate::currentDate(), T("dddd, d 'de' MMMM")),
                            r.som, mic, r.rede, r.bateriaLonga));
    }
    update();
}

void MiniBandeja::paintEvent(QPaintEvent *) {
    QPainter p(this);
    // no lugar do ícone da Bandeja: bolinha vermelha com as notificações não lidas (canto de cima)
    struct Bolinha {
        QPainter &p;
        const MiniBandeja *w;
        int n;
        ~Bolinha() {
            if (n <= 0) return;
            p.save();
            p.setRenderHint(QPainter::Antialiasing);
            const QString t = n > 9 ? QStringLiteral("9+") : QString::number(n);
            QFont f = fonteIcone();
            f.setBold(true);
            p.setFont(f);
            const int d = qMax(14, p.fontMetrics().horizontalAdvance(t) + 6);
            const QRect r(w->width() - d - 1, 0, d, 14);
            p.setPen(QPen(Qt::white, 1));
            p.setBrush(QColor(205, 0, 0));
            p.drawRoundedRect(r, 7, 7);
            p.setPen(Qt::white);
            p.drawText(r, Qt::AlignCenter, t);
            p.restore();
        }
    } bolinha{p, this, (m_bandeja && Config::instancia().bandejaNoRelogio && !Config::instancia().naoPerturbe) ? m_bandeja->naoLidas() : 0};
    const int modo = Config::instancia().miniModo;
    const QString hora = Traducao::local().toString(QTime::currentTime(), QStringLiteral("HH:mm"));
    auto caixinha = [&p](const QRect &r) { // caixa branca com contorno e sombra, nos rótulos clássicos
        p.fillRect(r.adjusted(1, 1, 1, 1), cinzaEscuro);
        p.fillRect(r, Qt::white);
        p.setPen(Qt::black);
        p.drawRect(r.adjusted(0, 0, -1, -1));
    };
    const int t = Config::instancia().miniTamanho;
    if (modo == 1) {
        caixinha(rect().adjusted(0, 0, -1, -1));
        QFont f = fonteSistema();
        f.setPointSizeF(f.pointSizeF() * 1.6 * t / 32.0);
        p.setFont(f);
        p.setPen(Qt::black);
        p.drawText(rect().adjusted(0, 0, -1, -1), Qt::AlignCenter, hora);
        return;
    }
    if (modo >= 2) {
        // como um ícone: relógio de 32 px em cima e o rótulo embaixo (a hora, ou o dia no modo só analógico)
        desenharRelogio(p, QRectF((width() - t) / 2.0 - 1, 1, t + 2, t + 2));
        if (modo == 2 && !Config::instancia().miniTexto) return; // sem a data embaixo
        const QString rotulo = modo == 3 ? hora
                                         : Traducao::local().toString(QDate::currentDate(), T("ddd d/MM"));
        p.setFont(fonteIcone());
        const QFontMetrics fm = p.fontMetrics();
        const int w = fm.horizontalAdvance(rotulo) + 4;
        const QRect r((width() - w) / 2, 2 + t + 3, w, fm.height() + 1);
        p.fillRect(r, Qt::white); // rótulo com fundo branco, como os dos ícones
        p.setPen(Qt::black);
        p.drawText(r, Qt::AlignCenter, rotulo);
        return;
    }
    // caixinha branca com contorno preto e sombra, nos rótulos clássicos
    p.fillRect(rect().adjusted(1, 1, 0, 0), cinzaEscuro);
    const QRect caixa = rect().adjusted(0, 0, -1, -1);
    p.fillRect(caixa, Qt::white);
    p.setPen(Qt::black);
    p.drawRect(caixa.adjusted(0, 0, -1, -1));
    p.setFont(fonteSistema());
    int x = 6;
    const int h = height() - 1;
    for (const auto &pt : partes()) {
        if (!pt.first.isNull()) {
            pt.first.paint(&p, QRect(x, (h - 16) / 2, 16, 16));
            x += 18;
        }
        if (!pt.second.isEmpty()) {
            const int tw = p.fontMetrics().horizontalAdvance(pt.second);
            p.drawText(QRect(x, 0, tw + 2, h), Qt::AlignVCenter | Qt::AlignLeft, pt.second);
            x += tw + 2;
        }
        x += 8;
    }
}

void MiniBandeja::mousePressEvent(QMouseEvent *e) {
    raise();
    m_arrastando = false;
    m_inicio = e->globalPosition().toPoint();
    m_posInicial = pos();
    if (e->button() == Qt::RightButton && m_bandeja) {
        QMenu m(this);
        m.addAction(T("&Abrir a Bandeja"), m_bandeja.data(), &Bandeja::abrir);
        m.addSeparator();
        m_bandeja->preencherMenuMini(&m);
        m.addSeparator();
        QAction *a = m.addAction(T("Rede &ligada"));
        a->setCheckable(true);
        a->setChecked(m_bandeja->resumo().redeLigada);
        connect(a, &QAction::toggled, this, [](bool b) { ligarRede(b); });
        m.exec(e->globalPosition().toPoint());
    }
}

void MiniBandeja::mouseMoveEvent(QMouseEvent *e) {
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

void MiniBandeja::mouseReleaseEvent(QMouseEvent *e) {
    if (e->button() != Qt::LeftButton) return;
    if (m_arrastando) {
        m_arrastando = false;
        Config::instancia().miniPos = pos();
        Config::instancia().salvar();
        emit movida();
        return;
    }
    if (!m_bandeja) return;
    // clique no relógio: calendário; no resto: a Bandeja
    const int modo = Config::instancia().miniModo;
    bool noRelogio = modo >= 1;
    if (modo == 0 && Config::instancia().miniRelogio) {
        const int fim = 6 + QFontMetrics(fonteSistema()).horizontalAdvance(m_bandeja->resumo().hora) + 6;
        noRelogio = e->position().x() < fim;
    }
    if (Config::instancia().bandejaNoRelogio) m_bandeja->abrir(); // o relógio faz as vezes do ícone da Bandeja
    else if (noRelogio) m_bandeja->mostrarCalendario();
    else m_bandeja->abrir();
}

