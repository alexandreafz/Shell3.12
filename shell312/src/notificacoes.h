// notificacoes.h - servidor de notificações (org.freedesktop.Notifications)
//
// Sem o plasmashell ninguém mostra as notificações; o shell312 assume o serviço
// (só se estiver livre — no Plasma normal quem mostra é o próprio Plasma).
#pragma once

#include <QDBusAbstractAdaptor>
#include <QDateTime>
#include <QImage>
#include <QObject>
#include <QStringList>
#include <QVariantMap>

struct Notificacao {
    uint id = 0;
    QString programa;      // app_name
    QString icone;         // app_icon (nome ou caminho)
    QString titulo;        // summary
    QString corpo;         // body (pode ter marcação simples)
    QStringList acoes;     // pares chave, rótulo
    QString desktop;       // dica desktop-entry
    int urgencia = 1;      // 0 baixa, 1 normal, 2 crítica
    QImage imagem;         // image-data / image-path
    QDateTime hora;
    int validade = -1;     // expire_timeout (ms)

    QString textoCorpo() const; // corpo sem marcação
    QStringList rotulosAcoes() const;
};

class AdaptadorNotificacoes;

class ServidorNotificacoes : public QObject {
    Q_OBJECT
public:
    explicit ServidorNotificacoes(QObject *parent = nullptr);
    /** Assume o serviço no D-Bus. false = outro programa (o Plasma) já mostra as notificações. */
    bool registrar();
    bool ativo() const { return m_ativo; }

    const QList<Notificacao> &lista() const { return m_lista; }
    void invocar(uint id, const QString &acao);
    void descartar(uint id);
    void limpar();

    uint Notify(const QString &app_name, uint replaces_id, const QString &app_icon, const QString &summary,
                const QString &body, const QStringList &actions, const QVariantMap &hints, int expire_timeout);
    void CloseNotification(uint id);

signals:
    void chegou(const Notificacao &n);
    void listaMudou();
    void acaoInvocada(uint id, const QString &acao); // botão de uma notificação (também as nossas)

private:
    AdaptadorNotificacoes *m_dbus;
    QList<Notificacao> m_lista;
    uint m_proximo = 1;
    bool m_ativo = false;
};

/** A interface org.freedesktop.Notifications no D-Bus (repassa para o ServidorNotificacoes). */
class AdaptadorNotificacoes : public QDBusAbstractAdaptor {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.Notifications")
public:
    explicit AdaptadorNotificacoes(ServidorNotificacoes *s);

public slots:
    QStringList GetCapabilities();
    uint Notify(const QString &app_name, uint replaces_id, const QString &app_icon, const QString &summary,
                const QString &body, const QStringList &actions, const QVariantMap &hints, int expire_timeout);
    void CloseNotification(uint id);
    QString GetServerInformation(QString &vendor, QString &version, QString &spec_version);

signals:
    void NotificationClosed(uint id, uint reason);
    void ActionInvoked(uint id, const QString &action_key);

private:
    ServidorNotificacoes *m_s;
};
