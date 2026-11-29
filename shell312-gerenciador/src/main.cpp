// main.cpp - shell312-gerenciador: área de trabalho do Shell 3.12 para o KDE Plasma
//
//   shell312-gerenciador                 abre o modo Shell 3.12 (tela cheia + Gerenciador de Programas)
//   shell312-gerenciador --alternar      abre, ou fecha se já estiver aberto (usado pelo atalho global)
//   shell312-gerenciador --restaurar     devolve as bordas e os painéis do Plasma (se algo ficou para trás)
//   shell312-gerenciador --atalho TECLAS define o atalho global (ex.: "Meta+Alt+G"; "" remove)
//   shell312-gerenciador --janela        abre numa janela comum, sem mexer no Plasma (para testar)
//   shell312-gerenciador --gerenciador   abre só o Gerenciador de Programas, sem mexer no Plasma
//                          (com --tamanho LxA, nesse tamanho; ex.: --tamanho 1024x768)
//   shell312-gerenciador --captura ARQ   desenha a tela fora da tela e salva em ARQ (PNG), sem mexer no Plasma
#include "areatrabalho.h"
#include "traducao.h"
#include "atalho.h"
#include "config.h"
#include "cores.h"
#include "estilo.h"
#include "janela312.h"
#include "kwin.h"
#include "gerenciador.h"
#include "sessao.h"

#include <KConfig>
#include <KConfigGroup>
#include <QPushButton>
#include <QDialog>
#include <QLineEdit>
#include <QAction>
#include <QApplication>
#include <QFile>
#include <QIcon>
#include <QStandardPaths>
#include <QCommandLineParser>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusInterface>
#include <QPainter>
#include <QScreen>
#include <QSettings>
#include <QSocketNotifier>
#include <QTimer>
#include <csignal>
#include <sys/socket.h>
#include <unistd.h>

