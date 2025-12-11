#include <stdio.h>
#include <stdint.h>
#include <unistd.h> // sleep en Linux/macOS

typedef enum {
    EPS_MODE_COMMISSIONING = 0,
    EPS_MODE_NOMINAL,
    EPS_MODE_SUNSAFE,
    EPS_MODE_CONTINGENCY
} eps_mode_t;

// Umbrales y Histeresis
#define V_NOMINAL_MIN      3000
#define V_SUNSAFE_MIN      2800
#define V_CONTINGENCY_MAX  2500
#define HYSTERESIS         80

// Tabla de transiciones permitidas [FROM][TO]
static const uint8_t eps_transitions[4][4] = {
/* TO:  COM, NOM, SUN, CONT */
/*FROM COMM*/ {0, 1, 1, 1},
/*FROM NOM  */ {0, 0, 1, 1},
/*FROM SUN  */ {0, 1, 0, 1},
/*FROM CONT */ {0, 1, 1, 0}
};

// Simulación de voltaje
static uint16_t read_sim_voltage(void) {
    static uint16_t V = 3300;  // 3.3V punto medio normal
    static int step = 150;      // pasos de 20 mV

    V += step;

    if (V >= 3400)   // 3.2V completamente cargada
        step = -150;
    else if (V <= 2300) // 2.3V nivel crítico
        step = +150;

    return V;
}

// Evaluar modo con tabla de permisos
static eps_mode_t evaluate_eps_mode(uint16_t V, eps_mode_t current_mode) {
    eps_mode_t candidate_mode = current_mode;

    switch (current_mode)
    {
        case EPS_MODE_COMMISSIONING:
            if (V > V_NOMINAL_MIN + HYSTERESIS)
                candidate_mode = EPS_MODE_NOMINAL;
            else if (V > V_SUNSAFE_MIN + HYSTERESIS)
                candidate_mode = EPS_MODE_SUNSAFE;
            else if (V < V_CONTINGENCY_MAX - HYSTERESIS)
                candidate_mode = EPS_MODE_CONTINGENCY;
            break;

        case EPS_MODE_NOMINAL:
            if (V < V_SUNSAFE_MIN - HYSTERESIS)
                candidate_mode = EPS_MODE_SUNSAFE;
            else if (V < V_CONTINGENCY_MAX - HYSTERESIS)
                candidate_mode = EPS_MODE_CONTINGENCY;
            break;

        case EPS_MODE_SUNSAFE:
            if (V < V_CONTINGENCY_MAX - HYSTERESIS)
                candidate_mode = EPS_MODE_CONTINGENCY;
            else if (V > V_NOMINAL_MIN + HYSTERESIS)
                candidate_mode = EPS_MODE_NOMINAL;
            break;

        case EPS_MODE_CONTINGENCY:
            if (V > V_SUNSAFE_MIN + HYSTERESIS)
                candidate_mode = EPS_MODE_SUNSAFE;
            break;
    }

    // Comprueba si la transición está permitida según la tabla
    if (eps_transitions[current_mode][candidate_mode])
        return candidate_mode;
    else
        return current_mode;
}

int main() {
    eps_mode_t current_mode = EPS_MODE_COMMISSIONING;

    while (1) {
        uint16_t voltage = read_sim_voltage();
        eps_mode_t new_mode = evaluate_eps_mode(voltage, current_mode);

        printf("[EPS-SIM] V=%umV, current_mode=%d\n", voltage, current_mode);

        if (new_mode != current_mode) {
            printf("[EPS-SIM] Mode change: %d -> %d\n", current_mode, new_mode);
            current_mode = new_mode;
        }

        usleep(300 * 1000); // 100 ms
    }

    return 0;
}