// bandeja.h - janela "Bandeja": relógio e estado do sistema, programas da bandeja e notificações
//
// Sem o plasmashell somem a bandeja, as notificações e também o relógio, o volume, o
// Wi-Fi e a bateria do painel — a Bandeja reúne tudo isso. Minimizada, vira o
// "quadradinho" clássico na área de trabalho; quando chega notificação aparece um
// envelope amarelo dentro dele, o rótulo mostra "Bandeja (3)" e o ícone pisca.
#pragma once

#include "config.h"
#include "traducao.h"
#include "notificacoes.h"

#include <QIcon>
#include <QPointer>
#include <QSet>
#include <QTimer>
#include <QWidget>

class HospedeiroSni;
class QCheckBox;
class QLabel;
class QListWidget;
class QListWidgetItem;
class QMenu;
class Aviso;
class PainelEstado;

/** O que a mini bandeja mostra (lido pelo painel de estado da Bandeja). */
struct ResumoEstado {
    QString hora;
    QIcon iconeSom;
    QString som;          // "40%" ou "mudo"
    QIcon iconeMic;
    QString mic;          // "40%", "off" ou "" (sem microfone)
    QIcon iconeRede;
    QString rede;         // "Wi-Fi: casa", "Rede desligada"...
    bool redeLigada = true;
    QIcon iconeBateria;
    QString bateria;      // "96%" ("" sem bateria)
    QString bateriaLonga; // texto completo, para a dica
};

/** Liga/desliga a rede (nmcli networking on/off). */
void ligarRede(bool ligar);

class Bandeja : public QWidget {
    Q_OBJECT
public:
    explicit Bandeja(QWidget *parent = nullptr);

    static QString tituloBase() { return T("Bandeja"); }
    /** Quadradinho clássico; com envelope se houver novidade ("aceso" = fase clara do pisca-pisca). */
    QIcon icone(bool aceso = false) const;
    /** Deve piscar na área de trabalho? (não lidas ou programa pedindo atenção, fora do "Não perturbe") */
    bool pedeAtencao() const;
    int naoLidas() const { return m_naoLidas.size(); }
    ServidorNotificacoes *servidor() const { return m_servidor; }

    void abrir();
    void iniciarMinimizada();
    const ResumoEstado &resumo() const;
    /** Menu das opções da mini bandeja (itens, mostrar, rede), usado também pela própria mini bandeja. */
    void preencherMenuMini(QMenu *m);
    /** O calendário (o mesmo do "Calendário »" da Bandeja). */
    void mostrarCalendario();
    /** Relê volume e microfone (o indicador avisa quando Fn+F1..F4 muda o som). */
    void atualizarSom();
    /** "Tamanho do relógio..." da mini bandeja (régua; salva no OK). */
    void ajustarTamanhoMini();

signals:
    void atencaoMudou();
    void resumoMudou();   // relógio, som, rede ou bateria mudou
    void miniMudou();     // opções da mini bandeja mudaram

protected:
    bool eventFilter(QObject *o, QEvent *e) override;
    void changeEvent(QEvent *e) override;
    void closeEvent(QCloseEvent *e) override;
    void keyPressEvent(QKeyEvent *e) override;

private:
    void preencherItens();
    void preencherNotificacoes();
    void ajustarAlturas();
    void selecionar(uint id);
    void atualizarTitulo();
    void atualizarRodape();
    void chegou(const Notificacao &n);
    void marcarLidas();
    uint idAtual() const { return m_selecionada; }
    void abrirNotificacao(uint id);
    QIcon iconeNotificacao(const Notificacao &n) const;
    bool temNovidade() const;

    HospedeiroSni *m_hosp;
    ServidorNotificacoes *m_servidor;
    PainelEstado *m_painel;
    class PainelDispositivos *m_disp = nullptr;
    QListWidget *m_itens;
    QListWidget *m_notifs;
    QLabel *m_aviso;
    QLabel *m_contagem;
    QCheckBox *m_naoPerturbe;
    QPointer<Aviso> m_toast;
    QSet<uint> m_naoLidas;
    QSet<QString> m_recolhidos;   // grupos (programas) recolhidos
    uint m_selecionada = 0;
};

/** Aviso pequeno no canto da tela quando chega uma notificação. */
class Aviso : public QWidget {
    Q_OBJECT
public:
    Aviso(const Notificacao &n, const QIcon &icone);
    static QString tituloJanela() { return QStringLiteral("Shell 3.12 — Aviso"); }
    uint id() const { return m_id; }

signals:
    void clicado(uint id);
    void acao(uint id, const QString &chave);

protected:
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *) override;

private:
    uint m_id;
    QString m_programa, m_titulo, m_corpo;
    QIcon m_icone;
};

/** Versão pequena da Bandeja, na área de trabalho junto dos ícones: relógio, som, rede, bateria.
 *  Arrastável; clique abre a Bandeja; botão direito: opções. */
class MiniBandeja : public QWidget {
    Q_OBJECT
public:
    MiniBandeja(Bandeja *b, QWidget *pai);
    void atualizar();
    bool foiMovida() const { return Config::instancia().miniPos.x() >= 0; }

signals:
    void movida();

protected:
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void mouseReleaseEvent(QMouseEvent *e) override;

private:
    QList<QPair<QIcon, QString>> partes() const;
    QPointer<Bandeja> m_bandeja;
    QPoint m_inicio, m_posInicial;
    bool m_arrastando = false;
};

