# Guia de Hardware e Esquema Elétrico

Este documento detalha toda a montagem elétrica segura para conectar o **DOIT ESP32 DEVKIT V4** às **2 portas DB9** do **Atari Flashback X**.

---

## 1. Regras de Segurança (Leia Antes de Ligar!)

1. **Lógica 3,3 V com Diodo de Proteção (Padrão do Firmware):** como a placa do Atari Flashback X trabalha em **3,3 V**, podemos acionar os pinos em modo **Open-Drain (`OUTPUT_OPEN_DRAIN`)** usando **1 diodo por linha** com o **cátodo (faixa) voltado para o ESP32**. Isso impede totalmente que o ESP32 retroalimente o Atari quando o console estiver desligado.
2. **Atenção à queda de tensão (`Vf`) do diodo:**
   - **Schottky (`BAT85`, `BAT43`, `BAT54` ou `1N5819`) — ideal:** queda de apenas `~0,2–0,3 V`, garantindo nível `LOW` bem folgado em portas CMOS de 3,3 V (`V_IL(max) ≈ 0,8–1,0 V`).
   - **Silício rápido (`1N4148`) — funciona bem** na maioria das placas 3,3 V (com a baixa corrente do pull-up interno, `Vf ≈ 0,55–0,65 V`). Se algum botão falhar na leitura, troque por Schottky.
3. **Alimente o ESP32 por fora (cabo USB 5 V):** **não** puxe energia do Pino 7 da porta DB9 do Atari para alimentar o ESP32. O rádio Bluetooth gera picos de 250–400 mA. Deixe o **Pino 7 do DB9 desconectado** e interligue apenas o **GND** (Pino 8 do DB9 ↔ `GND` do ESP32).
4. **Ordem de ligação:** mantenha o ESP32 alimentado junto ou antes do Atari. Se o Atari ficar ligado com o ESP32 totalmente sem energia, os diodos ESD internos do ESP32 podem fazer os pinos parecerem pressionados (sem risco de dano, mas o jogo pode abrir com botões "segurados").

---

## 2. Lista de Materiais (BOM)

### Itens comuns
- 1x **DOIT ESP32 DEVKIT V4** (30 ou 38 pinos, módulo ESP-WROOM-32)
- 2x **Cabos ou conectores DB9 Fêmea** (o console Atari Flashback X tem conectores DB9 Macho)
  - *Dica:* Cabos extensores de controle de Mega Drive / Atari 9 pinos (com todos os 9 fios ligados internamente!) facilitam muito a montagem.
- 1x Protoboard ou placa perfurada padrão + jumpers/fios
- 1x Fonte USB 5 V (carregador de celular comum ≥ 1 A) com cabo Micro-USB para o ESP32

### Interface de saída

#### Opção A — Diodos em Open-Drain (**Padrão do Firmware — `DB9_DRIVER_ACTIVE_HIGH false`**)
- 12x Diodos Schottky **BAT85** / **BAT43** / **1N5819** *(recomendado pela menor queda `Vf`)* **OU** 12x **1N4148**

#### Opção B — Alternativa com Transistores NPN ou Optoacopladores *(opcional)*
- Caso queira usar em um Atari 2600 original (5 V) ou ter isolamento total: 12x **BC547** + 12x **1 kΩ** (ou 12x **PC817** + 12x **330 Ω**), alterando `#define DB9_DRIVER_ACTIVE_HIGH true` em [`include/config.h`](../include/config.h).

---

## 3. Pinagem do Conector DB9 Fêmea (Cabo do Controle)

> **Atenção:** confira os números gravados no plástico do conector DB9! Olhar pelo lado errado inverte os pinos 1↔5 e 6↔9.

### Vista de FRENTE (olhando para os furinhos que encaixam no Atari):
```text
    _________________________
   \   5   4   3   2   1    /
    \    9   8   7   6     /
     \____________________/
```

### Vista de TRÁS (lado de solda dos fios no conector DB9 fêmea):
```text
    _________________________
   \   1   2   3   4   5    /
    \    6   7   8   9     /
     \____________________/
```

| Pino DB9 | Função Padrão Atari | Função no Projeto |
| :---: | :--- | :--- |
| **1** | UP (Cima) | Open-Drain via Diodo (P1 e P2) |
| **2** | DOWN (Baixo) | Open-Drain via Diodo (P1 e P2) |
| **3** | LEFT (Esquerda) | Open-Drain via Diodo (P1 e P2) |
| **4** | RIGHT (Direita) | Open-Drain via Diodo (P1 e P2) |
| **5** | Pot B / Extra | Open-Drain via Diodo (**apenas P1** — botões especiais) |
| **6** | FIRE (Tiro) | Open-Drain via Diodo (P1 e P2) |
| **7** | Alimentação do Console | **NÃO CONECTAR** (deixar isolado) |
| **8** | **GND (Terra)** | **Ligar ao GND comum** (ESP32 ↔ Atari) |
| **9** | Pot A / Extra | Open-Drain via Diodo (**apenas P1** — botões especiais) |

---

