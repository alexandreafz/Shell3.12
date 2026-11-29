// sni.h - programas da bandeja (StatusNotifierItem), sem o plasmashell
//
// O Plasma usa o protocolo StatusNotifierItem: cada programa registra um item no
// "observador" (org.kde.StatusNotifierWatcher, fornecido pelo kded6) e quem mostra
// a bandeja é um "hospedeiro" (normalmente o plasmashell). Aqui o shell312 é o
// hospedeiro; se não houver observador (fora do Plasma), ele mesmo faz esse papel.
// Os menus de botão direito chegam pelo protocolo com.canonical.dbusmenu.
#pragma once

#include <QDBusAbstractAdaptor>
#include <QDBusArgument>
#include <QDBusMessage>
#include <QIcon>
#include <QList>
#include <QObject>
#include <QStringList>
#include <QTimer>

class QMenu;

struct PixmapSni {
    int largura = 0, altura = 0;
    QByteArray dados; // ARGB32, ordem de bytes de rede
};
Q_DECLARE_METATYPE(PixmapSni)
Q_DECLARE_METATYPE(QList<PixmapSni>)

struct DicaSni {
    QString icone;
    QList<PixmapSni> pixmaps;
    QString titulo, texto;
};
Q_DECLARE_METATYPE(DicaSni)

QDBusArgument &operator<<(QDBusArgument &a, const PixmapSni &p);
const QDBusArgument &operator>>(const QDBusArgument &a, PixmapSni &p);
QDBusArgument &operator<<(QDBusArgument &a, const DicaSni &d);
const QDBusArgument &operator>>(const QDBusArgument &a, DicaSni &d);

/** Um programa na bandeja. */
class ItemSni : public QObject {
    Q_OBJECT
public:
    ItemSni(const QString &registro, QObject *parent = nullptr);

    QString registro() const { return m_registro; }
    QString servico() const { return m_servico; }
    /** Dono único no D-Bus + caminho: o mesmo programa às vezes se registra com dois nomes. */
    QString chave() const { return m_dono + m_caminho; }
    QString id() const { return m_id; }
    QString titulo() const;          // título, dica ou id (o que houver)
    QString dica() const;
    bool pedeAtencao() const { return m_status == QLatin1String("NeedsAttention"); }
    bool passivo() const { return m_status == QLatin1String("Passive"); }
    QIcon icone() const;

    void ativar(QPoint global);           // clique
    void ativarSecundario(QPoint global); // botão do meio
    void menu(QPoint global);             // botão direito

signals:
    void mudou();

private slots:
    void agendarAtualizacao();
    void novoStatus(const QString &s);

private:
    void atualizar();
    void aplicar(const QVariantMap &p);
    QVariantMap lerUmaAUma() const;
    QIcon iconeDe(const QString &nome, const QList<PixmapSni> &px) const;

    QString m_registro, m_servico, m_caminho, m_interface, m_dono;
    QString m_id, m_titulo, m_status, m_nomeIcone, m_nomeAtencao, m_nomeSobreposto, m_caminhoTema;
    QList<PixmapSni> m_pixIcone, m_pixAtencao, m_pixSobreposto;
    DicaSni m_dica;
    QString m_menu;
    bool m_ehMenu = false;
    QTimer m_atraso;
};

/** Hospedeiro (e, se preciso, observador) da bandeja. */
class HospedeiroSni : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.kde.StatusNotifierWatcher")
    Q_PROPERTY(QStringList RegisteredStatusNotifierItems READ RegisteredStatusNotifierItems)
    Q_PROPERTY(bool IsStatusNotifierHostRegistered READ IsStatusNotifierHostRegistered)
    Q_PROPERTY(int ProtocolVersion READ ProtocolVersion)
public:
    explicit HospedeiroSni(QObject *parent = nullptr);
    void iniciar();
    QList<ItemSni *> itens() const { return m_itens; }
    bool alguemPedeAtencao() const;

    // propriedades do observador (só quando o shell312 é o observador)
    QStringList RegisteredStatusNotifierItems() const;
    bool IsStatusNotifierHostRegistered() const { return true; }
    int ProtocolVersion() const { return 0; }

public slots:
    // métodos do observador (só quando o shell312 é o observador)
    Q_SCRIPTABLE void RegisterStatusNotifierItem(const QString &servico, const QDBusMessage &msg);
    Q_SCRIPTABLE void RegisterStatusNotifierHost(const QString &) {}

signals:
    Q_SCRIPTABLE void StatusNotifierItemRegistered(const QString &);
    Q_SCRIPTABLE void StatusNotifierItemUnregistered(const QString &);
    Q_SCRIPTABLE void StatusNotifierHostRegistered();

    void itensMudaram();
    void atencaoMudou();

private slots:
    void itemRegistrado(const QString &registro);
    void itemSaiu(const QString &registro);

private:
    void ligarObservadorExterno();
    void virarObservador();
    QList<ItemSni *> m_itens;
    bool m_souObservador = false;
    class QDBusServiceWatcher *m_vigia = nullptr;
};

/** Monta um QMenu a partir de um menu com.canonical.dbusmenu. */
namespace MenuDbus {
QMenu *criar(const QString &servico, const QString &caminho, QWidget *pai);
}
