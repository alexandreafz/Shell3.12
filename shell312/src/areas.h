// areas.h - áreas de trabalho virtuais do KWin (D-Bus /VirtualDesktopManager)
#pragma once

#include <QList>
#include <QObject>
#include <QString>

namespace Areas {

struct Area {
    QString id;
    QString nome;
};

/** As áreas de trabalho, na ordem do KWin (vazio se o KWin não responder). */
QList<Area> lista();
/** Id da área atual. */
QString atual();
/** Vai para a área de número "indice" (0 = primeira); não faz nada se ela não existir. */
void irPara(int indice);

/** Avisa (mudou) quando a área atual muda ou quando áreas são criadas/removidas/renomeadas. */
class Observador : public QObject {
    Q_OBJECT
public:
    explicit Observador(QObject *pai = nullptr);
signals:
    void mudou();
private slots:
    void aviso() { emit mudou(); }
};

} // namespace Areas