## 4. Tabela de Ligações — DOIT ESP32 DEVKIT V4

Todos os 12 GPIOs escolhidos existem tanto na versão de **30 pinos** quanto na de **38 pinos** do DOIT ESP32 DEVKIT e não interferem em boot, Flash SPI ou Serial USB.

### Jogador 1 (Cabo DB9 #1 — 7 canais)

| Sinal Atari | Pino DB9 (P1) | GPIO do ESP32 | Observação |
| :--- | :---: | :---: | :--- |
| **UP** | Pino 1 | `GPIO 32` | Direcional Cima |
| **DOWN** | Pino 2 | `GPIO 33` | Direcional Baixo |
| **LEFT** | Pino 3 | `GPIO 25` | Direcional Esquerda |
| **RIGHT** | Pino 4 | `GPIO 26` | Direcional Direita |
| **FIRE** | Pino 6 | `GPIO 27` | Tiro / Ação |
| **AUX5** | Pino 5 | `GPIO 13` | Linha extra Flashback X |
| **AUX9** | Pino 9 | `GPIO 4` | Linha extra Flashback X |
| **GND** | Pino 8 | `GND` | Terra comum |

### Jogador 2 (Cabo DB9 #2 — 5 canais)

| Sinal Atari | Pino DB9 (P2) | GPIO do ESP32 | Observação |
| :--- | :---: | :---: | :--- |
| **UP** | Pino 1 | `GPIO 18` | Direcional Cima |
| **DOWN** | Pino 2 | `GPIO 19` | Direcional Baixo |
| **LEFT** | Pino 3 | `GPIO 21` | Direcional Esquerda |
| **RIGHT** | Pino 4 | `GPIO 22` | Direcional Direita |
| **FIRE** | Pino 6 | `GPIO 23` | Tiro / Ação |
| **GND** | Pino 8 | `GND` | Terra comum |

### Recursos já integrados na placa DOIT
- **`GPIO 2`:** LED azul onboard (pisca rápido = 0 controles, pisca lento = 1 controle, aceso fixo = 2 controles).
- **`GPIO 0`:** Botão `BOOT` onboard (segure por **3 segundos** para limpar todos os controles Bluetooth pareados).

---

## 5. Circuito de Cada Canal (Repita 12 vezes)

### Opção A — Com Diodo em Open-Drain (Padrão Atual do Firmware)

```text
                                 Diodo (BAT85 / 1N5819 / 1N4148)
                                       ÂNODO     CÁTODO (faixa)
   Pino DB9 (ex: Pino 1 UP) ─────────────▶|─────────── ESP32 GPIO (OUTPUT_OPEN_DRAIN)

   DB9 Pino 8 (GND) ────────────────────────────────── ESP32 GND
```

- **Atenção à polaridade:** a **faixa (cátodo)** do diodo deve ficar voltada **para o pino do ESP32**!
  - Se o diodo ficar invertido, o ESP32 não conseguirá puxar o pino do Atari para `GND` (os botões nunca vão responder).
- **Como funciona:**
  - Botão solto → GPIO fica em alta impedância (`HIGH` open-drain) → diodo bloqueado → Atari vê `3,3 V` (pull-up interno).
  - Botão pressionado → GPIO vai para `LOW` (`0 V`) → corrente do pull-up do Atari flui pelo diodo para o `GND` do ESP32 → Atari lê nível `LOW` (`~0,25 V` com Schottky ou `~0,6 V` com 1N4148).

### Opção B — Alternativa com Transistor NPN (se quiser usar também em Atari 2600 5 V)

*(Neste caso, mude `#define DB9_DRIVER_ACTIVE_HIGH true` em [`include/config.h`](../include/config.h).)*

```text
                                     Pino do DB9 (ex: Pino 1 UP)
                                              │
                                              │ Coletor (C)
                                            ┌─┴─┐
   ESP32 GPIO ────[ 1 kΩ ]──── Base (B) ────┤NPN│  BC547 / 2N2222
                                            └─┬─┘
                                              │ Emissor (E)
                                              │
   ESP32 GND ─────────────────────────────────┴──────── DB9 Pino 8 (GND)
```

---

## 6. Checklist Antes de Ligar no Atari Flashback X

1. Confira a **faixa (cátodo)** de todos os 12 diodos: todas devem apontar **para o ESP32**.
2. Confirme que o **Pino 7** dos cabos DB9 está **desconectado / isolado** e que o **Pino 8 (GND)** dos dois cabos está ligado ao **GND** do ESP32.
3. Teste na bancada antes de plugar no Atari: ligue o ESP32 no PC via USB, abra o Monitor Serial (`115200` baud) e meça com multímetro (em escala de diodo ou tensão com um resistor pull-up de 10 kΩ para 3,3 V) enquanto envia `p1 up`, `p1 fire`, etc. Durante o pulso de 300 ms, o pino DB9 deve ir para `LOW` (`~0,2–0,6 V`) e voltar a ficar aberto logo depois.
4. Plugue os cabos DB9 no **Atari Flashback X** desligado e ligue o ESP32 e o console.
