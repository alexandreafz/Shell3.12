// kwin.cpp
#include "kwin.h"
#include "traducao.h"

#include <KService>
#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusInterface>
#include <QDBusReply>
#include <QDir>
#include <QFile>
#include <QRegularExpression>
#include <QFileInfo>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>
#include <QTimer>

namespace {

const QString SERVICO_KWIN = QStringLiteral("org.kde.KWin");
const QString NOME_RASTREIO = QStringLiteral("shell312-rastreio");

QString pastaScripts() {
    QString base = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    if (base.isEmpty()) base = QDir::tempPath();
    QString p = base + QStringLiteral("/shell312");
    QDir().mkpath(p);
    return p;
}

// Filtro comum aos scripts: janelas "de verdade" (não painéis, menus, notificações).
const char *JS_COMUM = R"JS(
const PID = %1;
const TITULO_AREA = %2;
function ehArea(w) { return w.pid === PID && w.caption.indexOf(TITULO_AREA) === 0; }
function ehAviso(w) { return w.pid === PID && w.caption.indexOf("Shell 3.12 — Aviso") === 0; }
function ehIndicador(w) { return w.pid === PID && w.caption.indexOf("Shell 3.12 — Indicador") === 0; }
function interessa(w) {
    if (!w || w.deleted) return false;
    if (!(w.normalWindow || w.dialog)) return false;
    if (w.transient) return false;
    if (ehArea(w) || ehAviso(w) || ehIndicador(w)) return false;
    if (w.skipTaskbar && w.pid !== PID) return false;
    return true;
}
)JS";

const char *JS_RASTREIO = R"JS(
function preparar(w) {
    // as janelas do próprio shell312 (área de trabalho, Gerenciador, Bandeja, aviso) ficam em todas as
    // atividades: sem o plasmashell, trocar de atividade (Meta+F9...) deixava a tela preta
    if (w.pid === PID) w.activities = [];
    if (ehArea(w)) {
        w.keepBelow = true;
        w.skipTaskbar = true;
        w.skipSwitcher = true;
        w.skipPager = true;
        w.onAllDesktops = true;
    }
    if (ehAviso(w)) {
        // aviso de notificação: canto inferior direito, por cima de tudo, sem roubar o foco
        w.keepAbove = true;
        w.skipTaskbar = true;
        w.skipSwitcher = true;
        w.skipPager = true;
        w.onAllDesktops = true;
        const a = workspace.clientArea(KWin.PlacementArea, workspace.activeScreen, workspace.currentDesktop);
        const g = w.frameGeometry;
        w.frameGeometry = {x: a.x + a.width - g.width - 12, y: a.y + a.height - g.height - 12,
                           width: g.width, height: g.height};
    }
    if (ehIndicador(w)) {
        // indicador de volume/brilho (Fn+F1..F6): embaixo, no meio, por cima de tudo, sem foco
        w.keepAbove = true;
        w.skipTaskbar = true;
        w.skipSwitcher = true;
        w.skipPager = true;
        w.onAllDesktops = true;
        const a = workspace.clientArea(KWin.PlacementArea, workspace.activeScreen, workspace.currentDesktop);
        const g = w.frameGeometry;
        w.frameGeometry = {x: a.x + Math.round((a.width - g.width) / 2), y: a.y + a.height - g.height - Math.round(a.height / 8),
                           width: g.width, height: g.height};
    }
}
let ultimaAtiva = null;
function enviar() {
    const l = [];
    const ativa = workspace.activeWindow;
    const atividade = workspace.currentActivity;
    for (const w of workspace.windowList()) {
        if (!interessa(w)) continue;
        // só os programas da atividade atual (ícones, Lista de Tarefas), como o painel do Plasma
        if (w.activities.length > 0 && atividade && w.activities.indexOf(atividade) < 0) continue;
        l.push({id: w.internalId.toString(), t: w.caption, c: w.resourceClass,
                d: w.desktopFileName, m: w.minimized, a: ativa === w, p: w.pid});
    }
    callDBus("org.alexandreafz.Shell312", "/Shell312", "org.alexandreafz.Shell312", "janelas", JSON.stringify(l));
}
function ligar(w) {
    preparar(w);
    w.captionChanged.connect(function() { preparar(w); enviar(); });
    w.minimizedChanged.connect(enviar);
    // caixa de diálogo do próprio Shell 3.12 minimizada: ela é modal e, escondida, travava o programa
    // (os ícones paravam de responder). Avisa o programa, que a fecha (como Cancelar).
    w.minimizedChanged.connect(function() {
        if (w.pid === PID && w.minimized && (w.transient || w.dialog || w.modal))
            callDBus("org.alexandreafz.Shell312", "/Shell312", "org.alexandreafz.Shell312", "dialogoMinimizado", w.caption);
    });
    if (w.activitiesChanged) w.activitiesChanged.connect(enviar);
    if (w.desktopFileNameChanged) w.desktopFileNameChanged.connect(enviar);
}
workspace.windowList().forEach(ligar);
workspace.windowAdded.connect(function(w) { ligar(w); enviar(); });
workspace.windowRemoved.connect(function() { enviar(); });
if (workspace.currentActivityChanged) workspace.currentActivityChanged.connect(function() { enviar(); });
workspace.windowActivated.connect(function(w) {
    if (w && (ehAviso(w) || ehIndicador(w))) {
        if (ultimaAtiva && !ultimaAtiva.deleted) workspace.activeWindow = ultimaAtiva;
    } else if (w) {
        ultimaAtiva = w;
    }
    enviar();
});
enviar();
)JS";

