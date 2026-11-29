// programas.h - itens e grupos do Gerenciador de Programas
//
// Na primeira execução os grupos são montados com os programas instalados
// (menu do KDE / arquivos .desktop), separados por categoria. Depois disso o
// arranjo fica em ~/.config/shell312-gerenciador/grupos.ini e é do usuário.
#pragma once

#include <QIcon>
#include <QList>
#include <QPoint>
#include <QRect>
#include <QString>
#include <QStringList>

/** Item interno "Cores" (abre Opções > Cores em vez de um programa). */
inline const QString COMANDO_CORES = QStringLiteral("shell312-gerenciador:cores");

struct ItemPrograma {
    QString nome;
    QString desktop;     // id do .desktop (ex.: org.kde.kate.desktop); vazio = comando
    QString comando;     // usado quando não há .desktop (ou para sobrepor)
    QString icone;       // nome do ícone no tema ou caminho
    QString pasta;       // pasta de trabalho
    QPoint pos{-1, -1};  // posição na janela do grupo (-1 = organizar)

    QIcon iconeQt() const;
    /** Abre o programa. Devolve mensagem de erro (vazia se deu certo). */
    QString executar() const;
};

struct GrupoProgramas {
    QString nome;
    QList<ItemPrograma> itens;
    QRect geometria;       // dentro do Gerenciador de Programas
    int estado = 0;        // 0 normal, 1 minimizado, 2 maximizado
    QPoint posIcone{-1, -1};
    bool favoritos = false; // grupo sincronizado com os favoritos do menu do Plasma
};

namespace Programas {

/** Grupos iniciais, a partir dos programas instalados. */
QList<GrupoProgramas> gruposPadrao();
/** Programas instalados que ainda não estão em nenhum grupo (para "Atualizar programas"). */
QList<QPair<QString, ItemPrograma>> novosProgramas(const QList<GrupoProgramas> &grupos);

QList<GrupoProgramas> carregar(bool *existia = nullptr);
void salvar(const QList<GrupoProgramas> &grupos);

/** Favoritos do menu do Plasma (Kickoff), na mesma ordem do menu. */
QList<ItemPrograma> favoritosPlasma();

/** Executa uma linha de comando (Arquivo > Executar). */
QString executarComando(const QString &linha, const QString &pasta = {});

/** Abre um .desktop pelo id. */
QString executarDesktop(const QString &id);

} // namespace Programas
