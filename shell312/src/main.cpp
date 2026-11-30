// main.cpp - shell312: o Shell 3.12 no lugar do plasmashell (com Bandeja e notificações)
//
//   shell312                 abre o modo Shell 3.12 (tela cheia + Gerenciador de Programas)
//   shell312 --alternar      abre, ou fecha se já estiver aberto (usado pelo atalho global)
//   shell312 --restaurar     devolve as bordas e os painéis do Plasma (se algo ficou para trás)
//   shell312 --atalho TECLAS define o atalho global (ex.: "Meta+Alt+S"; "" remove)
//   shell312 --janela        abre numa janela comum, sem mexer no Plasma (para testar)
//   shell312 --gerenciador   abre só o Gerenciador de Programas, sem mexer no Plasma
//                          (com --tamanho LxA, nesse tamanho; ex.: --tamanho 1024x768)
//   shell312 --captura ARQ   desenha a tela fora da tela e salva em ARQ (PNG), sem mexer no Plasma
//   shell312 --bandeja       abre a Bandeja (programas da bandeja + notificações)
//   shell312 --sessao        usado pela sessão "Plasma (Shell 3.12)" (o shell312 no lugar do plasmashell);
//                          fora dessa sessão não faz nada
#include "areatrabalho.h"
#include "traducao.h"
#include "areas.h"
#include "atalho.h"
#include "bandeja.h"
#include "config.h"
#include "cores.h"
#include "estilo.h"
#include "indicador.h"
#include "janela312.h"
#include "kwin.h"
#include "gerenciador.h"
#include "sessao.h"

#include <KConfig>
#include <KConfigGroup>
#include <QPushButton>
#include <QDialog>
#include <QJsonObject>
#include <QJsonDocument>
#include <QJsonArray>
#include <QProcess>
#include <QLineEdit>
#include <QMenu>
#include <QMenuBar>
#include <QAction>
#include <QApplication>
#include <QFile>
#include <QIcon>
#include <QStandardPaths>
#include <QCommandLineParser>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusInterface>
#include <QDBusObjectPath>
#include <QDBusReply>
#include <QPainter>
#include <QScreen>
#include <QSettings>
#include <QSocketNotifier>
#include <QTimer>
#include <csignal>
#include <functional>
#include <sys/socket.h>
#include <unistd.h>

namespace {

const QString SERVICO = QStringLiteral("org.alexandreafz.Shell312");
const QString CAMINHO = QStringLiteral("/Shell312");

/** O programa inteiro: área de trabalho + Gerenciador de Programas + Lista de Tarefas. */
class Shell : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.alexandreafz.Shell312")
public:
    explicit Shell(bool mexerNoPlasma) : m_plasma(mexerNoPlasma) {
        m_area = new AreaTrabalho;
        m_gerenciador = new GerenciadorProgramas;
        m_tarefas = new ListaTarefas;
        m_bandeja = new Bandeja;
        m_area->setBandeja(m_bandeja);
        connect(m_gerenciador, &GerenciadorProgramas::bandejaPedida, m_bandeja, &Bandeja::abrir);
        connect(m_gerenciador, &GerenciadorProgramas::sairPedido, this, &Shell::sair);
        connect(m_gerenciador, &GerenciadorProgramas::listaTarefasPedida, m_tarefas, &ListaTarefas::abrir);
        connect(m_gerenciador, &GerenciadorProgramas::areaTrabalhoMudou, m_area, &AreaTrabalho::recarregarAparencia);
        connect(m_area, &AreaTrabalho::listaTarefasPedida, m_tarefas, &ListaTarefas::abrir);
        connect(m_area, &AreaTrabalho::sairPedido, this, [this] {
            if (Dialogos_sair()) sair();
        });
        connect(m_area, &AreaTrabalho::desligarPedido, this, [this] {
            if (Dialogos_desligar()) encerrar(true);
        });
        connect(m_area, &AreaTrabalho::areaTrabalhoPedida, this, [this] {
            if (Dialogos_area()) m_area->recarregarAparencia();
        });
        connect(m_gerenciador, &GerenciadorProgramas::limiteMaximizarMudou, this, [this] { aplicarLimite(); });
        connect(m_gerenciador, &GerenciadorProgramas::iconesAbertosMudou, m_area, &AreaTrabalho::atualizarJanelas);
        connect(m_tarefas, &ListaTarefas::organizarIconesPedido, m_area, &AreaTrabalho::organizarIcones);
    }

