// sni.cpp
#include "sni.h"
#include "traducao.h"

#include <QActionGroup>
#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusInterface>
#include <QDBusMetaType>
#include <QDBusPendingCallWatcher>
#include <QDBusReply>
#include <QDBusServiceWatcher>
#include <QDBusVariant>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QImage>
#include <QMenu>
#include <QPainter>
#include <QPixmap>
#include <QtEndian>

namespace {
const QString OBSERVADOR = QStringLiteral("org.kde.StatusNotifierWatcher");
const QString CAMINHO_OBS = QStringLiteral("/StatusNotifierWatcher");

void registrarTipos() {
    static bool feito = false;
    if (feito) return;
    feito = true;
    qDBusRegisterMetaType<PixmapSni>();
    qDBusRegisterMetaType<QList<PixmapSni>>();
    qDBusRegisterMetaType<DicaSni>();
}

QImage imagemDe(const PixmapSni &p) {
    if (p.largura <= 0 || p.altura <= 0 || p.dados.size() < p.largura * p.altura * 4) return {};
    QImage img(p.largura, p.altura, QImage::Format_ARGB32);
    const quint32 *orig = reinterpret_cast<const quint32 *>(p.dados.constData());
    for (int y = 0; y < p.altura; ++y) {
        quint32 *linha = reinterpret_cast<quint32 *>(img.scanLine(y));
        for (int x = 0; x < p.largura; ++x) linha[x] = qFromBigEndian(orig[y * p.largura + x]);
    }
    return img;
}

template <typename T> T valor(const QVariantMap &m, const char *chave) {
    const QVariant v = m.value(QLatin1String(chave));
    if (v.canConvert<QDBusArgument>()) return qdbus_cast<T>(v.value<QDBusArgument>());
    return v.value<T>();
}
} // namespace

// ------------------------------------------------------------ (de)serialização

QDBusArgument &operator<<(QDBusArgument &a, const PixmapSni &p) {
    a.beginStructure();
    a << p.largura << p.altura << p.dados;
    a.endStructure();
    return a;
}
const QDBusArgument &operator>>(const QDBusArgument &a, PixmapSni &p) {
    a.beginStructure();
    a >> p.largura >> p.altura >> p.dados;
    a.endStructure();
    return a;
}
QDBusArgument &operator<<(QDBusArgument &a, const DicaSni &d) {
    a.beginStructure();
    a << d.icone << d.pixmaps << d.titulo << d.texto;
    a.endStructure();
    return a;
}
const QDBusArgument &operator>>(const QDBusArgument &a, DicaSni &d) {
    a.beginStructure();
    a >> d.icone >> d.pixmaps >> d.titulo >> d.texto;
    a.endStructure();
    return a;
}

// ============================================================ ItemSni

ItemSni::ItemSni(const QString &registro, QObject *parent) : QObject(parent), m_registro(registro) {
    registrarTipos();
    // "serviço/caminho" ou só "serviço" (caminho padrão /StatusNotifierItem)
    const int barra = registro.indexOf(QLatin1Char('/'));
    if (barra > 0) {
        m_servico = registro.left(barra);
        m_caminho = registro.mid(barra);
    } else {
        m_servico = registro;
        m_caminho = QStringLiteral("/StatusNotifierItem");
    }
    m_interface = QStringLiteral("org.kde.StatusNotifierItem");
    m_dono = m_servico;
    if (!m_servico.startsWith(QLatin1Char(':'))) {
        QDBusReply<QString> d = QDBusConnection::sessionBus().interface()->serviceOwner(m_servico);
        if (d.isValid()) m_dono = d.value();
    }
    m_atraso.setSingleShot(true);
    m_atraso.setInterval(80);
    connect(&m_atraso, &QTimer::timeout, this, &ItemSni::atualizar);

    QDBusConnection bus = QDBusConnection::sessionBus();
    for (const char *sinal : {"NewIcon", "NewAttentionIcon", "NewOverlayIcon", "NewTitle", "NewToolTip", "NewMenu"})
        bus.connect(m_servico, m_caminho, m_interface, QLatin1String(sinal), this, SLOT(agendarAtualizacao()));
    bus.connect(m_servico, m_caminho, m_interface, QStringLiteral("NewStatus"), this, SLOT(novoStatus(QString)));
    atualizar();
}

