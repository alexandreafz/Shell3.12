// programas.cpp
#include "programas.h"
#include "traducao.h"

#include "config.h"

#include <algorithm>

#include <KApplicationTrader>
#include <KIO/ApplicationLauncherJob>
#include <KIO/CommandLauncherJob>
#include <KService>
#include <QApplication>
#include <QCollator>
#include <QFileInfo>
#include <QMessageBox>
#include <QSettings>
#include <QSet>
#include <KConfig>
#include <KConfigGroup>
#include <QFile>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QUuid>

namespace {

struct Principal {
    const char *desktop;
    const char *nome;
};
// Grupo "Principal"
const Principal PRINCIPAL[] = {
    // gerenciador de arquivos clássico, se houver um instalado (só entra o primeiro que existir)
    {"shell312-arquivos.desktop", "Gerenciador de Arquivos"},
    {"winfile-qt.desktop", "Gerenciador de Arquivos"},
    {"systemsettings.desktop", "Painel de Controle"},
    {"org.kde.konsole.desktop", "Konsole"},
    {"org.kde.dolphin.desktop", "Dolphin"},
    {"org.kde.plasma-systemmonitor.desktop", "Monitor do Sistema"},
    {"org.kde.discover.desktop", "Instalar Programas"},
};

struct Regra {
    const char *grupo;
    QStringList categorias;
};
const QList<Regra> &regras() {
    static const QList<Regra> r = {
        {"Jogos", {QStringLiteral("Game")}},
        {"Escritório", {QStringLiteral("Office")}},
        {"Gráficos", {QStringLiteral("Graphics")}},
        {"Multimídia", {QStringLiteral("AudioVideo"), QStringLiteral("Audio"), QStringLiteral("Video")}},
        {"Desenvolvimento", {QStringLiteral("Development")}},
        {"Internet", {QStringLiteral("Network"), QStringLiteral("WebBrowser"), QStringLiteral("Email")}},
        {"Educação", {QStringLiteral("Education"), QStringLiteral("Science")}},
        {"Sistema", {QStringLiteral("Settings"), QStringLiteral("System")}},
        {"Acessórios", {QStringLiteral("Utility"), QStringLiteral("Accessibility"), QStringLiteral("TextEditor")}},
    };
    return r;
}
// ordem dos grupos na tela
const QStringList ORDEM = {T("Principal"), T("Acessórios"), T("Internet"),
                           T("Escritório"), T("Gráficos"), T("Multimídia"),
                           T("Jogos"), T("Educação"), T("Desenvolvimento"),
                           T("Sistema"), T("Outros")};

QString grupoDe(const KService::Ptr &s) {
    const QStringList cats = s->categories();
    for (const Regra &r : regras())
        for (const QString &c : r.categorias)
            if (cats.contains(c)) return T(r.grupo);
    return T("Outros");
}

bool interessa(const KService::Ptr &s) {
    if (!s || !s->isApplication() || s->noDisplay() || !s->showInCurrentDesktop()) return false;
    if (s->desktopEntryName() == QLatin1String("shell312") || s->desktopEntryName() == QLatin1String("shell312-gerenciador")) return false;
    if (s->exec().isEmpty()) return false;
    return true;
}

ItemPrograma itemDe(const KService::Ptr &s, const QString &nome = {}) {
    ItemPrograma i;
    i.nome = nome.isEmpty() ? s->name() : nome;
    i.desktop = s->storageId();
    i.icone = s->icon();
    return i;
}

void ordenar(QList<ItemPrograma> &l) {
    QCollator col;
    col.setCaseSensitivity(Qt::CaseInsensitive);
    std::sort(l.begin(), l.end(), [&](const ItemPrograma &a, const ItemPrograma &b) { return col.compare(a.nome, b.nome) < 0; });
}

ItemPrograma itemCores() {
    ItemPrograma it;
    it.nome = T("Cores");
    it.comando = COMANDO_CORES;
    it.icone = QStringLiteral(":/ico/cores.svg");
    return it;
}

bool ehCores(const ItemPrograma &it) { return it.comando == COMANDO_CORES; }

void avisar(const QString &msg) {
    QMessageBox::warning(QApplication::activeWindow(), T("Gerenciador de Programas"), msg);
}

} // namespace

