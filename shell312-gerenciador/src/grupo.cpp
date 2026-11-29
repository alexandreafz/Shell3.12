// grupo.cpp
#include "grupo.h"

#include "estilo.h"
#include "janela312.h"

#include <QDropEvent>
#include <QKeyEvent>
#include <QPainter>
#include <QTimer>

using namespace Estilo;

// ============================================================== delegado

QSize DelegadoIcone::celula() { return QSize(88, 72); }

QSize DelegadoIcone::sizeHint(const QStyleOptionViewItem &, const QModelIndex &) const { return celula() - QSize(4, 4); }

void DelegadoIcone::paint(QPainter *p, const QStyleOptionViewItem &opt, const QModelIndex &idx) const {
    p->save();
    p->setRenderHint(QPainter::SmoothPixmapTransform);
    const QRect r = opt.rect;
    const QIcon ic = idx.data(Qt::DecorationRole).value<QIcon>();
    const QRect ri(r.left() + (r.width() - tamIcone) / 2, r.top() + 2, tamIcone, tamIcone);
    ic.paint(p, ri);

    p->setFont(fonteIcone());
    const QFontMetrics fm = p->fontMetrics();
    const int larg = r.width() - 2;
    int quebra = Qt::AlignHCenter | Qt::TextWordWrap;
    for (const QString &palavra : idx.data(Qt::DisplayRole).toString().split(QLatin1Char(' ')))
        if (fm.horizontalAdvance(palavra) > larg) quebra = Qt::AlignHCenter | Qt::TextWrapAnywhere;
    QString texto = idx.data(Qt::DisplayRole).toString();
    QRect rt = fm.boundingRect(QRect(0, 0, larg, 1000), quebra, texto);
    if (rt.height() > fm.lineSpacing() * 2) {
        texto = fm.elidedText(texto, Qt::ElideRight, larg * 2 - fm.horizontalAdvance(QStringLiteral("...")) * 2);
        rt = fm.boundingRect(QRect(0, 0, larg, 1000), quebra, texto);
        rt.setHeight(qMin(rt.height(), fm.lineSpacing() * 2));
    }
    rt.moveTop(ri.bottom() + 4);
    rt.moveLeft(r.left() + (r.width() - rt.width()) / 2);

    auto *v = qobject_cast<const VisaoGrupo *>(opt.widget);
    const bool ativo = v ? v->grupoAtivo() : true;
    const bool sel = (opt.state & QStyle::State_Selected) && ativo;
    if (sel) p->fillRect(rt.adjusted(-2, 0, 2, 1), cor(Realce));
    p->setPen(cor(sel ? TextoRealcado : TextoJanela));
    p->drawText(rt, quebra, texto);
    if ((opt.state & QStyle::State_HasFocus) && !sel && ativo) {
        p->setPen(QPen(preto, 1, Qt::DotLine));
        p->drawRect(rt.adjusted(-2, 0, 1, 0));
    }
    p->restore();
}

// ============================================================== visão

VisaoGrupo::VisaoGrupo(QWidget *parent) : QListWidget(parent) {
    setViewMode(QListView::IconMode);
    setMovement(QListView::Snap);
    setGridSize(DelegadoIcone::celula());
    setSpacing(0);
    setWordWrap(true);
    setUniformItemSizes(true);
    setSelectionMode(QAbstractItemView::SingleSelection);
    setDragDropMode(QAbstractItemView::DragDrop);
    setDefaultDropAction(Qt::MoveAction);
    setFrameShape(QFrame::NoFrame);
    setItemDelegate(new DelegadoIcone(this));
    setResizeMode(QListView::Adjust);
    setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    setStyleSheet(QStringLiteral("QListWidget { border: none; }"));

    connect(this, &QListWidget::itemActivated, this, [this](QListWidgetItem *i) { emit executar(item(row(i))); });
    connect(model(), &QAbstractItemModel::rowsInserted, this, [this] {
        // um item vindo de outro grupo: seleciona e salva
        QTimer::singleShot(0, this, &VisaoGrupo::alterado);
    });
    connect(model(), &QAbstractItemModel::rowsRemoved, this, &VisaoGrupo::alterado);
    connect(this, &QListView::indexesMoved, this, &VisaoGrupo::alterado);
}

