// grupo.h - ícones de programas de um grupo (conteúdo da janela do grupo)
#pragma once

#include "programas.h"

#include <QListWidget>
#include <QStyledItemDelegate>

enum PapelItem {
    PapelDesktop = Qt::UserRole + 1,
    PapelComando,
    PapelIcone,
    PapelPasta,
};

class VisaoGrupo : public QListWidget {
    Q_OBJECT
public:
    explicit VisaoGrupo(QWidget *parent = nullptr);

    void carregar(const QList<ItemPrograma> &itens, bool usarPosicoes);
    QList<ItemPrograma> itens() const;
    ItemPrograma item(int linha) const;
    void definirItem(int linha, const ItemPrograma &it);
    void adicionarItem(const ItemPrograma &it);
    void setAutoOrganizar(bool a);
    void organizar();
    /** Janela do grupo ativa? (destaque do rótulo só no grupo ativo) */
    bool grupoAtivo() const;

signals:
    void alterado();
    void executar(const ItemPrograma &it);

protected:
    void dropEvent(QDropEvent *e) override;
    void keyPressEvent(QKeyEvent *e) override;
    void focusInEvent(QFocusEvent *e) override;
    void focusOutEvent(QFocusEvent *e) override;

private:
    static QListWidgetItem *novoItem(const ItemPrograma &it);
};

class DelegadoIcone : public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;
    void paint(QPainter *p, const QStyleOptionViewItem &opt, const QModelIndex &idx) const override;
    QSize sizeHint(const QStyleOptionViewItem &opt, const QModelIndex &idx) const override;
    static QSize celula();
};
