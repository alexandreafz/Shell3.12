// sessao.cpp
#include "sessao.h"
#include "traducao.h"

#include "config.h"
#include "estilo.h"

#include <KConfig>
#include <KConfigGroup>
#include <KSharedConfig>
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusInterface>
#include <QDBusReply>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QKeySequence>
#include <QProcess>
#include <QRegularExpression>
#include <QThread>
#include <QTimer>
#include <QSettings>
#include <QStandardPaths>

namespace {

const QString GRUPO_DECO = QStringLiteral("org.kde.kdecoration2");
const QStringList CHAVES = {QStringLiteral("library"),       QStringLiteral("theme"),
                            QStringLiteral("ButtonsOnLeft"), QStringLiteral("ButtonsOnRight"),
                            QStringLiteral("CloseOnDoubleClickOnMenu"), QStringLiteral("BorderSize"),
                            QStringLiteral("BorderSizeAuto")};

// A versão 0.2.8 punha a tecla Meta em kwinrc [ModifierOnlyShortcuts] (o KWin 6 não usa mais isso);
// o restaurar ainda limpa o que ela deixou.
const QString GRUPO_META = QStringLiteral("ModifierOnlyShortcuts");

QString arquivoRestaurar() { return Config::pasta() + QStringLiteral("/restaurar.ini"); }

bool servico(const QString &nome) {
    auto *i = QDBusConnection::sessionBus().interface();
    if (!i || !i->isServiceRegistered(nome)) return false;
    // na sessão Shell 3.12 o próprio shell312 pega "org.kde.plasmashell" (indicador de volume/brilho,
    // ver indicador.h): esse não é o plasmashell
    return i->servicePid(nome).value() != uint(QCoreApplication::applicationPid());
}

void reconfigurarKWin() {
    if (!servico(QStringLiteral("org.kde.KWin"))) return;
    QDBusInterface k(QStringLiteral("org.kde.KWin"), QStringLiteral("/KWin"), QStringLiteral("org.kde.KWin"));
    k.call(QStringLiteral("reconfigure"));
}

QString scriptPlasma(const QString &js) {
    if (!servico(QStringLiteral("org.kde.plasmashell"))) return {};
    QDBusInterface p(QStringLiteral("org.kde.plasmashell"), QStringLiteral("/PlasmaShell"),
                     QStringLiteral("org.kde.PlasmaShell"));
    QDBusReply<QString> r = p.call(QStringLiteral("evaluateScript"), js);
    return r.isValid() ? r.value().trimmed() : QString();
}

/** Põe as cores do esquema (Opções > Cores) nas propriedades "cor..." do Moldura312.qml. */
QByteArray comCores(const QString &arquivo, const QByteArray &dados) {
    using namespace Estilo;
    if (arquivo != QLatin1String("Moldura312.qml")) return dados;
    QString t = QString::fromUtf8(dados);
    const QList<QPair<QString, Elemento>> mapa = {
        {QStringLiteral("corTituloAtivo"), TituloAtivo},       {QStringLiteral("corTextoAtivo"), TextoTituloAtivo},
        {QStringLiteral("corTituloInativo"), TituloInativo},   {QStringLiteral("corTextoInativo"), TextoTituloInativo},
        {QStringLiteral("corBordaAtiva"), BordaAtiva},         {QStringLiteral("corBordaInativa"), BordaInativa},
        {QStringLiteral("corFace"), FaceBotao}};
    for (const auto &m : mapa) {
        const QRegularExpression re(QStringLiteral("(property color %1: )\"[^\"]*\"").arg(m.first));
        t.replace(re, QStringLiteral("\\1\"%1\"").arg(cor(m.second).name()));
    }
    return t.toUtf8();
}

const QString TEMA = QStringLiteral("shell312");
QString nomeKWin(const QString &nome) { return QStringLiteral("kwin4_decoration_qml_") + nome; }

/** Copia o tema de bordas (QML, dos recursos: res/kwin) com as cores do esquema para
 *  ~/.local/share/kwin/decorations/kwin4_decoration_qml_<TEMA>_<código> e devolve o nome usado.
 *  O código vem do conteúdo: o KWin guarda na memória o QML de um tema já carregado, então tema
 *  novo (outra versão do programa ou outras cores) precisa de outro nome para valer na hora.
 *  As cópias antigas são apagadas, menos a que o KWin está usando agora. */
QString instalarTema() {
    const QString raiz = QStringLiteral(":/kwin");
    QList<QPair<QString, QByteArray>> arquivos;
    QCryptographicHash hash(QCryptographicHash::Sha1);
    QDirIterator it(raiz, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString origem = it.next();
        QFile a(origem);
        if (!a.open(QIODevice::ReadOnly)) continue;
        const QString rel = origem.mid(raiz.size() + 1);
        const QByteArray dados = comCores(it.fileName(), a.readAll());
        arquivos << qMakePair(rel, dados);
        hash.addData(rel.toUtf8());
        hash.addData(dados);
    }
    const QString nome = TEMA + QLatin1Char('_') + QString::fromLatin1(hash.result().toHex().left(8));
    const QString base = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) +
                         QStringLiteral("/kwin/decorations/");
    const QString destino = base + nomeKWin(nome);
    for (const auto &[rel, conteudo] : std::as_const(arquivos)) {
        QByteArray dados = conteudo;
        if (rel == QLatin1String("metadata.json"))
            dados.replace(QStringLiteral("\"Id\": \"%1\"").arg(nomeKWin(TEMA)).toUtf8(),
                          QStringLiteral("\"Id\": \"%1\"").arg(nomeKWin(nome)).toUtf8());
        const QString alvo = destino + QLatin1Char('/') + rel;
        QDir().mkpath(QFileInfo(alvo).path());
        QFile b(alvo);
        if (b.open(QIODevice::ReadOnly) && b.readAll() == dados) continue;
        b.close();
        if (b.open(QIODevice::WriteOnly | QIODevice::Truncate)) b.write(dados);
    }
    // limpeza: cópias antigas (inclusive as de nome fixo das versões anteriores)
    const QString emUso = KConfigGroup(KSharedConfig::openConfig(QStringLiteral("kwinrc")), GRUPO_DECO).readEntry("theme", QString());
    const QStringList dirs = QDir(base).entryList({nomeKWin(TEMA) + QLatin1Char('*')}, QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QString &dir : dirs) {
        if (dir == nomeKWin(nome) || dir == emUso) continue;
        // só os nossos: TEMA, TEMA + "b" (versões anteriores) ou TEMA_<código>
        const QString resto = dir.mid(nomeKWin(TEMA).size());
        if (!(resto.isEmpty() || resto == QLatin1String("b") || resto.startsWith(QLatin1Char('_')))) continue;
        QDir(base + dir).removeRecursively();
    }
    return nome;
}

} // namespace

