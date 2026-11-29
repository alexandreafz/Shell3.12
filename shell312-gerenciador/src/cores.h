// cores.h - esquemas de cores (Opções > Cores)
#pragma once

#include <QColor>
#include <QList>
#include <QString>

class QWidget;

namespace Cores {

struct Esquema {
    QString nome;
    QList<QColor> cores; // uma por Estilo::Elemento (inclui a área de trabalho)
    bool proprio = false; // salvo pelo usuário (pode ser removido)
};

/** Esquemas que vêm com o programa ("Padrão", "Azul claro"...). */
QList<Esquema> esquemasPadrao();
/** Padrão + os salvos pelo usuário. */
QList<Esquema> esquemas();

/** Lê as cores salvas (shell312-gerenciador.ini, [Cores]) e passa para o Estilo, sem reaplicar. Chamar antes de Estilo::aplicar. */
void carregar();

/** A janela Cores. true = o usuário escolheu OK e as cores mudaram (já aplicadas e salvas). */
bool dialogo(QWidget *pai);

} // namespace Cores
