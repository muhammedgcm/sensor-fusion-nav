#ifndef SIGNAL_GENERATOR_H
#define SIGNAL_GENERATOR_H

#include "radar_types.h"

// Sinyal üretim fonksiyonları
Signal* generate_chirp_signal(const RadarConfig* config);
Signal* generate_pulse_signal(const RadarConfig* config);
void add_target_echo(Signal* signal, const Target* target, const RadarConfig* config);
void add_gaussian_noise(Signal* signal, double snr_db);

// Yardımcı fonksiyonlar
double calculate_range_delay(double range, double c);
ComplexNumber create_complex(double real, double imag);

#endif // SIGNAL_GENERATOR_H