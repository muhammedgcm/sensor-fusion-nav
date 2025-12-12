#ifndef RADAR_SIMULATOR_H
#define RADAR_SIMULATOR_H

#include "radar_types.h"
#include "signal_generator.h"
#include "window_functions.h"
#include "fft_processor.h"
#include "target_detector.h"

// Ana simülatör yapısı
typedef struct {
    RadarConfig* config;
    DetectionParams* detection_params;
    Signal* transmitted_signal;
    Signal* received_signal;
    FFTResult* fft_result;
    DetectionResult* detection_result;
    WindowType window_type;
} RadarSimulator;

// Simülatör fonksiyonları
RadarSimulator* radar_simulator_create(void);
void radar_simulator_destroy(RadarSimulator* simulator);

// Konfigürasyon
bool configure_radar(RadarSimulator* simulator, double frequency, double sampling_rate, 
                    double pulse_width, int num_samples);
bool configure_detection(RadarSimulator* simulator, double threshold_db, 
                        double min_range, double max_range);

// Simülasyon çalıştırma
bool run_full_simulation(RadarSimulator* simulator, double target_range, 
                        double target_amplitude, double snr_db, WindowType window_type);

// Sonuç raporlama
void print_simulation_results(const RadarSimulator* simulator);

#endif // RADAR_SIMULATOR_H