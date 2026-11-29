// indicador.cpp - ver indicador.h
#include "indicador.h"
#include "traducao.h"

#include "estilo.h"

#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QPainter>
#include <QProcess>

using namespace Estilo;

namespace {

const QString NOME = QStringLiteral("org.kde.plasmashell");
const QString CAMINHO = QStringLiteral("/org/kde/osdService");
const QString INTERFACE = QStringLiteral("org.kde.osdService");

QIcon icone(const QStringList &nomes) {
    for (const QString &n : nomes)
        if (QIcon::hasThemeIcon(n)) return QIcon::fromTheme(n);
    return QIcon::fromTheme(nomes.value(0));
}

/** Mudo? (wpctl get-volume diz "[MUTED]"). alvo: @DEFAULT_AUDIO_SINK@ ou @DEFAULT_AUDIO_SOURCE@. */
bool mudo(const QString &alvo) {
    QProcess p;
    p.start(QStringLiteral("wpctl"), {QStringLiteral("get-volume"), alvo});
    if (!p.waitForFinished(500)) return false;
    return p.readAllStandardOutput().contains("MUTED");
}

QString nivel(const QString &base, int v, bool semSom) {
    if (semSom) return base + QStringLiteral("-muted");
    return base + (v > 66 ? QStringLiteral("-high") : v > 33 ? QStringLiteral("-medium") : QStringLiteral("-low"));
}

} // namespace

// ============================================================ Indicador

Indicador::Indicador()
    : QWidget(nullptr, Qt::Window | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::WindowDoesNotAcceptFocus) {
    setWindowTitle(tituloJanela());
    setAttribute(Qt::WA_ShowWithoutActivating);
    setFixedSize(320, 86);
    m_some.setSingleShot(true);
    m_some.setInterval(1800);
    connect(&m_some, &QTimer::timeout, this, &QWidget::hide);
}

void Indicador::mostrar(const QString &titulo, const QIcon &icone, int percent, const QString &texto, int maximo) {
    m_titulo = titulo;
    m_icone = icone;
    m_percent = percent;
    m_maximo = maximo > 0 ? maximo : 100;
    m_texto = texto;
    update();
    if (!isVisible()) show(); // o script do KWin põe embaixo, no meio, por cima e sem foco
    m_some.start();
}

void Indicador::paintEvent(QPaintEvent *) {
    QPainter p(this);
    const QRect r = rect();
    p.fillRect(r, cinza);
    p.setPen(preto);
    p.drawRect(r.adjusted(0, 0, -1, -1));
    relevo(p, r.adjusted(1, 1, -1, -1), false, 1);
    // barra de título
    const QRect barra(4, 4, width() - 8, altTitulo);
    p.fillRect(barra, azul);
    p.setFont(fonteSistema());
    p.setPen(branco);
    p.drawText(barra, Qt::AlignCenter, m_titulo);
    // corpo
    const QRect area(4, barra.bottom() + 1, width() - 8, height() - barra.bottom() - 5);
    p.setPen(preto);
    p.drawLine(area.topLeft(), area.topRight());
    m_icone.paint(&p, QRect(area.left() + 10, area.top() + (area.height() - 32) / 2 + 1, 32, 32));
    const QRect resto(area.left() + 54, area.top() + 1, area.width() - 64, area.height() - 1);
    if (m_percent < 0) {
        p.setFont(fonteIcone());
        p.drawText(resto, Qt::AlignVCenter | Qt::AlignLeft | Qt::TextWordWrap, m_texto);
        return;
    }
    // medidor clássico: fundo branco, parte cheia azul, número no meio (invertido)
    const QRect med(resto.left(), resto.top() + (resto.height() - 22) / 2, resto.width(), 22);
    relevo(p, med, true, 1);
    const QRect dentro = med.adjusted(1, 1, -1, -1);
    p.fillRect(dentro, branco);
    p.setPen(preto);
    p.drawRect(dentro.adjusted(0, 0, -1, -1));
    const QRect util = dentro.adjusted(1, 1, -1, -1);
    const int cheio = qBound(0, util.width() * m_percent / m_maximo, util.width());
    const QRect parte(util.left(), util.top(), cheio, util.height());
    p.fillRect(parte, azul);
    const QString t = m_texto.isEmpty() ? QStringLiteral("%1%").arg(m_percent) : m_texto;
    p.setFont(fonteSistema());
    p.setClipRect(util);
    p.setPen(preto);
    p.drawText(util, Qt::AlignCenter, t);
    p.setClipRect(parte);
    p.setPen(branco);
    p.drawText(util, Qt::AlignCenter, t);
}