void ItemSni::agendarAtualizacao() { m_atraso.start(); }

void ItemSni::novoStatus(const QString &s) {
    m_status = s;
    emit mudou();
}

void ItemSni::atualizar() {
    QDBusMessage m = QDBusMessage::createMethodCall(m_servico, m_caminho, QStringLiteral("org.freedesktop.DBus.Properties"),
                                                    QStringLiteral("GetAll"));
    m << m_interface;
    auto *w = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(m, 4000), this);
    connect(w, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        QDBusPendingReply<QVariantMap> r = *w;
        if (r.isError()) {
            // Alguns programas (ex.: Toki) dão erro em uma propriedade (IconName) e o GetAll inteiro
            // falha. Então pergunta uma por uma e aproveita o que vier.
            const QVariantMap avulsas = lerUmaAUma();
            if (!avulsas.isEmpty()) {
                aplicar(avulsas);
                return;
            }
            // alguns programas usam o nome freedesktop da interface
            if (m_interface == QLatin1String("org.kde.StatusNotifierItem")) {
                m_interface = QStringLiteral("org.freedesktop.StatusNotifierItem");
                QDBusConnection bus = QDBusConnection::sessionBus();
                for (const char *sinal : {"NewIcon", "NewAttentionIcon", "NewOverlayIcon", "NewTitle", "NewToolTip"})
                    bus.connect(m_servico, m_caminho, m_interface, QLatin1String(sinal), this, SLOT(agendarAtualizacao()));
                bus.connect(m_servico, m_caminho, m_interface, QStringLiteral("NewStatus"), this, SLOT(novoStatus(QString)));
                atualizar();
            }
            return;
        }
        aplicar(r.value());
    });
}

QVariantMap ItemSni::lerUmaAUma() const {
    static const char *nomes[] = {"Id", "Title", "Status", "IconName", "AttentionIconName", "OverlayIconName",
                                  "IconThemePath", "IconPixmap", "AttentionIconPixmap", "OverlayIconPixmap",
                                  "ToolTip", "Menu", "ItemIsMenu"};
    QVariantMap m;
    for (const char *nome : nomes) {
        QDBusMessage msg = QDBusMessage::createMethodCall(m_servico, m_caminho, QStringLiteral("org.freedesktop.DBus.Properties"),
                                                          QStringLiteral("Get"));
        msg << m_interface << QString::fromLatin1(nome);
        const QDBusMessage r = QDBusConnection::sessionBus().call(msg, QDBus::Block, 1500);
        if (r.type() == QDBusMessage::ReplyMessage && !r.arguments().isEmpty())
            m.insert(QString::fromLatin1(nome), r.arguments().first().value<QDBusVariant>().variant());
    }
    return m;
}

void ItemSni::aplicar(const QVariantMap &p) {
    m_id = p.value(QStringLiteral("Id")).toString();
    m_titulo = p.value(QStringLiteral("Title")).toString();
    m_status = p.value(QStringLiteral("Status")).toString();
    m_nomeIcone = p.value(QStringLiteral("IconName")).toString();
    m_nomeAtencao = p.value(QStringLiteral("AttentionIconName")).toString();
    m_nomeSobreposto = p.value(QStringLiteral("OverlayIconName")).toString();
    m_caminhoTema = p.value(QStringLiteral("IconThemePath")).toString();
    m_pixIcone = valor<QList<PixmapSni>>(p, "IconPixmap");
    m_pixAtencao = valor<QList<PixmapSni>>(p, "AttentionIconPixmap");
    m_pixSobreposto = valor<QList<PixmapSni>>(p, "OverlayIconPixmap");
    if (p.contains(QStringLiteral("ToolTip"))) m_dica = valor<DicaSni>(p, "ToolTip");
    m_menu = p.value(QStringLiteral("Menu")).value<QDBusObjectPath>().path();
    m_ehMenu = p.value(QStringLiteral("ItemIsMenu")).toBool();
    emit mudou();
}