QString jsString(const QString &s) {
    return QString::fromUtf8(QJsonDocument(QJsonArray{s}).toJson(QJsonDocument::Compact)).mid(1).chopped(1);
}

} // namespace

/** Procura o .desktop ignorando maiúsculas/minúsculas, e pelo StartupWMClass (ex.: o programa diz
 *  "todo" e o atalho se chama ToDo.desktop). O resultado fica guardado. */
static KService::Ptr servicoParecido(const QString &id) {
    static QHash<QString, KService::Ptr> memo;
    const QString chave = id.toLower();
    if (memo.contains(chave)) return memo.value(chave);
    KService::Ptr achado;
    const KService::List todos = KService::allServices();
    for (const KService::Ptr &s : todos)
        if (s->desktopEntryName().compare(id, Qt::CaseInsensitive) == 0) {
            achado = s;
            break;
        }
    if (!achado)
        for (const KService::Ptr &s : todos)
            if (s->property<QString>(QStringLiteral("StartupWMClass")).compare(id, Qt::CaseInsensitive) == 0) {
                achado = s;
                break;
            }
    // sem ligar para espaços, traços, pontos e sublinhados: a janela "pdftk-gui" e o atalho
    // "Pdftk Gui.desktop" (Exec .../pdftk_gui.py) são o mesmo programa
    auto simples = [](QString t) {
        t = t.toLower();
        t.remove(QRegularExpression(QStringLiteral("[^a-z0-9]")));
        return t;
    };
    const QString alvo = simples(id);
    if (!achado && !alvo.isEmpty())
        for (const KService::Ptr &s : todos)
            if (simples(s->desktopEntryName()) == alvo || simples(s->property<QString>(QStringLiteral("StartupWMClass"))) == alvo) {
                achado = s;
                break;
            }
    if (!achado && !alvo.isEmpty())
        for (const KService::Ptr &s : todos) {
            // o programa do Exec (sem pasta nem extensão), pulando "env VAR=..."
            QString prog;
            for (const QString &t : s->exec().split(QLatin1Char(' '), Qt::SkipEmptyParts)) {
                if (t == QLatin1String("env") || t.contains(QLatin1Char('='))) continue;
                prog = t;
                break;
            }
            prog = QFileInfo(prog).completeBaseName();
            if (!prog.isEmpty() && simples(prog) == alvo) {
                achado = s;
                break;
            }
        }
    memo.insert(chave, achado);
    return achado;
}

QIcon JanelaKWin::icone() const {
    QString nomeIcone;
    for (QString id : {desktop, classe}) {
        if (id.isEmpty()) continue;
        if (id.endsWith(QLatin1String(".desktop"))) id.chop(8); // alguns programas mandam "nome.desktop"
        KService::Ptr s = KService::serviceByDesktopName(id);
        if (!s) s = KService::serviceByStorageId(id + QStringLiteral(".desktop"));
        if (!s) s = servicoParecido(id);
        if (s && !s->icon().isEmpty()) { nomeIcone = s->icon(); break; }
    }
    if (nomeIcone.isEmpty() && pid == QCoreApplication::applicationPid())
        return QIcon(); // janelas do próprio programa: quem chama decide
    QIcon ic;
    if (!nomeIcone.isEmpty()) {
        ic = nomeIcone.startsWith(QLatin1Char('/')) ? QIcon(nomeIcone) : QIcon::fromTheme(nomeIcone);
    }
    if (ic.isNull() && !classe.isEmpty()) ic = QIcon::fromTheme(classe.toLower());
    if (ic.isNull()) ic = QIcon::fromTheme(QStringLiteral("application-x-executable"));
    return ic;
}

