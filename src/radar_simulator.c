#include "radar_simulator.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define LIGHT_SPEED 299792458.0

RadarSimulator* radar_simulator_create(void) {
    RadarSimulator* simulator = malloc(sizeof(RadarSimulator));
    if (!simulator) return NULL;
    
    // Yapıları başlat
    simulator->config = malloc(sizeof(RadarConfig));
    simulator->detection_params = detection_params_create();
    
    if (!simulator->config || !simulator->detection_params) {
        radar_simulator_destroy(simulator);
        return NULL;
    }
    
    // Diğer pointer'ları NULL yap
    simulator->transmitted_signal = NULL;
    simulator->received_signal = NULL;
    simulator->fft_result = NULL;
    simulator->detection_result = NULL;
    simulator->window_type = WINDOW_HAMMING;
    
    return simulator;
}

void radar_simulator_destroy(RadarSimulator* simulator) {
    if (!simulator) return;
    
    free(simulator->config);
    detection_params_destroy(simulator->detection_params);
    signal_destroy(simulator->transmitted_signal);
    signal_destroy(simulator->received_signal);
    fft_result_destroy(simulator->fft_result);
    detection_result_destroy(simulator->detection_result);
    
    free(simulator);
}

bool configure_radar(RadarSimulator* simulator, double frequency, double sampling_rate, 
                    double pulse_width, int num_samples) {
    if (!simulator || !simulator->config) return false;
    
    simulator->config->frequency = frequency;
    simulator->config->sampling_rate = sampling_rate;
    simulator->config->pulse_width = pulse_width;
    simulator->config->num_samples = num_samples;
    
    // Hesaplanan parametreler
    simulator->config->range_resolution = LIGHT_SPEED / (2.0 * sampling_rate);
    simulator->config->max_range = (LIGHT_SPEED * num_samples) / (2.0 * sampling_rate);
    
    return true;
}

bool configure_detection(RadarSimulator* simulator, double threshold_db, 
                        double min_range, double max_range) {
    if (!simulator || !simulator->detection_params) return false;
    
    simulator->detection_params->threshold_db = threshold_db;
    simulator->detection_params->min_range = min_range;
    simulator->detection_params->max_range = max_range;
    
    return true;
}

bool run_full_simulation(RadarSimulator* simulator, double target_range, 
                        double target_amplitude, double snr_db, WindowType window_type) {
    if (!simulator) return false;
    
    printf("=== RADAR SİMÜLASYONU BAŞLATILIYOR ===\n\n");
    
    // 1. Gönderilen sinyali üret
    printf("1. Gönderilen sinyal üretiliyor...\n");
    simulator->transmitted_signal = generate_chirp_signal(simulator->config);
    if (!simulator->transmitted_signal) {
        printf("HATA: Sinyal üretilemedi!\n");
        return false;
    }
    printf("   ✓ Chirp sinyali üretildi\n\n");
    
    // 2. Alınan sinyali oluştur (gönderilen sinyalin kopyası)
    simulator->received_signal = signal_create(simulator->transmitted_signal->length, 
                                              simulator->transmitted_signal->sampling_rate);
    if (!simulator->received_signal) return false;
    
    memcpy(simulator->received_signal->data, simulator->transmitted_signal->data, 
           simulator->transmitted_signal->length * sizeof(ComplexNumber));
    memcpy(simulator->received_signal->time_axis, simulator->transmitted_signal->time_axis, 
           simulator->transmitted_signal->length * sizeof(double));
    
    // 3. Hedef yankısını ekle
    printf("2. Hedef yankısı ekleniyor...\n");
    printf("   Hedef mesafesi: %.1f metre\n", target_range);
    printf("   Hedef genliği: %.3f\n", target_amplitude);
    Target* target = target_create(target_range, target_amplitude);
    if (!target) return false;
    
    add_target_echo(simulator->received_signal, target, simulator->config);
    printf("   ✓ Hedef yankısı eklendi\n\n");
    
    // 4. Gürültü ekle
    printf("3. Gürültü ekleniyor...\n");
    printf("   SNR: %.1f dB\n", snr_db);
    add_gaussian_noise(simulator->received_signal, snr_db);
    printf("   ✓ Gaussian gürültü eklendi\n\n");
    
    // 5. Pencere fonksiyonu uygula
    printf("4. Pencere fonksiyonu uygulanıyor...\n");
    printf("   Pencere tipi: %s\n", get_window_name(window_type));
    simulator->window_type = window_type;
    apply_window(simulator->received_signal, window_type);
    printf("   ✓ %s penceresi uygulandı\n\n", get_window_name(window_type));
    
    // 6. FFT işle
    printf("5. FFT işleniyor...\n");
    simulator->fft_result = perform_fft(simulator->received_signal, simulator->config);
    if (!simulator->fft_result) {
        printf("HATA: FFT işlenemedi!\n");
        target_destroy(target);
        return false;
    }
    printf("   ✓ FFT tamamlandı\n\n");
    
    // 7. Hedef tespiti
    printf("6. Hedef tespiti yapılıyor...\n");
    simulator->detection_result = detect_targets(simulator->fft_result, simulator->detection_params);
    if (!simulator->detection_result) {
        printf("HATA: Hedef tespiti yapılamadı!\n");
        target_destroy(target);
        return false;
    }
    printf("   ✓ Hedef tespiti tamamlandı\n\n");
    
    target_destroy(target);
    return true;
}

void print_simulation_results(const RadarSimulator* simulator) {
    if (!simulator) return;
    
    printf("=== SİMÜLASYON SONUÇLARI ===\n\n");
    
    // Radar konfigürasyonu
    printf("RADAR KONFİGÜRASYONU:\n");
    printf("  Frekans: %.2f MHz\n", simulator->config->frequency / 1e6);
    printf("  Örnekleme hızı: %.2f MHz\n", simulator->config->sampling_rate / 1e6);
    printf("  Darbe genişliği: %.1f µs\n", simulator->config->pulse_width * 1e6);
    printf("  Örnek sayısı: %d\n", simulator->config->num_samples);
    printf("  Maksimum menzil: %.1f m\n", simulator->config->max_range);
    printf("  Mesafe çözünürlüğü: %.2f m\n\n", simulator->config->range_resolution);
    
    // Tespit sonuçları
    printf("HEDEF TESPİT SONUÇLARI:\n");
    
    if (simulator->detection_result->num_targets == 0) {
        printf("  Hiçbir hedef tespit edilmedi.\n\n");
        return;
    }
    
    printf("  Tespit edilen hedef sayısı: %d\n\n", simulator->detection_result->num_targets);
    
    for (int i = 0; i < simulator->detection_result->num_targets; i++) {
        printf("  Hedef %d:\n", i + 1);
        printf("    Mesafe: %.1f metre\n", simulator->detection_result->targets[i].range);
        printf("    Genlik: %.3f\n", simulator->detection_result->targets[i].amplitude);
        printf("    Güç: %.1f dB\n", simulator->detection_result->detection_powers[i]);
        printf("\n");
    }
    
    // Ana sonuç mesajı
    if (simulator->detection_result->num_targets == 1) {
        printf(">>> 1 hedef tespit edildi, mesafe: %.1f metre <<<\n\n", 
               simulator->detection_result->targets[0].range);
    } else {
        printf(">>> %d hedef tespit edildi <<<\n\n", simulator->detection_result->num_targets);
    }
    
    printf("=== SİMÜLASYON TAMAMLANDI ===\n");
}