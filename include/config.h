#pragma once

#include <Arduino.h>

// ============================================================================
// CONFIGURAÇÃO DE HARDWARE — ESP32 DevKitC V4 (montagem interna Flashback X)
// ============================================================================
// Apenas 10 GPIOs (5 para Jogador 1 + 5 para Jogador 2) — todos seguros para
// saída digital (sem conflito com Flash 6-11, Input-Only 34-39, UART0 1/3,
// PSRAM 16/17 ou Strapping 0/2/5/12/15).
//
// INTERFACE ELÉTRICA — ATARI FLASHBACK X (LÓGICA 3,3 V) COM DIODOS:
//   Cada canal usa 1 diodo (Schottky BAT43/1N5819 recomendado, ou 1N4148)
//   com o CÁTODO (faixa) voltado para o GPIO do ESP32 e o ÂNODO no Atari:
//     Atari Sinal ────▶|──── GPIO ESP32 (OUTPUT_OPEN_DRAIN)
//   - GPIO HIGH (Hi-Z / Open-Drain): diodo bloqueado -> botão SOLTO (impede
//     o ESP32 de retroalimentar o Atari).
//   - GPIO LOW (0 V): diodo conduz -> sinal puxado para GND (botão ATIVO).
//
// `false` = modo Open-Drain direto com diodos (PADRÃO para Flashback X 3,3 V).
// `true`  = somente se usar driver inversor externo (NPN BC547 / PC817).
#define DB9_DRIVER_ACTIVE_HIGH false

// --- Jogador 1 (Porta Esquerda — 5 linhas padrão + combos especiais) ---
#define P1_PIN_UP     32  // DB9 Pino 1 (Cima)
#define P1_PIN_DOWN   33  // DB9 Pino 2 (Baixo)
#define P1_PIN_LEFT   25  // DB9 Pino 3 (Esquerda)
#define P1_PIN_RIGHT  26  // DB9 Pino 4 (Direita)
#define P1_PIN_FIRE   27  // DB9 Pino 6 (Tiro / Ação)

// --- Jogador 2 (Porta Direita — 5 linhas padrão) ---
#define P2_PIN_UP     18  // DB9 Pino 1 (Cima)
#define P2_PIN_DOWN   19  // DB9 Pino 2 (Baixo)
#define P2_PIN_LEFT   21  // DB9 Pino 3 (Esquerda)
#define P2_PIN_RIGHT  22  // DB9 Pino 4 (Direita)
#define P2_PIN_FIRE   23  // DB9 Pino 6 (Tiro / Ação)

// --- Sistema / Interface da Placa ---
#define STATUS_LED_PIN     2   // LED de status opcional (GPIO 2 -> 330R -> LED -> GND)
#define PAIR_BUTTON_PIN    0   // Botão BOOT integrado (segurar 3s limpa pareamento)
#define PAIR_HOLD_MS    3000   // Tempo (ms) segurando BOOT para esquecer controles

// ============================================================================
// CONFIGURAÇÃO DE JOGABILIDADE (CONTROLE XBOX ONE S — MODELO 1708)
// ============================================================================

// Zona morta do analógico esquerdo (escala Bluepad32: -511 a +512)
#define ANALOG_DEADZONE   160

// Gatilho analógico (RT) mínimo para considerar pressionado (0 a 1023)
#define TRIGGER_THRESHOLD 250

// Turbo Fire (botão RB no Xbox): frequência em Hz (ex.: 12 Hz = 12 tiros/seg)
#define TURBO_FIRE_HZ      12

// Permite trocar Jogador 1 <-> Jogador 2 segurando LB + RB + View (Back)
#define ENABLE_PLAYER_SWAP true

// Mostra na Serial (115200 baud) cada mudança nas saídas (P1/P2)
// Pode ser ligado/desligado em tempo real digitando `log on` ou `log off`.
#define SERIAL_LOG_INPUTS_DEFAULT true

// ============================================================================
// BITS DAS LINHAS DO ATARI FLASHBACK X
// ============================================================================
namespace AtariBit {
    constexpr uint8_t NONE  = 0x00;
    constexpr uint8_t UP    = 1 << 0;  // Pino 1 (Cima)
    constexpr uint8_t DOWN  = 1 << 1;  // Pino 2 (Baixo)
    constexpr uint8_t LEFT  = 1 << 2;  // Pino 3 (Esquerda)
    constexpr uint8_t RIGHT = 1 << 3;  // Pino 4 (Direita)
    constexpr uint8_t FIRE  = 1 << 4;  // Pino 6 (Tiro)
}

// ============================================================================
// BOTÕES ESPECIAIS DO ATARI FLASHBACK X (MULTIPLEXADOS POR DIODOS NO P1)
// ============================================================================
// Combinações "impossíveis" de direcionais detectadas pela porta esquerda (P1):
constexpr uint8_t FBX_MASK_Y    = AtariBit::RIGHT | AtariBit::LEFT;                     // Tecla Y    -> Right + Left
constexpr uint8_t FBX_MASK_X    = AtariBit::LEFT  | AtariBit::UP    | AtariBit::DOWN;   // Tecla X    -> Left + Up + Down
constexpr uint8_t FBX_MASK_MENU = AtariBit::UP    | AtariBit::DOWN;                     // Tecla Menu -> Up + Down
constexpr uint8_t FBX_MASK_B    = AtariBit::UP    | AtariBit::RIGHT | AtariBit::LEFT;   // Tecla B    -> Up + Right + Left
