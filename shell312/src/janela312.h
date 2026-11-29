// janela312.h - janela-filha (MDI) desenhada como no Shell 3.12, área MDI e ícone minimizado
#pragma once

#include <QIcon>
#include <QPointer>
#include <QTimer>
#include <QWidget>

class Janela312 : public QWidget {
    Q_OBJECT
public:
    enum Estado { Normal, Minimizada, Maximizada };

    explicit Janela312(const QString &titulo, QWidget *parent = nullptr);

    void setConteudo(QWidget *w);
    QWidget *conteudo() const { return m_conteudo; }

    QString titulo() const { return m_titulo; }
    void setTitulo(const QString &t);
    bool ativa() const { return m_ativa; }
    void setAtiva(bool a);
    Estado estado() const { return m_estado; }
    void setEstado(Estado e);

    QRect geometriaNormal() const { return m_geomNormal; }
    void setGeometriaNormal(const QRect &r) { m_geomNormal = r; }

    QRect retanguloConteudo() const;

signals:
    void pedidoAtivar();
    void pedidoMinimizar();
    void pedidoMaximizar();
    void pedidoMenu(QPoint global);
    void pedidoFechar();

protected:
    void paintEvent(QPaintEvent *) override;
    void resizeEvent(QResizeEvent *) override;
    void mousePressEvent(QMouseEvent *) override;
    void mouseMoveEvent(QMouseEvent *) override;
    void mouseReleaseEvent(QMouseEvent *) override;
    void mouseDoubleClickEvent(QMouseEvent *) override;

private:
    enum Parte { Nada, Menu, Titulo, BotaoMin, BotaoMax, Borda };
    Parte parteEm(QPoint p, Qt::Edges *bordas = nullptr) const;
    QRect retMenu() const;
    QRect retMin() const;
    QRect retMax() const;
    void atualizarCursor(QPoint p);

    QString m_titulo;
    QPointer<QWidget> m_conteudo;
    bool m_ativa = false;
    Estado m_estado = Normal;
    QRect m_geomNormal;

    Parte m_pressionado = Nada;
    bool m_dentroBotao = false;
    Qt::Edges m_bordas;
    QPoint m_origemGlobal;
    QRect m_geomInicial;
    QTimer m_timerMenu; // espera o duplo clique antes de abrir o menu de controle
};

/** Ícone de janela minimizada (de grupo, dentro do Gerenciador; ou de programa, na área de trabalho). */
class IconeMinimizado : public QWidget {
    Q_OBJECT
public:
    IconeMinimizado(const QIcon &icone, const QString &rotulo, QWidget *parent = nullptr);
    void setRotulo(const QString &r);
    QString rotulo() const { return m_rotulo; }
    void setIcone(const QIcon &i) { m_icone = i; update(); }
    void setSelecionado(bool s);
    bool selecionado() const { return m_sel; }
    /** Estilo do rótulo: fundo branco (área de trabalho) ou transparente. */
    void setFundoRotulo(bool b) { m_fundoRotulo = b; update(); }
    /** Sem o nome embaixo (o nome vira dica do mouse). */
    void setSemRotulo(bool b);
    bool foiMovido() const { return m_movido; }
    void setMovido(bool m) { m_movido = m; }

    /** Rótulo numa linha só, cortado com "..." (ícones da área de trabalho: ficam mais baixos). */
    void setUmaLinha(bool b);
    /** Clique esquerdo já abre (duploClique); o menu fica só no botão direito (área de trabalho). */
    void setCliqueAbre(bool b) { m_cliqueAbre = b; }

    static QSize tamanho();
    /** Tamanho dos ícones de uma linha (área de trabalho). */
    static QSize tamanhoUmaLinha();

signals:
    void clicado(QPoint global);
    void duploClique();
    void movido();

protected:
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *) override;
    void mouseMoveEvent(QMouseEvent *) override;
    void mouseReleaseEvent(QMouseEvent *) override;
    void mouseDoubleClickEvent(QMouseEvent *) override;

private:
    QIcon m_icone;
    QString m_rotulo;
    bool m_sel = false;
    bool m_fundoRotulo = false;
    bool m_umaLinha = false;
    bool m_semRotulo = false;
    bool m_cliqueAbre = false;
    bool m_arrastando = false;
    bool m_movido = false;
    QPoint m_inicio, m_posInicial;
    QTimer m_timerClique;
    QPoint m_posClique;
};

/** Área cliente MDI (o fundo branco do Gerenciador de Programas). */
class AreaMdi312 : public QWidget {
    Q_OBJECT
public:
    explicit AreaMdi312(QWidget *parent = nullptr);

    void adicionar(Janela312 *j, const QIcon &iconeMin);
    void remover(Janela312 *j);
    QList<Janela312 *> janelas() const { return m_janelas; }
    Janela312 *ativa() const { return m_ativa; }
    Janela312 *maximizada() const;

    void ativar(Janela312 *j);
    void minimizar(Janela312 *j);
    void maximizar(Janela312 *j);
    void restaurar(Janela312 *j);
    void proxima();

    void emCascata();
    void ladoALado();
    void organizarIcones();
    void reorganizarIcones();
    void manterVisiveis();

    IconeMinimizado *iconeDe(Janela312 *j) const;

signals:
    void ativaMudou(Janela312 *j);
    void maximizadaMudou(Janela312 *j);   // nullptr quando nenhuma
    void menuControle(Janela312 *j, QPoint global);
    void layoutMudou();

protected:
    void resizeEvent(QResizeEvent *) override;
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *) override;

private:
    QPoint proximaPosicaoIcone() const;
    QList<Janela312 *> m_janelas;   // ordem de empilhamento
    QList<Janela312 *> m_criacao;   // ordem dos grupos
    QHash<Janela312 *, IconeMinimizado *> m_icones;
    QPointer<Janela312> m_ativa;
    int m_cascata = 0;
};
