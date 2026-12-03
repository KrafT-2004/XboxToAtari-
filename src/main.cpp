#include <Arduino.h>
#include <Bluepad32.h>
#include "config.h"
#include "atari_port.h"

// Compatibilidade de constantes entre versões do Bluepad32 (v3.x e v4.x)
#ifndef MISC_BUTTON_SYSTEM
#define MISC_BUTTON_SYSTEM 0x01
#endif
#ifndef MISC_BUTTON_SELECT
#define MISC_BUTTON_SELECT 0x02
#endif
#ifndef MISC_BUTTON_START
#define MISC_BUTTON_START 0x04
#endif

// ============================================================================
// INSTÂNCIAS DAS 2 PORTAS DB9 (JOGADOR 1 E JOGADOR 2)
// ============================================================================
static AtariPort portP1({
    P1_PIN_UP,
    P1_PIN_DOWN,
    P1_PIN_LEFT,
    P1_PIN_RIGHT,
    P1_PIN_FIRE,
    P1_PIN_AUX5,
    P1_PIN_AUX9
});

static AtariPort portP2({
    P2_PIN_UP,
    P2_PIN_DOWN,
    P2_PIN_LEFT,
    P2_PIN_RIGHT,
    P2_PIN_FIRE,
    -1,
    -1
});

// ============================================================================
// ESTADO DOS CONTROLES BLUETOOTH (ATÉ 2 JOGADORES)
// ============================================================================
static constexpr uint8_t MAX_PLAYERS = 2;
static ControllerPtr players[MAX_PLAYERS] = { nullptr, nullptr };

// Controle de troca rápida P1 <-> P2 (anti-repetição)
static bool swapComboLatched = false;

// Estado do botão BOOT para limpar pareamentos Bluetooth
static unsigned long pairButtonPressStart = 0;
static bool pairResetTriggered = false;

// Estado do Modo Diagnóstico via Serial (para mapear botões especiais do Flashback X)
static bool diagActive = false;
static uint8_t diagP1Mask = AtariBit::NONE;
static uint8_t diagP2Mask = AtariBit::NONE;
static unsigned long diagReleaseAtMs = 0;
static String serialBuffer;

// ============================================================================
// UTILITÁRIOS
// ============================================================================
static uint8_t countConnectedPlayers() {
    uint8_t count = 0;
    for (uint8_t i = 0; i < MAX_PLAYERS; i++) {
        if (players[i] && players[i]->isConnected()) {
            count++;
        }
    }
    return count;
}

static void printMaskBits(uint8_t mask) {
    if (mask == AtariBit::NONE) {
        Serial.print("NONE");
        return;
    }
    bool first = true;
    auto emit = [&](uint8_t bit, const char* name) {
        if (mask & bit) {
            if (!first) Serial.print("|");
            Serial.print(name);
            first = false;
        }
    };
    emit(AtariBit::UP,    "UP(P1)");
    emit(AtariBit::DOWN,  "DOWN(P2)");
    emit(AtariBit::LEFT,  "LEFT(P3)");
    emit(AtariBit::RIGHT, "RIGHT(P4)");
    emit(AtariBit::FIRE,  "FIRE(P6)");
    emit(AtariBit::AUX5,  "AUX5(P5)");
    emit(AtariBit::AUX9,  "AUX9(P9)");
}

// ============================================================================
// CALLBACKS DO BLUEPAD32
// ============================================================================
static void onConnectedController(ControllerPtr ctl) {
    for (uint8_t i = 0; i < MAX_PLAYERS; i++) {
        if (players[i] == nullptr) {
            players[i] = ctl;
            ControllerProperties props = ctl->getProperties();
            Serial.printf(
                "[BT] Controle conectado no slot P%u: %s (VID=0x%04x PID=0x%04x)\n",
                i + 1,
                ctl->getModelName().c_str(),
                props.vendor_id,
                props.product_id
            );

            // Pequeno feedback tátil no controle Xbox (1 pulso para P1, 2 pulsos para P2)
            ctl->playDualRumble(0, (i == 0) ? 180 : 350, 0x60, 0x60);

            // Se já temos 2 controles conectados, pausa novas buscas para economizar rádio
            if (countConnectedPlayers() >= MAX_PLAYERS) {
                BP32.enableNewBluetoothConnections(false);
                Serial.println("[BT] 2 jogadores conectados — novas conexões pausadas.");
            }
            return;
        }
    }

    Serial.println("[BT] Limite de 2 controles atingido. Ignorando controle extra.");
}

