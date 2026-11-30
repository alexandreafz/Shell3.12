// dialogos.h - caixas de diálogo do Gerenciador de Programas
#pragma once

#include "programas.h"

#include <QDialog>
#include <QPixmap>

class QLineEdit;
class QLabel;
class QComboBox;
class QCheckBox;
class QRadioButton;
class QPushButton;
class QKeySequenceEdit;

namespace Dialogos {

/** Arquivo > Novo: 0 = grupo, 1 = item, -1 = cancelado. */
int novo(QWidget *pai, bool itemPadrao);

/** Propriedades do grupo (nome). */
bool propriedadesGrupo(QWidget *pai, QString &nome, bool novo);

/** Propriedades do item. */
bool propriedadesItem(QWidget *pai, ItemPrograma &it, bool novo);

/** Mover/Copiar: devolve o índice do grupo de destino (-1 = cancelado). */
int escolherGrupo(QWidget *pai, const QString &titulo, const QString &item, const QString &grupoAtual,
                  const QStringList &grupos);

/** Arquivo > Executar. */
void executar(QWidget *pai);

/** Sair do Shell 3.12: true = confirmou. */
bool sairDoShell(QWidget *pai);

/** Desligar o computador (mesma caixa do Sair): true = confirmou. */
bool desligarComputador(QWidget *pai);

/** Ajuda > Sobre. */
void sobre(QWidget *pai);

/** Ajuda > Ajuda rápida: os recursos modernos e o botão de fechar oculto. */
void ajuda(QWidget *pai);

/** Barra de título com a área do botão de fechar oculto marcada (para a ajuda). */
QPixmap ilustracaoFechar();

/** Opções > Área de trabalho (cor, papel de parede, Plasma, atalho). true = mudou algo. */
bool areaDeTrabalho(QWidget *pai);

/** Mensagem no estilo clássico (ícone + texto + OK / OK-Cancelar). */
bool mensagem(QWidget *pai, const QString &titulo, const QString &texto, bool pergunta = false);

} // namespace Dialogos

/** Diálogo com o fundo cinza e botões à direita, no estilo clássico. */
class Dialogo312 : public QDialog {
    Q_OBJECT
public:
    explicit Dialogo312(QWidget *pai, const QString &titulo);
};
