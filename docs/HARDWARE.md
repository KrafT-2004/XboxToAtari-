# Guia de Hardware e Esquema Elétrico (Montagem Interna no Atari Flashback X)

Este documento detalha a ligação elétrica segura do **ESP32 DevKitC V4** instalado **dentro do gabinete do Atari Flashback X**, conectado em paralelo/direto às 5 linhas digitais da porta esquerda (P1) e às 5 linhas da porta direita (P2), usando apenas **10 diodos**.

---

## 1. Regras de Segurança e Alimentação Interna

1. **Lógica 3,3 V com Diodo de Proteção (`OUTPUT_OPEN_DRAIN`):** a placa do Atari Flashback X trabalha em **3,3 V**. Cada uma das **10 linhas** usa **1 diodo** com o **cátodo (faixa) voltado para o ESP32** e o **ânodo** no sinal do Atari. Isso bloqueia 100% qualquer corrente do ESP32 para o Atari (sem risco de retroalimentação).
2. **Diodos recomendados:**
   - **Schottky (`BAT43` ou `1N5819`) — ideal:** queda `Vf ≈ 0,2–0,3 V`, garantindo nível lógico `LOW` bem folgado em entradas CMOS de 3,3 V.
   - **Alternativa:** `1N4148` (`Vf ≈ 0,55–0,65 V` em corrente baixa de pull-up).
3. **Alimentação 5 V dentro do gabinete:**
   - O ESP32 precisa de **5 V** no pino `5V` (ou via cabo USB) com picos de **250–400 mA** no rádio Bluetooth.
   - Se alimentar o ESP32 a partir da linha de entrada **5 V USB** da própria placa do Flashback X (antes do regulador de 3,3 V do Atari), use uma **fonte externa USB de pelo menos 5 V / 2 A** para alimentar o console + ESP32 com folga e sem quedas de tensão!
   - Interligue o **`GND`** do ESP32 ao **`GND`** da placa do Atari (mesmo ponto do Pino 8 dos DB9).
   - **Não** ligue o Pino 7 dos conectores DB9 ao ESP32.
4. **Posicionamento da antena:** evite colar a antena PCB do ESP32 diretamente sobre planos de cobre/blindagem metálica para manter o alcance Bluetooth ótimo.

---

## 2. Lista de Materiais (BOM)

- 1x **Placa ESP32 DevKitC V4** (38 pinos, `ESP-WROOM-32D`)
- 10x **Diodos Schottky `BAT43`** (ou `1N5819`, ou `1N4148`)
- Fios finos flexíveis (AWG 24–28) e termo-retrátil / fita Kapton para isolamento interno
- *(Opcional)* 1x LED + 1x resistor `330 Ω` no `GPIO 2` → `GND` se quiser indicador visual de pareamento Bluetooth

---

## 3. Tabela de Ligações (Apenas 10 Fios + GND + 5 V)

As linhas `AUX5` (Pino 5) e `AUX9` (Pino 9) **não são utilizadas** — todas as funções especiais do Flashback X são acionadas por combinações simultâneas nas 4 linhas direcionais da porta esquerda (P1).

### Jogador 1 — Porta Esquerda do Atari (5 canais)

| Sinal Atari | Pino DB9 (P1) | GPIO do ESP32 | Diodo (faixa p/ ESP32) |
| :--- | :---: | :---: | :--- |
| **UP** | Pino 1 | `GPIO 32` | `P1 Pino 1 ──▶|── GPIO 32` |
| **DOWN** | Pino 2 | `GPIO 33` | `P1 Pino 2 ──▶|── GPIO 33` |
| **LEFT** | Pino 3 | `GPIO 25` | `P1 Pino 3 ──▶|── GPIO 25` |
| **RIGHT** | Pino 4 | `GPIO 26` | `P1 Pino 4 ──▶|── GPIO 26` |
| **FIRE** | Pino 6 | `GPIO 27` | `P1 Pino 6 ──▶|── GPIO 27` |

### Jogador 2 — Porta Direita do Atari (5 canais)

| Sinal Atari | Pino DB9 (P2) | GPIO do ESP32 | Diodo (faixa p/ ESP32) |
| :--- | :---: | :---: | :--- |
| **UP** | Pino 1 | `GPIO 18` | `P2 Pino 1 ──▶|── GPIO 18` |
| **DOWN** | Pino 2 | `GPIO 19` | `P2 Pino 2 ──▶|── GPIO 19` |
| **LEFT** | Pino 3 | `GPIO 21` | `P2 Pino 3 ──▶|── GPIO 21` |
| **RIGHT** | Pino 4 | `GPIO 22` | `P2 Pino 4 ──▶|── GPIO 22` |
| **FIRE** | Pino 6 | `GPIO 23` | `P2 Pino 6 ──▶|── GPIO 23` |

### Alimentação e Sistema

| Ponto na Placa do Atari | Pino no ESP32 DevKitC V4 | Observação |
| :--- | :---: | :--- |
| **GND** (mesmo terra do Pino 8 DB9) | `GND` | Terra comum obrigatório |
| **+5 V** (entrada USB do console) | `5V` | Usar fonte USB ≥ 2 A |
| *(Opcional)* LED de status externo | `GPIO 2` | `GPIO 2 ──[330 Ω]── LED ── GND` |
| Botão `BOOT` na própria placa | `GPIO 0` | Segurar 3 s limpa controles pareados |

---

## 4. Circuito de Cada Canal (Repita 10 vezes)

```text
                                      Diodo Schottky (BAT43 / 1N5819)
                                           ÂNODO     CÁTODO (faixa)
   Sinal na Placa do Atari (3,3 V) ─────────▶|────────── ESP32 GPIO (OUTPUT_OPEN_DRAIN)

   GND da Placa do Atari ─────────────────────────────── ESP32 GND
```

- **Atenção à polaridade:** a **faixa (cátodo)** de todos os 10 diodos deve apontar **para o ESP32**!
- **Por que funciona para combinações especiais?** Como cada GPIO aciona sua linha de forma independente em `OUTPUT_OPEN_DRAIN`, o ESP32 pode puxar simultaneamente `UP + DOWN`, `RIGHT + LEFT`, `LEFT + UP + DOWN` ou `UP + RIGHT + LEFT` sem nenhum diodo extra de matriz — os próprios 10 diodos de proteção já isolam tudo!

---

## 5. Referência dos Pinos DB9 na Placa (Olhando o Conector Macho de Frente)

```text
    _________________________
   \   1   2   3   4   5    /
    \    6   7   8   9     /
     \____________________/
```
- **Pino 1:** UP | **Pino 2:** DOWN | **Pino 3:** LEFT | **Pino 4:** RIGHT | **Pino 6:** FIRE | **Pino 8:** GND
- **Pinos 5, 7 e 9:** não conectados.
