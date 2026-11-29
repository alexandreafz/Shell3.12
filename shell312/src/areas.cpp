// areas.cpp
#include "areas.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusVariant>

namespace {
const QString KWIN = QStringLiteral("org.kde.KWin");
const QString CAMINHO = QStringLiteral("/VirtualDesktopManager");
const QString INTERFACE = QStringLiteral("org.kde.KWin.VirtualDesktopManager");

QVariant propriedade(const QString &nome) {
    QDBusMessage m = QDBusMessage::createMethodCall(KWIN, CAMINHO, QStringLiteral("org.freedesktop.DBus.Properties"),
                                                    QStringLiteral("Get"));
    m << INTERFACE << nome;
    const QDBusMessage r = QDBusConnection::sessionBus().call(m, QDBus::Block, 2000);
    if (r.type() != QDBusMessage::ReplyMessage || r.arguments().isEmpty()) return {};
    return r.arguments().first().value<QDBusVariant>().variant();
}
} // namespace

namespace Areas {

QList<Area> lista() {
    QList<Area> l;
    const QVariant v = propriedade(QStringLiteral("desktops"));
    if (!v.canConvert<QDBusArgument>()) return l;
    const QDBusArgument arg = v.value<QDBusArgument>();
    arg.beginArray(); // a(uss): posição, id, nome
    while (!arg.atEnd()) {
        uint pos = 0;
        Area a;
        arg.beginStructure();
        arg >> pos >> a.id >> a.nome;
        arg.endStructure();
        l << a;
    }
    arg.endArray();
    return l;
}

Observador::Observador(QObject *pai) : QObject(pai) {
    QDBusConnection bus = QDBusConnection::sessionBus();
    for (const char *sinal : {"currentChanged", "countChanged", "desktopCreated", "desktopRemoved", "desktopDataChanged"})
        bus.connect(KWIN, CAMINHO, INTERFACE, QString::fromLatin1(sinal), this, SLOT(aviso()));
}

QString atual() { return propriedade(QStringLiteral("current")).toString(); }

void irPara(int indice) {
    const QList<Area> l = lista();
    if (indice < 0 || indice >= l.size()) return;
    QDBusMessage m = QDBusMessage::createMethodCall(KWIN, CAMINHO, QStringLiteral("org.freedesktop.DBus.Properties"),
                                                    QStringLiteral("Set"));
    m << INTERFACE << QStringLiteral("current") << QVariant::fromValue(QDBusVariant(l[indice].id));
    QDBusConnection::sessionBus().call(m, QDBus::NoBlock);
}

} // namespace Areas