QString ItemSni::titulo() const {
    if (!m_titulo.isEmpty()) return m_titulo;
    if (!m_dica.titulo.isEmpty()) return m_dica.titulo;
    return m_id.isEmpty() ? m_servico : m_id;
}

QString ItemSni::dica() const {
    QString t = m_dica.titulo;
    if (!m_dica.texto.isEmpty()) t += (t.isEmpty() ? QString() : QStringLiteral("\n")) + m_dica.texto;
    return t.isEmpty() ? titulo() : t;
}

QIcon ItemSni::iconeDe(const QString &nome, const QList<PixmapSni> &px) const {
    QIcon ic;
    if (!nome.isEmpty()) {
        if (QFileInfo(nome).isAbsolute() && QFileInfo::exists(nome)) {
            ic = QIcon(nome);
        } else if (!m_caminhoTema.isEmpty()) {
            // programas (Electron, Telegram...) que mandam o ícone numa pasta própria
            for (const QString &ext : {QStringLiteral(".png"), QStringLiteral(".svg"), QString()}) {
                const QString direto = m_caminhoTema + QLatin1Char('/') + nome + ext;
                if (QFileInfo(direto).isFile()) {
                    ic = QIcon(direto);
                    break;
                }
            }
            if (ic.isNull()) {
                QDir d(m_caminhoTema);
                const QStringList achados = [&] {
                    QStringList l;
                    for (const QString &sub : d.entryList(QDir::Dirs | QDir::NoDotAndDotDot))
                        for (const QString &sub2 : QDir(d.filePath(sub)).entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
                            const QString f = d.filePath(sub + QLatin1Char('/') + sub2 + QLatin1Char('/') + nome + QStringLiteral(".png"));
                            if (QFileInfo::exists(f)) l << f;
                        }
                    return l;
                }();
                for (const QString &f : achados) ic.addFile(f);
            }
        }
        if (ic.isNull()) ic = QIcon::fromTheme(nome);
    }
    if (ic.isNull()) {
        for (const PixmapSni &p : px) {
            const QImage img = imagemDe(p);
            if (!img.isNull()) ic.addPixmap(QPixmap::fromImage(img));
        }
    }
    return ic;
}

QIcon ItemSni::icone() const {
    QIcon ic;
    if (pedeAtencao()) ic = iconeDe(m_nomeAtencao, m_pixAtencao);
    if (ic.isNull()) ic = iconeDe(m_nomeIcone, m_pixIcone);
    if (ic.isNull()) ic = QIcon::fromTheme(QStringLiteral("application-x-executable"));
    const QIcon sobre = iconeDe(m_nomeSobreposto, m_pixSobreposto);
    if (sobre.isNull()) return ic;
    // ícone sobreposto no canto inferior direito
    QPixmap base = ic.pixmap(64, 64);
    QPainter p(&base);
    sobre.paint(&p, QRect(32, 32, 32, 32));
    p.end();
    return QIcon(base);
}

void ItemSni::ativar(QPoint g) {
    if (m_ehMenu) {
        menu(g);
        return;
    }
    QDBusMessage m = QDBusMessage::createMethodCall(m_servico, m_caminho, m_interface, QStringLiteral("Activate"));
    m << g.x() << g.y();
    QDBusConnection::sessionBus().asyncCall(m);
}

void ItemSni::ativarSecundario(QPoint g) {
    QDBusMessage m = QDBusMessage::createMethodCall(m_servico, m_caminho, m_interface, QStringLiteral("SecondaryActivate"));
    m << g.x() << g.y();
    QDBusConnection::sessionBus().asyncCall(m);
}

