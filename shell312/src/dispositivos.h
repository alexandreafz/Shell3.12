// dispositivos.h - pendrives, HDs externos, cartões, celulares e câmeras (Solid), na Bandeja
//
// Sem o plasmashell some o "Notificador de dispositivos" do painel. Esta seção da Bandeja faz o
// mesmo: lista o que está conectado, Abrir (monta e abre no gerenciador de arquivos), Ejetar
// (remoção segura) e um aviso "conectado — Abrir" quando chega algo novo.
#pragma once

#include <QStringList>
#include <QWidget>

class QVBoxLayout;
class QLabel;
class ServidorNotificacoes;

class PainelDispositivos : public QWidget {
    Q_OBJECT
public:
    PainelDispositivos(ServidorNotificacoes *notif, QWidget *pai);
    int quantos() const { return m_udis.size(); }
    /** O servidor de notificações (avisos "conectado — Abrir"); pode vir depois do construtor. */
    void setNotificacoes(ServidorNotificacoes *n);

signals:
    void mudou();

private:
    void recarregar();
    void adicionado(const QString &udi);
    void abrir(const QString &udi);
    void ejetar(const QString &udi);
    void avisar(const QString &titulo, const QString &texto, const QString &icone, const QString &udiAbrir = {});
    static bool interessa(const QString &udi);

    ServidorNotificacoes *m_notif;
    QVBoxLayout *m_linhas;
    QLabel *m_vazio;
    QStringList m_udis;
    QHash<uint, QString> m_avisos; // id da notificação -> udi (botão Abrir)
};