KWin &KWin::instancia() {
    static KWin k;
    return k;
}

QString KWin::tituloAreaTrabalho() { return QStringLiteral("Shell 3.12 — Área de Trabalho"); }

bool KWin::disponivel() const {
    auto *i = QDBusConnection::sessionBus().interface();
    return i && i->isServiceRegistered(SERVICO_KWIN);
}

bool KWin::rodarScript(const QString &codigo, const QString &nome, bool manter) {
    if (!disponivel()) return false;
    const QString caminho = pastaScripts() + QLatin1Char('/') + nome + QStringLiteral(".js");
    QFile f(caminho);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) return false;
    const QString cabecalho = QString::fromUtf8(JS_COMUM)
                                  .arg(QCoreApplication::applicationPid())
                                  .arg(jsString(tituloAreaTrabalho()));
    f.write((cabecalho + codigo).toUtf8());
    f.close();

    QDBusInterface scripting(SERVICO_KWIN, QStringLiteral("/Scripting"), QStringLiteral("org.kde.kwin.Scripting"));
    scripting.call(QStringLiteral("unloadScript"), nome);
    QDBusReply<int> id = scripting.call(QStringLiteral("loadScript"), caminho, nome);
    if (!id.isValid() || id.value() < 0) {
        qWarning("shell312: %s", qPrintable(T("o KWin recusou o script %1").arg(nome)));
        return false;
    }
    QDBusInterface script(SERVICO_KWIN, QStringLiteral("/Scripting/Script%1").arg(id.value()),
                          QStringLiteral("org.kde.kwin.Script"));
    script.call(QStringLiteral("run"));
    if (!manter) {
        QTimer::singleShot(1500, [nome, caminho] {
            QDBusInterface s(SERVICO_KWIN, QStringLiteral("/Scripting"), QStringLiteral("org.kde.kwin.Scripting"));
            s.call(QStringLiteral("unloadScript"), nome);
            QFile::remove(caminho);
        });
    }
    return true;
}

namespace {
const QString NOME_LIMITE = QStringLiteral("shell312-maximizar");

// Opção Janela > Maximizar acima dos ícones. A janela continua "maximizada" para o KWin (botão
// restaurar, duplo clique), só a altura fica menor.
const char *JS_LIMITE = R"JS(
const RESERVA = %1;
function ajustar(w) {
    if (!interessa(w) || w.fullScreen || !w.resizeable || w.minimized) return;
    const a = workspace.clientArea(KWin.MaximizeArea, w);
    const g = w.frameGeometry;
    if (Math.abs(g.x - a.x) <= 1 && Math.abs(g.y - a.y) <= 1 && Math.abs(g.width - a.width) <= 1 &&
        Math.abs(g.height - a.height) <= 1)
        w.frameGeometry = {x: a.x, y: a.y, width: a.width, height: a.height - RESERVA};
}
function ligar(w) {
    w.frameGeometryChanged.connect(function () { ajustar(w); });
    ajustar(w);
}
workspace.windowList().forEach(ligar);
workspace.windowAdded.connect(ligar);
)JS";

// desligado: quem estava "maximizada acima dos ícones" volta a ocupar a área toda
const char *JS_SEM_LIMITE = R"JS(
const RESERVA = %1;
for (const w of workspace.windowList()) {
    if (!interessa(w) || w.fullScreen || w.minimized) continue;
    const a = workspace.clientArea(KWin.MaximizeArea, w);
    const g = w.frameGeometry;
    if (Math.abs(g.x - a.x) <= 1 && Math.abs(g.y - a.y) <= 1 && Math.abs(g.width - a.width) <= 1 &&
        Math.abs(g.height - (a.height - RESERVA)) <= 1)
        w.frameGeometry = {x: a.x, y: a.y, width: a.width, height: a.height};
}
)JS";
} // namespace

void KWin::limitarMaximizadas(bool ligar, int reserva) {
    if (!disponivel()) return;
    if (ligar) {
        m_reserva = reserva;
        rodarScript(QString::fromUtf8(JS_LIMITE).arg(reserva), NOME_LIMITE, true);
        return;
    }
    QDBusInterface s(SERVICO_KWIN, QStringLiteral("/Scripting"), QStringLiteral("org.kde.kwin.Scripting"));
    QDBusReply<bool> carregado = s.call(QStringLiteral("isScriptLoaded"), NOME_LIMITE);
    if (!carregado.isValid() || !carregado.value()) return;
    s.call(QStringLiteral("unloadScript"), NOME_LIMITE);
    if (m_reserva > 0)
        rodarScript(QString::fromUtf8(JS_SEM_LIMITE).arg(m_reserva), QStringLiteral("shell312-maximizar-fim-%1").arg(++m_contador), false);
}

