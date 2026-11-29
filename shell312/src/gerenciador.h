// gerenciador.h - Gerenciador de Programas (janela principal)
#pragma once

#include "programas.h"

#include <QHash>
#include <QMainWindow>
#include <QPointer>

class AreaMdi312;
class Janela312;
class VisaoGrupo;
class QAction;
class QMenu;
class QWidget;

class GerenciadorProgramas : public QMainWindow {
    Q_OBJECT
public:
    explicit GerenciadorProgramas(QWidget *parent = nullptr);

    void salvar(bool layout = true);
    AreaMdi312 *area() const { return m_area; }
    /** Não pergunta "Sair do Shell 3.12" ao fechar (o modo está sendo encerrado de fora). */
    void setSaindo(bool s) { m_saindo = s; }

signals:
    void sairPedido();
    void listaTarefasPedida();
    void areaTrabalhoMudou();
    void limiteMaximizarMudou();
    void iconesAbertosMudou();
    void bandejaPedida();

protected:
    void closeEvent(QCloseEvent *e) override;
    void showEvent(QShowEvent *e) override;

private:
    void criarMenus();
    void carregarGrupos();
    Janela312 *criarGrupo(const GrupoProgramas &g);
    VisaoGrupo *visao(Janela312 *j) const { return m_visoes.value(j); }
    Janela312 *grupoAtual() const;          // ativo ou ícone selecionado
    Janela312 *iconeSelecionado() const;
    void atualizarMenuJanela();
    void atualizarMaximizada(Janela312 *j);
    void menuControle(Janela312 *j, QPoint global);
    QStringList nomesGrupos() const;
    void agendarSalvar();

    // ações
    void novo();
    void abrir();
    void moverOuCopiar(bool copiar);
    void excluir();
    void propriedades();
    void procurar();
    void atualizarProgramas();
    void executarItem(const ItemPrograma &it);

    AreaMdi312 *m_area;
    QList<Janela312 *> m_ordem;              // ordem dos grupos (para salvar e para o menu Janela)
    QHash<Janela312 *, VisaoGrupo *> m_visoes;
    QMenu *m_menuJanela = nullptr;
    QAction *m_aAuto = nullptr, *m_aMin = nullptr, *m_aSalvar = nullptr;
    QList<QAction *> m_acoesGrupos;
    QWidget *m_cantoEsq = nullptr, *m_cantoDir = nullptr; // caixa de controle e Restaurar do grupo maximizado
    QPointer<Janela312> m_maxima;
    QPointer<Janela312> m_favoritos; // grupo dos favoritos do menu do Plasma
    bool m_saindo = false;
    bool m_carregado = false;
    bool m_salvarAgendado = false;
};
