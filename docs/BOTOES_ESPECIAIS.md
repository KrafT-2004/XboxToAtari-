# Botões Especiais do Atari Flashback X

No **Atari Flashback X**, os 4 botões especiais da porta esquerda (**Jogador 1**) são multiplexados no controle original através de **diodos que acionam combinações "impossíveis" dos 4 direcionais** (Pinos 1, 2, 3 e 4 do DB9) simultaneamente — sem usar os pinos 5 nem 9!

O firmware emula exatamente essas 4 combinações no Jogador 1 (em [`include/config.h`](../include/config.h) e [`src/main.cpp`](../src/main.cpp)):

| Botão no Xbox One S (P1) | Sinais Acionados Simultaneamente no Atari (P1) | Comando de Teste Serial |
| :--- | :--- | :--- |
| **Menu (`≡`)** | `UP + DOWN` *(Pinos 1 + 2)* | `combo 1` |
| **Y** | `RIGHT + LEFT` *(Pinos 4 + 3)* | `combo 2` |
| **X** | `LEFT + UP + DOWN` *(Pinos 3 + 1 + 2)* | `combo 3` |
| **B** | `UP + RIGHT + LEFT` *(Pinos 1 + 4 + 3)* | `combo 4` |

### Proteções implementadas no código

1. **Exclusividade das combinações (`if / else if`):** enquanto uma das 4 teclas especiais (`Menu`, `Y`, `X` ou `B`) está pressionada no Jogador 1, o firmware ignora o D-Pad/analógico naquele instante para evitar misturar sinais (por exemplo, impedir que `Menu` = `UP+DOWN` + `LEFT` acidental vire `X` = `LEFT+UP+DOWN`).
2. **Bloqueio de direções opostas durante jogo normal:** se o jogador mover o analógico para um lado e apertar o D-Pad para o lado oposto ao mesmo tempo, o firmware cancela o par oposto para **nunca** disparar uma função especial por acidente no meio da partida.
3. **Log ao vivo no Monitor Serial (`115200` baud):** cada acionamento aparece claramente identificado no terminal:
   - `[P1] UP|DOWN [MENU]`
   - `[P1] RIGHT|LEFT [Y]`
   - `[P1] LEFT|UP|DOWN [X]`
   - `[P1] UP|RIGHT|LEFT [B]`