QIcon ItemPrograma::iconeQt() const {
    QIcon ic;
    if (!icone.isEmpty())
        ic = ((icone.startsWith(QLatin1Char('/')) || icone.startsWith(QLatin1String(":/"))) && QFileInfo::exists(icone))
                 ? QIcon(icone)
                 : QIcon::fromTheme(icone);
    if (ic.isNull() && !desktop.isEmpty()) {
        if (KService::Ptr s = KService::serviceByStorageId(desktop)) ic = QIcon::fromTheme(s->icon());
    }
    if (ic.isNull()) ic = QIcon::fromTheme(QStringLiteral("application-x-executable"));
    return ic;
}

QString ItemPrograma::executar() const {
    if (!comando.trimmed().isEmpty()) return Programas::executarComando(comando, pasta);
    return Programas::executarDesktop(desktop);
}

namespace Programas {

QString executarDesktop(const QString &id) {
    KService::Ptr s = KService::serviceByStorageId(id);
    if (!s) return T("Não foi possível encontrar o programa “%1”.\n\n"
                                  "Talvez ele tenha sido desinstalado. Use Arquivo > Propriedades para corrigir o item.")
            .arg(id);
    auto *job = new KIO::ApplicationLauncherJob(s);
    QObject::connect(job, &KJob::result, [](KJob *j) {
        if (j->error()) avisar(j->errorString());
    });
    job->start();
    return {};
}

QString executarComando(const QString &linha, const QString &pasta) {
    if (linha.trimmed().isEmpty()) return T("Digite uma linha de comando.");
    auto *job = new KIO::CommandLauncherJob(linha);
    if (!pasta.isEmpty()) job->setWorkingDirectory(pasta);
    QObject::connect(job, &KJob::result, [](KJob *j) {
        if (j->error()) avisar(j->errorString());
    });
    job->start();
    return {};
}

QList<ItemPrograma> favoritosPlasma() {
    // 1) qual menu Kickoff está num painel (cada um tem sua própria lista)
    KConfig applets(QStringLiteral("plasma-org.kde.plasma.desktop-appletsrc"), KConfig::SimpleConfig);
    QString instancia;
    const KConfigGroup conts(&applets, QStringLiteral("Containments"));
    for (const QString &c : conts.groupList()) {
        const KConfigGroup cont = conts.group(c);
        const bool painel = cont.readEntry("plugin", QString()) == QLatin1String("org.kde.panel");
        const KConfigGroup aps = cont.group(QStringLiteral("Applets"));
        for (const QString &a : aps.groupList()) {
            const QString plugin = aps.group(a).readEntry("plugin", QString());
            if (plugin == QLatin1String("org.kde.plasma.kickoff") || plugin == QLatin1String("org.kde.plasma.kicker")) {
                if (painel || instancia.isEmpty()) instancia = a;
            }
        }
        if (painel && !instancia.isEmpty()) break;
    }
    // 2) atividade atual
    KConfig atividades(QStringLiteral("kactivitymanagerdrc"), KConfig::SimpleConfig);
    const QString atividade = KConfigGroup(&atividades, QStringLiteral("main")).readEntry("currentActivity", QString());

    // 3) ordem do menu (kactivitymanagerd-statsrc)
    QStringList ordem;
    KConfig stats(QStringLiteral("kactivitymanagerd-statsrc"), KConfig::SimpleConfig);
    for (const QString &suf : {atividade, QStringLiteral("global")}) {
        if (suf.isEmpty() || instancia.isEmpty() || !ordem.isEmpty()) continue;
        const KConfigGroup g(&stats, QStringLiteral("Favorites-org.kde.plasma.kickoff.favorites.instance-%1-%2").arg(instancia, suf));
        ordem = g.readEntry("ordering", QStringList());
    }

    // 4) o que está marcado como favorito (banco do kactivitymanagerd), na atividade atual ou em todas
    QStringList marcados;
    const QString banco = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) +
                          QStringLiteral("/kactivitymanagerd/resources/database");
    if (QFile::exists(banco)) {
        const QString conexao = QStringLiteral("shell312-favoritos-") + QUuid::createUuid().toString(QUuid::Id128);
        {
            QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), conexao);
            db.setDatabaseName(banco);
            db.setConnectOptions(QStringLiteral("QSQLITE_OPEN_READONLY"));
            if (db.open()) {
                QSqlQuery q(db);
                q.prepare(QStringLiteral("SELECT targettedResource FROM ResourceLink WHERE initiatingAgent = "
                                         "'org.kde.plasma.favorites.applications' AND (usedActivity = ':global' OR usedActivity = ?)"));
                q.addBindValue(atividade);
                if (q.exec())
                    while (q.next()) marcados << q.value(0).toString();
                db.close();
            }
        }
        QSqlDatabase::removeDatabase(conexao);
    }

    QStringList lista;
    for (const QString &r : std::as_const(ordem))
        if (marcados.isEmpty() || marcados.contains(r)) lista << r;
    QStringList resto;
    for (const QString &r : std::as_const(marcados))
        if (!lista.contains(r) && !resto.contains(r)) resto << r;
    std::sort(resto.begin(), resto.end());
    lista << resto;

    if (qEnvironmentVariableIsSet("SHELL312_DEBUG"))
        qInfo("shell312: %s", qPrintable(T("favoritos: kickoff=%1 atividade=%2 ordem=%3 marcados=%4")
                                            .arg(instancia, atividade).arg(ordem.size()).arg(marcados.size())));
    QList<ItemPrograma> itens;
    QSet<QString> vistos;
    for (QString r : std::as_const(lista)) {
        if (!r.startsWith(QLatin1String("applications:"))) continue; // só programas (não arquivos)
        r = r.mid(13);
        KService::Ptr s = KService::serviceByStorageId(r);
        if (!s) s = KService::serviceByStorageId(r + QStringLiteral(".desktop"));
        if (!s || vistos.contains(s->storageId())) continue; // programa desinstalado ou repetido
        vistos << s->storageId();
        itens << itemDe(s);
    }
    if (qEnvironmentVariableIsSet("SHELL312_DEBUG")) qInfo("shell312: %s", qPrintable(T("favoritos: %1 programa(s)").arg(itens.size())));
    return itens;
}