void ItemSni::menu(QPoint g) {
    if (!m_menu.isEmpty() && m_menu != QLatin1String("/")) {
        if (QMenu *m = MenuDbus::criar(m_servico, m_menu, nullptr)) {
            m->setAttribute(Qt::WA_DeleteOnClose);
            m->popup(g);
            return;
        }
    }
    QDBusMessage m = QDBusMessage::createMethodCall(m_servico, m_caminho, m_interface, QStringLiteral("ContextMenu"));
    m << g.x() << g.y();
    QDBusConnection::sessionBus().asyncCall(m);
}

// ============================================================ HospedeiroSni

HospedeiroSni::HospedeiroSni(QObject *parent) : QObject(parent) { registrarTipos(); }

void HospedeiroSni::iniciar() {
    QDBusConnection bus = QDBusConnection::sessionBus();
    bus.registerService(QStringLiteral("org.kde.StatusNotifierHost-%1").arg(QCoreApplication::applicationPid()));
    if (bus.interface()->isServiceRegistered(OBSERVADOR)) ligarObservadorExterno();
    else virarObservador();
}

void HospedeiroSni::ligarObservadorExterno() {
    QDBusConnection bus = QDBusConnection::sessionBus();
    bus.connect(OBSERVADOR, CAMINHO_OBS, OBSERVADOR, QStringLiteral("StatusNotifierItemRegistered"), this,
                SLOT(itemRegistrado(QString)));
    bus.connect(OBSERVADOR, CAMINHO_OBS, OBSERVADOR, QStringLiteral("StatusNotifierItemUnregistered"), this,
                SLOT(itemSaiu(QString)));
    QDBusInterface obs(OBSERVADOR, CAMINHO_OBS, OBSERVADOR);
    obs.call(QStringLiteral("RegisterStatusNotifierHost"),
             QStringLiteral("org.kde.StatusNotifierHost-%1").arg(QCoreApplication::applicationPid()));
    const QStringList atuais = obs.property("RegisteredStatusNotifierItems").toStringList();
    for (const QString &r : atuais) itemRegistrado(r);
    // se o observador reiniciar (kded), registra de novo
    if (!m_vigia) {
        m_vigia = new QDBusServiceWatcher(OBSERVADOR, bus, QDBusServiceWatcher::WatchForRegistration, this);
        connect(m_vigia, &QDBusServiceWatcher::serviceRegistered, this, [this] {
            if (m_souObservador) return;
            QDBusInterface o(OBSERVADOR, CAMINHO_OBS, OBSERVADOR);
            o.call(QStringLiteral("RegisterStatusNotifierHost"),
                   QStringLiteral("org.kde.StatusNotifierHost-%1").arg(QCoreApplication::applicationPid()));
            for (const QString &r : o.property("RegisteredStatusNotifierItems").toStringList()) itemRegistrado(r);
        });
    }
}

void HospedeiroSni::virarObservador() {
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.registerService(OBSERVADOR)) {
        ligarObservadorExterno();
        return;
    }
    bus.registerObject(CAMINHO_OBS, this, QDBusConnection::ExportScriptableContents | QDBusConnection::ExportAllProperties);
    m_souObservador = true;
    // itens que somem do barramento saem da bandeja
    m_vigia = new QDBusServiceWatcher(this);
    m_vigia->setConnection(bus);
    m_vigia->setWatchMode(QDBusServiceWatcher::WatchForUnregistration);
    connect(m_vigia, &QDBusServiceWatcher::serviceUnregistered, this, [this](const QString &s) {
        for (ItemSni *i : std::as_const(m_itens))
            if (i->servico() == s) {
                emit StatusNotifierItemUnregistered(i->registro());
                itemSaiu(i->registro());
                break;
            }
    });
    emit StatusNotifierHostRegistered();
}

