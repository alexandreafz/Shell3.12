// dispositivos.cpp
#include "dispositivos.h"
#include "traducao.h"

#include "estilo.h"
#include "notificacoes.h"

#include <KIO/OpenUrlJob>
#include <QHBoxLayout>
#include <QLabel>
#include <QProcess>
#include <QPushButton>
#include <QStorageInfo>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>
#include <Solid/Block>
#include <Solid/Camera>
#include <Solid/Device>
#include <Solid/DeviceNotifier>
#include <Solid/OpticalDrive>
#include <Solid/PortableMediaPlayer>
#include <Solid/StorageAccess>
#include <Solid/StorageDrive>
#include <Solid/StorageVolume>

using namespace Estilo;

namespace {
/** O disco (StorageDrive) a que um volume pertence. */
Solid::Device discoDe(const Solid::Device &d) {
    for (Solid::Device p = d; p.isValid(); p = p.parent())
        if (p.is<Solid::StorageDrive>()) return p;
    return {};
}

QString tamanho(qint64 b) {
    return Traducao::local().formattedDataSize(b, 1, QLocale::DataSizeTraditionalFormat);
}

QPushButton *botao(const QString &t, QWidget *pai) {
    auto *b = new QPushButton(t, pai);
    b->setFocusPolicy(Qt::NoFocus);
    b->setStyleSheet(QStringLiteral("QPushButton { min-width: %1px; min-height: 16px; padding: 0px 6px; }")
                         .arg(QFontMetrics(fonteSistema()).horizontalAdvance(t) + 4));
    return b;
}
} // namespace

bool PainelDispositivos::interessa(const QString &udi) {
    const Solid::Device d(udi);
    if (!d.isValid()) return false;
    if (d.is<Solid::PortableMediaPlayer>() || d.is<Solid::Camera>()) return true; // celular (MTP), câmera
    if (!d.is<Solid::StorageAccess>()) return false;
    if (const auto *v = d.as<Solid::StorageVolume>()) {
        if (v->isIgnored()) return false;
        if (v->usage() != Solid::StorageVolume::FileSystem && v->usage() != Solid::StorageVolume::Encrypted) return false;
    }
    const Solid::Device disco = discoDe(d);
    if (!disco.isValid()) return false;
    const auto *dr = disco.as<Solid::StorageDrive>();
    return dr && (dr->isHotpluggable() || dr->isRemovable()); // só os de tirar e pôr (não os discos internos)
}

PainelDispositivos::PainelDispositivos(ServidorNotificacoes *notif, QWidget *pai) : QWidget(pai), m_notif(notif) {
    auto *v = new QVBoxLayout(this);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(2);
    m_vazio = new QLabel(T("Nenhum pendrive, HD externo, celular ou câmera conectado."), this);
    m_vazio->setFont(fonteIcone());
    m_vazio->setStyleSheet(QStringLiteral("font-weight: normal; color: #606060;"));
    v->addWidget(m_vazio);
    m_linhas = new QVBoxLayout;
    m_linhas->setSpacing(2);
    v->addLayout(m_linhas);

    auto *n = Solid::DeviceNotifier::instance();
    connect(n, &Solid::DeviceNotifier::deviceAdded, this, [this](const QString &udi) {
        // o volume aparece antes de estar pronto; espera um pouco
        QTimer::singleShot(800, this, [this, udi] { adicionado(udi); });
    });
    connect(n, &Solid::DeviceNotifier::deviceRemoved, this, [this](const QString &udi) {
        if (m_udis.contains(udi)) recarregar();
    });
    setNotificacoes(m_notif);
    recarregar();
}

void PainelDispositivos::setNotificacoes(ServidorNotificacoes *n) {
    m_notif = n;
    if (!n) return;
    connect(n, &ServidorNotificacoes::acaoInvocada, this, [this](uint id, const QString &acao) {
        if (acao == QLatin1String("abrir") && m_avisos.contains(id)) abrir(m_avisos.value(id));
        m_avisos.remove(id);
    }, Qt::UniqueConnection);
}

void PainelDispositivos::adicionado(const QString &udi) {
    if (!interessa(udi)) return;
    recarregar();
    const Solid::Device d(udi);
    avisar(T("Dispositivo conectado"), d.description(),
           d.icon().isEmpty() ? QStringLiteral("drive-removable-media") : d.icon(), udi);
}