static void onDisconnectedController(ControllerPtr ctl) {
    for (uint8_t i = 0; i < MAX_PLAYERS; i++) {
        if (players[i] == ctl) {
            players[i] = nullptr;
            if (i == 0) portP1.releaseAll();
            if (i == 1) portP2.releaseAll();

            Serial.printf("[BT] Controle desconectado do slot P%u.\n", i + 1);
            BP32.enableNewBluetoothConnections(true);
            return;
        }
    }
}

// ============================================================================
// TRADUÇÃO CONTROLE XBOX ONE S -> MÁSCARA DE SAÍDA ATARI DB9
// ============================================================================
static uint8_t buildAtariMaskFromXbox(ControllerPtr ctl, bool allowSpecialButtons) {
    if (!ctl || !ctl->isConnected() || !ctl->isGamepad()) {
        return AtariBit::NONE;
    }

    const uint8_t dpad = ctl->dpad();
    const uint8_t misc = ctl->miscButtons();
    const int32_t ax   = ctl->axisX();
    const int32_t ay   = ctl->axisY();

    // 1) Botões especiais do Atari Flashback X (somente no Player 1)
    if (allowSpecialButtons) {
        const bool btnStart  = (misc & MISC_BUTTON_START) != 0;   // Menu (≡)
        const bool btnSelect = (misc & MISC_BUTTON_SELECT) != 0;  // View (⧉)
        const bool btnMenu   = ctl->y() || ((misc & MISC_BUTTON_SYSTEM) != 0); // Y ou botão Xbox
        const bool btnRewind = ctl->l1() || (ctl->brake() > TRIGGER_THRESHOLD); // LB ou LT

        uint8_t specialMask = AtariBit::NONE;
        if (btnMenu)   specialMask |= FBX_MASK_MENU;
        if (btnRewind) specialMask |= FBX_MASK_REWIND;
        if (btnStart)  specialMask |= FBX_MASK_START;
        if (btnSelect) specialMask |= FBX_MASK_SELECT;

        if (specialMask != AtariBit::NONE) {
#if FBX_SPECIAL_OVERRIDES_DIRECTIONS
            return specialMask;
#else
            // Continua abaixo somando às direções (caso use linhas independentes)
            uint8_t normalMask = specialMask;
            if ((dpad & DPAD_UP)    || ay < -ANALOG_DEADZONE) normalMask |= AtariBit::UP;
            if ((dpad & DPAD_DOWN)  || ay >  ANALOG_DEADZONE) normalMask |= AtariBit::DOWN;
            if ((dpad & DPAD_LEFT)  || ax < -ANALOG_DEADZONE) normalMask |= AtariBit::LEFT;
            if ((dpad & DPAD_RIGHT) || ax >  ANALOG_DEADZONE) normalMask |= AtariBit::RIGHT;
            if (ctl->a() || ctl->throttle() > TRIGGER_THRESHOLD) normalMask |= AtariBit::FIRE;
            return normalMask;
#endif
        }
    }

    // 2) Direções normais (D-Pad + Analógico Esquerdo)
    bool up    = (dpad & DPAD_UP)    != 0 || (ay < -ANALOG_DEADZONE);
    bool down  = (dpad & DPAD_DOWN)  != 0 || (ay >  ANALOG_DEADZONE);
    bool left  = (dpad & DPAD_LEFT)  != 0 || (ax < -ANALOG_DEADZONE);
    bool right = (dpad & DPAD_RIGHT) != 0 || (ax >  ANALOG_DEADZONE);

#if MAP_B_TO_UP
    if (ctl->b()) {
        up = true;
    }
#endif

    // Proteção contra direções opostas simultâneas durante o jogo normal
    if (up && down) {
        up = false;
        down = false;
    }
    if (left && right) {
        left = false;
        right = false;
    }

    // 3) Tiro (A ou RT) + Turbo Fire (X)
    bool fire = ctl->a() || (ctl->throttle() > TRIGGER_THRESHOLD);
    if (!fire && ctl->x()) {
        const uint32_t halfPeriodMs = 500UL / TURBO_FIRE_HZ;
        fire = ((millis() / halfPeriodMs) % 2UL) == 0;
    }

    uint8_t mask = AtariBit::NONE;
    if (up)    mask |= AtariBit::UP;
    if (down)  mask |= AtariBit::DOWN;
    if (left)  mask |= AtariBit::LEFT;
    if (right) mask |= AtariBit::RIGHT;
    if (fire)  mask |= AtariBit::FIRE;
    return mask;
}

