#include <stdio.h>
#include <stdlib.h>
#include "radar_simulator.h"

int main() {
    printf("=== MİNİ RADAR SİNYAL İŞLEME SİMÜLASYONU ===\n\n");
    
    // Simülatör oluştur
    RadarSimulator* simulator = radar_simulator_create();
    if (!simulator) {
        printf("HATA: Simülatör oluşturulamadı!\n");
        return -1;
    }
    
    // Radar parametrelerini ayarla
    double frequency = 10e9;        // 10 GHz (X-band radar)
    double sampling_rate = 100e6;   // 100 MHz örnekleme
    double pulse_width = 1e-6;      // 1 µs darbe genişliği
    int num_samples = 1024;         // 1024 örnek
    
    if (!configure_radar(simulator, frequency, sampling_rate, pulse_width, num_samples)) {
        printf("HATA: Radar konfigürasyonu başarısız!\n");
        radar_simulator_destroy(simulator);
        return -1;
    }
    
    // Tespit parametrelerini ayarla
    double threshold_db = 10.0;     // 10 dB tespit eşiği
    double min_range = 50.0;        // 50 m minimum mesafe
    double max_range = 800.0;       // 800 m maksimum mesafe
    
    if (!configure_detection(simulator, threshold_db, min_range, max_range)) {
        printf("HATA: Tespit parametreleri ayarlanamadı!\n");
        radar_simulator_destroy(simulator);
        return -1;
    }
    
    // Simülasyon parametreleri
    double target_range = 250.0;    // 250 metre mesafede hedef
    double target_amplitude = 0.8;  // Hedef genliği
    double snr_db = 20.0;          // 20 dB SNR
    WindowType window_type = WINDOW_HAMMING;  // Hamming penceresi
    
    printf("SİMÜLASYON PARAMETRELERİ:\n");
    printf("  Hedef mesafesi: %.1f m\n", target_range);
    printf("  Hedef genliği: %.2f\n", target_amplitude);
    printf("  SNR: %.1f dB\n", snr_db);
    printf("  Pencere fonksiyonu: %s\n\n", get_window_name(window_type));
    
    // Tam simülasyonu çalıştır
    if (!run_full_simulation(simulator, target_range, target_amplitude, snr_db, window_type)) {
        printf("HATA: Simülasyon başarısız!\n");
        radar_simulator_destroy(simulator);
        return -1;
    }
    
    // Sonuçları yazdır
    print_simulation_results(simulator);
    
    // Temizlik
    radar_simulator_destroy(simulator);
    
    printf("Program başarıyla tamamlandı.\n");
    return 0;
}