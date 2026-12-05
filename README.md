# XboxToAtari — ESP32 (Bluepad32) → Atari Flashback X

Firmware e esquema elétrico para instalar um **ESP32 DevKitC V4** dentro do gabinete do **Atari Flashback X**, permitindo jogar com até **2 controles Xbox One S (Modelo 1708, Bluetooth)** usando apenas **10 fios + 10 diodos** e com emulação completa dos **4 botões especiais multiplexados** da porta esquerda.

---

## Recursos Implementados

- **2 jogadores simultâneos** via Bluetooth usando **Bluepad32** em um único ESP32.
- **Montagem enxuta (10 fios):** apenas as 5 linhas padrão (`UP`, `DOWN`, `LEFT`, `RIGHT`, `FIRE`) por jogador com proteção por diodo (`OUTPUT_OPEN_DRAIN` em 3,3 V).
- **Emulação exata dos botões especiais do Flashback X** no Jogador 1 por combinações de direcionais (`Menu`, `Y`, `X`, `B`), com proteção contra disparo acidental durante o jogo.
- **D-Pad + Analógico Esquerdo** (com deadzone configurável) + **Turbo Fire** opcional no botão `RB` (12 Hz).
- **Troca rápida de jogadores (`P1 ↔ P2`)** segurando `LB + RB + View`.
- **Feedback tátil e visual:** vibração no controle Xbox ao parear (1 pulso curto = P1, mais longo = P2) + LED de status opcional no `GPIO 2`.
- **Log ao vivo e console de diagnóstico via USB Serial (`115200` baud):** mostra cada tecla acionada em tempo real (`log on` / `log off`) e permite testar pinos e combos (`p1 up`, `combo 1..4`, `status`, `forget`).

---

## Mapeamento de Botões (Xbox One S 1708 → Atari Flashback X)

| Botão no Xbox One S | Jogador 1 (Porta Esquerda) | Jogador 2 (Porta Direita) |
| :--- | :--- | :--- |
| **D-Pad / Analógico Esq.** | Cima, Baixo, Esquerda, Direita | Cima, Baixo, Esquerda, Direita |
| **A** ou **RT** | Fire (Tiro) | Fire (Tiro) |
| **RB** | Turbo Fire (12 Hz) | Turbo Fire (12 Hz) |
| **Menu (`≡`)** | Especial: `Up + Down` | — |
| **Y** | Especial: `Right + Left` | — |
| **X** | Especial: `Left + Up + Down` | — |
| **B** | Especial: `Up + Right + Left` | — |
| **LB + RB + View** | Troca rápida `P1 ↔ P2` | Troca rápida `P1 ↔ P2` |

---

## Pareamento do Controle Xbox One S (Modelo 1708)

1. Ligue o ESP32 (ou o Atari com o ESP32 alimentado internamente).
2. Ligue o controle Xbox e **segure o botão Sync** no topo até o logotipo Xbox piscar rápido.
3. Em poucos segundos o controle vibra e o logotipo fica aceso fixo (Jogador 1 conectado).
4. Repita com o 2º controle para o Jogador 2.
5. Para **apagar pareamentos salvos**: segure o botão **`BOOT`** na placa do ESP32 por **3 segundos** (ou digite `forget` no Monitor Serial).

*(Dica: se o controle 1708 não parear, atualize o firmware dele pelo app oficial **Acessórios Xbox** no Windows.)*

---

## Montagem Elétrica

- Esquema elétrico de 10 fios + 10 diodos para instalação interna no gabinete: [`docs/HARDWARE.md`](docs/HARDWARE.md)
- Detalhes das combinações dos botões especiais: [`docs/BOTOES_ESPECIAIS.md`](docs/BOTOES_ESPECIAIS.md)

---

## Como Compilar e Gravar (PlatformIO)

```powershell
pio run -t upload
pio device monitor -b 115200
```

Para subir alterações para o GitHub pessoal (`KrafT-2004/XboxToAtari-`):
```powershell
.\commit-push.ps1 "Sua mensagem em ingles"
```

---

## Estrutura do Projeto

```text
ControleXboxAtari/
├── platformio.ini            # Configuração PlatformIO + Bluepad32
├── commit-push.ps1           # Script PowerShell para commit e push no GitHub pessoal
├── include/
│   ├── config.h              # 10 GPIOs, deadzone, turbo e combinações especiais Flashback X
│   └── atari_port.h          # Interface do driver de 5 linhas por jogador
├── src/
│   ├── atari_port.cpp        # Driver open-drain com diodos (3,3 V)
│   └── main.cpp              # Firmware Bluepad32 (2 controles) + log ao vivo + diagnóstico
└── docs/
    ├── HARDWARE.md           # Esquema de 10 fios + 10 diodos para montagem interna
    └── BOTOES_ESPECIAIS.md   # Tabela das combinações especiais do Flashback X
```