QStringList HospedeiroSni::RegisteredStatusNotifierItems() const {
    QStringList l;
    for (ItemSni *i : m_itens) l << i->registro();
    return l;
}

void HospedeiroSni::RegisterStatusNotifierItem(const QString &servico, const QDBusMessage &msg) {
    // o item pode mandar só o caminho (usa o remetente) ou o nome do serviço
    QString registro = servico;
    if (servico.startsWith(QLatin1Char('/'))) registro = msg.service() + servico;
    else if (!servico.contains(QLatin1Char('/'))) registro = servico + QStringLiteral("/StatusNotifierItem");
    for (ItemSni *i : std::as_const(m_itens))
        if (i->registro() == registro) return;
    if (m_vigia) m_vigia->addWatchedService(registro.left(registro.indexOf(QLatin1Char('/'))));
    itemRegistrado(registro);
    emit StatusNotifierItemRegistered(registro);
}

void HospedeiroSni::itemRegistrado(const QString &registro) {
    for (ItemSni *i : std::as_const(m_itens))
        if (i->registro() == registro) return;
    auto *i = new ItemSni(registro, this);
    if (qEnvironmentVariableIsSet("SHELL312_DEBUG"))
        qInfo("shell312: %s", qPrintable(T("registro de bandeja %1 (chave %2)").arg(registro, i->chave())));
    for (ItemSni *o : std::as_const(m_itens))
        if (o->chave() == i->chave()) { // mesmo programa registrado com outro nome
            delete i;
            return;
        }
    connect(i, &ItemSni::mudou, this, [this] {
        emit itensMudaram();
        emit atencaoMudou();
    });
    m_itens << i;
    emit itensMudaram();
}

void HospedeiroSni::itemSaiu(const QString &registro) {
    for (int k = 0; k < m_itens.size(); ++k)
        if (m_itens[k]->registro() == registro) {
            m_itens.takeAt(k)->deleteLater();
            emit itensMudaram();
            emit atencaoMudou();
            return;
        }
}

bool HospedeiroSni::alguemPedeAtencao() const {
    for (ItemSni *i : m_itens)
        if (i->pedeAtencao()) return true;
    return false;
}

// ============================================================ MenuDbus