// ============================================================ ServicoOsd

ServicoOsd::ServicoOsd(QObject *pai) : QDBusVirtualObject(pai), m_ind(new Indicador) {}

bool ServicoOsd::registrar() {
    QDBusConnection bus = QDBusConnection::sessionBus();
    auto *i = bus.interface();
    if (!i || i->isServiceRegistered(NOME)) return false;
    if (i->registerService(NOME, QDBusConnectionInterface::DontQueueService,
                           QDBusConnectionInterface::DontAllowReplacement)
            .value() != QDBusConnectionInterface::ServiceRegistered)
        return false;
    return bus.registerVirtualObject(CAMINHO, this, QDBusConnection::SingleNode);
}

QString ServicoOsd::introspect(const QString &) const {
    return QStringLiteral(
        "<interface name=\"org.kde.osdService\">"
        "<method name=\"brightnessChanged\"><arg name=\"percent\" type=\"i\" direction=\"in\"/></method>"
        "<method name=\"screenBrightnessChanged\"><arg name=\"percent\" type=\"i\" direction=\"in\"/>"
        "<arg name=\"displayId\" type=\"s\" direction=\"in\"/><arg name=\"displayLabel\" type=\"s\" direction=\"in\"/>"
        "<arg name=\"priority\" type=\"i\" direction=\"in\"/><arg name=\"screenGeometry\" type=\"(iiii)\" direction=\"in\"/></method>"
        "<method name=\"keyboardBrightnessChanged\"><arg name=\"percent\" type=\"i\" direction=\"in\"/></method>"
        "<method name=\"volumeChanged\"><arg name=\"percent\" type=\"i\" direction=\"in\"/>"
        "<arg name=\"maximumPercent\" type=\"i\" direction=\"in\"/></method>"
        "<method name=\"microphoneVolumeChanged\"><arg name=\"percent\" type=\"i\" direction=\"in\"/></method>"
        "<method name=\"mediaPlayerVolumeChanged\"><arg name=\"percent\" type=\"i\" direction=\"in\"/>"
        "<arg name=\"playerName\" type=\"s\" direction=\"in\"/><arg name=\"playerIconName\" type=\"s\" direction=\"in\"/></method>"
        "<method name=\"kbdLayoutChanged\"><arg name=\"layoutName\" type=\"s\" direction=\"in\"/></method>"
        "<method name=\"virtualDesktopChanged\"><arg name=\"currentVirtualDesktopName\" type=\"s\" direction=\"in\"/></method>"
        "<method name=\"touchpadEnabledChanged\"><arg name=\"touchpadEnabled\" type=\"b\" direction=\"in\"/></method>"
        "<method name=\"wifiEnabledChanged\"><arg name=\"wifiEnabled\" type=\"b\" direction=\"in\"/></method>"
        "<method name=\"bluetoothEnabledChanged\"><arg name=\"bluetoothEnabled\" type=\"b\" direction=\"in\"/></method>"
        "<method name=\"wwanEnabledChanged\"><arg name=\"wwanEnabled\" type=\"b\" direction=\"in\"/></method>"
        "<method name=\"powerProfileChanged\"><arg name=\"profile\" type=\"s\" direction=\"in\"/></method>"
        "<method name=\"showText\"><arg name=\"icon\" type=\"s\" direction=\"in\"/>"
        "<arg name=\"text\" type=\"s\" direction=\"in\"/></method>"
        "</interface>");
}

bool ServicoOsd::handleMessage(const QDBusMessage &m, const QDBusConnection &c) {
    if (m.type() != QDBusMessage::MethodCallMessage) return false;
    if (!m.interface().isEmpty() && m.interface() != INTERFACE) return false;
    tratar(m.member(), m.arguments());
    if (!m.isReplyRequired() || m.isDelayedReply()) return true;
    c.send(m.createReply());
    return true;
}

