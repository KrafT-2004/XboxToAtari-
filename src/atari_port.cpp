#include "atari_port.h"

AtariPort::AtariPort(const AtariPortPins& pins) : _pins(pins) {}

void AtariPort::begin() {
    const int8_t allPins[] = {
        _pins.up, _pins.down, _pins.left, _pins.right,
        _pins.fire, _pins.aux5, _pins.aux9
    };

    for (int8_t gpio : allPins) {
        if (gpio < 0) continue;

        // Define estado inativo antes de habilitar OUTPUT para evitar pulso no boot
#if DB9_DRIVER_ACTIVE_HIGH
        digitalWrite(gpio, LOW);
        pinMode(gpio, OUTPUT);
#else
        digitalWrite(gpio, HIGH);
        pinMode(gpio, OUTPUT_OPEN_DRAIN);
#endif
    }

    _lastMask = AtariBit::NONE;
}

void AtariPort::releaseAll() {
    writeMask(AtariBit::NONE);
}

void AtariPort::writeMask(uint8_t mask) {
    if (mask == _lastMask) {
        return;
    }

    setPinState(_pins.up,    (mask & AtariBit::UP)    != 0);
    setPinState(_pins.down,  (mask & AtariBit::DOWN)  != 0);
    setPinState(_pins.left,  (mask & AtariBit::LEFT)  != 0);
    setPinState(_pins.right, (mask & AtariBit::RIGHT) != 0);
    setPinState(_pins.fire,  (mask & AtariBit::FIRE)  != 0);
    setPinState(_pins.aux5,  (mask & AtariBit::AUX5)  != 0);
    setPinState(_pins.aux9,  (mask & AtariBit::AUX9)  != 0);

    _lastMask = mask;
}

void AtariPort::setPinState(int8_t gpio, bool active) {
    if (gpio < 0) return;

#if DB9_DRIVER_ACTIVE_HIGH
    // Driver inversor externo (ULN2803A / NPN BC547 / MOSFET 2N7000 / PC817):
    // HIGH no GPIO -> transistor conduz -> pino DB9 vai a GND (pressionado).
    digitalWrite(gpio, active ? HIGH : LOW);
#else
    // Modo open-drain direto (apenas se garantido que a porta é 3.3V):
    // LOW puxa para GND; HIGH deixa em alta impedância.
    digitalWrite(gpio, active ? LOW : HIGH);
#endif
}
