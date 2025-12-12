#include "signal_generator.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define PI 3.14159265358979323846
#define LIGHT_SPEED 299792458.0  // m/s

Signal* generate_chirp_signal(const RadarConfig* config) {
    Signal* signal = signal_create(config->num_samples, config->sampling_rate);
    if (!signal) return NULL;
    
    double dt = 1.0 / config->sampling_rate;
    double bandwidth = config->sampling_rate / 2.0;  // Nyquist limit
    double chirp_rate = bandwidth / config->pulse_width;
    
    for (int i = 0; i < config->num_samples; i++) {
        double t = i * dt;
        signal->time_axis[i] = t;
        
        if (t <= config->pulse_width) {
            // Chirp sinyali: f(t) = f0 + k*t, k = chirp_rate
            double phase = 2.0 * PI * (config->frequency * t + 0.5 * chirp_rate * t * t);
            signal->data[i] = complex_create(cos(phase), sin(phase));
        } else {
            signal->data[i] = complex_create(0.0, 0.0);
        }
    }
    
    return signal;
}

void add_target_echo(Signal* signal, const Target* target, const RadarConfig* config) {
    if (!signal || !target || !config) return;
    
    // İki yönlü yayılım gecikmesi
    double delay = (2.0 * target->range) / LIGHT_SPEED;
    int delay_samples = (int)(delay * config->sampling_rate);
    
    if (delay_samples >= signal->length) return;
    
    // Hedef yankısını ekle
    for (int i = delay_samples; i < signal->length; i++) {
        int original_index = i - delay_samples;
        if (original_index < signal->length) {
            ComplexNumber echo = complex_create(
                signal->data[original_index].real * target->amplitude,
                signal->data[original_index].imag * target->amplitude
            );
            // Faz kayması ekle
            ComplexNumber phase_shift = complex_create(cos(target->phase), sin(target->phase));
            echo = complex_mul(echo, phase_shift);
            signal->data[i] = complex_add(signal->data[i], echo);
        }
    }
}

void add_gaussian_noise(Signal* signal, double snr_db) {
    if (!signal) return;
    
    // SNR'yi lineer ölçeğe çevir
    double snr_linear = pow(10.0, snr_db / 10.0);
    
    // Sinyal gücünü hesapla
    double signal_power = 0.0;
    for (int i = 0; i < signal->length; i++) {
        signal_power += signal->data[i].real * signal->data[i].real + 
                       signal->data[i].imag * signal->data[i].imag;
    }
    signal_power /= signal->length;
    
    // Gürültü gücünü hesapla
    double noise_power = signal_power / snr_linear;
    double noise_std = sqrt(noise_power / 2.0);  // Karmaşık gürültü için
    
    // Gaussian gürültü ekle
    srand((unsigned int)time(NULL));
    for (int i = 0; i < signal->length; i++) {
        double u1 = ((double)rand() / RAND_MAX);
        double u2 = ((double)rand() / RAND_MAX);
        
        double noise_real = sqrt(-2.0 * log(u1)) * cos(2.0 * PI * u2) * noise_std;
        double noise_imag = sqrt(-2.0 * log(u1)) * sin(2.0 * PI * u2) * noise_std;
        
        ComplexNumber noise = complex_create(noise_real, noise_imag);
        signal->data[i] = complex_add(signal->data[i], noise);
    }
}