// ============================================================================
// TROCA RÁPIDA P1 <-> P2 (LB + RB + VIEW)
// ============================================================================
static void checkPlayerSwapCombo() {
#if !ENABLE_PLAYER_SWAP
    return;
#endif
    bool comboPressed = false;
    for (uint8_t i = 0; i < MAX_PLAYERS; i++) {
        ControllerPtr c = players[i];
        if (!c || !c->isConnected()) continue;
        const bool lb   = c->l1();
        const bool rb   = c->r1();
        const bool view = (c->miscButtons() & MISC_BUTTON_SELECT) != 0;
        if (lb && rb && view) {
            comboPressed = true;
            break;
        }
    }

    if (comboPressed && !swapComboLatched) {
        swapComboLatched = true;
        ControllerPtr tmp = players[0];
        players[0] = players[1];
        players[1] = tmp;
        portP1.releaseAll();
        portP2.releaseAll();
        Serial.println("[SYS] Jogadores invertidos: P1 <-> P2!");
        if (players[0]) players[0]->playDualRumble(0, 150, 0x80, 0x80);
        if (players[1]) players[1]->playDualRumble(0, 300, 0x80, 0x80);
    } else if (!comboPressed) {
        swapComboLatched = false;
    }
}

// ============================================================================
// LED DE STATUS E BOTÃO BOOT (LIMPAR PAREAMENTOS BLUETOOTH)
// ============================================================================
static void updateStatusLed() {
    const uint8_t connected = countConnectedPlayers();
    const unsigned long now = millis();

    if (diagActive) {
        // Pisca ultra-rápido em modo diagnóstico
        digitalWrite(STATUS_LED_PIN, ((now / 100UL) % 2UL) ? HIGH : LOW);
    } else if (connected == 0) {
        // Pisca rápido: aguardando pareamento
        digitalWrite(STATUS_LED_PIN, ((now / 250UL) % 2UL) ? HIGH : LOW);
    } else if (connected == 1) {
        // Pisca lento: 1 controle conectado (aguardando opcionalmente o 2º)
        digitalWrite(STATUS_LED_PIN, ((now / 900UL) % 2UL) ? HIGH : LOW);
    } else {
        // Aceso fixo: 2 controles conectados
        digitalWrite(STATUS_LED_PIN, HIGH);
    }
}

static void checkPairResetButton() {
    const bool pressed = (digitalRead(PAIR_BUTTON_PIN) == LOW);
    if (pressed) {
        if (pairButtonPressStart == 0) {
            pairButtonPressStart = millis();
        } else if (!pairResetTriggered && (millis() - pairButtonPressStart >= PAIR_HOLD_MS)) {
            pairResetTriggered = true;
            Serial.println("[BT] Botão BOOT segurado por 3s — limpando chaves Bluetooth!");
            BP32.forgetBluetoothKeys();
            BP32.enableNewBluetoothConnections(true);
            for (int i = 0; i < 6; i++) {
                digitalWrite(STATUS_LED_PIN, i % 2);
                delay(80);
            }
        }
    } else {
        pairButtonPressStart = 0;
        pairResetTriggered = false;
    }
}

// ============================================================================
// CONSOLE SERIAL DE DIAGNÓSTICO (TESTE DE PINOS E BOTÕES ESPECIAIS)
// ============================================================================
static void printSerialHelp() {
    Serial.println("\n=== CONSOLE DE DIAGNÓSTICO — ControleXboxAtari ===");
    Serial.println("Comandos disponíveis (115200 baud):");
    Serial.println("  help              -> Mostra esta ajuda");
    Serial.println("  status            -> Mostra controles conectados e máscaras atuais");
    Serial.println("  p1 <sinal>        -> Pulsa 300ms no P1: up, down, left, right, fire, aux5, aux9");
    Serial.println("  p2 <sinal>        -> Pulsa 300ms no P2: up, down, left, right, fire");
    Serial.println("  combo <n>         -> Testa combinações comuns no P1 (n = 1..8) por 300ms:");
    Serial.println("                       1: UP+DOWN       2: LEFT+RIGHT");
    Serial.println("                       3: AUX5          4: AUX9");
    Serial.println("                       5: AUX5+FIRE     6: AUX9+FIRE");
    Serial.println("                       7: AUX5+AUX9     8: UP+DOWN+FIRE");
    Serial.println("  mask <hex>        -> Pulsa máscara hex arbitrária no P1 (ex: mask 0x20)");
    Serial.println("  hold <hex>        -> Mantém máscara hex no P1 até digitar 'release'");
    Serial.println("  release           -> Solta todos os pinos e sai do modo diagnóstico");
    Serial.println("  forget            -> Limpa todos os pareamentos Bluetooth salvos");
    Serial.println("==================================================\n");
}

