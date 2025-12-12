#include "target_detector.h"
#include <math.h>
#include <stdlib.h>

#define MAX_PEAKS 100

DetectionResult* detect_targets(const FFTResult* fft_result, const DetectionParams* params) {
    if (!fft_result || !params) return NULL;
    
    DetectionResult* result = detection_result_create(MAX_PEAKS);
    if (!result) return NULL;
    
    // Basit pik tespiti
    double threshold = pow(10.0, params->threshold_db / 10.0);
    
    // Debug: maksimum magnitude'u bul
    double max_magnitude = 0.0;
    int max_index = 0;
    for (int i = 0; i < fft_result->length; i++) {
        if (fft_result->magnitude[i] > max_magnitude) {
            max_magnitude = fft_result->magnitude[i];
            max_index = i;
        }
    }
    printf("   Debug: Max magnitude = %.3f at index %d (range = %.1f m)\n", 
           max_magnitude, max_index, fft_result->range_axis[max_index]);
    
    for (int i = 1; i < fft_result->length - 1; i++) {
        double range = fft_result->range_axis[i];
        
        // Mesafe kontrolü
        if (range < params->min_range || range > params->max_range) {
            continue;
        }
        
        // Lokal maksimum kontrolü ve eşik kontrolü
        if (fft_result->magnitude[i] > fft_result->magnitude[i-1] && 
            fft_result->magnitude[i] > fft_result->magnitude[i+1] &&
            fft_result->magnitude[i] > threshold) {
            
            if (result->num_targets < result->max_targets) {
                result->targets[result->num_targets].range = range;
                result->targets[result->num_targets].amplitude = fft_result->magnitude[i];
                result->targets[result->num_targets].detected = true;
                result->detection_ranges[result->num_targets] = range;
                result->detection_powers[result->num_targets] = 10.0 * log10(fft_result->magnitude[i]);
                result->num_targets++;
            }
        }
    }
    
    return result;
}

DetectionParams* detection_params_create(void) {
    DetectionParams* params = malloc(sizeof(DetectionParams));
    if (!params) return NULL;
    
    // Varsayılan değerler
    params->threshold_db = 10.0;        // 10 dB eşik
    params->min_range = 10.0;           // 10 metre minimum
    params->max_range = 1000.0;         // 1 km maksimum
    
    return params;
}

DetectionResult* detection_result_create(int max_targets) {
    DetectionResult* result = malloc(sizeof(DetectionResult));
    if (!result) return NULL;
    
    result->targets = malloc(max_targets * sizeof(Target));
    result->detection_ranges = malloc(max_targets * sizeof(double));
    result->detection_powers = malloc(max_targets * sizeof(double));
    
    if (!result->targets || !result->detection_ranges || !result->detection_powers) {
        detection_result_destroy(result);
        return NULL;
    }
    
    result->num_targets = 0;
    result->max_targets = max_targets;
    
    return result;
}

void detection_params_destroy(DetectionParams* params) {
    free(params);
}

void detection_result_destroy(DetectionResult* result) {
    if (!result) return;
    
    free(result->targets);
    free(result->detection_ranges);
    free(result->detection_powers);
    free(result);
}