    /** Janela > Maximizar acima dos ícones (só no modo de tela cheia, onde há ícones no rodapé). */
    void aplicarLimite() {
        if (!m_telaCheia) return;
        // altura da fileira de ícones da área de trabalho + a margem de baixo + 2 de folga
        KWin::instancia().limitarMaximizadas(Config::instancia().maximizarAcimaIcones,
                                             IconeMinimizado::tamanhoUmaLinha().height() + 4 + 2);
    }

    AreaTrabalho *area() const { return m_area; }
    Bandeja *janelaBandeja() const { return m_bandeja; }
    GerenciadorProgramas *gerenciadorProgramas() const { return m_gerenciador; }
    Bandeja *bandejaJanela() const { return m_bandeja; }

    enum Modo { TelaCheia, Janela, SoGerenciador };

    void entrar(Modo modo, QSize tamanho = {}) {
        if (m_plasma) {
            Sessao::entrar();
            ouvirTeclaMeta();
        }
        if (KWin::instancia().disponivel()) KWin::instancia().iniciarRastreio();
        if (modo == SoGerenciador) {
            // só o Gerenciador de Programas, como um programa comum do Plasma
            if (tamanho.isValid()) m_gerenciador->resize(tamanho); // --tamanho
            m_gerenciador->show();
            return;
        }
        // a Bandeja começa minimizada (vira ícone na área de trabalho)
        QTimer::singleShot(400, m_bandeja, [this] { m_bandeja->iniciarMinimizada(); });
        if (modo == TelaCheia) {
            m_telaCheia = true;
            aplicarLimite();
            m_area->showFullScreen();
        } else {
            m_area->resize(1024, 700);
            m_area->show();
        }
        // o Gerenciador aparece por cima da área de trabalho
        QTimer::singleShot(150, m_gerenciador, [this] {
            m_gerenciador->show();
            m_gerenciador->raise();
            m_gerenciador->activateWindow();
        });
    }

    /** A tecla Meta (registrada pelo Sessao::entrar no KGlobalAccel) mostra o Gerenciador. */
    void ouvirTeclaMeta() {
        QDBusInterface a(QStringLiteral("org.kde.kglobalaccel"), QStringLiteral("/kglobalaccel"),
                         QStringLiteral("org.kde.KGlobalAccel"));
        QDBusReply<QDBusObjectPath> comp = a.call(QStringLiteral("getComponent"), QStringLiteral("shell312"));
        if (!comp.isValid()) return;
        QDBusConnection::sessionBus().connect(QStringLiteral("org.kde.kglobalaccel"), comp.value().path(),
                                              QStringLiteral("org.kde.kglobalaccel.Component"),
                                              QStringLiteral("globalShortcutPressed"), this,
                                              SLOT(atalhoGlobal(QString, QString, qlonglong)));
    }

public slots:
    void atalhoGlobal(const QString &, const QString &acao, qlonglong) {
        if (acao == QLatin1String("mostrar-gerenciador")) mostrar();
        else if (acao == QLatin1String("minimizar-todas")) KWin::instancia().alternarMinimizarTodas(); // Meta+D
        else if (acao.startsWith(QLatin1String("area-"))) Areas::irPara(acao.mid(5).toInt() - 1); // Meta+1..4
    }

    Q_SCRIPTABLE void janelas(const QString &json) { KWin::instancia().receber(json); }
    /** O KWin avisa que uma caixa de diálogo nossa foi minimizada: fecha (como Cancelar). */
    Q_SCRIPTABLE void dialogoMinimizado(const QString &titulo) {
        for (QWidget *w : QApplication::topLevelWidgets())
            if (auto *d = qobject_cast<QDialog *>(w); d && d->isVisible() && d->windowTitle() == titulo) {
                d->reject();
                return;
            }
        // sem título igual: a caixa modal que estiver aberta
        if (auto *d = qobject_cast<QDialog *>(QApplication::activeModalWidget())) d->reject();
    }
    /** Resposta do script "minimizar todas" (ver KWin::minimizarTodas). */
    Q_SCRIPTABLE void minimizadas(const QString &json) {
        const QJsonObject o = QJsonDocument::fromJson(json.toUtf8()).object();
        QStringList ids;
        for (const QJsonValue &v : o.value(QStringLiteral("ids")).toArray()) ids << v.toString();
        KWin::instancia().registrarMinimizadas(ids, o.value(QStringLiteral("ativa")).toString());
    }
    Q_SCRIPTABLE void alternar() {
        // na sessão "Plasma (Shell 3.12)" o shell312 é o shell: o atalho só traz o Gerenciador
        if (Sessao::modoSessao()) mostrar();
        else sair();
    }
    Q_SCRIPTABLE void bandeja() { m_bandeja->abrir(); }
    Q_SCRIPTABLE void mostrar() {
        m_gerenciador->showNormal();
        m_gerenciador->raise();
        m_gerenciador->activateWindow();
        // no Wayland o pedido de foco de quem está em segundo plano pode ser negado: pede ao KWin
        const QString t = m_gerenciador->windowTitle();
        for (const JanelaKWin &j : KWin::instancia().janelas())
            if (j.pid == QCoreApplication::applicationPid() && j.titulo == t) KWin::instancia().ativar(j.id);
    }
    Q_SCRIPTABLE void sair() { encerrar(false); }
    /** shell312 --reiniciar: fecha e abre de novo (ex.: depois de instalar uma versão nova), sem
     *  encerrar a sessão. Na sessão Shell 3.12 quem reabre é o shell312-laco (saída 3 = "caiu"). */
    Q_SCRIPTABLE void reiniciar() {
        m_reiniciando = true;
        encerrar(false);
    }

