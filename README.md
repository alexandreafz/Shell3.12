# Shell 3.12

**A retro desktop shell for KDE Plasma 6, written in C++/Qt6.**
**Um shell retrô para o KDE Plasma 6, feito em C++/Qt6.**

[English](#english) · [Português](#português)

![Shell 3.12](shell312/docs/screenshot.png)

---

## English

Shell 3.12 brings back the look and feel of the early-90s desktops (program groups, minimized
programs as icons, beveled grey buttons, classic window borders) on top of a modern Plasma 6
desktop, with full 32-bit colors and smooth fonts.

The repository has two programs, which can be installed side by side:

| Program | What it is |
|---|---|
| [**shell312**](shell312/) — *Shell 3.12* | The complete shell: replaces `plasmashell` with the retro desktop, program groups, a **Tray** window (clock, volume, network, battery, Bluetooth, devices, system tray programs and notifications), an on-screen indicator for volume/brightness keys and a **"Plasma (Shell 3.12)"** login session. |
| [**shell312-gerenciador**](shell312-gerenciador/) — *Shell 3.12 Manager* | A lighter version: opens the retro desktop full screen on top of your normal Plasma session and gives everything back when you exit. |

The interface is in English or Brazilian Portuguese, following the system language
(force one with `SHELL312_IDIOMA=en` or `SHELL312_IDIOMA=pt`).

![Shell 3.12 Manager](shell312-gerenciador/docs/screenshot.png)

### 📥 Download the package (no building needed)

1. Open the [**latest release**][release] and download the `.deb` files under *Assets*:
   `shell312_….deb` (Shell 3.12) and/or `shell312-gerenciador_….deb` (Shell 3.12 Manager).
2. Install them with a double click in your package installer, or in the terminal:
   ```sh
   sudo apt install ./shell312_*.deb ./shell312-gerenciador_*.deb
   ```
3. Log out and choose **Plasma (Shell 3.12)** on the login screen, or run `shell312` inside
   your normal Plasma session.

Requires Debian 13 (trixie) or newer, or Ubuntu/Kubuntu 25.04 or newer, with KDE Plasma 6.
Other distributions: see below.

> [!NOTE]
> Shell 3.12 has **only been tested on Debian 13.8** (KDE Plasma 6). It should work on other
> distributions and versions, but they have not been tested.

### Building from source

**Debian / Ubuntu** — build a `.deb` for each program:

```sh
shell312/packaging/build-deb.sh
shell312-gerenciador/packaging/build-deb.sh
sudo apt install ./shell312/dist/shell312_*.deb ./shell312-gerenciador/dist/shell312-gerenciador_*.deb
```

**Any other distribution** (Fedora, Arch, openSUSE...) — build and install with one script:

```sh
./instalar.sh                         # both programs, into /usr
./instalar.sh shell312                # only one of them
./instalar.sh --desinstalar           # uninstall
```

The script lists the packages to install if something is missing. Requirements: CMake ≥ 3.19,
a C++17 compiler, Qt 6 (Widgets, DBus, Sql) and KDE Frameworks 6 (KService, KIO, KConfig, Solid),
running on KDE Plasma 6 (KWin).

### Using

- **Shell 3.12**: choose the **Plasma (Shell 3.12)** session on the login screen, or run
  `shell312` inside a normal Plasma session (global shortcut **Meta+Alt+S**).
- **Shell 3.12 Manager**: run `shell312-gerenciador` (global shortcut **Meta+Alt+G**).
- If something is left behind after a crash (classic borders, hidden panels): `shell312 --restore` (or `shell312-gerenciador --restore`).
- Try it without touching Plasma: `shell312 --window` (opens in a normal window).

### Quick help

> [!TIP]
> **Hidden close button.** Windows show only ▼ and ▲ on the title bar, in the classic style, but
> the close button is still there, hidden: **one click on the empty space just left of ▼** (as wide
> as three buttons) closes the window, like the X. On a **maximized** window that space is at the
> **top of the screen**, in the right corner. Alt+F4 and *Close* in the control menu also work.

![Hidden close button](shell312/docs/hidden-close.png)

Modern features (all of them are also in **Help → Quick Help**, F1):

- **Shut down the computer**: right-click on the desktop and choose *Shut Down the Computer*.
- **Find Program** (File, **Ctrl+F**): type part of the name and press Enter; *Show in Group* shows where it is.
- **Options** and **Window** menus: auto arrange, minimize on use, color schemes, desktop and global
  shortcut; icons of open programs on the desktop, focus follows mouse, maximize above the icons
  and the **Tray** (clock, volume, network, battery, devices, tray programs and notifications).
- **Window List** (**Ctrl+Esc**); **Meta** shows Program Groups, **Meta+D** / **Meta+'** minimize and
  restore all windows, **Meta+1…4** switch virtual desktops (Shell 3.12).

| Find Program | Options menu | Window menu |
|---|---|---|
| ![Find Program](shell312/docs/find.png) | ![Options menu](shell312/docs/options.png) | ![Window menu](shell312/docs/window-menu.png) |

![Quick Help](shell312/docs/help.png)

### Suggestion: winfile-qt

To complete the retro desktop, try **[winfile-qt](https://github.com/alexandreafz/winfile-qt)**:
a classic two-pane file manager (tree and list) for Linux, written in C++/Qt6.

### ☕ Support the project

If Shell 3.12 helped you, consider buying me a coffee:

<a href="https://buymeacoffee.com/alexandreafz"><img src="https://cdn.buymeacoffee.com/buttons/v2/default-yellow.png" alt="Buy me a coffee" height="60" width="217"></a>

### Author and license

Made by **Alexandre Ferreira** — <https://github.com/alexandreafz/alexandreafz>.
Released under the [MIT License](LICENSE).

*Shell 3.12 is an independent project, not affiliated with or endorsed by any company.
All product names mentioned belong to their owners.*

---

## Português

O Shell 3.12 traz de volta a aparência das áreas de trabalho do começo dos anos 90 (grupos de
programas, programas minimizados como ícones, botões cinza em relevo, bordas de janela clássicas)
sobre um Plasma 6 moderno, com cores de 32 bits e fontes suavizadas.

O repositório tem dois programas, que podem ficar instalados juntos:

| Programa | O que é |
|---|---|
| [**shell312**](shell312/) — *Shell 3.12* | O shell completo: substitui o `plasmashell` pela área de trabalho retrô, grupos de programas, uma janela **Bandeja** (relógio, volume, rede, bateria, Bluetooth, dispositivos, programas da bandeja do sistema e notificações), indicador na tela para as teclas de volume/brilho e uma sessão de login **"Plasma (Shell 3.12)"**. |
| [**shell312-gerenciador**](shell312-gerenciador/) — *Shell 3.12 Gerenciador* | Versão mais leve: abre a área de trabalho retrô em tela cheia sobre a sua sessão Plasma comum e devolve tudo como estava ao sair. |

A interface fica em português do Brasil ou em inglês, conforme o idioma do sistema
(para forçar um deles: `SHELL312_IDIOMA=pt` ou `SHELL312_IDIOMA=en`).

![Shell 3.12](shell312/docs/captura.png)

### 📥 Baixar o pacote (sem compilar)

1. Abra a [**última versão**][release] e baixe os arquivos `.deb` em *Assets*:
   `shell312_….deb` (Shell 3.12) e/ou `shell312-gerenciador_….deb` (Shell 3.12 Gerenciador).
2. Instale com dois cliques no instalador de pacotes, ou no terminal:
   ```sh
   sudo apt install ./shell312_*.deb ./shell312-gerenciador_*.deb
   ```
3. Saia da sessão e escolha **Plasma (Shell 3.12)** na tela de login, ou rode `shell312` dentro
   do Plasma comum.

Requer Debian 13 (trixie) ou mais novo, ou Ubuntu/Kubuntu 25.04 ou mais novo, com KDE Plasma 6.
Outras distribuições: veja abaixo.

> [!NOTE]
> O Shell 3.12 **só foi testado no Debian 13.8** (KDE Plasma 6). Em outras distribuições e versões deve
> funcionar, mas não foi testado.

### Compilar a partir do código

**Debian / Ubuntu** — gere um `.deb` para cada programa:

```sh
shell312/packaging/build-deb.sh
shell312-gerenciador/packaging/build-deb.sh
sudo apt install ./shell312/dist/shell312_*.deb ./shell312-gerenciador/dist/shell312-gerenciador_*.deb
```

**Qualquer outra distribuição** (Fedora, Arch, openSUSE...) — compile e instale com um script:

```sh
./instalar.sh                         # os dois programas, em /usr
./instalar.sh shell312                # só um deles
./instalar.sh --desinstalar           # desinstalar
```

Se faltar algo, o script mostra os pacotes a instalar. Requisitos: CMake ≥ 3.19, compilador C++17,
Qt 6 (Widgets, DBus, Sql) e KDE Frameworks 6 (KService, KIO, KConfig, Solid), rodando no KDE
Plasma 6 (KWin).

### Uso

- **Shell 3.12**: escolha a sessão **Plasma (Shell 3.12)** na tela de login, ou rode `shell312`
  dentro do Plasma comum (atalho global **Meta+Alt+S**).
- **Shell 3.12 Gerenciador**: rode `shell312-gerenciador` (atalho global **Meta+Alt+G**).
- Se algo ficar para trás depois de um travamento (bordas clássicas, painéis ocultos):
  `shell312 --restaurar` (ou `shell312-gerenciador --restaurar`).
- Para experimentar sem mexer no Plasma: `shell312 --janela` (abre numa janela comum).

### Ajuda rápida

> [!TIP]
> **Botão de fechar oculto.** As janelas mostram só ▼ e ▲ na barra de título, como no estilo
> clássico, mas o botão de fechar continua lá, oculto: **um clique no espaço vazio logo à esquerda
> do ▼** (da largura de três botões) fecha a janela, como o X. Numa janela **maximizada**, esse
> espaço fica no **topo da tela**, no canto direito. Alt+F4 e *Fechar* no menu de controle também
> funcionam.

![Botão de fechar oculto](shell312/docs/fechar-oculto.png)

Recursos modernos (tudo isso também está em **Ajuda → Ajuda rápida**, F1):

- **Desligar o computador**: clique com o botão direito na área de trabalho e escolha *Desligar o computador*.
- **Procurar programa** (Arquivo, **Ctrl+F**): digite parte do nome e tecle Enter; *Mostrar no grupo*
  mostra onde ele está.
- Menus **Opções** e **Janela**: organizar automaticamente, minimizar ao usar, esquemas de cores,
  área de trabalho e atalho global; ícones dos programas abertos na área de trabalho, foco ao passar
  o mouse, maximizar acima dos ícones e a **Bandeja** (relógio, volume, rede, bateria, dispositivos,
  programas da bandeja e notificações).
- **Lista de Tarefas** (**Ctrl+Esc**); **Meta** mostra o Gerenciador de Programas, **Meta+D** /
  **Meta+'** minimizam e devolvem as janelas, **Meta+1…4** trocam de área de trabalho (Shell 3.12).

| Procurar programa | Menu Opções | Menu Janela |
|---|---|---|
| ![Procurar programa](shell312/docs/procurar.png) | ![Menu Opções](shell312/docs/opcoes.png) | ![Menu Janela](shell312/docs/janela.png) |

![Ajuda rápida](shell312/docs/ajuda.png)

### Sugestão: winfile-qt

Para completar a área de trabalho retrô, experimente o **[winfile-qt](https://github.com/alexandreafz/winfile-qt)**:
um gerenciador de arquivos clássico, com árvore e lista, para Linux, feito em C++/Qt6.

### ☕ Apoie o projeto

Se o Shell 3.12 te ajudou, considere me pagar um café:

<a href="https://buymeacoffee.com/alexandreafz"><img src="https://cdn.buymeacoffee.com/buttons/v2/default-yellow.png" alt="Me pague um café" height="60" width="217"></a>

### Autor e licença

Feito por **Alexandre Ferreira** — <https://github.com/alexandreafz/alexandreafz>.
Distribuído sob a [Licença MIT](LICENSE).

*O Shell 3.12 é um projeto independente, sem vínculo com nenhuma empresa nem endossado por ela.
Os nomes de produtos citados pertencem aos seus donos.*

[release]: https://github.com/alexandreafz/Shell3.12/releases/latest
