#include "fft_processor.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define PI 3.14159265358979323846
#define LIGHT_SPEED 299792458.0

int next_power_of_2(int n) {
    int power = 1;
    while (power < n) {
        power *= 2;
    }
    return power;
}

void bit_reverse(ComplexNumber* data, int n) {
    int j = 0;
    for (int i = 1; i < n; i++) {
        int bit = n >> 1;
        while (j & bit) {
            j ^= bit;
            bit >>= 1;
        }
        j ^= bit;
        
        if (i < j) {
            ComplexNumber temp = data[i];
            data[i] = data[j];
            data[j] = temp;
        }
    }
}

void fft_iterative(ComplexNumber* data, int n) {
    bit_reverse(data, n);
    
    for (int len = 2; len <= n; len *= 2) {
        double angle = -2.0 * PI / len;
        ComplexNumber wlen = complex_create(cos(angle), sin(angle));
        
        for (int i = 0; i < n; i += len) {
            ComplexNumber w = complex_create(1.0, 0.0);
            
            for (int j = 0; j < len / 2; j++) {
                ComplexNumber u = data[i + j];
                ComplexNumber v = complex_mul(data[i + j + len / 2], w);
                
                data[i + j] = complex_add(u, v);
                data[i + j + len / 2] = complex_add(u, complex_create(-v.real, -v.imag));
                
                w = complex_mul(w, wlen);
            }
        }
    }
}

FFTResult* perform_fft(const Signal* signal, const RadarConfig* config) {
    if (!signal || !config) return NULL;
    
    int fft_size = next_power_of_2(signal->length);
    
    FFTResult* result = malloc(sizeof(FFTResult));
    if (!result) return NULL;
    
    result->frequency_domain = malloc(fft_size * sizeof(ComplexNumber));
    result->magnitude = malloc(fft_size * sizeof(double));
    result->range_axis = malloc(fft_size * sizeof(double));
    
    if (!result->frequency_domain || !result->magnitude || !result->range_axis) {
        fft_result_destroy(result);
        return NULL;
    }
    
    result->length = fft_size;
    
    // Veriyi kopyala ve sıfırlarla doldur (zero-padding)
    for (int i = 0; i < fft_size; i++) {
        if (i < signal->length) {
            result->frequency_domain[i] = signal->data[i];
        } else {
            result->frequency_domain[i] = complex_create(0.0, 0.0);
        }
    }
    
    // FFT hesapla
    fft_iterative(result->frequency_domain, fft_size);
    
    // Magnitude ve range axis hesapla
    double range_bin = LIGHT_SPEED / (2.0 * config->sampling_rate);
    
    for (int i = 0; i < fft_size; i++) {
        result->magnitude[i] = complex_magnitude(result->frequency_domain[i]);
        result->range_axis[i] = i * range_bin;
    }
    
    return result;
}

void fft_result_destroy(FFTResult* result) {
    if (!result) return;
    
    free(result->frequency_domain);
    free(result->magnitude);
    free(result->range_axis);
    free(result);
}