    /** Sai do modo Shell 3.12; com desligar = true, depois desliga o computador. */
    void encerrar(bool desligar) {
        if (m_saindo) return;
        m_saindo = true;
        m_gerenciador->salvar(Config::instancia().salvarAoSair);
        if (m_telaCheia) KWin::instancia().limitarMaximizadas(false);
        KWin::instancia().pararRastreio();
        Sessao::sair(); // bordas/painéis (modo tela cheia) e reabre o Plasma se foi fechado pelo menu
        m_gerenciador->setSaindo(true);
        m_bandeja->setProperty("saindo", true);
        m_bandeja->close();
        m_tarefas->close();
        m_gerenciador->close();
        m_area->close();
        if (desligar) Sessao::desligarComputador();
        else if (m_reiniciando) {
            // fora da sessão: abre o novo depois que este soltar o nome no D-Bus
            if (!Sessao::modoSessao())
                QProcess::startDetached(QStringLiteral("sh"), {QStringLiteral("-c"), QStringLiteral("sleep 1; exec shell312")});
            QCoreApplication::exit(3); // na sessão, o laço abre de novo
            return;
        } else if (Sessao::modoSessao()) Sessao::encerrarSessao(); // Sair do Shell 3.12 = sair da sessão
        QCoreApplication::quit();
    }

private:
    bool Dialogos_sair();
    bool Dialogos_desligar();
    bool Dialogos_area();
    AreaTrabalho *m_area;
    GerenciadorProgramas *m_gerenciador;
    ListaTarefas *m_tarefas;
    Bandeja *m_bandeja;
    bool m_plasma;
    bool m_saindo = false;
    bool m_telaCheia = false;
    bool m_reiniciando = false;
};

} // namespace

#include "dialogos.h"
bool Shell::Dialogos_sair() { return Dialogos::sairDoShell(m_area); }
bool Shell::Dialogos_desligar() {
    return Dialogos::desligarComputador(m_area);
}
bool Shell::Dialogos_area() { return Dialogos::areaDeTrabalho(m_area); }

