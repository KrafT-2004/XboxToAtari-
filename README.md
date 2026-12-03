# ControleXboxAtari — ESP32 (Bluepad32) → Atari Flashback X

Firmware e esquema elétrico para conectar até **2 controles Xbox One S (Modelo 1708, Bluetooth)** simultaneamente ao **Atari Flashback X** usando um único **DOIT ESP32 DEVKIT V4** com **2 saídas DB9** e emulação configurável dos botões especiais (**Menu, Start, Select e Rewind**).

---

## Recursos Implementados

- **2 jogadores simultâneos** via Bluetooth usando **Bluepad32** em um único ESP32.
- **Suporte a D-Pad + Analógico Esquerdo** (com deadzone configurável) em ambos os controles.
- **Turbo Fire** automático no botão `X` (12 Hz configurável) e opção de pulo no botão `B`.
- **Emulação dos botões especiais** do Atari Flashback X no Jogador 1 (`Menu`, `Start`, `Select`, `Rewind`), totalmente configurável em [`include/config.h`](include/config.h).
- **Troca rápida de jogadores (`P1 ↔ P2`)** segurando `LB + RB + View`.
- **Feedback visual e tátil:** vibração no controle Xbox ao conectar (1 pulso = P1, 2 pulsos = P2) + LED azul da placa indicando status.
- **Console de diagnóstico via USB Serial (`115200` baud)** para testar cada pino DB9 e descobrir o mapeamento exato dos botões especiais do seu Flashback X.

---

## Mapeamento de Botões (Xbox One S 1708 → Atari Flashback X)

| Botão no Xbox One S | Jogador 1 (DB9 #1) | Jogador 2 (DB9 #2) |
| :--- | :--- | :--- |
| **D-Pad / Analógico Esq.** | Cima, Baixo, Esquerda, Direita | Cima, Baixo, Esquerda, Direita |
| **A** ou **RT** | Fire (Tiro) | Fire (Tiro) |
| **X** | Turbo Fire (12 Hz) | Turbo Fire (12 Hz) |
| **B** | Cima *(útil para pular — opcional)* | Cima *(opcional)* |
| **Menu (`≡`)** | `START` (Flashback X) | — |
| **View (`⧉`)** | `SELECT` (Flashback X) | — |
| **Y** ou **Botão Xbox** | `MENU` (Flashback X) | — |
| **LB** ou **LT** | `REWIND` (Flashback X) | — |
| **LB + RB + View** | Troca rápida `P1 ↔ P2` | Troca rápida `P1 ↔ P2` |

---

## Importante Sobre o Controle Xbox One S (Modelo 1708)

O controle **Modelo 1708** suporta Bluetooth Classic e BLE dependendo da versão do firmware interno:
- **Recomendado:** atualize o firmware do controle para a versão mais recente (v5.15+) usando o app oficial **Acessórios Xbox** no Windows ou em um console Xbox. Isso garante conexão BLE estável com o Bluepad32.
- Para parear com o ESP32:
  1. Ligue o ESP32 (o LED azul começa a piscar rápido).
  2. Ligue o controle Xbox e **segure o botão Sync** (pequeno botão no topo do controle, perto da porta USB) até o logotipo Xbox piscar rapidamente.
  3. Aguarde alguns segundos: o controle vai vibrar e o logotipo Xbox ficará aceso fixo.
  4. Repita o processo com o 2º controle para o Jogador 2 (o LED azul do ESP32 ficará aceso fixo).
- Para **apagar pareamentos salvos**: segure o botão **`BOOT`** na placa do ESP32 por **3 segundos** (ou digite `forget` no Monitor Serial).

---

## Montagem Elétrica

Leia atentamente o guia completo antes de ligar no console:
- Esquema elétrico, lista de materiais e pinagem DB9: [`docs/HARDWARE.md`](docs/HARDWARE.md)
- Guia para validar/ajustar `Menu`, `Start`, `Select` e `Rewind`: [`docs/BOTOES_ESPECIAIS.md`](docs/BOTOES_ESPECIAIS.md)

---

## Como Compilar e Gravar no ESP32

### Opção 1 — PlatformIO (VS Code) — Recomendado

1. Instale a extensão **PlatformIO IDE** no VS Code (ou `pip install platformio`).
2. Abra a pasta deste projeto no VS Code.
3. Conecte o **DOIT ESP32 DEVKIT V4** na porta USB do PC.
4. Clique em **Upload** (ou rode `pio run -t upload` no terminal).
5. Abra o **Monitor Serial** (`pio device monitor` — `115200` baud).

> *Nota:* Na primeira compilação o PlatformIO fará o download automático do pacote Arduino-ESP32 com Bluepad32 configurado em [`platformio.ini`](platformio.ini).

### Opção 2 — Arduino IDE (2.x)

Se preferir usar a Arduino IDE em vez do PlatformIO:
1. Em **Arquivo → Preferências → URLs Adicionais para Gerenciadores de Placas**, adicione as duas URLs:
   - `https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json`
   - `https://raw.githubusercontent.com/ricardoquesada/esp32-arduino-lib-builder/master/bluepad32_files/package_esp32_bluepad32_index.json`
2. No **Gerenciador de Placas**, instale **esp32_bluepad32** (por Ricardo Quesada).
3. Selecione a placa **DOIT ESP32 DEVKIT V1** (em `esp32_bluepad32`) — 100% compatível com o DEVKIT V4.
4. Copie `src/main.cpp` (renomeando para `ControleXboxAtari.ino`), `include/config.h`, `include/atari_port.h` e `src/atari_port.cpp` para uma pasta `ControleXboxAtari/` e clique em **Carregar**.

---

## Estrutura do Projeto

```text
ControleXboxAtari/
├── platformio.ini            # Configuração PlatformIO + Bluepad32
├── include/
│   ├── config.h              # Pinos do ESP32, deadzone, turbo e máscaras Flashback X
│   └── atari_port.h          # Interface do driver DB9
├── src/
│   ├── atari_port.cpp        # Driver de saída segura para as 2 portas DB9
│   └── main.cpp              # Firmware Bluepad32 (2 controles) + console diagnóstico
└── docs/
    ├── HARDWARE.md           # Lista de peças, pinagem DB9 e circuito com diodos (3,3 V)
    └── BOTOES_ESPECIAIS.md   # Procedimento para validar Menu/Start/Select/Rewind
```
