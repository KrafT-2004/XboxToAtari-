# Mapeamento dos Botões Especiais do Atari Flashback X

Os direcionais (**Up, Down, Left, Right**) e o botão **Fire** do Atari Flashback X seguem o padrão clássico Atari 2600 nos pinos `1, 2, 3, 4, 6` + `8 (GND)` do DB9.

Já os **4 botões extras** do controle original do Jogador 1 (**Menu, Start, Select, Rewind**) utilizam um esquema proprietário da AtGames (sem documentação oficial pública, podendo variar conforme o lote/revisão do console):
- **Caso 1 — Combinações de pinos ou Pinos 5/9 para GND** (ex.: `AUX5`, `AUX9`, `UP+DOWN`, `LEFT+RIGHT`, etc.): **já suportado diretamente pelo firmware atual**, bastando ajustar as 4 máscaras em [`include/config.h`](../include/config.h).
- **Caso 2 — Divisor resistivo nos Pinos 5 ou 9** (cada botão aplica uma resistência diferente no pino analógico): requer 1 resistor por botão no canal correspondente.
- **Caso 3 — Protocolo serial/clocked (estilo shift-register)** usando um pino de clock + pino de dados: requer implementar o emulador de protocolo no ESP32.

Este guia mostra como descobrir em **5 minutos** qual caso o seu Atari Flashback X usa!

---

## Etapa 1 — Teste Rápido com o Console Ligado (Sem Abrir o Controle!)

Com o circuito já montado e o ESP32 conectado ao PC via USB (Monitor Serial em `115200` baud) e o cabo DB9 #1 plugado na porta **P1** do Atari Flashback X ligado na TV (dentro de um jogo):

1. Primeiro valide os botões padrão:
   ```text
   p1 up
   p1 down
   p1 left
   p1 right
   p1 fire
   ```
   Confirme na TV que o personagem/cursor se move e atira.

2. Agora teste os pinos extras e combinações clássicas:
   ```text
   p1 aux5
   p1 aux9
   combo 1    (UP + DOWN)
   combo 2    (LEFT + RIGHT)
   combo 3    (AUX5)
   combo 4    (AUX9)
   combo 5    (AUX5 + FIRE)
   combo 6    (AUX9 + FIRE)
   combo 7    (AUX5 + AUX9)
   combo 8    (UP + DOWN + FIRE)
   ```
   Anote o que acontece na TV para cada comando (ex.: abre o **Menu**, aciona **Rewind**, muda seleção **Select**, inicia **Start**).

3. Se algum deles disparar um botão especial, basta atualizar as 4 linhas em [`include/config.h`](../include/config.h):
   ```cpp
   constexpr uint8_t FBX_MASK_MENU   = ...;
   constexpr uint8_t FBX_MASK_REWIND = ...;
   constexpr uint8_t FBX_MASK_START  = ...;
   constexpr uint8_t FBX_MASK_SELECT = ...;
   ```

---

## Etapa 2 — Medição Direta no Controle Original (Multímetro)

Se nenhum dos comandos acima acionou `Menu`, `Start`, `Select` ou `Rewind`, faça esta medição simples no controle original do Player 1 (desconectado do console):

1. Coloque o multímetro em **escala de continuidade / resistência (20 kΩ / 200 kΩ)**.
2. Deixe a ponta preta no **Pino 8 (GND)** do conector DB9 do controle original.
3. Pressione e segure **um botão especial de cada vez** (`Menu`, `Start`, `Select`, `Rewind`) e toque com a ponta vermelha nos pinos **1, 2, 3, 4, 5, 6, 7 e 9**.
4. Anote numa tabelinha o que aparecer para cada botão:

| Botão no Controle Original | Pinos que dão continuidade (0 Ω) ou resistência com Pino 8 (GND) |
| :--- | :--- |
| **Menu** | *(anotar aqui)* |
| **Start** | *(anotar aqui)* |
| **Select** | *(anotar aqui)* |
| **Rewind** | *(anotar aqui)* |

### Como interpretar o resultado:
- **Deu continuidade (0 Ω ou ~0,6 V em modo diodo) em 1 ou mais pinos:** é o **Caso 1**! Basta combinar os bits correspondentes (`AtariBit::UP`, `DOWN`, `LEFT`, `RIGHT`, `FIRE`, `AUX5`, `AUX9`) em [`include/config.h`](../include/config.h).
- **Deu resistências diferentes (ex.: 10 kΩ, 47 kΩ, 100 kΩ) no Pino 5 ou Pino 9:** é o **Caso 2** (escada resistiva). Basta colocar um resistor desse valor em série no coletor de cada transistor dedicado ligado ao Pino 5 ou 9.
- **Não deu continuidade nenhuma com o controle desconectado (e o controle tem um CI interno alimentado pelo Pino 7):** é o **Caso 3** (protocolo serial/multiplexado). Meça a tensão de cada pino com o console **ligado** (ou abra o controle e tire uma foto da placa interna) — com esses dados implementamos o driver exato do protocolo serial no ESP32!