void ServicoOsd::tratar(const QString &metodo, const QVariantList &a) {
    const int n = a.value(0).toInt();
    const auto liga = [&](const QString &oque, const QStringList &icones) {
        const bool on = a.value(0).toBool();
        m_ind->mostrar(oque, icone(icones), -1, on ? T("%1 ligado").arg(oque) : T("%1 desligado").arg(oque));
    };
    if (metodo == QLatin1String("volumeChanged")) {
        const bool semSom = n == 0 && mudo(QStringLiteral("@DEFAULT_AUDIO_SINK@"));
        m_ind->mostrar(QStringLiteral("Volume"), icone({nivel(QStringLiteral("audio-volume"), n, semSom || n == 0)}), n,
                       semSom ? T("Sem som") : QString(), qMax(100, a.value(1).toInt()));
        emit somMudou();
    } else if (metodo == QLatin1String("microphoneVolumeChanged")) {
        const bool semSom = n == 0 && mudo(QStringLiteral("@DEFAULT_AUDIO_SOURCE@"));
        m_ind->mostrar(T("Microfone"),
                       icone({nivel(QStringLiteral("microphone-sensitivity"), n, semSom || n == 0), QStringLiteral("audio-input-microphone")}),
                       n, semSom ? T("Microfone desligado") : QString());
        emit somMudou();
    } else if (metodo == QLatin1String("mediaPlayerVolumeChanged")) {
        m_ind->mostrar(a.value(1).toString().isEmpty() ? T("Volume do player") : a.value(1).toString(),
                       icone({a.value(2).toString(), nivel(QStringLiteral("audio-volume"), n, n == 0)}), n);
    } else if (metodo == QLatin1String("brightnessChanged") || metodo == QLatin1String("screenBrightnessChanged")) {
        // PowerDevil 6.3: screenBrightnessChanged(percent, conector "eDP-1", nome "Tela embutida", prioridade, área)
        m_ind->mostrar(T("Brilho da tela"),
                       icone({QStringLiteral("video-display-brightness"), QStringLiteral("brightness-high"),
                              QStringLiteral("preferences-desktop-display")}),
                       n);
    } else if (metodo == QLatin1String("keyboardBrightnessChanged")) {
        m_ind->mostrar(T("Luz do teclado"),
                       icone({QStringLiteral("input-keyboard-brightness"), QStringLiteral("input-keyboard")}), n);
    } else if (metodo == QLatin1String("kbdLayoutChanged")) {
        m_ind->mostrar(T("Teclado"), icone({QStringLiteral("input-keyboard")}), -1,
                       QStringLiteral("Layout: %1").arg(a.value(0).toString()));
    } else if (metodo == QLatin1String("virtualDesktopChanged")) {
        m_ind->mostrar(T("Área de trabalho"), icone({QStringLiteral("preferences-desktop-virtual")}), -1,
                       a.value(0).toString());
    } else if (metodo == QLatin1String("touchpadEnabledChanged")) {
        liga(QStringLiteral("Touchpad"), {QStringLiteral("input-touchpad-on"), QStringLiteral("input-touchpad")});
    } else if (metodo == QLatin1String("wifiEnabledChanged")) {
        liga(QStringLiteral("Wi-Fi"), {QStringLiteral("network-wireless")});
    } else if (metodo == QLatin1String("bluetoothEnabledChanged")) {
        liga(QStringLiteral("Bluetooth"), {QStringLiteral("network-bluetooth")});
    } else if (metodo == QLatin1String("wwanEnabledChanged")) {
        liga(T("Rede móvel"), {QStringLiteral("network-mobile")});
    } else if (metodo == QLatin1String("powerProfileChanged")) {
        const QString p = a.value(0).toString();
        const QString nome = p == QLatin1String("power-saver") ? T("Economia de energia")
                             : p == QLatin1String("performance") ? T("Desempenho")
                             : p == QLatin1String("balanced")    ? T("Equilibrado")
                                                                 : p;
        m_ind->mostrar(T("Perfil de energia"), icone({QStringLiteral("battery-profile-performance"),
                                                                   QStringLiteral("preferences-system-power-management")}),
                       -1, nome);
    } else if (metodo == QLatin1String("showText")) {
        const QString ic = a.value(0).toString();
        QString titulo = T("Aviso");
        if (ic.startsWith(QLatin1String("microphone"))) titulo = T("Microfone");
        else if (ic.startsWith(QLatin1String("audio"))) titulo = T("Som");
        m_ind->mostrar(titulo, icone({ic}), -1, a.value(1).toString());
        if (titulo != QLatin1String("Aviso")) emit somMudou();
    }
}
