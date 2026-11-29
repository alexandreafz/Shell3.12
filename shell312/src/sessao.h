// sessao.h - liga/desliga o "modo Shell 3.12" no Plasma e restaura tudo depois
//
// Ao entrar: guarda as configurações atuais em ~/.config/shell312/restaurar.ini,
// instala o tema Aurorae "shell312" em ~/.local/share/aurorae/themes, troca a
// decoração do KWin (botões: menu à esquerda; minimizar e maximizar à direita)
// e põe os painéis do Plasma em "ocultar automaticamente".
// Ao sair (ou com "shell312 --restaurar"): volta tudo como estava.
// Se o programa cair, o restaurar.ini continua lá e a próxima execução não
// sobrescreve os valores originais.
#pragma once

#include <QString>

namespace Sessao {

void entrar();
void sair();
/** Restaura sem precisar da interface (shell312 --restaurar). */
bool restaurarPendente();
/** Desliga o computador pelo KDE (fecha os programas direito e desliga). */
void desligarComputador();

/** O plasmashell (painéis, papel de parede, bandeja) está rodando? */
bool plasmaAberto();
/** Opções > Fechar o Plasma: devolve os painéis ao estado original e roda "kquitapp6 plasmashell".
 *  Assim, um "kstart plasmashell" depois traz os painéis sem "ocultar automaticamente". */
void fecharPlasma();
/** Opções > Abrir o Plasma: "kstart plasmashell". Também é feito ao sair do Shell 3.12 e no --restaurar. */
void abrirPlasma();

/** Depois de mudar o esquema de cores: regrava o tema das bordas com as novas cores e avisa o KWin. */
void atualizarCores();

/** Janela > Foco ao passar o mouse: com o modo aberto, põe o KWin em "foco segue o mouse" (ligar) ou
 *  devolve a política original (desligar). O original fica em restaurar.ini e volta ao sair. */
void aplicarFoco(bool ligar);

/** Estamos na sessão "Plasma (Shell 3.12)" (o shell312 no lugar do plasmashell)? */
bool modoSessao();
/** Sai da sessão (Sair do Shell 3.12 nessa sessão). */
void encerrarSessao();

} // namespace Sessao