static uint8_t parseSignalName(const String& sig) {
    if (sig == "up")    return AtariBit::UP;
    if (sig == "down")  return AtariBit::DOWN;
    if (sig == "left")  return AtariBit::LEFT;
    if (sig == "right") return AtariBit::RIGHT;
    if (sig == "fire")  return AtariBit::FIRE;
    if (sig == "aux5")  return AtariBit::AUX5;
    if (sig == "aux9")  return AtariBit::AUX9;
    return AtariBit::NONE;
}

static void triggerDiagPulse(uint8_t p1Mask, uint8_t p2Mask, uint32_t durationMs) {
    diagActive = true;
    diagP1Mask = p1Mask;
    diagP2Mask = p2Mask;
    diagReleaseAtMs = (durationMs > 0) ? (millis() + durationMs) : 0;

    portP1.writeMask(diagP1Mask);
    portP2.writeMask(diagP2Mask);

    Serial.print("[DIAG] P1=");
    printMaskBits(diagP1Mask);
    Serial.print(" | P2=");
    printMaskBits(diagP2Mask);
    if (durationMs > 0) {
        Serial.printf(" (pulso %lu ms)\n", static_cast<unsigned long>(durationMs));
    } else {
        Serial.println(" (MANTIDO — digite 'release' para soltar)");
    }
}

static void processSerialCommand(String cmd) {
    cmd.trim();
    cmd.toLowerCase();
    if (cmd.length() == 0) return;

    if (cmd == "help" || cmd == "?") {
        printSerialHelp();
    } else if (cmd == "status") {
        Serial.printf("[STATUS] Controles conectados: %u/%u | Diag: %s\n",
                      countConnectedPlayers(), MAX_PLAYERS, diagActive ? "ON" : "OFF");
        for (uint8_t i = 0; i < MAX_PLAYERS; i++) {
            Serial.printf("  P%u: %s\n", i + 1,
                          (players[i] && players[i]->isConnected())
                              ? players[i]->getModelName().c_str()
                              : "(vazio)");
        }
        Serial.print("  Saída P1: "); printMaskBits(portP1.currentMask()); Serial.println();
        Serial.print("  Saída P2: "); printMaskBits(portP2.currentMask()); Serial.println();
    } else if (cmd == "release") {
        diagActive = false;
        diagP1Mask = AtariBit::NONE;
        diagP2Mask = AtariBit::NONE;
        diagReleaseAtMs = 0;
        portP1.releaseAll();
        portP2.releaseAll();
        Serial.println("[DIAG] Todos os pinos soltos. Voltando ao modo normal.");
    } else if (cmd == "forget") {
        BP32.forgetBluetoothKeys();
        BP32.enableNewBluetoothConnections(true);
        Serial.println("[BT] Chaves Bluetooth limpas.");
    } else if (cmd.startsWith("p1 ")) {
        uint8_t m = parseSignalName(cmd.substring(3));
        if (m == AtariBit::NONE) {
            Serial.println("[DIAG] Sinal inválido. Use: up, down, left, right, fire, aux5, aux9");
        } else {
            triggerDiagPulse(m, AtariBit::NONE, 300);
        }
    } else if (cmd.startsWith("p2 ")) {
        uint8_t m = parseSignalName(cmd.substring(3));
        if (m == AtariBit::NONE || m == AtariBit::AUX5 || m == AtariBit::AUX9) {
            Serial.println("[DIAG] Sinal inválido para P2. Use: up, down, left, right, fire");
        } else {
            triggerDiagPulse(AtariBit::NONE, m, 300);
        }
    } else if (cmd.startsWith("combo ")) {
        int n = cmd.substring(6).toInt();
        static const uint8_t combos[] = {
            AtariBit::UP | AtariBit::DOWN,                       // 1
            AtariBit::LEFT | AtariBit::RIGHT,                    // 2
            AtariBit::AUX5,                                      // 3
            AtariBit::AUX9,                                      // 4
            AtariBit::AUX5 | AtariBit::FIRE,                     // 5
            AtariBit::AUX9 | AtariBit::FIRE,                     // 6
            AtariBit::AUX5 | AtariBit::AUX9,                     // 7
            AtariBit::UP | AtariBit::DOWN | AtariBit::FIRE       // 8
        };
        if (n >= 1 && n <= 8) {
            triggerDiagPulse(combos[n - 1], AtariBit::NONE, 300);
        } else {
            Serial.println("[DIAG] Use combo 1 até 8.");
        }
    } else if (cmd.startsWith("mask ") || cmd.startsWith("hold ")) {
        const bool isHold = cmd.startsWith("hold ");
        String arg = cmd.substring(5);
        arg.trim();
        uint8_t m = static_cast<uint8_t>(strtoul(arg.c_str(), nullptr, 0)) & 0x7F;
        triggerDiagPulse(m, AtariBit::NONE, isHold ? 0 : 300);
    } else {
        Serial.printf("[DIAG] Comando desconhecido: '%s'. Digite 'help'.\n", cmd.c_str());
    }
}

