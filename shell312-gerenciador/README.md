# Shell 3.12 Gerenciador / Shell 3.12 Manager

[English](#english) · [Português](#português)

![Shell 3.12 Manager](docs/screenshot.png)

## English

Opens a full-screen retro desktop on top of your normal KDE Plasma 6 session, with the programs
that are really installed, and gives everything back when you exit. C++/Qt6 + KDE Frameworks
(KService, KIO, KConfig).

- **Desktop** (teal color or wallpaper), always below the other windows. Minimized programs become
  **desktop icons**: double click restores, one click opens the control menu. Double click on the
  background or **Ctrl+Esc** opens the **Window List** (Switch To, End Task, Cascade, Tile, Arrange Icons).
- **Program Groups** window with group windows (MDI): control menu box, ▼ ▲ buttons, minimized
  groups at the bottom, maximize inside the window.
  - The groups are built from the KDE menu the first time (Main, Accessories, Internet, Office,
    Graphics, Multimedia, Games, Education, Development, System, Other); after that the layout is yours.
  - **Favorites** group: the favorites of the Plasma menu, in the same order.
  - File: New, Open, Move (F7), Copy (F8), Delete, Properties, Run, **Find Program** (Ctrl+F).
  - Options: Auto Arrange, Minimize on Use, Save Settings on Exit, Confirm on Exit, Desktop
    (color, wallpaper, Plasma, shortcut), **Colors** (color schemes, clickable preview, color
    palette, save/remove schemes; the window borders of all programs change too).
  - Drag icons between groups (Ctrl copies). Ctrl+F6 / Ctrl+Tab: next group.
- **Classic window borders in all programs**: a KWin QML decoration (`res/kwin`), used only while
  the mode is open. Plasma panels go to "auto-hide" during the mode.
- 32-bit color icons and Plasma's smooth fonts.

![Colors](docs/colors.png)

### Usage

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j$(nproc)
./build/shell312-gerenciador --window     # try it in a normal window, without touching Plasma
packaging/build-deb.sh                    # Debian/Ubuntu: dist/shell312-gerenciador_<version>-1_<arch>.deb
../instalar.sh shell312-gerenciador       # other distributions
```

```
shell312-gerenciador                     opens the mode (global shortcut Meta+Alt+G)
shell312-gerenciador --toggle            opens, or closes if already open (what the shortcut runs)
shell312-gerenciador --restore           gives back the Plasma borders and panels (after a crash)
shell312-gerenciador --shortcut KEYS     sets the global shortcut ("" removes it)
shell312-gerenciador --window            normal window, without touching Plasma
shell312-gerenciador --manager           only the Program Groups window, without touching Plasma
shell312-gerenciador --screenshot FILE   saves a screenshot (test)
```

Both the English and the Portuguese option names work (`--window` = `--janela`).

Settings: `~/.config/shell312-gerenciador/` (`shell312-gerenciador.ini`, `grupos.ini` — delete it to
rebuild the groups from the KDE menu). Debug: `SHELL312G_DEBUG=1`.

**Hidden close button:** one click on the empty space just left of ▼ on the title bar closes the
window (on a maximized window, at the top of the screen, in the right corner). See **Help → Quick Help** (F1).

![Hidden close button](../shell312/docs/hidden-close.png)

## Português

Abre em tela cheia uma área de trabalho retrô por cima da sua sessão KDE Plasma 6 comum, com os
programas que estão instalados de verdade, e devolve tudo como estava ao sair. C++/Qt6 + KDE
Frameworks (KService, KIO, KConfig).

![Shell 3.12 Gerenciador](docs/captura.png)

- **Área de trabalho** (verde-azulada ou papel de parede), sempre por baixo das outras janelas.
  Programas minimizados viram **ícones na área de trabalho**: duplo clique restaura, um clique abre
  o menu de controle. Duplo clique no fundo ou **Ctrl+Esc** abre a **Lista de Tarefas** (Alternar
  para, Finalizar tarefa, Em cascata, Lado a lado, Organizar ícones).
- **Gerenciador de Programas** com janelas de grupo (MDI): caixa do menu de controle, botões ▼ ▲,
  grupos minimizados no rodapé, maximizar dentro da janela.
  - Na primeira vez os grupos são montados a partir do menu do KDE (Principal, Acessórios, Internet,
    Escritório, Gráficos, Multimídia, Jogos, Educação, Desenvolvimento, Sistema, Outros); depois o
    arranjo é seu.
  - Grupo **Favoritos**: os favoritos do menu do Plasma, na mesma ordem.
  - Arquivo: Novo, Abrir, Mover (F7), Copiar (F8), Excluir, Propriedades, Executar,
    **Procurar programa** (Ctrl+F).
  - Opções: Organizar automaticamente, Minimizar ao usar, Salvar configurações ao sair, Confirmar
    ao sair, Área de trabalho (cor, papel de parede, Plasma, atalho), **Cores** (esquemas, prévia
    clicável, paleta de cores, salvar/remover esquema; as bordas de todos os programas mudam junto).
  - Arrastar ícones entre grupos (Ctrl copia). Ctrl+F6 / Ctrl+Tab: próximo grupo.
- **Bordas de janela clássicas em todos os programas**: decoração QML do KWin (`res/kwin`), usada só
  enquanto o modo está aberto. Os painéis do Plasma ficam em "ocultar automaticamente" durante o modo.
- Ícones em cores de 32 bits e as fontes suavizadas do Plasma.

![Cores](docs/cores.png)

### Uso

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j$(nproc)
./build/shell312-gerenciador --janela     # testa numa janela comum, sem mexer no Plasma
packaging/build-deb.sh                    # Debian/Ubuntu: dist/shell312-gerenciador_<versão>-1_<arq>.deb
../instalar.sh shell312-gerenciador       # outras distribuições
```

```
shell312-gerenciador                 abre o modo (atalho global Meta+Alt+G)
shell312-gerenciador --alternar      abre, ou fecha se já estiver aberto (é o que o atalho roda)
shell312-gerenciador --restaurar     devolve bordas e painéis do Plasma (depois de um travamento)
shell312-gerenciador --atalho TECLAS define o atalho global ("" remove)
shell312-gerenciador --janela        janela comum, sem mexer no Plasma
shell312-gerenciador --gerenciador   só o Gerenciador de Programas, sem mexer no Plasma
shell312-gerenciador --captura ARQ   salva uma imagem da tela (teste)
```

Os nomes das opções em inglês também funcionam (`--window` = `--janela`).

Configuração: `~/.config/shell312-gerenciador/` (`shell312-gerenciador.ini`, `grupos.ini` — apagar
remonta os grupos a partir do menu do KDE). Diagnóstico: `SHELL312G_DEBUG=1`.

**Botão de fechar oculto:** um clique no espaço vazio logo à esquerda do ▼, na barra de título,
fecha a janela (numa janela maximizada, no topo da tela, no canto direito). Veja **Ajuda → Ajuda rápida** (F1).

![Botão de fechar oculto](../shell312/docs/fechar-oculto.png)

### Como funciona por dentro

- `src/kwin.cpp` — um script do KWin acompanha as janelas e avisa o programa por D-Bus
  (`org.alexandreafz.Shell312Gerenciador`); as ações (ativar, minimizar, fechar, cascata, lado a
  lado) são scripts curtos. Funciona no Wayland.
- `src/sessao.cpp` — troca a decoração no `kwinrc` e os painéis, guardando antes os valores originais.
- `src/janela312.cpp` — moldura, área MDI e ícones minimizados (desenho próprio).
- `src/programas.cpp` — grupos padrão (KApplicationTrader) e execução (KIO::ApplicationLauncherJob).
- `src/traducao.cpp` + `i18n/en.tsv` — interface em português ou inglês.

Autor / Author: **Alexandre Ferreira** — <https://github.com/alexandreafz/alexandreafz> · Licença / License: MIT