namespace {

// ---- Ctrl+F4 (fechar grupo no Gerenciador). No KDE ele costuma ser "Mudar para a área de
// trabalho 4"; o KWin pega a tecla antes. Durante o modo Shell 3.12 o atalho é tirado de quem o usa
// e devolvido ao sair (guardado em restaurar.ini, seção Atalho).
const int CTRL_F4 = QKeyCombination(Qt::CTRL | Qt::Key_F4).toCombined();
const QString ACEL = QStringLiteral("org.kde.kglobalaccel");

/** Tira "tecla" de quem a usa no KGlobalAccel, guardando o dono e as teclas dele em restaurar.ini
 *  (grupo "grupo") para devolver ao sair. */
void liberarTecla(QSettings &r, int tecla, const QString &grupo, bool guardar) {
    if (!servico(ACEL)) return;
    QDBusInterface a(ACEL, QStringLiteral("/kglobalaccel"), QStringLiteral("org.kde.KGlobalAccel"));
    QDBusReply<QStringList> dono = a.call(QStringLiteral("action"), tecla);
    if (!dono.isValid() || dono.value().size() < 4 || dono.value().at(0).isEmpty()) return;
    if (dono.value().at(0).startsWith(QLatin1String("shell312"))) return;
    QDBusReply<QList<int>> teclas = a.call(QStringLiteral("shortcut"), dono.value());
    if (!teclas.isValid()) return;
    if (guardar || !r.contains(grupo + QStringLiteral("/dono"))) {
        r.setValue(grupo + QStringLiteral("/dono"), dono.value());
        QVariantList l;
        for (int k : teclas.value()) l << k;
        r.setValue(grupo + QStringLiteral("/teclas"), l);
        r.sync();
    }
    QList<int> resto = teclas.value();
    resto.removeAll(tecla);
    a.call(QStringLiteral("setForeignShortcut"), dono.value(), QVariant::fromValue(resto));
}

void devolverTecla(QSettings &r, const QString &grupo) {
    const QStringList dono = r.value(grupo + QStringLiteral("/dono")).toStringList();
    if (dono.size() < 4) return;
    QList<int> teclas;
    for (const QVariant &v : r.value(grupo + QStringLiteral("/teclas")).toList()) teclas << v.toInt();
    if (servico(ACEL)) {
        QDBusInterface a(ACEL, QStringLiteral("/kglobalaccel"), QStringLiteral("org.kde.KGlobalAccel"));
        a.call(QStringLiteral("setForeignShortcut"), dono, QVariant::fromValue(teclas));
        return;
    }
    // sem o kglobalaccel (a sessão já terminou): grava direto no kglobalshortcutsrc
    KConfig k(QStringLiteral("kglobalshortcutsrc"));
    KConfigGroup g(&k, dono.at(0));
    QStringList campos = g.readEntry(dono.at(1), QString()).split(QLatin1Char(','));
    if (campos.isEmpty() || campos.first().isEmpty() && campos.size() == 1) return;
    QStringList ks;
    for (int t : teclas) ks << QKeySequence(t).toString(QKeySequence::PortableText);
    campos[0] = ks.isEmpty() ? QStringLiteral("none") : ks.join(QLatin1Char('\t'));
    g.writeEntry(dono.at(1), campos.join(QLatin1Char(',')));
    k.sync();
}

void liberarCtrlF4(QSettings &r, bool guardar) { liberarTecla(r, CTRL_F4, T("Atalho"), guardar); }
void devolverCtrlF4(QSettings &r) { devolverTecla(r, T("Atalho")); }

// ---- tecla Meta (Meta) sozinha. No Plasma 6 ela é um atalho global comum do plasmashell
// ("activate application launcher"). Durante o modo Shell 3.12 vira um atalho do shell312, que mostra o
// Gerenciador de Programas (o aviso chega pelo sinal globalShortcutPressed, ver main.cpp).
const int TECLA_META = Qt::Key_Meta;
const QString COMPONENTE = QStringLiteral("shell312");
QStringList idAcao(const QString &acao, const QString &nome) {
    return {COMPONENTE, acao, QStringLiteral("Shell 3.12 Shell"), nome};
}
const QStringList ID_META = idAcao(QStringLiteral("mostrar-gerenciador"), T("Mostrar o Gerenciador de Programas"));
// Meta+1..4: trocar de área de trabalho (no Plasma são "ativar entrada N do gerenciador de tarefas")
int teclaArea(int n) { return QKeyCombination(Qt::META, Qt::Key(Qt::Key_0 + n)).toCombined(); }
const int TECLA_META_D = QKeyCombination(Qt::META, Qt::Key_D).toCombined();
const int TECLA_META_APOSTROFO = QKeyCombination(Qt::META, Qt::Key_Apostrophe).toCombined(); // Meta+'
const QStringList ID_META_D = idAcao(QStringLiteral("minimizar-todas"), T("Minimizar/restaurar as janelas"));
QStringList idArea(int n) {
    return idAcao(QStringLiteral("area-%1").arg(n), T("Ir para a área de trabalho %1").arg(n));
}

/** Registra uma ação do shell312 no KGlobalAccel com a tecla dada (o aviso chega pelo sinal
 *  globalShortcutPressed de /component/shell312, ver main.cpp). */
void registrarAcao(const QStringList &id, const QList<int> &teclas) {
    if (!servico(ACEL)) return;
    QDBusInterface a(ACEL, QStringLiteral("/kglobalaccel"), QStringLiteral("org.kde.KGlobalAccel"));
    a.call(QStringLiteral("doRegister"), id);
    // 2 = SetPresent, 4 = NoAutoloading (usa estas teclas, não as gravadas)
    a.call(QStringLiteral("setShortcut"), id, QVariant::fromValue(teclas), uint(2 | 4));
}
void registrarAcao(const QStringList &id, int tecla) { registrarAcao(id, QList<int>{tecla}); }

void soltarAcao(const QStringList &id) {
    if (!servico(ACEL)) return;
    QDBusInterface a(ACEL, QStringLiteral("/kglobalaccel"), QStringLiteral("org.kde.KGlobalAccel"));
    a.call(QStringLiteral("setShortcut"), id, QVariant::fromValue(QList<int>{}), uint(2 | 4));
    a.call(QStringLiteral("unregister"), id.at(0), id.at(1));
}

void registrarMeta() { registrarAcao(ID_META, TECLA_META); }
void soltarMeta() { soltarAcao(ID_META); }

/** Devolve FocusPolicy/DelayFocusInterval guardados por aplicarFoco. false = não havia nada guardado. */
bool devolverFoco(QSettings &r, KConfigGroup &w) {
    bool algum = false;
    for (const QString &k : {QStringLiteral("FocusPolicy"), QStringLiteral("DelayFocusInterval")}) {
        if (r.contains(QStringLiteral("Foco/") + k)) {
            w.writeEntry(k, r.value(QStringLiteral("Foco/") + k).toString());
            algum = true;
        } else if (r.value(QStringLiteral("FocoAusente/") + k).toBool()) {
            w.deleteEntry(k);
            algum = true;
        }
    }
    // versão 0.1.20 / 0.2.14 guardava só a política em Foco/valor ou Foco/ausente
    if (r.contains(QStringLiteral("Foco/valor"))) { w.writeEntry("FocusPolicy", r.value(QStringLiteral("Foco/valor")).toString()); algum = true; }
    else if (r.value(QStringLiteral("Foco/ausente")).toBool()) { w.deleteEntry("FocusPolicy"); algum = true; }
    r.remove(QStringLiteral("Foco"));
    r.remove(QStringLiteral("FocoAusente"));
    return algum;
}

} // namespace

