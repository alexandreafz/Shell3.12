// kwin.h - conversa com o KWin por scripts (funciona no Wayland e no X11)
//
// Um script fica carregado o tempo todo ("shell312-gerenciador-rastreio"): a cada mudança nas
// janelas ele chama org.alexandreafz.Shell312Gerenciador /Shell312Gerenciador janelas(json). As ações
// (ativar, minimizar, fechar, cascata...) são scripts curtos de uma vez só.
#pragma once

#include <QIcon>
#include <QList>
#include <QObject>
#include <QString>

struct JanelaKWin {
    QString id;           // internalId do KWin ({uuid})
    QString titulo;
    QString classe;       // resourceClass
    QString desktop;      // desktopFileName
    bool minimizada = false;
    bool ativa = false;
    qint64 pid = 0;
    QIcon icone() const;  // ícone do programa (pelo .desktop ou pela classe)
};

class KWin : public QObject {
    Q_OBJECT
public:
    static KWin &instancia();

    /** Título da janela da área de trabalho (o script a reconhece por ele + pid). */
    static QString tituloAreaTrabalho();

    bool disponivel() const;
    bool iniciarRastreio();
    void pararRastreio();

    const QList<JanelaKWin> &janelas() const { return m_janelas; }
    /** Janelas que entram na Lista de Tarefas / ícones da área de trabalho. */
    QList<JanelaKWin> tarefas() const;

    void ativar(const QString &id);
    /** Clique no ícone da área de trabalho: minimiza se for o programa da frente; senão, traz para a frente. */
    void alternar(const QString &id);
    void minimizar(const QString &id);
    void maximizar(const QString &id);
    void fechar(const QString &id);
    void emCascata();
    void ladoALado();
    /** Minimiza as janelas dos programas abertos (não as do próprio Shell 3.12). */
    void minimizarTodas();
    /** Janelas maximizadas param "reserva" pixels acima do rodapé (os ícones da área de trabalho
     *  continuam à vista). Um script fica carregado enquanto ligado; ao desligar, as janelas
     *  maximizadas voltam ao tamanho inteiro. */
    void limitarMaximizadas(bool ligar, int reserva = 0);

    // chamado pelo serviço D-Bus
    void receber(const QString &json);

signals:
    void mudou();

private:
    KWin() = default;
    bool rodarScript(const QString &codigo, const QString &nome, bool manter);
    void acao(const QString &id, const QString &js);

    QList<JanelaKWin> m_janelas;
    QString m_ultimaAtiva;
    int m_reserva = 0;
    int m_contador = 0;
};