bool KWin::iniciarRastreio() { return rodarScript(QString::fromUtf8(JS_RASTREIO), NOME_RASTREIO, true); }

void KWin::pararRastreio() {
    if (!disponivel()) return;
    QDBusInterface s(SERVICO_KWIN, QStringLiteral("/Scripting"), QStringLiteral("org.kde.kwin.Scripting"));
    s.call(QStringLiteral("unloadScript"), NOME_RASTREIO);
}

void KWin::receber(const QString &json) {
    if (qEnvironmentVariableIsSet("SHELL312_DEBUG")) qInfo("shell312: %s", qPrintable(T("janelas %1").arg(json)));
    QList<JanelaKWin> l;
    const QJsonArray a = QJsonDocument::fromJson(json.toUtf8()).array();
    for (const QJsonValue &v : a) {
        const QJsonObject o = v.toObject();
        JanelaKWin j;
        j.id = o.value(QStringLiteral("id")).toString();
        j.titulo = o.value(QStringLiteral("t")).toString();
        j.classe = o.value(QStringLiteral("c")).toString();
        j.desktop = o.value(QStringLiteral("d")).toString();
        j.minimizada = o.value(QStringLiteral("m")).toBool();
        j.ativa = o.value(QStringLiteral("a")).toBool();
        j.pid = o.value(QStringLiteral("p")).toInteger();
        l << j;
    }
    m_janelas = l;
    // o último programa ativo (um clique na área de trabalho deixa ela ativa; isso não conta)
    const qint64 eu = QCoreApplication::applicationPid();
    for (const JanelaKWin &j : std::as_const(m_janelas))
        if (j.ativa && j.pid != eu) m_ultimaAtiva = j.id;
    emit mudou();
}

QList<JanelaKWin> KWin::tarefas() const {
    QList<JanelaKWin> l;
    const qint64 eu = QCoreApplication::applicationPid();
    for (const JanelaKWin &j : m_janelas) {
        // das janelas do próprio programa, só o Gerenciador de Programas é "tarefa"
        if (j.pid == eu && !j.titulo.startsWith(T("Gerenciador de Programas")) &&
            !j.titulo.startsWith(T("Bandeja")))
            continue;
        l << j;
    }
    return l;
}

void KWin::acao(const QString &id, const QString &js) {
    const QString codigo = QStringLiteral("const ALVO = %1;\n"
                                          "for (const w of workspace.windowList()) {\n"
                                          "    if (w.internalId.toString() !== ALVO) continue;\n"
                                          "    %2\n"
                                          "}\n")
                               .arg(jsString(id), js);
    rodarScript(codigo, QStringLiteral("shell312-acao-%1").arg(++m_contador), false);
}

void KWin::alternar(const QString &id) {
    // como o painel do Plasma: o programa que está na frente minimiza; os outros vêm para a frente
    for (const JanelaKWin &j : std::as_const(m_janelas))
        if (j.id == id && !j.minimizada && id == m_ultimaAtiva) {
            minimizar(id);
            return;
        }
    ativar(id);
}

void KWin::ativar(const QString &id) {
    acao(id, QStringLiteral("w.minimized = false; workspace.activeWindow = w;"));
}
void KWin::minimizar(const QString &id) { acao(id, QStringLiteral("w.minimized = true;")); }
void KWin::maximizar(const QString &id) {
    acao(id, QStringLiteral("w.minimized = false; w.setMaximize(true, true); workspace.activeWindow = w;"));
}
void KWin::fechar(const QString &id) { acao(id, QStringLiteral("w.closeWindow();")); }