namespace {

int g_sinais[2] = {-1, -1};
void aoSinal(int) {
    char c = 1;
    [[maybe_unused]] auto r = ::write(g_sinais[1], &c, 1);
}

// a caixa de diálogo da captura, para desenhar também na imagem da tela (numa moldura clássica)
QPixmap &capturaDialogo() {
    static QPixmap px; // (não pode ser global: QPixmap só depois do QGuiApplication)
    return px;
}
QString g_tituloDialogo;

/** Captura de teste: desenha tudo num widget fora da tela, como se fosse o monitor. */
int capturar(Shell &s, const QString &arquivo, QSize tela) {
    // janelas de exemplo minimizadas na área de trabalho
    // janelas de exemplo (SHELL312_CAPTURA_JANELAS troca por outro JSON, para testar ícones)
    const QString exemplo = qEnvironmentVariable("SHELL312_CAPTURA_JANELAS");
    if (!exemplo.isEmpty()) KWin::instancia().receber(exemplo);
    else
    KWin::instancia().receber(QStringLiteral(
        R"([{"id":"a","t":"Firefox","c":"firefox","d":"firefox","m":true,"p":1},
            {"id":"b","t":"Thunderbird","c":"thunderbird","d":"thunderbird","m":true,"p":1},
            {"id":"c","t":"Documento - LibreOffice Writer","c":"libreoffice-writer","d":"libreoffice-writer","m":true,"p":1},
            {"id":"d","t":"Konsole","c":"org.kde.konsole","d":"org.kde.konsole","m":false,"p":1}])"));
    AreaTrabalho *a = s.area();
    a->setAttribute(Qt::WA_DontShowOnScreen);
    a->resize(tela);
    a->show();
    // o Gerenciador de Programas dentro de uma moldura igual à do tema do KWin
    auto *moldura = new Janela312(s.gerenciadorProgramas()->windowTitle(), a);
    GerenciadorProgramas *p = s.gerenciadorProgramas();
    p->setWindowFlags(Qt::Widget);
    moldura->setConteudo(p);
    moldura->setAtiva(true);
    moldura->setGeometry(16, 16, qMin(860, tela.width() - 32), qMin(620, tela.height() - 120));
    moldura->show();
    p->show();
    if (qEnvironmentVariableIsSet("SHELL312_CAPTURA_BANDEJA")) {
        // Bandeja com notificações de exemplo, numa moldura clássica à direita
        Bandeja *b = s.janelaBandeja();
        b->servidor()->Notify(QStringLiteral("Telegram"), 0, QStringLiteral("telegram"), T("Grupo da escola"),
                              T("Reunião de pais confirmada para sexta, 19h."), {}, {}, -1);
        b->servidor()->Notify(QStringLiteral("KDE Connect"), 0, QStringLiteral("kdeconnect"), T("Celular: bateria em 15%"),
                              T("Conecte o carregador."), {}, {}, -1);
        b->servidor()->Notify(QStringLiteral("Telegram"), 0, QStringLiteral("telegram"), QStringLiteral("Maria"),
                              T("Chego às 19h, pode ser?"),
                              {QStringLiteral("default"), T("Abrir"), QStringLiteral("responder"), T("Responder")},
                              {}, -1);
        // a própria Bandeja também aparece minimizada na área de trabalho (com o envelope)
        const QString exemplo = QStringLiteral("[{\"id\":\"a\",\"t\":\"Firefox\",\"c\":\"firefox\",\"d\":\"firefox\",\"m\":true,\"p\":1},"
                                               "{\"id\":\"b\",\"t\":\"Thunderbird\",\"c\":\"thunderbird\",\"d\":\"thunderbird\",\"m\":true,\"p\":1},"
                                               "{\"id\":\"z\",\"t\":\"Bandeja (4)\",\"c\":\"shell312\",\"d\":\"shell312\",\"m\":true,\"p\":%1}]");
        KWin::instancia().receber(exemplo.arg(QCoreApplication::applicationPid()));
        b->servidor()->Notify(QStringLiteral("Thunderbird"), 0, QStringLiteral("thunderbird"), T("3 mensagens novas"),
                              T("Escola: reunião de pais na sexta\nBanco: fatura disponível"),
                              {QStringLiteral("abrir"), T("Abrir")}, {}, -1);
        auto *mb = new Janela312(b->windowTitle(), a);
        b->setWindowFlags(Qt::Widget);
        mb->setConteudo(b);
        mb->setGeometry(tela.width() - 660, 16, 644, qMin(800, tela.height() - 32));
        mb->show();
        b->show();
    }
    // teste das caixas de diálogo: SHELL312_CAPTURA_DIALOGO=cores|paleta|sair salva também ARQ-dialogo.png
    const QString dlg = qEnvironmentVariable("SHELL312_CAPTURA_DIALOGO");
    if (dlg == QLatin1String("bandeja")) { // SHELL312_CAPTURA_DIALOGO=bandeja: salva ARQ-dialogo.png com a Bandeja
        Bandeja *b = s.bandejaJanela();
        b->setAttribute(Qt::WA_DontShowOnScreen);
        b->resize(640, 760); // o tamanho com que a Bandeja abre
        b->show();
        QTimer::singleShot(1500, [b, arquivo] {
            QString nome = arquivo;
            nome.replace(QStringLiteral(".png"), QStringLiteral("-dialogo.png"));
            qInfo("%s", qPrintable(T("captura do diálogo: %1").arg(b->grab().save(nome) ? T("salva") : T("FALHOU"))));
        });
    } else if (dlg == QLatin1String("indicador")) { // SHELL312_CAPTURA_DIALOGO=indicador: volume, microfone mudo e brilho
        auto *ind = new Indicador;
        ind->setAttribute(Qt::WA_DontShowOnScreen);
        const QList<std::function<void()>> exemplos = {
            [ind] { ind->mostrar(QStringLiteral("Volume"), QIcon::fromTheme(QStringLiteral("audio-volume-medium")), 55); },
            [ind] { ind->mostrar(T("Microfone"), QIcon::fromTheme(QStringLiteral("microphone-sensitivity-muted")), 0,
                                 T("Microfone desligado")); },
            [ind] { ind->mostrar(T("Brilho da tela"), QIcon::fromTheme(QStringLiteral("video-display-brightness")), 80); }};
        QTimer::singleShot(800, [ind, exemplos, arquivo] {
            for (int i = 0; i < exemplos.size(); ++i) {
                exemplos[i]();
                QString nome = arquivo;
                nome.replace(QStringLiteral(".png"), QStringLiteral("-indicador%1.png").arg(i + 1));
                qInfo("%s", qPrintable(T("captura do indicador: %1").arg(ind->grab().save(nome) ? T("salva") : T("FALHOU"))));
            }
        });
    } else if (!dlg.isEmpty()) {
        QTimer::singleShot(300, [p, dlg, arquivo] {
            QTimer::singleShot(500, [dlg, arquivo] {
                QWidget *d = QApplication::activeModalWidget();
                if (!d) { qWarning("%s", qPrintable(T("captura: nenhum diálogo aberto"))); return; }
                if (auto *campo = d->findChild<QLineEdit *>(); campo && qEnvironmentVariableIsSet("SHELL312_CAPTURA_TEXTO"))
                    campo->setText(qEnvironmentVariable("SHELL312_CAPTURA_TEXTO"));
                if (dlg == QLatin1String("paleta"))
                    for (auto *b : d->findChildren<QPushButton *>())
                        if (b->text().startsWith(T("&Paleta"))) b->click();
                QTimer::singleShot(300, [d, arquivo] {
                    QString nome = arquivo;
                    nome.replace(QStringLiteral(".png"), QStringLiteral("-dialogo.png"));
                    capturaDialogo() = d->grab();
                    g_tituloDialogo = d->windowTitle();
                    qInfo("%s", qPrintable(T("captura do diálogo: %1").arg(capturaDialogo().save(nome) ? T("salva") : T("FALHOU"))));
                    static_cast<QDialog *>(d)->reject();
                });
            });
            if (dlg == QLatin1String("sair")) Dialogos::sairDoShell(p);
            else if (dlg == QLatin1String("desligar")) Dialogos::desligarComputador(p);
            else if (dlg == QLatin1String("sobre")) Dialogos::sobre(p);
            else if (dlg == QLatin1String("ajuda")) Dialogos::ajuda(p);
            else if (dlg == QLatin1String("procurar")) {
                for (QAction *a : p->findChildren<QAction *>())
                    if (a->text().startsWith(T("Procu&rar"))) a->trigger();
            }
            else Cores::dialogo(p);
        });
    }
    // SHELL312_CAPTURA_FECHAR=1: uma janela maximizada, com a área do botão de fechar oculto marcada
    const bool fechar = qEnvironmentVariableIsSet("SHELL312_CAPTURA_FECHAR");
    if (fechar) {
        constexpr int B = Estilo::borda;
        const int alt = tela.height() - IconeMinimizado::tamanhoUmaLinha().height() - 4 - 2;
        moldura->setGeometry(-B, -B, tela.width() + 2 * B, alt + 2 * B);
    }
    // SHELL312_CAPTURA_MENU=arquivo|opcoes|janela|ajuda: desenha esse menu aberto na imagem
    const QString menu = qEnvironmentVariable("SHELL312_CAPTURA_MENU");
    QTimer::singleShot(dlg.isEmpty() ? 400 : 2500, [a, moldura, p, arquivo, menu, fechar] {
        moldura->setTitulo(p->windowTitle());
        if (!capturaDialogo().isNull()) moldura->setAtiva(false); // o diálogo é que fica ativo
        QCoreApplication::processEvents();
        QPixmap tela = a->grab();
        QPainter pt(&tela);
        if (!menu.isEmpty()) {
            const QHash<QString, QString> nomes = {{QStringLiteral("arquivo"), T("&Arquivo")},
                                                   {QStringLiteral("opcoes"), T("&Opções")},
                                                   {QStringLiteral("janela"), T("&Janela")},
                                                   {QStringLiteral("ajuda"), T("Aj&uda")}};
            if (auto *mb = p->findChild<QMenuBar *>())
                for (QAction *ac : mb->actions()) {
                    if (ac->text() != nomes.value(menu) || !ac->menu()) continue;
                    QMenu *m = ac->menu();
                    emit m->aboutToShow(); // o menu Janela se monta aqui
                    m->setAttribute(Qt::WA_DontShowOnScreen);
                    m->ensurePolished();
                    m->adjustSize();
                    if (!m->actions().isEmpty()) m->setActiveAction(m->actions().constFirst());
                    const QRect r = mb->actionGeometry(ac);
                    // o título do menu aceso, como quando ele está aberto
                    const QRect rt(mb->mapTo(a, r.topLeft()), r.size());
                    pt.fillRect(rt, Estilo::cor(Estilo::Realce));
                    QFont f = mb->font();
                    pt.setFont(f);
                    pt.setPen(Estilo::cor(Estilo::TextoRealcado));
                    QString t = ac->text();
                    t.remove(QLatin1Char('&'));
                    pt.drawText(rt, Qt::AlignCenter, t);
                    pt.drawPixmap(rt.bottomLeft() + QPoint(0, 1), m->grab());
                }
        }
        if (!capturaDialogo().isNull()) {
            // o diálogo no meio da tela, numa moldura como a do tema do KWin (sem ▼ e ▲)
            constexpr int B = Estilo::borda, AT = Estilo::altTitulo;
            const QSize sd = capturaDialogo().deviceIndependentSize().toSize();
            Janela312 j(g_tituloDialogo);
            j.setAtiva(true);
            j.resize(sd.width() + 2 * B, sd.height() + 2 * B + AT + 1);
            QPixmap f = j.grab();
            {
                QPainter pf(&f);
                pf.fillRect(QRect(j.width() - B - 2 * AT, B, 2 * AT, AT), Estilo::cor(Estilo::TituloAtivo));
                pf.drawPixmap(B, B + AT + 1, capturaDialogo());
            }
            pt.drawPixmap(qMin((tela.width() - j.width()) / 2 + 120, tela.width() - j.width() - 8), qMax(8, (tela.height() - j.height()) / 2 - 20), f);
        }
        if (fechar) {
            // a mesma área do tema do KWin: três botões logo à esquerda do ▼, no topo da tela
            constexpr int AT = Estilo::altTitulo;
            const QRect zona(tela.width() - 2 * AT - 3 * AT, 0, 3 * AT, AT);
            const QColor vermelho(210, 0, 0);
            pt.setRenderHint(QPainter::Antialiasing);
            pt.setPen(QPen(vermelho, 3, Qt::DashLine));
            pt.setBrush(Qt::NoBrush);
            pt.drawRect(QRectF(zona).adjusted(1.5, 1.5, -1.5, -1.5));
            const QString txt = T("Botão de fechar oculto: um clique aqui, no topo da tela, fecha a janela maximizada");
            QFont f = Estilo::fonteSistema();
            f.setPointSizeF(f.pointSizeF() * 1.25);
            pt.setFont(f);
            const QFontMetrics fm(f);
            const int cx = zona.center().x();
            const QRect caixa(tela.width() - fm.horizontalAdvance(txt) - 40, AT + 70, fm.horizontalAdvance(txt) + 24, fm.height() + 16);
            pt.setPen(QPen(vermelho, 3));
            pt.drawLine(QPoint(cx, caixa.top()), QPoint(cx, AT + 6));
            pt.setBrush(vermelho);
            pt.drawPolygon(QPolygon({QPoint(cx - 8, AT + 18), QPoint(cx + 8, AT + 18), QPoint(cx, AT + 3)}));
            pt.setBrush(QColor(255, 255, 225));
            pt.drawRect(caixa);
            pt.setPen(Qt::black);
            pt.drawText(caixa, Qt::AlignCenter, txt);
        }
        pt.end();
        const bool ok = tela.save(arquivo);
        qInfo("%s", qPrintable(T("captura %1: %2").arg(ok ? T("salva") : T("FALHOU"), arquivo)));
        QCoreApplication::exit(ok ? 0 : 1);
    });
    return QApplication::exec();
}

} // namespace

