# Shell 3.12

[English](#english) · [Português](#português)

![Shell 3.12](docs/screenshot.png)

## English

The complete Shell 3.12: the retro desktop **instead of `plasmashell`**, with the **Tray** (system
tray programs and notifications) and the **"Plasma (Shell 3.12)"** login session. It has everything
from Shell 3.12 Manager (full-screen desktop, Program Groups, Window List, classic borders, color
schemes) and more:

- **Tray**: one window with **clock and system status** (analog clock, time, date, calendar,
  volume through `wpctl`, Wi-Fi through `nmcli`, battery, Bluetooth), **devices** (USB drives,
  external disks, phones and cameras: Open, safe Eject), the **system tray programs**
  (StatusNotifierItem) and the **notifications grouped by program** (unread marks, action buttons,
  Do Not Disturb, Clear All). When minimized it becomes a desktop icon with an envelope that
  **blinks** when something arrives; a small pop-up appears in the screen corner.
- **Mini tray** on the desktop (clock, sound, microphone, network, battery).
- **On-screen indicator** for the volume, microphone, brightness and keyboard keys (Fn+F1…F6).
- **"Plasma (Shell 3.12)" session** on the login screen: the normal Plasma session (KWin,
  shortcuts, screen lock, power management...) **without plasmashell**. plasmashell is masked only
  during this session (`systemctl --user mask --runtime`) and comes back when you log out — the
  normal Plasma session does not change. In this session, Exit Shell 3.12 ends the session and
  shell312 is restarted automatically if it crashes.
- **Meta** key shows Program Groups; **Meta+D** / **Meta+'** minimize and restore all windows;
  **Meta+1…4** switch virtual desktops.

### Usage

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j$(nproc)
./build/shell312 --window      # try it in a normal window, without touching Plasma
packaging/build-deb.sh         # Debian/Ubuntu: dist/shell312_<version>-1_<arch>.deb
../instalar.sh shell312        # other distributions
```

After installing, choose **Plasma (Shell 3.12)** on the login screen. It also works inside a
normal Plasma session (`shell312`, global shortcut Meta+Alt+S).

```
shell312             full-screen mode inside normal Plasma
shell312 --tray      opens the Tray
shell312 --manager   only the Program Groups window
shell312 --window    normal window, without touching Plasma
shell312 --restart   closes and reopens the running shell (e.g. after an upgrade)
shell312 --restore   gives back the Plasma borders and panels
shell312 --session   used by the Shell 3.12 session (does nothing outside it)
```

`shell312-barra-navegadores on|off|status` makes Firefox and Chrome use the system title bar
(with the classic borders) instead of drawing tabs in it. Close the browsers first; each changed
file gets a backup.

Both the English and the Portuguese option names work (`--window` = `--janela`).

Settings: `~/.config/shell312/`. Debug: `SHELL312_DEBUG=1 shell312 ...` shows tray items, menus
and notifications.

**Hidden close button:** one click on the empty space just left of ▼ on the title bar closes the
window (on a maximized window, at the top of the screen, in the right corner). See **Help → Quick Help** (F1).

![Hidden close button](docs/hidden-close.png)

## Português

O Shell 3.12 completo: a área de trabalho retrô **no lugar do `plasmashell`**, com a **Bandeja**
(programas da bandeja do sistema e notificações) e a sessão de login **"Plasma (Shell 3.12)"**.
Tem tudo do Shell 3.12 Gerenciador (área de trabalho em tela cheia, Gerenciador de Programas, Lista
de Tarefas, bordas clássicas, esquemas de cores) e mais:

![Shell 3.12](docs/captura.png)

- **Bandeja**: uma janela com **relógio e estado do sistema** (relógio de ponteiros, hora, data,
  calendário, volume pelo `wpctl`, Wi-Fi pelo `nmcli`, bateria, Bluetooth), **dispositivos**
  (pendrives, HDs externos, celulares e câmeras: Abrir, Ejetar com segurança), os **programas da
  bandeja do sistema** (StatusNotifierItem) e as **notificações agrupadas por programa** (marca de
  não lida, botões de ação, Não perturbe, Limpar todas). Minimizada, vira um ícone na área de
  trabalho com um envelope que **pisca** quando chega algo; aparece um aviso pequeno no canto da tela.
- **Mini bandeja** na área de trabalho (relógio, som, microfone, rede, bateria).
- **Indicador na tela** para as teclas de volume, microfone, brilho e teclado (Fn+F1…F6).
- **Sessão "Plasma (Shell 3.12)"** na tela de login: a sessão Plasma normal (KWin, atalhos,
  bloqueio de tela, energia...) **sem o plasmashell**. O plasmashell é desligado só durante essa
  sessão (`systemctl --user mask --runtime`) e volta ao sair — a sessão Plasma comum não muda.
  Nessa sessão, Sair do Shell 3.12 encerra a sessão, e o shell312 é reaberto sozinho se cair.
- Tecla **Meta** mostra o Gerenciador de Programas; **Meta+D** / **Meta+'** minimizam e devolvem
  as janelas; **Meta+1…4** trocam de área de trabalho.

### Uso

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j$(nproc)
./build/shell312 --janela      # testa numa janela comum, sem mexer no Plasma
packaging/build-deb.sh         # Debian/Ubuntu: dist/shell312_<versão>-1_<arq>.deb
../instalar.sh shell312        # outras distribuições
```

Depois de instalado, escolha **Plasma (Shell 3.12)** na tela de login. Também funciona dentro do
Plasma comum (`shell312`, atalho global Meta+Alt+S).

```
shell312                 modo em tela cheia dentro do Plasma comum
shell312 --bandeja       abre a Bandeja
shell312 --gerenciador   só o Gerenciador de Programas
shell312 --janela        janela comum, sem mexer no Plasma
shell312 --reiniciar     fecha e abre de novo o shell aberto (ex.: depois de atualizar)
shell312 --restaurar     devolve bordas e painéis do Plasma
shell312 --sessao        usado pela sessão Shell 3.12 (fora dela não faz nada)
```

`shell312-barra-navegadores ligar|desligar|estado` faz o Firefox e o Chrome usarem a barra de
título do sistema (com as bordas clássicas) em vez de desenhar as abas nela. Feche os navegadores
antes; cada arquivo alterado ganha um backup.

Os nomes das opções em inglês também funcionam (`--window` = `--janela`).

Configuração: `~/.config/shell312/`. Diagnóstico: `SHELL312_DEBUG=1 shell312 ...` mostra itens da
bandeja, menus e notificações.

**Botão de fechar oculto:** um clique no espaço vazio logo à esquerda do ▼, na barra de título,
fecha a janela (numa janela maximizada, no topo da tela, no canto direito). Veja **Ajuda → Ajuda rápida** (F1).

![Botão de fechar oculto](docs/fechar-oculto.png)

### Como funciona por dentro

- `src/sni.cpp` — hospedeiro StatusNotifierItem; menus `com.canonical.dbusmenu` viram QMenu.
- `src/notificacoes.cpp` — servidor `org.freedesktop.Notifications` (só assume se estiver livre).
- `src/indicador.cpp` — indicador na tela; na sessão Shell 3.12 atende `org.kde.osdService`.
- `src/bandeja.cpp` — janela da Bandeja, ícone com contador e o aviso no canto.
- `src/traducao.cpp` + `i18n/en.tsv` — interface em português ou inglês.
- `packaging/sessao/` — `shell312-sessao` (inicia o Plasma sem o plasmashell), `shell312-laco`
  (início automático; reabre se cair) e os `.desktop` da sessão e do autostart.

Autor / Author: **Alexandre Ferreira** — <https://github.com/alexandreafz/alexandreafz> · Licença / License: MIT
