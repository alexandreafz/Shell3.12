// indicador.h - indicador na tela (volume, microfone, brilho...) no desenho clássico
//
// No Plasma, quem mostra a barrinha ao apertar Fn+F1..F6 é o plasmashell: o kded (atalhos de
// áudio), o PowerDevil (brilho) e outros chamam org.kde.osdService em /org/kde/osdService do
// serviço "org.kde.plasmashell". Na sessão Shell 3.12 o plasmashell não roda, então o shell312
// assume esse nome (só se ninguém o tiver) e desenha o indicador.
#pragma once

#include <QDBusVirtualObject>
#include <QIcon>
#include <QTimer>
#include <QWidget>

/** A janelinha: barra de título azul, ícone e o medidor (ou só um texto). Some sozinha. */
class Indicador : public QWidget {
    Q_OBJECT
public:
    Indicador();
    static QString tituloJanela() { return QStringLiteral("Shell 3.12 — Indicador"); }
    /** percent < 0 = sem medidor (só o texto). */
    void mostrar(const QString &titulo, const QIcon &icone, int percent, const QString &texto = {}, int maximo = 100);

protected:
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *) override { hide(); }

private:
    QString m_titulo, m_texto;
    QIcon m_icone;
    int m_percent = -1, m_maximo = 100;
    QTimer m_some;
};

/** org.kde.osdService em /org/kde/osdService (aceita os métodos do Plasma pelo nome). */
class ServicoOsd : public QDBusVirtualObject {
    Q_OBJECT
public:
    explicit ServicoOsd(QObject *pai = nullptr);
    /** Pega o nome org.kde.plasmashell e registra o objeto. false se o plasmashell (ou outro) já o tem. */
    bool registrar();
    bool handleMessage(const QDBusMessage &m, const QDBusConnection &c) override;
    QString introspect(const QString &path) const override;
    /** Mostra o indicador (também usado pelos atalhos próprios). */
    Indicador *indicador() { return m_ind; }

signals:
    void somMudou();       // volume/mudo da saída ou do microfone (a Bandeja relê)

private:
    void tratar(const QString &metodo, const QVariantList &a);
    Indicador *m_ind;
};