static void handleSerialConsole() {
    while (Serial.available() > 0) {
        char c = static_cast<char>(Serial.read());
        if (c == '\r') continue;
        if (c == '\n') {
            processSerialCommand(serialBuffer);
            serialBuffer = "";
        } else if (serialBuffer.length() < 64) {
            serialBuffer += c;
        }
    }

    if (diagActive && diagReleaseAtMs > 0 && millis() >= diagReleaseAtMs) {
        diagActive = false;
        diagP1Mask = AtariBit::NONE;
        diagP2Mask = AtariBit::NONE;
        diagReleaseAtMs = 0;
        portP1.releaseAll();
        portP2.releaseAll();
        Serial.println("[DIAG] Pulso finalizado.");
    }
}

// ============================================================================
// SETUP & LOOP
// ============================================================================
void setup() {
    Serial.begin(115200);
    delay(200);

    // 1) Inicializa portas DB9 primeiro (garante todos os botões soltos no boot)
    portP1.begin();
    portP2.begin();

    pinMode(STATUS_LED_PIN, OUTPUT);
    digitalWrite(STATUS_LED_PIN, LOW);
    pinMode(PAIR_BUTTON_PIN, INPUT_PULLUP);

    Serial.println("\n==================================================");
    Serial.println(" ControleXboxAtari — ESP32 DEVKIT V4 + Bluepad32");
    Serial.println(" Atari Flashback X (2x DB9) <- 2x Xbox One S 1708");
    Serial.println("==================================================");
    Serial.printf("Bluepad32 Firmware: %s\n", BP32.firmwareVersion());

    const uint8_t* addr = BP32.localBdAddress();
    Serial.printf("Bluetooth MAC: %02X:%02X:%02X:%02X:%02X:%02X\n",
                  addr[0], addr[1], addr[2], addr[3], addr[4], addr[5]);

    // 2) Configura pilha Bluepad32
    BP32.setup(&onConnectedController, &onDisconnectedController);

    // Desabilita emulação de mouse/teclado virtual (queremos apenas gamepads)
    BP32.enableVirtualDevice(false);

    // Habilita pareamento automático de novos controles
    BP32.enableNewBluetoothConnections(true);

    printSerialHelp();
    Serial.println("[BT] Aguardando pareamento do controle Xbox One S (Modelo 1708)...");
    Serial.println("[BT] Coloque o controle em modo pareamento (segure o botão Sync no topo).");
}

void loop() {
    BP32.update();

    handleSerialConsole();
    checkPairResetButton();
    updateStatusLed();

    // Se estiver em modo diagnóstico serial, não sobrescreve as saídas DB9
    if (diagActive) {
        delay(5);
        return;
    }

    checkPlayerSwapCombo();

    // Atualiza Jogador 1 (com suporte aos botões especiais do Flashback X)
    const uint8_t p1Mask = buildAtariMaskFromXbox(players[0], true);
    portP1.writeMask(p1Mask);

    // Atualiza Jogador 2 (direções + tiro + turbo)
    const uint8_t p2Mask = buildAtariMaskFromXbox(players[1], false);
    portP2.writeMask(p2Mask);

    // Loop rápido (~200 Hz) para baixa latência nos jogos de Atari
    delay(5);
}
