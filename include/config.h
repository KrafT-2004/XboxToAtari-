#pragma once

#include <Arduino.h>

// ============================================================================
// CONFIGURAÇÃO DE HARDWARE — DOIT ESP32 DEVKIT V4 (30 ou 38 pinos)
// ============================================================================
// Todos os GPIOs abaixo são seguros para saída digital (sem conflito com
// Flash 6-11, Input-Only 34-39, UART0 1/3, PSRAM 16/17 ou Strapping 0/2/5/12/15).
//
// INTERFACE ELÉTRICA — ATARI FLASHBACK X (LÓGICA 3,3 V) COM DIODOS:
//   Cada canal usa 1 diodo (Schottky BAT85/1N5819 recomendado, ou 1N4148)
//   com o CÁTODO (faixa) voltado para o GPIO do ESP32 e o ÂNODO no pino DB9:
//     DB9 Pino ────▶|──── GPIO ESP32 (OUTPUT_OPEN_DRAIN)
//   - GPIO HIGH (Hi-Z / Open-Drain): diodo bloqueado -> botão SOLTO (zero
//     corrente do ESP32 para o Atari, impedindo retroalimentação).
//   - GPIO LOW (0 V): diodo conduz -> pino DB9 puxado para GND (botão ATIVO).
//
// `false` = modo Open-Drain direto com diodos (PADRÃO para Flashback X 3,3 V).
// `true`  = somente se usar driver inversor externo (NPN BC547 / PC817 / MOSFET).
#define DB9_DRIVER_ACTIVE_HIGH false

// --- Jogador 1 (Cabo DB9 #1 — com 2 linhas extras para Pinos 5 e 9) ---
#define P1_PIN_UP     32  // DB9 Pino 1 (Cima)
#define P1_PIN_DOWN   33  // DB9 Pino 2 (Baixo)
#define P1_PIN_LEFT   25  // DB9 Pino 3 (Esquerda)
#define P1_PIN_RIGHT  26  // DB9 Pino 4 (Direita)
#define P1_PIN_FIRE   27  // DB9 Pino 6 (Tiro / Ação)
#define P1_PIN_AUX5   13  // DB9 Pino 5 (Linha auxiliar / Pot B / Especial)
#define P1_PIN_AUX9    4  // DB9 Pino 9 (Linha auxiliar / Pot A / Especial)

// --- Jogador 2 (Cabo DB9 #2 — 5 linhas padrão Atari) ---
#define P2_PIN_UP     18  // DB9 Pino 1 (Cima)
#define P2_PIN_DOWN   19  // DB9 Pino 2 (Baixo)
#define P2_PIN_LEFT   21  // DB9 Pino 3 (Esquerda)
#define P2_PIN_RIGHT  22  // DB9 Pino 4 (Direita)
#define P2_PIN_FIRE   23  // DB9 Pino 6 (Tiro / Ação)

// --- Sistema / Interface da Placa ---
#define STATUS_LED_PIN     2   // LED azul integrado no DOIT ESP32 DEVKIT
#define PAIR_BUTTON_PIN    0   // Botão BOOT integrado (segurar 3s limpa pareamento)
#define PAIR_HOLD_MS    3000   // Tempo (ms) segurando BOOT para esquecer controles

// ============================================================================
// CONFIGURAÇÃO DE JOGABILIDADE (CONTROLE XBOX ONE S — MODELO 1708)
// ============================================================================

// Zona morta do analógico esquerdo (escala Bluepad32: -511 a +512)
#define ANALOG_DEADZONE   160

// Gatilho analógico (LT/RT) mínimo para considerar pressionado (0 a 1023)
#define TRIGGER_THRESHOLD 250

// Turbo Fire (botão X no Xbox): frequência em Hz (ex.: 12 Hz = 12 tiros/seg)
#define TURBO_FIRE_HZ      12

// Botão B do Xbox funciona como "Cima" (útil para pular em jogos de plataforma)
#define MAP_B_TO_UP      true

// Permite trocar Jogador 1 <-> Jogador 2 segurando LB + RB + View (Back)
#define ENABLE_PLAYER_SWAP true

// ============================================================================
// BOTÕES ESPECIAIS DO ATARI FLASHBACK X (START, SELECT, MENU, REWIND)
// ============================================================================
// Cada linha do conector DB9 do Jogador 1 é representada por um bit abaixo:
namespace AtariBit {
    constexpr uint8_t NONE  = 0x00;
    constexpr uint8_t UP    = 1 << 0;  // DB9 Pino 1
    constexpr uint8_t DOWN  = 1 << 1;  // DB9 Pino 2
    constexpr uint8_t LEFT  = 1 << 2;  // DB9 Pino 3
    constexpr uint8_t RIGHT = 1 << 3;  // DB9 Pino 4
    constexpr uint8_t FIRE  = 1 << 4;  // DB9 Pino 6
    constexpr uint8_t AUX5  = 1 << 5;  // DB9 Pino 5
    constexpr uint8_t AUX9  = 1 << 6;  // DB9 Pino 9
}

// ----------------------------------------------------------------------------
// MASCARAMENTO DOS BOTÕES ESPECIAIS (AJUSTE APÓS VALIDAR NO SEU FLASHBACK X!)
// ----------------------------------------------------------------------------
// O Atari Flashback X não possui esquema oficial público para os botões extras
// (Menu, Start, Select, Rewind) do controle P1, e diferentes lotes da AtGames
// usam combinações de pinos ou pinos 5/9/protocolo específico.
//
// Use o guia em `docs/BOTOES_ESPECIAIS.md` e o Modo Diagnóstico via Serial
// (115200 baud) para confirmar exatamente qual máscara aciona cada função no
// seu console, e ajuste as 4 constantes abaixo se necessário.
//
// Valores iniciais sugeridos para teste (ajuste conforme medição):
constexpr uint8_t FBX_MASK_MENU   = AtariBit::AUX5;                    // Botão Y ou Xbox
constexpr uint8_t FBX_MASK_REWIND = AtariBit::AUX9;                    // Botão LB ou LT
constexpr uint8_t FBX_MASK_START  = AtariBit::AUX5 | AtariBit::FIRE;   // Botão Menu (≡)
constexpr uint8_t FBX_MASK_SELECT = AtariBit::AUX9 | AtariBit::FIRE;   // Botão View (⧉)

// Quando `true`, acionar um botão especial bloqueia direções/tiro normais no P1
// naquele instante para evitar conflito com combinações de pinos.
#define FBX_SPECIAL_OVERRIDES_DIRECTIONS true