int main(int argc, char **argv) {
    // sem XDG_MENU_PREFIX (ex.: aberto fora da sessão Plasma) o KDE não acha o menu e a lista de programas vem vazia
    if (qEnvironmentVariableIsEmpty("XDG_MENU_PREFIX") && QFile::exists(QStringLiteral("/etc/xdg/menus/plasma-applications.menu")))
        qputenv("XDG_MENU_PREFIX", "plasma-");
    QApplication::setApplicationName(QStringLiteral("shell312"));
    QApplication::setApplicationVersion(QStringLiteral(SHELL312_VERSAO));
    QApplication::setDesktopFileName(QStringLiteral("shell312"));
    QApplication app(argc, argv);
    app.setQuitOnLastWindowClosed(false);

    QCommandLineParser cli;
    cli.setApplicationDescription(T("Área de trabalho do Shell 3.12 para o KDE Plasma."));
    // cada opção vale em português e em inglês; a ajuda mostra primeiro a do idioma da interface
    auto nomes = [](const char *pt, const char *en) {
        return Traducao::ingles() ? QStringList{QString::fromLatin1(en), QString::fromLatin1(pt)}
                                  : QStringList{QString::fromLatin1(pt), QString::fromLatin1(en)};
    };
    cli.addHelpOption();
    cli.addVersionOption();
    QCommandLineOption opReiniciar(nomes("reiniciar", "restart"),
                                   T("Fecha e abre de novo o shell312 que está aberto (sem sair da sessão)."));
    QCommandLineOption opAlternar(nomes("alternar", "toggle"), T("Abre o modo Shell 3.12, ou fecha se já estiver aberto."));
    QCommandLineOption opRestaurar(nomes("restaurar", "restore"), T("Devolve as bordas e os painéis do Plasma."));
    QCommandLineOption opAtalho(nomes("atalho", "shortcut"), T("Define o atalho global (ex.: \"Meta+Alt+S\")."),
                                T("teclas"));
    QCommandLineOption opJanela(nomes("janela", "window"), T("Abre numa janela comum, sem mexer no Plasma."));
    QCommandLineOption opGerenciador(nomes("gerenciador", "manager"),
                                     T("Abre só o Gerenciador de Programas, sem a área de trabalho e sem mexer no Plasma."));
    QCommandLineOption opCaptura(nomes("captura", "screenshot"), T("Salva uma imagem da tela (teste)."),
                                 T("arquivo"));
    QCommandLineOption opBandeja(nomes("bandeja", "tray"), T("Abre a Bandeja (programas da bandeja e notificações)."));
    QCommandLineOption opSessao(nomes("sessao", "session"),
                                T("Usado pela sessão \"Plasma (Shell 3.12)\"; fora dela não faz nada."));
    QCommandLineOption opTamanho(nomes("tamanho", "size"), T("Tamanho da janela com --gerenciador, ou da imagem com --captura (ex.: 1536x864)."),
                                 T("LxA"), QStringLiteral("1536x864"));
    cli.addOptions({opReiniciar, opAlternar, opRestaurar, opAtalho, opJanela, opGerenciador, opBandeja, opSessao, opCaptura, opTamanho});
    cli.process(app);

    if (cli.isSet(opSessao) && !Sessao::modoSessao()) return 0; // autostart fora da sessão Shell 3.12
    if (cli.isSet(opRestaurar)) {
        const bool havia = Sessao::restaurarPendente();
        qInfo("%s", qPrintable(havia ? T("Bordas e painéis do Plasma restaurados.") : T("Nada para restaurar.")));
        return 0;
    }
    if (cli.isSet(opAtalho)) {
        const QString erro = Atalho::definir(QKeySequence(cli.value(opAtalho)));
        if (!erro.isEmpty()) {
            qCritical("%s", qPrintable(erro));
            return 1;
        }
        qInfo("%s", qPrintable(T("Atalho definido: %1").arg(Atalho::atual().toString())));
        return 0;
    }

    // tema de ícones do Plasma mesmo fora dele (ex.: captura com QT_QPA_PLATFORM=offscreen)
    if (QIcon::themeName().isEmpty() || QIcon::themeName() == QLatin1String("hicolor")) {
        KConfig kdeglobals(QStringLiteral("kdeglobals"));
        QIcon::setThemeName(KConfigGroup(&kdeglobals, QStringLiteral("Icons")).readEntry("Theme", QStringLiteral("breeze")));
        QStringList caminhos = QIcon::themeSearchPaths();
        for (const QString &d : QStandardPaths::standardLocations(QStandardPaths::GenericDataLocation))
            caminhos << d + QStringLiteral("/icons");
        caminhos << QStringLiteral("/usr/share/pixmaps");
        QIcon::setThemeSearchPaths(caminhos);
        QIcon::setFallbackSearchPaths({QStringLiteral("/usr/share/pixmaps")});
    }
    QIcon::setFallbackThemeName(QStringLiteral("breeze"));

    QSize tamanho;
    if (cli.isSet(opTamanho)) {
        const QStringList t = cli.value(opTamanho).toLower().split(QLatin1Char('x'));
        tamanho = QSize(t.value(0).toInt(), t.value(1).toInt());
        if (t.size() != 2 || tamanho.width() <= 0 || tamanho.height() <= 0) {
            qCritical("%s", qPrintable(T("--tamanho deve ser LARGURAxALTURA, por exemplo 1024x768.")));
            return 1;
        }
    }

    Config::instancia().carregar();
    Cores::carregar();
    Estilo::aplicar(app);
    app.setWindowIcon(Estilo::iconeApp());

    const bool captura = cli.isSet(opCaptura);
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!captura) {
        // instância única
        if (bus.interface() && bus.interface()->isServiceRegistered(SERVICO)) {
            QDBusInterface outro(SERVICO, CAMINHO, SERVICO);
            outro.call(cli.isSet(opReiniciar) ? QStringLiteral("reiniciar")
                       : cli.isSet(opAlternar) ? QStringLiteral("alternar")
                       : cli.isSet(opBandeja)  ? QStringLiteral("bandeja")
                                               : QStringLiteral("mostrar"));
            return 0;
        }
        if (cli.isSet(opReiniciar)) {
            qInfo("%s", qPrintable(T("O shell312 não está aberto.")));
            return 0;
        }
    }

    Shell shell(!captura && !cli.isSet(opJanela) && !cli.isSet(opGerenciador));
    // teste: SHELL312_TESTE_SOBRE=1 abre "Sobre" (caixa modal) 3 s depois de iniciar
    if (qEnvironmentVariableIsSet("SHELL312_TESTE_SOBRE"))
        QTimer::singleShot(3000, &shell, [&shell] { Dialogos::sobre(shell.gerenciadorProgramas()); });
    if (captura) {
        return capturar(shell, cli.value(opCaptura), tamanho.isValid() ? tamanho : QSize(1536, 864));
    }

    if (!bus.registerService(SERVICO) ||
        !bus.registerObject(CAMINHO, &shell, QDBusConnection::ExportScriptableSlots)) {
        qWarning("shell312: %s", qPrintable(T("não consegui registrar %1 no D-Bus; os ícones dos programas minimizados não vão aparecer.").arg(SERVICO)));
    }

    // Ctrl+C / kill: restaura o Plasma antes de sair
    if (::socketpair(AF_UNIX, SOCK_STREAM, 0, g_sinais) == 0) {
        auto *n = new QSocketNotifier(g_sinais[0], QSocketNotifier::Read, &app);
        QObject::connect(n, &QSocketNotifier::activated, &shell, [&shell] {
            char c;
            [[maybe_unused]] auto r = ::read(g_sinais[0], &c, 1);
            shell.sair();
        });
        std::signal(SIGINT, aoSinal);
        std::signal(SIGTERM, aoSinal);
        std::signal(SIGHUP, aoSinal);
    }
    QObject::connect(&app, &QCoreApplication::aboutToQuit, &shell, &Shell::sair);

    // primeira execução com o .desktop instalado: atalho global padrão Meta+Alt+S
    {
        QSettings s(Config::pasta() + QStringLiteral("/shell312.ini"), QSettings::IniFormat);
        if (!s.value(QStringLiteral("Opcoes/AtalhoPadraoFeito")).toBool() && Atalho::desktopInstalado()) {
            if (Atalho::atual().isEmpty()) Atalho::definir(QKeySequence(QStringLiteral("Meta+Alt+S")));
            s.setValue(QStringLiteral("Opcoes/AtalhoPadraoFeito"), true);
        }
    }

    // sessão Shell 3.12: indicador de volume/microfone/brilho (Fn+F1..F6) no lugar do OSD do plasmashell
    if (Sessao::modoSessao()) {
        auto *osd = new ServicoOsd(&shell);
        if (osd->registrar())
            QObject::connect(osd, &ServicoOsd::somMudou, shell.janelaBandeja(), &Bandeja::atualizarSom);
        else
            qWarning("shell312: %s", qPrintable(T("org.kde.plasmashell já está em uso; o indicador de volume/brilho fica com ele.")));
    }

    shell.entrar(cli.isSet(opGerenciador) ? Shell::SoGerenciador
                 : cli.isSet(opJanela)    ? Shell::Janela
                                          : Shell::TelaCheia,
                 tamanho);
    if (cli.isSet(opBandeja)) QTimer::singleShot(600, shell.janelaBandeja(), &Bandeja::abrir);
    if (Sessao::modoSessao()) {
        // sem o plasmashell, a tela de abertura espera o sinal "área de trabalho pronta"
        QTimer::singleShot(800, [] {
            QDBusMessage m = QDBusMessage::createMethodCall(QStringLiteral("org.kde.KSplash"), QStringLiteral("/KSplash"),
                                                            QStringLiteral("org.kde.KSplash"), QStringLiteral("setStage"));
            m << QStringLiteral("desktop");
            QDBusConnection::sessionBus().asyncCall(m);
        });
    }
    return QApplication::exec();
}

#include "main.moc"
