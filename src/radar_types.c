#include "radar_types.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

// Complex number işlemleri
ComplexNumber complex_create(double real, double imag) {
    ComplexNumber c = {real, imag};
    return c;
}

ComplexNumber complex_add(ComplexNumber a, ComplexNumber b) {
    ComplexNumber result = {a.real + b.real, a.imag + b.imag};
    return result;
}

ComplexNumber complex_mul(ComplexNumber a, ComplexNumber b) {
    ComplexNumber result = {
        a.real * b.real - a.imag * b.imag,
        a.real * b.imag + a.imag * b.real
    };
    return result;
}

double complex_magnitude(ComplexNumber c) {
    return sqrt(c.real * c.real + c.imag * c.imag);
}

Signal* signal_create(int length, double sampling_rate) {
    Signal* signal = malloc(sizeof(Signal));
    if (!signal) return NULL;
    
    signal->data = malloc(length * sizeof(ComplexNumber));
    signal->time_axis = malloc(length * sizeof(double));
    
    if (!signal->data || !signal->time_axis) {
        signal_destroy(signal);
        return NULL;
    }
    
    signal->length = length;
    signal->sampling_rate = sampling_rate;
    
    // Sıfırla
    memset(signal->data, 0, length * sizeof(ComplexNumber));
    memset(signal->time_axis, 0, length * sizeof(double));
    
    return signal;
}

void signal_destroy(Signal* signal) {
    if (!signal) return;
    
    free(signal->data);
    free(signal->time_axis);
    free(signal);
}

Target* target_create(double range, double amplitude) {
    Target* target = malloc(sizeof(Target));
    if (!target) return NULL;
    
    target->range = range;
    target->amplitude = amplitude;
    target->phase = 0.0;
    target->detected = false;
    
    return target;
}

void target_destroy(Target* target) {
    free(target);
}