void PainelDispositivos::recarregar() {
    while (QLayoutItem *it = m_linhas->takeAt(0)) {
        if (it->layout()) {
            while (QLayoutItem *f = it->layout()->takeAt(0)) {
                delete f->widget();
                delete f;
            }
        }
        delete it->widget();
        delete it;
    }
    m_udis.clear();
    QList<Solid::Device> lista;
    for (const auto tipo : {Solid::DeviceInterface::StorageAccess, Solid::DeviceInterface::PortableMediaPlayer,
                            Solid::DeviceInterface::Camera})
        for (const Solid::Device &d : Solid::Device::listFromType(tipo))
            if (!m_udis.contains(d.udi()) && interessa(d.udi())) {
                m_udis << d.udi();
                lista << d;
            }
    for (const Solid::Device &d : std::as_const(lista)) {
        const QString udi = d.udi();
        auto *h = new QHBoxLayout;
        h->setSpacing(6);
        auto *ic = new QLabel(this);
        ic->setPixmap(QIcon::fromTheme(d.icon(), QIcon::fromTheme(QStringLiteral("drive-removable-media"))).pixmap(22, 22));
        h->addWidget(ic);
        QString info = d.description();
        if (const auto *a = d.as<Solid::StorageAccess>()) {
            if (a->isAccessible() && !a->filePath().isEmpty()) {
                const QStorageInfo s(a->filePath());
                info += T(" — %1 livres de %2").arg(tamanho(s.bytesAvailable()), tamanho(s.bytesTotal()));
            } else {
                info += T(" — não montado");
            }
        }
        auto *rot = new QLabel(info, this);
        rot->setFont(fonteIcone());
        rot->setStyleSheet(QStringLiteral("font-weight: normal;"));
        rot->setToolTip(udi);
        h->addWidget(rot, 1);
        auto *bAbrir = botao(T("Abrir"), this);
        connect(bAbrir, &QPushButton::clicked, this, [this, udi] { abrir(udi); });
        h->addWidget(bAbrir);
        if (d.is<Solid::StorageAccess>()) {
            auto *bEjetar = botao(T("Ejetar"), this);
            bEjetar->setToolTip(T("Remoção segura: desmonta e desliga o dispositivo"));
            connect(bEjetar, &QPushButton::clicked, this, [this, udi] { ejetar(udi); });
            h->addWidget(bEjetar);
        }
        m_linhas->addLayout(h);
        // muda montado/não montado e o espaço livre
        if (auto *a = Solid::Device(udi).as<Solid::StorageAccess>())
            connect(a, &Solid::StorageAccess::accessibilityChanged, this, [this] { QTimer::singleShot(0, this, [this] { recarregar(); }); },
                    Qt::UniqueConnection);
    }
    m_vazio->setVisible(m_udis.isEmpty());
    emit mudou();
}

void PainelDispositivos::abrir(const QString &udi) {
    Solid::Device d(udi);
    auto abrirUrl = [](const QUrl &url) {
        auto *job = new KIO::OpenUrlJob(url, QStringLiteral("inode/directory"));
        job->start();
    };
    if (d.is<Solid::PortableMediaPlayer>()) { // celular: pelo KIO mtp:/ (como o Plasma)
        abrirUrl(QUrl(QStringLiteral("mtp:udi=") + udi));
        return;
    }
    if (d.is<Solid::Camera>()) {
        abrirUrl(QUrl(QStringLiteral("camera:/")));
        return;
    }
    auto *a = d.as<Solid::StorageAccess>();
    if (!a) return;
    if (a->isAccessible()) {
        abrirUrl(QUrl::fromLocalFile(a->filePath()));
        return;
    }
    connect(a, &Solid::StorageAccess::setupDone, this,
            [this, udi, abrirUrl](Solid::ErrorType erro, const QVariant &dados, const QString &) {
                Solid::Device dd(udi);
                if (erro != Solid::NoError) {
                    avisar(T("Não foi possível abrir"), dd.description() + QStringLiteral(": ") + dados.toString(),
                           QStringLiteral("dialog-error"));
                    return;
                }
                if (auto *aa = dd.as<Solid::StorageAccess>()) abrirUrl(QUrl::fromLocalFile(aa->filePath()));
            },
            Qt::SingleShotConnection);
    a->setup();
}

void PainelDispositivos::ejetar(const QString &udi) {
    Solid::Device d(udi);
    auto *a = d.as<Solid::StorageAccess>();
    if (!a) return;
    const QString nome = d.description();
    // o disco inteiro (/dev/sdb), para desligar depois de desmontar
    QString bloco;
    const Solid::Device disco = discoDe(d);
    if (disco.isValid() && disco.is<Solid::Block>()) bloco = disco.as<Solid::Block>()->device();
    const bool optico = disco.isValid() && disco.is<Solid::OpticalDrive>();
    auto depois = [this, udi, nome, bloco, optico](Solid::ErrorType erro, const QVariant &dados) {
        if (erro != Solid::NoError) {
            avisar(T("Não foi possível ejetar"),
                   nome + QStringLiteral(": ") + (dados.toString().isEmpty() ? T("o dispositivo está em uso") : dados.toString()),
                   QStringLiteral("dialog-error"));
            return;
        }
        if (optico) {
            if (auto *o = Solid::Device(udi).parent().as<Solid::OpticalDrive>()) o->eject();
        } else if (!bloco.isEmpty()) {
            QProcess::startDetached(QStringLiteral("udisksctl"), {QStringLiteral("power-off"), QStringLiteral("-b"), bloco});
        }
        avisar(T("Pode remover com segurança"), nome, QStringLiteral("media-eject"));
        QTimer::singleShot(500, this, [this] { recarregar(); });
    };
    if (!a->isAccessible()) {
        depois(Solid::NoError, {});
        return;
    }
    connect(a, &Solid::StorageAccess::teardownDone, this,
            [depois](Solid::ErrorType erro, const QVariant &dados, const QString &) { depois(erro, dados); },
            Qt::SingleShotConnection);
    a->teardown();
}

void PainelDispositivos::avisar(const QString &titulo, const QString &texto, const QString &icone, const QString &udiAbrir) {
    if (!m_notif || !m_notif->ativo()) return; // com o Plasma aberto, o notificador dele cuida disso
    const QStringList acoes = udiAbrir.isEmpty() ? QStringList() : QStringList{QStringLiteral("abrir"), T("Abrir")};
    const uint id = m_notif->Notify(T("Dispositivos"), 0, icone, titulo, texto, acoes, {}, -1);
    if (!udiAbrir.isEmpty()) m_avisos.insert(id, udiAbrir);
}
