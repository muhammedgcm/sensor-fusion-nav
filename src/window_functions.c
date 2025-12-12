#include "window_functions.h"
#include <math.h>

#define PI 3.14159265358979323846

void apply_hamming_window(Signal* signal) {
    if (!signal || !signal->data) return;
    
    for (int i = 0; i < signal->length; i++) {
        double coeff = 0.54 - 0.46 * cos(2.0 * PI * i / (signal->length - 1));
        signal->data[i].real *= coeff;
        signal->data[i].imag *= coeff;
    }
}

void apply_blackman_window(Signal* signal) {
    if (!signal || !signal->data) return;
    
    for (int i = 0; i < signal->length; i++) {
        double n = (double)i / (signal->length - 1);
        double coeff = 0.42 - 0.5 * cos(2.0 * PI * n) + 0.08 * cos(4.0 * PI * n);
        signal->data[i].real *= coeff;
        signal->data[i].imag *= coeff;
    }
}

void apply_window(Signal* signal, WindowType window_type) {
    switch (window_type) {
        case WINDOW_HAMMING:
            apply_hamming_window(signal);
            break;
        case WINDOW_BLACKMAN:
            apply_blackman_window(signal);
            break;
        case WINDOW_RECTANGULAR:
        default:
            // Dikdörtgen pencere - hiçbir değişiklik yapmaz
            break;
    }
}

const char* get_window_name(WindowType window_type) {
    switch (window_type) {
        case WINDOW_HAMMING:
            return "Hamming";
        case WINDOW_BLACKMAN:
            return "Blackman";
        case WINDOW_RECTANGULAR:
        default:
            return "Rectangular";
    }
}