// Minimizar todas (menu da área de trabalho, Meta+D, Meta+'). O próprio script do KWin diz quais
// janelas minimizou (método D-Bus "minimizadas"), na ordem de empilhamento, para devolver igual.
void KWin::minimizarTodas() {
    m_minimizado = true;
    m_minimizadasPorMim.clear();
    m_relogioMinimizar.start();
    rodarScript(QStringLiteral(R"JS(
// compara pelo id: o KWin pode entregar objetos diferentes para a mesma área de trabalho
const ESTA_AREA = (w) => (w.onAllDesktops || w.desktops.some(d => d.id === workspace.currentDesktop.id)) &&
                         (w.activities.length === 0 || w.activities.indexOf(workspace.currentActivity) >= 0);
const ativa = workspace.activeWindow;
const ids = [];
for (const w of workspace.stackingOrder) {
    // só os programas abertos (nesta área de trabalho e atividade): as janelas do próprio Shell 3.12 ficam
    if (interessa(w) && w.pid !== PID && w.minimizable && !w.minimized && ESTA_AREA(w)) {
        ids.push(w.internalId.toString());
        w.minimized = true;
    }
}
callDBus("org.alexandreafz.Shell312", "/Shell312", "org.alexandreafz.Shell312", "minimizadas",
         JSON.stringify({ids: ids, ativa: ativa ? ativa.internalId.toString() : ""}));
)JS"),
                QStringLiteral("shell312-acao-%1").arg(++m_contador), false);
}

void KWin::registrarMinimizadas(const QStringList &ids, const QString &ativa) {
    m_minimizadasPorMim = ids;
    m_ativaAntes = ativa;
}

void KWin::alternarMinimizarTodas() {
    bool devolver = m_minimizado;
    // passado um tempo (o estado das janelas já chegou), se o usuário abriu alguma das minimizadas,
    // o próximo aperto minimiza tudo de novo, como o Meta+D
    if (devolver && m_relogioMinimizar.isValid() && m_relogioMinimizar.elapsed() > 1500) {
        for (const JanelaKWin &j : std::as_const(m_janelas))
            if (!j.minimizada && m_minimizadasPorMim.contains(j.id)) devolver = false;
    }
    if (!devolver) {
        minimizarTodas();
        return;
    }
    m_minimizado = false;
    QStringList js;
    for (const QString &id : std::as_const(m_minimizadasPorMim)) js << jsString(id);
    // na mesma ordem de empilhamento (a de cima volta por cima) e a que estava ativa fica ativa
    rodarScript(QStringLiteral("const IDS = [%1];\n"
                               "const ATIVA = %2;\n"
                               "const porId = {};\n"
                               "for (const w of workspace.windowList()) porId[w.internalId.toString()] = w;\n"
                               "for (const id of IDS) if (porId[id]) porId[id].minimized = false;\n"
                               "if (ATIVA && porId[ATIVA]) workspace.activeWindow = porId[ATIVA];\n")
                    .arg(js.join(QLatin1Char(',')), jsString(m_ativaAntes)),
                QStringLiteral("shell312-acao-%1").arg(++m_contador), false);
    m_minimizadasPorMim.clear();
}

void KWin::emCascata() {
    rodarScript(QStringLiteral(R"JS(
const area = workspace.clientArea(KWin.MaximizeArea, workspace.activeScreen, workspace.currentDesktop);
const passo = 26;
let i = 0;
const lista = workspace.stackingOrder.filter(w => interessa(w) && !w.minimized && w.moveable && w.resizeable);
for (const w of lista) {
    w.setMaximize(false, false);
    const largura = Math.round(area.width * 0.62), altura = Math.round(area.height * 0.62);
    let x = area.x + i * passo, y = area.y + i * passo;
    if (y + altura > area.y + area.height) { i = 0; x = area.x; y = area.y; }
    w.frameGeometry = {x: x, y: y, width: largura, height: altura};
    i++;
}
if (lista.length) workspace.activeWindow = lista[lista.length - 1];
)JS"),
                QStringLiteral("shell312-acao-%1").arg(++m_contador), false);
}

void KWin::ladoALado() {
    rodarScript(QStringLiteral(R"JS(
const area = workspace.clientArea(KWin.MaximizeArea, workspace.activeScreen, workspace.currentDesktop);
const lista = workspace.stackingOrder.filter(w => interessa(w) && !w.minimized && w.moveable && w.resizeable);
const n = lista.length;
if (n > 0) {
    const colunas = Math.ceil(Math.sqrt(n));
    const linhas = Math.ceil(n / colunas);
    for (let k = 0; k < n; k++) {
        const w = lista[k];
        w.setMaximize(false, false);
        const c = k % colunas, l = Math.floor(k / colunas);
        const nesta = (l === linhas - 1) ? (n - l * colunas) : colunas;
        const larg = Math.floor(area.width / nesta), alt = Math.floor(area.height / linhas);
        w.frameGeometry = {x: area.x + c * larg, y: area.y + l * alt, width: larg, height: alt};
    }
}
)JS"),
                QStringLiteral("shell312-acao-%1").arg(++m_contador), false);
}