namespace {

struct NoMenu {
    int id = 0;
    QVariantMap props;
    QList<NoMenu> filhos;
};

void lerNo(const QDBusArgument &a, NoMenu &n) {
    a.beginStructure();
    a >> n.id;
    a >> n.props;
    a.beginArray();
    while (!a.atEnd()) {
        QDBusVariant v;
        a >> v;
        NoMenu f;
        lerNo(v.variant().value<QDBusArgument>(), f);
        n.filhos << f;
    }
    a.endArray();
    a.endStructure();
}

QString rotuloQt(QString s) {
    // dbusmenu usa "_" como mnemônico; o Qt usa "&"
    s.replace(QLatin1Char('&'), QStringLiteral("&&"));
    QString r;
    for (int i = 0; i < s.size(); ++i) {
        if (s[i] == QLatin1Char('_')) {
            if (i + 1 < s.size() && s[i + 1] == QLatin1Char('_')) {
                r += QLatin1Char('_');
                ++i;
            } else {
                r += QLatin1Char('&');
            }
        } else {
            r += s[i];
        }
    }
    return r;
}

void evento(const QString &servico, const QString &caminho, int id, const QString &tipo) {
    QDBusMessage m = QDBusMessage::createMethodCall(servico, caminho, QStringLiteral("com.canonical.dbusmenu"),
                                                    QStringLiteral("Event"));
    m << id << tipo << QVariant::fromValue(QDBusVariant(QVariant(0))) << uint(QDateTime::currentSecsSinceEpoch());
    QDBusConnection::sessionBus().asyncCall(m);
}

void preencher(QMenu *menu, const NoMenu &no, const QString &servico, const QString &caminho) {
    QActionGroup *grupoRadio = nullptr;
    for (const NoMenu &f : no.filhos) {
        const QVariantMap &p = f.props;
        if (p.contains(QStringLiteral("visible")) && !p.value(QStringLiteral("visible")).toBool()) continue;
        if (p.value(QStringLiteral("type")).toString() == QLatin1String("separator")) {
            menu->addSeparator();
            continue;
        }
        const QString rotulo = rotuloQt(p.value(QStringLiteral("label")).toString());
        QIcon ic;
        if (p.contains(QStringLiteral("icon-name"))) ic = QIcon::fromTheme(p.value(QStringLiteral("icon-name")).toString());
        if (ic.isNull() && p.contains(QStringLiteral("icon-data"))) {
            QPixmap px;
            px.loadFromData(p.value(QStringLiteral("icon-data")).toByteArray());
            if (!px.isNull()) ic = QIcon(px);
        }
        const bool sub = !f.filhos.isEmpty() || p.value(QStringLiteral("children-display")).toString() == QLatin1String("submenu");
        if (sub) {
            QMenu *s = menu->addMenu(ic, rotulo);
            preencher(s, f, servico, caminho);
            const int id = f.id;
            QObject::connect(s, &QMenu::aboutToShow, s, [servico, caminho, id] {
                QDBusMessage m = QDBusMessage::createMethodCall(servico, caminho, QStringLiteral("com.canonical.dbusmenu"),
                                                                QStringLiteral("AboutToShow"));
                m << id;
                QDBusConnection::sessionBus().asyncCall(m);
            });
            s->setEnabled(!p.contains(QStringLiteral("enabled")) || p.value(QStringLiteral("enabled")).toBool());
            continue;
        }
        QAction *a = menu->addAction(ic, rotulo);
        a->setEnabled(!p.contains(QStringLiteral("enabled")) || p.value(QStringLiteral("enabled")).toBool());
        const QString tipo = p.value(QStringLiteral("toggle-type")).toString();
        if (tipo == QLatin1String("checkmark") || tipo == QLatin1String("radio")) {
            a->setCheckable(true);
            a->setChecked(p.value(QStringLiteral("toggle-state")).toInt() == 1);
            if (tipo == QLatin1String("radio")) {
                if (!grupoRadio) grupoRadio = new QActionGroup(menu);
                grupoRadio->addAction(a);
            }
        } else {
            grupoRadio = nullptr;
        }
        const int id = f.id;
        QObject::connect(a, &QAction::triggered, menu, [servico, caminho, id] { evento(servico, caminho, id, QStringLiteral("clicked")); });
    }
}

} // namespace

QMenu *MenuDbus::criar(const QString &servico, const QString &caminho, QWidget *pai) {
    QDBusInterface m(servico, caminho, QStringLiteral("com.canonical.dbusmenu"));
    if (!m.isValid()) return nullptr;
    m.setTimeout(3000);
    m.call(QStringLiteral("AboutToShow"), 0);
    QDBusMessage r = m.call(QStringLiteral("GetLayout"), 0, -1, QStringList());
    if (r.type() != QDBusMessage::ReplyMessage || r.arguments().size() < 2) return nullptr;
    NoMenu raiz;
    lerNo(r.arguments().at(1).value<QDBusArgument>(), raiz);
    if (raiz.filhos.isEmpty()) return nullptr;
    auto *menu = new QMenu(pai);
    preencher(menu, raiz, servico, caminho);
    if (qEnvironmentVariableIsSet("SHELL312_DEBUG"))
        for (QAction *a : menu->actions())
            qInfo("shell312: %s", qPrintable(T("menu da bandeja: \"%1\"%2%3")
                                                 .arg(a->text(), a->isSeparator() ? T(" (separador)") : QString(),
                                                      a->menu() ? T(" (submenu)") : QString())));
    evento(servico, caminho, 0, QStringLiteral("opened"));
    QObject::connect(menu, &QMenu::aboutToHide, menu, [servico, caminho] { evento(servico, caminho, 0, QStringLiteral("closed")); });
    return menu;
}