bool VisaoGrupo::grupoAtivo() const {
    for (QWidget *w = parentWidget(); w; w = w->parentWidget())
        if (auto *j = qobject_cast<Janela312 *>(w)) return j->ativa();
    return true;
}

QListWidgetItem *VisaoGrupo::novoItem(const ItemPrograma &it) {
    auto *i = new QListWidgetItem(it.iconeQt(), it.nome);
    i->setData(PapelDesktop, it.desktop);
    i->setData(PapelComando, it.comando);
    i->setData(PapelIcone, it.icone);
    i->setData(PapelPasta, it.pasta);
    i->setFlags(Qt::ItemIsSelectable | Qt::ItemIsEnabled | Qt::ItemIsDragEnabled);
    return i;
}

void VisaoGrupo::carregar(const QList<ItemPrograma> &itens, bool usarPosicoes) {
    QSignalBlocker b(this);
    QSignalBlocker bm(model());
    clear();
    for (const ItemPrograma &it : itens) addItem(novoItem(it));
    if (usarPosicoes) {
        doItemsLayout();
        for (int i = 0; i < itens.size(); ++i)
            if (itens[i].pos.x() >= 0) setPositionForIndex(itens[i].pos, model()->index(i, 0));
    }
}

ItemPrograma VisaoGrupo::item(int linha) const {
    ItemPrograma it;
    const QListWidgetItem *i = QListWidget::item(linha);
    if (!i) return it;
    it.nome = i->text();
    it.desktop = i->data(PapelDesktop).toString();
    it.comando = i->data(PapelComando).toString();
    it.icone = i->data(PapelIcone).toString();
    it.pasta = i->data(PapelPasta).toString();
    const QRect r = visualRect(model()->index(linha, 0));
    it.pos = r.topLeft() + QPoint(horizontalOffset(), verticalOffset());
    return it;
}

QList<ItemPrograma> VisaoGrupo::itens() const {
    QList<ItemPrograma> l;
    for (int i = 0; i < count(); ++i) l << item(i);
    return l;
}

void VisaoGrupo::definirItem(int linha, const ItemPrograma &it) {
    QListWidgetItem *i = QListWidget::item(linha);
    if (!i) return;
    i->setText(it.nome);
    i->setIcon(it.iconeQt());
    i->setData(PapelDesktop, it.desktop);
    i->setData(PapelComando, it.comando);
    i->setData(PapelIcone, it.icone);
    i->setData(PapelPasta, it.pasta);
    emit alterado();
}

void VisaoGrupo::adicionarItem(const ItemPrograma &it) {
    addItem(novoItem(it));
    setCurrentRow(count() - 1);
}

void VisaoGrupo::setAutoOrganizar(bool a) {
    setResizeMode(a ? QListView::Adjust : QListView::Fixed);
    if (a) organizar();
}

void VisaoGrupo::organizar() {
    doItemsLayout();
    emit alterado();
}

void VisaoGrupo::dropEvent(QDropEvent *e) {
    // Ctrl copia, senão move (também entre grupos), no estilo clássico
    if (e->source() != this) {
        e->setDropAction((e->modifiers() & Qt::ControlModifier) ? Qt::CopyAction : Qt::MoveAction);
    }
    QListWidget::dropEvent(e);
    if (e->source() != this) {
        for (int i = 0; i < count(); ++i) {
            QListWidgetItem *it = QListWidget::item(i);
            it->setFlags(Qt::ItemIsSelectable | Qt::ItemIsEnabled | Qt::ItemIsDragEnabled);
        }
        if (resizeMode() == QListView::Adjust) QTimer::singleShot(0, this, [this] { doItemsLayout(); });
    }
    emit alterado();
}

void VisaoGrupo::keyPressEvent(QKeyEvent *e) {
    if ((e->key() == Qt::Key_Return || e->key() == Qt::Key_Enter) && !(e->modifiers() & Qt::AltModifier)) {
        if (currentRow() >= 0) emit executar(item(currentRow()));
        return;
    }
    QListWidget::keyPressEvent(e);
}

void VisaoGrupo::focusInEvent(QFocusEvent *e) {
    QListWidget::focusInEvent(e);
    if (currentRow() < 0 && count() > 0) setCurrentRow(0);
    viewport()->update();
}

void VisaoGrupo::focusOutEvent(QFocusEvent *e) {
    QListWidget::focusOutEvent(e);
    viewport()->update();
}