namespace Sessao {

void entrar() {
    const Config &c = Config::instancia();
    QSettings r(arquivoRestaurar(), QSettings::IniFormat);
    const bool jaGuardado = r.value(QStringLiteral("Estado/ativo")).toBool();

    KConfig kwinrc(QStringLiteral("kwinrc"));
    KConfigGroup g(&kwinrc, GRUPO_DECO);
    if (!jaGuardado) {
        r.remove(QString());
        for (const QString &k : CHAVES) {
            if (g.hasKey(k)) r.setValue(QStringLiteral("kwinrc/") + k, g.readEntry(k));
            else r.setValue(QStringLiteral("kwinrc_ausente/") + k, true);
        }
        if (c.ocultarPaineis && !modoSessao()) {
            const QString estado = scriptPlasma(QStringLiteral(
                "print(JSON.stringify(panels().map(function(p){ return p.hiding; })))"));
            if (!estado.isEmpty()) r.setValue(QStringLiteral("Plasma/paineis"), estado);
        }
        r.setValue(QStringLiteral("Estado/bordas"), c.bordas312);
        r.setValue(QStringLiteral("Estado/ativo"), true);
        r.sync();
    }
    liberarCtrlF4(r, !jaGuardado);
    // tecla Meta sozinha: sai do plasmashell (menu) e passa a mostrar o Gerenciador de Programas
    liberarTecla(r, TECLA_META, QStringLiteral("AtalhoMeta"), !jaGuardado);
    registrarMeta();
    for (int n = 1; n <= 4; ++n) {
        liberarTecla(r, teclaArea(n), QStringLiteral("AtalhoArea%1").arg(n), !jaGuardado);
        registrarAcao(idArea(n), teclaArea(n));
    }
    // Meta+D: no KWin é "Espiar área de trabalho", que esconde também a área de trabalho do Shell 3.12
    // (tela preta, sem o plasmashell). Durante o modo: minimiza/restaura as janelas dos programas.
    liberarTecla(r, TECLA_META_D, QStringLiteral("AtalhoMetaD"), !jaGuardado);
    liberarTecla(r, TECLA_META_APOSTROFO, QStringLiteral("AtalhoMetaApostrofo"), !jaGuardado); // Meta+' faz o mesmo
    registrarAcao(ID_META_D, QList<int>{TECLA_META_D, TECLA_META_APOSTROFO});
    if (c.focoMouse) {
        r.sync();
        aplicarFoco(true);
    }

    if (c.bordas312) {
        const QString nome = instalarTema();
        g.writeEntry("library", QStringLiteral("org.kde.kwin.aurorae"));
        g.writeEntry("theme", nomeKWin(nome));
        g.writeEntry("ButtonsOnLeft", QStringLiteral("M"));
        g.writeEntry("ButtonsOnRight", QStringLiteral("IA"));
        g.writeEntry("CloseOnDoubleClickOnMenu", true);
        g.writeEntry("BorderSize", QStringLiteral("Normal"));
        g.writeEntry("BorderSizeAuto", false);
        kwinrc.sync();
        reconfigurarKWin();
        // O KWin troca o tema sem esperar: uma janela que aparece nesse meio tempo (o Gerenciador de
        // Programas abre logo depois) ficava com a borda antiga (Breeze). Pedir de novo redesenha todas.
        QTimer::singleShot(2500, [] { reconfigurarKWin(); });
    }
    if (c.ocultarPaineis && !modoSessao())
        scriptPlasma(QStringLiteral("panels().forEach(function(p){ p.hiding = 'autohide'; })"));
}

bool modoSessao() {
    // o script da sessão (shell312-sessao) cria esta marca antes de iniciar o Plasma
    QString base = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    if (base.isEmpty()) return false;
    return QFile::exists(base + QStringLiteral("/shell312-sessao"));
}

void encerrarSessao() {
    QDBusMessage m = QDBusMessage::createMethodCall(QStringLiteral("org.kde.Shutdown"), QStringLiteral("/Shutdown"),
                                                    QStringLiteral("org.kde.Shutdown"), QStringLiteral("logout"));
    QDBusConnection::sessionBus().call(m, QDBus::Block, 5000);
}

bool plasmaAberto() { return servico(QStringLiteral("org.kde.plasmashell")); }

void fecharPlasma() {
    if (!plasmaAberto()) return;
    QSettings r(arquivoRestaurar(), QSettings::IniFormat);
    // painéis de volta ao estado original antes de fechar (o plasmashell grava isso ao sair)
    const QString paineis = r.value(QStringLiteral("Plasma/paineis")).toString();
    if (paineis.startsWith(QLatin1Char('['))) {
        scriptPlasma(QStringLiteral("var v = %1; panels().forEach(function(p, i){ if (i < v.length) p.hiding = v[i]; })")
                         .arg(paineis));
        QThread::msleep(500);
    }
    r.remove(QStringLiteral("Plasma/paineis"));
    r.setValue(QStringLiteral("Plasma/fechado"), true);
    r.sync();
    QProcess::startDetached(QStringLiteral("kquitapp6"), {QStringLiteral("plasmashell")});
}

void abrirPlasma() {
    {
        QSettings r(arquivoRestaurar(), QSettings::IniFormat);
        r.remove(QStringLiteral("Plasma/fechado"));
        r.sync();
        if (r.allKeys().isEmpty()) QFile::remove(arquivoRestaurar());
    }
    if (!plasmaAberto()) QProcess::startDetached(QStringLiteral("kstart"), {QStringLiteral("plasmashell")});
}

bool restaurarPendente() {
    QSettings r(arquivoRestaurar(), QSettings::IniFormat);
    const bool plasmaFechado = r.value(QStringLiteral("Plasma/fechado")).toBool();
    if (!r.value(QStringLiteral("Estado/ativo")).toBool()) {
        if (!plasmaFechado) return false;
        abrirPlasma();
        return true;
    }

    if (r.value(QStringLiteral("Estado/bordas"), true).toBool()) {
        KConfig kwinrc(QStringLiteral("kwinrc"));
        KConfigGroup g(&kwinrc, GRUPO_DECO);
        for (const QString &k : CHAVES) {
            if (r.contains(QStringLiteral("kwinrc/") + k))
                g.writeEntry(k, r.value(QStringLiteral("kwinrc/") + k).toString());
            else if (r.value(QStringLiteral("kwinrc_ausente/") + k).toBool())
                g.deleteEntry(k);
        }
        kwinrc.sync();
        reconfigurarKWin();
    }
    devolverCtrlF4(r);
    {
        KConfig kwinrc(QStringLiteral("kwinrc"));
        KConfigGroup w(&kwinrc, QStringLiteral("Windows"));
        if (devolverFoco(r, w)) {
            kwinrc.sync();
            reconfigurarKWin();
        }
    }
    soltarMeta();
    devolverTecla(r, QStringLiteral("AtalhoMeta"));
    for (int n = 1; n <= 4; ++n) {
        soltarAcao(idArea(n));
        devolverTecla(r, QStringLiteral("AtalhoArea%1").arg(n));
    }
    soltarAcao(ID_META_D);
    devolverTecla(r, QStringLiteral("AtalhoMetaD"));
    devolverTecla(r, QStringLiteral("AtalhoMetaApostrofo"));
    if (r.contains(QStringLiteral("Meta/valor")) || r.value(QStringLiteral("Meta/ausente")).toBool()) {
        KConfig kwinrc(QStringLiteral("kwinrc"));
        KConfigGroup m(&kwinrc, GRUPO_META);
        if (r.contains(QStringLiteral("Meta/valor"))) m.writeEntry("Meta", r.value(QStringLiteral("Meta/valor")).toString());
        else m.deleteEntry("Meta");
        kwinrc.sync();
        reconfigurarKWin();
    }
    const QString paineis = r.value(QStringLiteral("Plasma/paineis")).toString();
    if (!paineis.isEmpty())
        scriptPlasma(QStringLiteral("var v = %1; panels().forEach(function(p, i){ if (i < v.length) p.hiding = v[i]; })")
                         .arg(paineis));
    r.clear();
    r.sync();
    QFile::remove(arquivoRestaurar());
    if (plasmaFechado) abrirPlasma();
    return true;
}

void sair() { restaurarPendente(); }

void desligarComputador() {
    QDBusMessage m = QDBusMessage::createMethodCall(QStringLiteral("org.kde.Shutdown"), QStringLiteral("/Shutdown"),
                                                    QStringLiteral("org.kde.Shutdown"), QStringLiteral("logoutAndShutdown"));
    QDBusConnection::sessionBus().call(m, QDBus::Block, 5000);
}

void atualizarCores() {
    QSettings r(arquivoRestaurar(), QSettings::IniFormat);
    if (!r.value(QStringLiteral("Estado/ativo")).toBool() || !r.value(QStringLiteral("Estado/bordas")).toBool()) return;
    const QString nome = instalarTema(); // cores novas = nome novo (ver instalarTema)
    KConfig kwinrc(QStringLiteral("kwinrc"));
    KConfigGroup g(&kwinrc, GRUPO_DECO);
    g.writeEntry("theme", nomeKWin(nome));
    kwinrc.sync();
    reconfigurarKWin();
}

void aplicarFoco(bool ligar) {
    QSettings r(arquivoRestaurar(), QSettings::IniFormat);
    if (!r.value(QStringLiteral("Estado/ativo")).toBool()) return; // fora do modo: vale na próxima vez
    KConfig kwinrc(QStringLiteral("kwinrc"));
    KConfigGroup w(&kwinrc, QStringLiteral("Windows"));
    // só a política; o atraso do KWin (DelayFocusInterval, 300 ms) fica como o usuário tem
    // (a versão 0.1.22 / 0.2.16 zerava o atraso; devolverFoco ainda devolve o valor guardado por ela)
    const QStringList chaves = {QStringLiteral("FocusPolicy")};
    if (ligar) {
        if (!r.value(QStringLiteral("Foco/guardado")).toBool()) {
            for (const QString &k : chaves) {
                if (w.hasKey(k)) r.setValue(QStringLiteral("Foco/") + k, w.readEntry(k, QString()));
                else r.setValue(QStringLiteral("FocoAusente/") + k, true);
            }
            r.setValue(QStringLiteral("Foco/guardado"), true);
            r.sync();
        }
        w.writeEntry("FocusPolicy", QStringLiteral("FocusFollowsMouse"));
    } else {
        if (!devolverFoco(r, w)) return;
    }
    kwinrc.sync();
    reconfigurarKWin();
}

} // namespace Sessao