QList<GrupoProgramas> gruposPadrao() {
    QMap<QString, GrupoProgramas> mapa;
    QSet<QString> usados;
    GrupoProgramas principal;
    principal.nome = T("Principal");
    for (const Principal &p : PRINCIPAL) {
        KService::Ptr s = KService::serviceByStorageId(QString::fromLatin1(p.desktop));
        if (!s) continue;
        const QString nome = T(p.nome);
        if (std::any_of(principal.itens.cbegin(), principal.itens.cend(),
                        [&nome](const ItemPrograma &i) { return i.nome == nome; }))
            continue;
        principal.itens << itemDe(s, nome);
        usados << s->storageId();
        if (qstrcmp(p.desktop, "systemsettings.desktop") == 0) principal.itens << itemCores();
    }
    if (std::none_of(principal.itens.cbegin(), principal.itens.cend(), ehCores)) principal.itens << itemCores();
    mapa.insert(principal.nome, principal);

    const KService::List todos = KApplicationTrader::query([](const KService::Ptr &) { return true; });
    for (const KService::Ptr &s : todos) {
        if (!interessa(s) || usados.contains(s->storageId())) continue;
        usados << s->storageId();
        const QString g = grupoDe(s);
        mapa[g].nome = g;
        mapa[g].itens << itemDe(s);
    }
    QList<GrupoProgramas> l;
    for (const QString &nome : ORDEM) {
        if (!mapa.contains(nome)) continue;
        GrupoProgramas g = mapa.value(nome);
        if (nome != QLatin1String("Principal")) ordenar(g.itens);
        g.estado = (nome == T("Principal") || nome == T("Acessórios")) ? 0 : 1;
        l << g;
    }
    return l;
}

QList<QPair<QString, ItemPrograma>> novosProgramas(const QList<GrupoProgramas> &grupos) {
    QSet<QString> ja;
    for (const GrupoProgramas &g : grupos)
        for (const ItemPrograma &i : g.itens)
            if (!i.desktop.isEmpty()) ja << i.desktop;
    QList<QPair<QString, ItemPrograma>> l;
    const KService::List todos = KApplicationTrader::query([](const KService::Ptr &) { return true; });
    for (const KService::Ptr &s : todos) {
        if (!interessa(s) || ja.contains(s->storageId())) continue;
        ja << s->storageId();
        l << qMakePair(grupoDe(s), itemDe(s));
    }
    return l;
}

