// areatrabalho.h - a "tela" do Shell 3.12: fundo em tela cheia + programas minimizados como ícones
#pragma once

#include <QHash>
#include <QPixmap>
#include <QPointer>
#include <QWidget>

class IconeMinimizado;
class QDialog;

class AreaTrabalho : public QWidget {
    Q_OBJECT
public:
    explicit AreaTrabalho(QWidget *parent = nullptr);

    void recarregarAparencia();
    void organizarIcones();
    void atualizarJanelas();

signals:
    void listaTarefasPedida();
    void sairPedido();
    void desligarPedido();
    void areaTrabalhoPedida();

protected:
    void paintEvent(QPaintEvent *) override;
    void mouseDoubleClickEvent(QMouseEvent *) override;
    void mousePressEvent(QMouseEvent *) override;
    void resizeEvent(QResizeEvent *) override;
    void keyPressEvent(QKeyEvent *) override;

private:
    QPoint proximaPosicao() const;
    void menuIcone(const QString &id, QPoint global);

    QHash<QString, IconeMinimizado *> m_icones; // id da janela do KWin -> ícone
    QPixmap m_papel;
};

/** Lista de Tarefas (Ctrl+Esc ou duplo clique na área de trabalho). */
class ListaTarefas : public QWidget {
    Q_OBJECT
public:
    explicit ListaTarefas(QWidget *parent = nullptr);
    void abrir();

signals:
    void organizarIconesPedido();

protected:
    void keyPressEvent(QKeyEvent *) override;
    void changeEvent(QEvent *) override;

private:
    void preencher();
    QString idAtual() const;
    class QListWidget *m_lista;
};
