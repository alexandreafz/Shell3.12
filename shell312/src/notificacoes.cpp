// notificacoes.cpp
#include "notificacoes.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QTextDocumentFragment>
#include <QUrl>

namespace {

/** Dica image-data: (iiibiiay) largura, altura, bytes por linha, alfa, bits, canais, dados. */
QImage imagemDaDica(const QVariant &v) {
    if (!v.canConvert<QDBusArgument>()) return {};
    const QDBusArgument a = v.value<QDBusArgument>();
    int w = 0, h = 0, linha = 0, bits = 0, canais = 0;
    bool alfa = false;
    QByteArray dados;
    a.beginStructure();
    a >> w >> h >> linha >> alfa >> bits >> canais >> dados;
    a.endStructure();
    if (w <= 0 || h <= 0 || bits != 8 || dados.size() < linha * (h - 1) + w * canais) return {};
    QImage img(reinterpret_cast<const uchar *>(dados.constData()), w, h, linha,
               alfa ? QImage::Format_RGBA8888 : QImage::Format_RGB888);
    return img.copy(); // dados é local
}

} // namespace

QString Notificacao::textoCorpo() const {
    QString c = corpo;
    c.replace(QStringLiteral("\n"), QStringLiteral("<br>"));
    return QTextDocumentFragment::fromHtml(c).toPlainText().trimmed();
}

QStringList Notificacao::rotulosAcoes() const {
    QStringList l;
    for (int i = 0; i + 1 < acoes.size(); i += 2)
        if (acoes[i] != QLatin1String("default")) l << acoes[i + 1];
    return l;
}

ServidorNotificacoes::ServidorNotificacoes(QObject *parent) : QObject(parent) {
    m_dbus = new AdaptadorNotificacoes(this);
}

AdaptadorNotificacoes::AdaptadorNotificacoes(ServidorNotificacoes *s) : QDBusAbstractAdaptor(s), m_s(s) {
    setAutoRelaySignals(false); // os sinais internos do servidor não vão para o D-Bus
}

uint AdaptadorNotificacoes::Notify(const QString &app_name, uint replaces_id, const QString &app_icon,
                                   const QString &summary, const QString &body, const QStringList &actions,
                                   const QVariantMap &hints, int expire_timeout) {
    return m_s->Notify(app_name, replaces_id, app_icon, summary, body, actions, hints, expire_timeout);
}
void AdaptadorNotificacoes::CloseNotification(uint id) { m_s->CloseNotification(id); }

bool ServidorNotificacoes::registrar() {
    QDBusConnection bus = QDBusConnection::sessionBus();
    const QString nome = QStringLiteral("org.freedesktop.Notifications");
    if (bus.interface() && bus.interface()->isServiceRegistered(nome)) return false;
    if (!bus.registerObject(QStringLiteral("/org/freedesktop/Notifications"), this, QDBusConnection::ExportAdaptors))
        return false;
    if (!bus.registerService(nome)) {
        bus.unregisterObject(QStringLiteral("/org/freedesktop/Notifications"));
        return false;
    }
    m_ativo = true;
    return true;
}

QStringList AdaptadorNotificacoes::GetCapabilities() {
    return {QStringLiteral("body"), QStringLiteral("body-markup"), QStringLiteral("body-hyperlinks"),
            QStringLiteral("actions"), QStringLiteral("icon-static"), QStringLiteral("persistence")};
}

QString AdaptadorNotificacoes::GetServerInformation(QString &vendor, QString &version, QString &spec_version) {
    vendor = QStringLiteral("alexandreafz");
    version = QStringLiteral(SHELL312_VERSAO);
    spec_version = QStringLiteral("1.2");
    return QStringLiteral("Shell 3.12");
}

uint ServidorNotificacoes::Notify(const QString &app_name, uint replaces_id, const QString &app_icon,
                                  const QString &summary, const QString &body, const QStringList &actions,
                                  const QVariantMap &hints, int expire_timeout) {
    Notificacao n;
    n.id = replaces_id ? replaces_id : m_proximo++;
    n.programa = app_name;
    n.icone = app_icon.startsWith(QLatin1String("file://")) ? QUrl(app_icon).toLocalFile() : app_icon;
    n.titulo = summary;
    n.corpo = body;
    n.acoes = actions;
    n.desktop = hints.value(QStringLiteral("desktop-entry")).toString();
    if (hints.contains(QStringLiteral("urgency"))) n.urgencia = hints.value(QStringLiteral("urgency")).toInt();
    for (const char *k : {"image-data", "image_data", "icon_data"}) {
        if (n.imagem.isNull() && hints.contains(QLatin1String(k))) n.imagem = imagemDaDica(hints.value(QLatin1String(k)));
    }
    for (const char *k : {"image-path", "image_path"}) {
        if (n.imagem.isNull() && hints.contains(QLatin1String(k))) {
            QString c = hints.value(QLatin1String(k)).toString();
            if (c.startsWith(QLatin1String("file://"))) c = QUrl(c).toLocalFile();
            if (c.startsWith(QLatin1Char('/'))) n.imagem = QImage(c);
            else if (n.icone.isEmpty()) n.icone = c;
        }
    }
    n.hora = QDateTime::currentDateTime();
    n.validade = expire_timeout;

    bool trocou = false;
    for (Notificacao &o : m_lista)
        if (o.id == n.id) {
            o = n;
            trocou = true;
        }
    if (!trocou) m_lista.prepend(n);
    while (m_lista.size() > 200) m_lista.removeLast();
    emit listaMudou();
    emit chegou(n);
    return n.id;
}

void ServidorNotificacoes::CloseNotification(uint id) {
    // o programa retirou a notificação (ex.: mensagem lida no celular)
    for (int i = 0; i < m_lista.size(); ++i)
        if (m_lista[i].id == id) {
            m_lista.removeAt(i);
            emit listaMudou();
            break;
        }
    emit m_dbus->NotificationClosed(id, 3);
}

void ServidorNotificacoes::invocar(uint id, const QString &acao) {
    emit m_dbus->ActionInvoked(id, acao);
    emit acaoInvocada(id, acao);
    descartar(id);
}

void ServidorNotificacoes::descartar(uint id) {
    for (int i = 0; i < m_lista.size(); ++i)
        if (m_lista[i].id == id) {
            m_lista.removeAt(i);
            emit listaMudou();
            break;
        }
    emit m_dbus->NotificationClosed(id, 2);
}

void ServidorNotificacoes::limpar() {
    const QList<Notificacao> l = m_lista;
    m_lista.clear();
    emit listaMudou();
    for (const Notificacao &n : l) emit m_dbus->NotificationClosed(n.id, 2);
}