namespace {

const QString SERVICO = QStringLiteral("org.alexandreafz.Shell312Gerenciador");
const QString CAMINHO = QStringLiteral("/Shell312Gerenciador");

/** O programa inteiro: área de trabalho + Gerenciador de Programas + Lista de Tarefas. */
class Shell : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.alexandreafz.Shell312Gerenciador")
public:
    explicit Shell(bool mexerNoPlasma) : m_plasma(mexerNoPlasma) {
        m_area = new AreaTrabalho;
        m_gerenciador = new GerenciadorProgramas;
        m_tarefas = new ListaTarefas;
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
    GerenciadorProgramas *gerenciadorProgramas() const { return m_gerenciador; }

    enum Modo { TelaCheia, Janela, SoGerenciador };

    void entrar(Modo modo, QSize tamanho = {}) {
        if (m_plasma) Sessao::entrar();
        if (KWin::instancia().disponivel()) KWin::instancia().iniciarRastreio();
        if (modo == SoGerenciador) {
            // só o Gerenciador de Programas, como um programa comum do Plasma
            if (tamanho.isValid()) m_gerenciador->resize(tamanho); // --tamanho
            m_gerenciador->show();
            return;
        }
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

public slots:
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
    Q_SCRIPTABLE void alternar() { sair(); }
    Q_SCRIPTABLE void mostrar() {
        m_gerenciador->showNormal();
        m_gerenciador->raise();
        m_gerenciador->activateWindow();
    }
    Q_SCRIPTABLE void sair() { encerrar(false); }

    /** Sai do modo Shell 3.12; com desligar = true, depois desliga o computador. */
    void encerrar(bool desligar) {
        if (m_saindo) return;
        m_saindo = true;
        m_gerenciador->salvar(Config::instancia().salvarAoSair);
        if (m_telaCheia) KWin::instancia().limitarMaximizadas(false);
        KWin::instancia().pararRastreio();
        Sessao::sair(); // bordas/painéis (modo tela cheia) e reabre o Plasma se foi fechado pelo menu
        m_gerenciador->setSaindo(true);
        m_tarefas->close();
        m_gerenciador->close();
        m_area->close();
        if (desligar) Sessao::desligarComputador();
        QCoreApplication::quit();
    }

private:
    bool Dialogos_sair();
    bool Dialogos_desligar();
    bool Dialogos_area();
    AreaTrabalho *m_area;
    GerenciadorProgramas *m_gerenciador;
    ListaTarefas *m_tarefas;
    bool m_plasma;
    bool m_saindo = false;
    bool m_telaCheia = false;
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

/** Captura de teste: desenha tudo num widget fora da tela, como se fosse o monitor. */
int capturar(Shell &s, const QString &arquivo, QSize tela) {
    // janelas de exemplo minimizadas na área de trabalho
    // janelas de exemplo (SHELL312G_CAPTURA_JANELAS troca por outro JSON, para testar ícones)
    const QString exemplo = qEnvironmentVariable("SHELL312G_CAPTURA_JANELAS");
    if (!exemplo.isEmpty()) KWin::instancia().receber(exemplo);
    else
    KWin::instancia().receber(QStringLiteral(
        R"([{"id":"a","t":"Firefox","c":"firefox","d":"firefox","m":true,"p":1},
            {"id":"b","t":"Thunderbird","c":"thunderbird","d":"thunderbird","m":true,"p":1},
            {"id":"c","t":"Documento - LibreOffice Writer","c":"libreoffice-writer","d":"libreoffice-writer","m":true,"p":1}])"));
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
    // teste das caixas de diálogo: SHELL312G_CAPTURA_DIALOGO=cores|paleta|sair salva também ARQ-dialogo.png
    const QString dlg = qEnvironmentVariable("SHELL312G_CAPTURA_DIALOGO");
    if (!dlg.isEmpty()) {
        QTimer::singleShot(300, [p, dlg, arquivo] {
            QTimer::singleShot(500, [dlg, arquivo] {
                QWidget *d = QApplication::activeModalWidget();
                if (!d) { qWarning("%s", qPrintable(T("captura: nenhum diálogo aberto"))); return; }
                if (auto *campo = d->findChild<QLineEdit *>(); campo && qEnvironmentVariableIsSet("SHELL312G_CAPTURA_TEXTO"))
                    campo->setText(qEnvironmentVariable("SHELL312G_CAPTURA_TEXTO"));
                if (dlg == QLatin1String("paleta"))
                    for (auto *b : d->findChildren<QPushButton *>())
                        if (b->text().startsWith(T("&Paleta"))) b->click();
                QTimer::singleShot(300, [d, arquivo] {
                    QString nome = arquivo;
                    nome.replace(QStringLiteral(".png"), QStringLiteral("-dialogo.png"));
                    qInfo("%s", qPrintable(T("captura do diálogo: %1").arg(d->grab().save(nome) ? T("salva") : T("FALHOU"))));
                    static_cast<QDialog *>(d)->reject();
                });
            });
            if (dlg == QLatin1String("sair")) Dialogos::sairDoShell(p);
            else if (dlg == QLatin1String("desligar")) Dialogos::desligarComputador(p);
            else if (dlg == QLatin1String("sobre")) Dialogos::sobre(p);
            else if (dlg == QLatin1String("procurar")) {
                for (QAction *a : p->findChildren<QAction *>())
                    if (a->text().startsWith(T("Procu&rar"))) a->trigger();
            }
            else Cores::dialogo(p);
        });
    }
    QTimer::singleShot(dlg.isEmpty() ? 400 : 2500, [a, moldura, p, arquivo] {
        moldura->setTitulo(p->windowTitle());
        QCoreApplication::processEvents();
        const bool ok = a->grab().save(arquivo);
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
    QApplication::setApplicationName(QStringLiteral("shell312-gerenciador"));
    QApplication::setApplicationVersion(QStringLiteral(SHELL312G_VERSAO));
    QApplication::setDesktopFileName(QStringLiteral("shell312-gerenciador"));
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
    QCommandLineOption opAlternar(nomes("alternar", "toggle"), T("Abre o modo Shell 3.12, ou fecha se já estiver aberto."));
    QCommandLineOption opRestaurar(nomes("restaurar", "restore"), T("Devolve as bordas e os painéis do Plasma."));
    QCommandLineOption opAtalho(nomes("atalho", "shortcut"), T("Define o atalho global (ex.: \"Meta+Alt+G\")."),
                                T("teclas"));
    QCommandLineOption opJanela(nomes("janela", "window"), T("Abre numa janela comum, sem mexer no Plasma."));
    QCommandLineOption opGerenciador(nomes("gerenciador", "manager"),
                                     T("Abre só o Gerenciador de Programas, sem a área de trabalho e sem mexer no Plasma."));
    QCommandLineOption opCaptura(nomes("captura", "screenshot"), T("Salva uma imagem da tela (teste)."),
                                 T("arquivo"));
    QCommandLineOption opTamanho(nomes("tamanho", "size"), T("Tamanho da janela com --gerenciador, ou da imagem com --captura (ex.: 1536x864)."),
                                 T("LxA"), QStringLiteral("1536x864"));
    cli.addOptions({opAlternar, opRestaurar, opAtalho, opJanela, opGerenciador, opCaptura, opTamanho});
    cli.process(app);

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
            outro.call(cli.isSet(opAlternar) ? QStringLiteral("alternar") : QStringLiteral("mostrar"));
            return 0;
        }
    }

    Shell shell(!captura && !cli.isSet(opJanela) && !cli.isSet(opGerenciador));
    // teste: SHELL312G_TESTE_SOBRE=1 abre "Sobre" (caixa modal) 3 s depois de iniciar
    if (qEnvironmentVariableIsSet("SHELL312G_TESTE_SOBRE"))
        QTimer::singleShot(3000, &shell, [&shell] { Dialogos::sobre(shell.gerenciadorProgramas()); });
    if (captura) {
        return capturar(shell, cli.value(opCaptura), tamanho.isValid() ? tamanho : QSize(1536, 864));
    }

    if (!bus.registerService(SERVICO) ||
        !bus.registerObject(CAMINHO, &shell, QDBusConnection::ExportScriptableSlots)) {
        qWarning("shell312-gerenciador: %s", qPrintable(T("não consegui registrar %1 no D-Bus; os ícones dos programas minimizados não vão aparecer.").arg(SERVICO)));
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

    // primeira execução com o .desktop instalado: atalho global padrão Meta+Alt+G
    {
        QSettings s(Config::pasta() + QStringLiteral("/shell312-gerenciador.ini"), QSettings::IniFormat);
        if (!s.value(QStringLiteral("Opcoes/AtalhoPadraoFeito")).toBool() && Atalho::desktopInstalado()) {
            if (Atalho::atual().isEmpty()) Atalho::definir(QKeySequence(QStringLiteral("Meta+Alt+G")));
            s.setValue(QStringLiteral("Opcoes/AtalhoPadraoFeito"), true);
        }
    }

    shell.entrar(cli.isSet(opGerenciador) ? Shell::SoGerenciador
                 : cli.isSet(opJanela)    ? Shell::Janela
                                          : Shell::TelaCheia,
                 tamanho);
    return QApplication::exec();
}

#include "main.moc"
