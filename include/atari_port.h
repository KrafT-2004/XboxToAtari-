#pragma once

#include <Arduino.h>
#include "config.h"

struct AtariPortPins {
    int8_t up;
    int8_t down;
    int8_t left;
    int8_t right;
    int8_t fire;
    int8_t aux5;   // -1 se não conectado (ex.: Player 2)
    int8_t aux9;   // -1 se não conectado (ex.: Player 2)
};

class AtariPort {
public:
    explicit AtariPort(const AtariPortPins& pins);

    // Configura GPIOs com segurança (todos os pinos soltos no boot)
    void begin();

    // Solta todos os pinos (estado neutro)
    void releaseAll();

    // Aplica uma máscara de bits (AtariBit::UP | AtariBit::FIRE | ...)
    void writeMask(uint8_t mask);

    // Retorna a última máscara aplicada
    uint8_t currentMask() const { return _lastMask; }

private:
    void setPinState(int8_t gpio, bool active);

    AtariPortPins _pins;
    uint8_t _lastMask = AtariBit::NONE;
};
