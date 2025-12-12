#ifndef RADAR_TYPES_H
#define RADAR_TYPES_H

#include <stdbool.h>

// Basit complex number implementasyonu (Visual Studio uyumlu)
typedef struct {
    double real;
    double imag;
} ComplexNumber;

// Radar parametreleri
typedef struct {
    double frequency;           // Taşıyıcı frekans (Hz)
    double sampling_rate;       // Örnekleme hızı (Hz)
    double pulse_width;         // Darbe genişliği (saniye)
    double range_resolution;    // Mesafe çözünürlüğü (metre)
    double max_range;          // Maksimum menzil (metre)
    int num_samples;           // Örnek sayısı
} RadarConfig;

// Sinyal yapısı
typedef struct {
    ComplexNumber* data;
    int length;
    double* time_axis;
    double sampling_rate;
} Signal;

// Hedef bilgisi
typedef struct {
    double range;              // Mesafe (metre)
    double amplitude;          // Genlik
    double phase;              // Faz
    bool detected;             // Tespit durumu
} Target;

// Pencere tipleri
typedef enum {
    WINDOW_RECTANGULAR,
    WINDOW_HAMMING,
    WINDOW_BLACKMAN,
    WINDOW_HANNING
} WindowType;

// Complex number işlemleri
ComplexNumber complex_create(double real, double imag);
ComplexNumber complex_add(ComplexNumber a, ComplexNumber b);
ComplexNumber complex_mul(ComplexNumber a, ComplexNumber b);
double complex_magnitude(ComplexNumber c);

// Fonksiyon prototipleri
Signal* signal_create(int length, double sampling_rate);
void signal_destroy(Signal* signal);
Target* target_create(double range, double amplitude);
void target_destroy(Target* target);

#endif // RADAR_TYPES_H