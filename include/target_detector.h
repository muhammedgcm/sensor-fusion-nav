#ifndef TARGET_DETECTOR_H
#define TARGET_DETECTOR_H

#include "radar_types.h"
#include "fft_processor.h"

// Hedef tespit parametreleri
typedef struct {
    double threshold_db;        // Tespit eşiği (dB)
    double min_range;          // Minimum tespit mesafesi (m)
    double max_range;          // Maksimum tespit mesafesi (m)
} DetectionParams;

// Tespit sonucu
typedef struct {
    Target* targets;           // Tespit edilen hedefler
    int num_targets;          // Hedef sayısı
    int max_targets;          // Maksimum hedef kapasitesi
    double* detection_ranges; // Tespit mesafeleri
    double* detection_powers; // Tespit güçleri
} DetectionResult;

// Hedef tespit fonksiyonları
DetectionResult* detect_targets(const FFTResult* fft_result, const DetectionParams* params);
DetectionParams* detection_params_create(void);
DetectionResult* detection_result_create(int max_targets);
void detection_params_destroy(DetectionParams* params);
void detection_result_destroy(DetectionResult* result);

#endif // TARGET_DETECTOR_H