static QString arquivo() { return Config::pasta() + QStringLiteral("/grupos.ini"); }

QList<GrupoProgramas> carregar(bool *existia) {
    QSettings s(arquivo(), QSettings::IniFormat);
    const int n = s.beginReadArray(QStringLiteral("Grupos"));
    QList<GrupoProgramas> l;
    for (int i = 0; i < n; ++i) {
        s.setArrayIndex(i);
        GrupoProgramas g;
        g.nome = s.value(QStringLiteral("nome")).toString();
        g.geometria = s.value(QStringLiteral("geometria")).toRect();
        g.estado = s.value(QStringLiteral("estado")).toInt();
        g.posIcone = s.value(QStringLiteral("posIcone"), QPoint(-1, -1)).toPoint();
        g.favoritos = s.value(QStringLiteral("favoritos"), false).toBool();
        const int m = s.beginReadArray(QStringLiteral("itens"));
        for (int j = 0; j < m; ++j) {
            s.setArrayIndex(j);
            ItemPrograma it;
            it.nome = s.value(QStringLiteral("nome")).toString();
            it.desktop = s.value(QStringLiteral("desktop")).toString();
            it.comando = s.value(QStringLiteral("comando")).toString();
            it.icone = s.value(QStringLiteral("icone")).toString();
            it.pasta = s.value(QStringLiteral("pasta")).toString();
            it.pos = s.value(QStringLiteral("pos"), QPoint(-1, -1)).toPoint();
            g.itens << it;
        }
        s.endArray();
        l << g;
    }
    s.endArray();
    if (existia) *existia = n > 0;
    // versões anteriores à 0.1.14 não tinham o item "Cores" no grupo Principal (põe uma vez só)
    if (n > 0 && !s.value(QStringLiteral("Versao/itemCores"), false).toBool()) {
        bool tem = false;
        for (const GrupoProgramas &g : l)
            tem = tem || std::any_of(g.itens.cbegin(), g.itens.cend(), ehCores);
        if (!tem)
            for (GrupoProgramas &g : l) {
                if (g.nome != T("Principal")) continue;
                int pos = g.itens.size();
                for (int i = 0; i < g.itens.size(); ++i)
                    if (g.itens[i].desktop == QLatin1String("systemsettings.desktop")) pos = i + 1;
                g.itens.insert(pos, itemCores());
                break;
            }
        s.setValue(QStringLiteral("Versao/itemCores"), true);
    }
    return l;
}

void salvar(const QList<GrupoProgramas> &grupos) {
    QSettings s(arquivo(), QSettings::IniFormat);
    s.clear();
    s.setValue(QStringLiteral("Versao/itemCores"), true);
    s.beginWriteArray(QStringLiteral("Grupos"), grupos.size());
    for (int i = 0; i < grupos.size(); ++i) {
        const GrupoProgramas &g = grupos[i];
        s.setArrayIndex(i);
        s.setValue(QStringLiteral("nome"), g.nome);
        s.setValue(QStringLiteral("geometria"), g.geometria);
        s.setValue(QStringLiteral("estado"), g.estado);
        s.setValue(QStringLiteral("posIcone"), g.posIcone);
        if (g.favoritos) s.setValue(QStringLiteral("favoritos"), true);
        s.beginWriteArray(QStringLiteral("itens"), g.itens.size());
        for (int j = 0; j < g.itens.size(); ++j) {
            const ItemPrograma &it = g.itens[j];
            s.setArrayIndex(j);
            s.setValue(QStringLiteral("nome"), it.nome);
            s.setValue(QStringLiteral("desktop"), it.desktop);
            s.setValue(QStringLiteral("comando"), it.comando);
            s.setValue(QStringLiteral("icone"), it.icone);
            s.setValue(QStringLiteral("pasta"), it.pasta);
            s.setValue(QStringLiteral("pos"), it.pos);
        }
        s.endArray();
    }
    s.endArray();
    s.sync();
}

} // namespace Programas
