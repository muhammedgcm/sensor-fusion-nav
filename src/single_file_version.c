/*
 * Mini Radar Signal Processing Simulation - Single File Version
 * Online derleyiciler için tek dosya halinde birleştirilmiş versiyon
 */

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <time.h>
#include <complex.h>
#include <stdbool.h>

#define PI 3.14159265358979323846
#define LIGHT_SPEED 299792458.0
#define MAX_PEAKS 100

// Temel veri tipleri
typedef double complex ComplexNumber;

typedef struct {
    double frequency;
    double sampling_rate;
    double pulse_width;
    double range_resolution;
    double max_range;
    int num_samples;
} RadarConfig;

typedef struct {
    ComplexNumber* data;
    int length;
    double* time_axis;
    double sampling_rate;
} Signal;

typedef struct {
    double range;
    double amplitude;
    double phase;
    bool detected;
} Target;

typedef enum {
    WINDOW_RECTANGULAR,
    WINDOW_HAMMING,
    WINDOW_BLACKMAN,
    WINDOW_HANNING
} WindowType;

typedef struct {
    ComplexNumber* frequency_domain;
    double* magnitude;
    double* range_axis;
    int length;
} FFTResult;

typedef struct {
    double threshold_db;
    double min_range;
    double max_range;
} DetectionParams;

typedef struct {
    Target* targets;
    int num_targets;
    int max_targets;
    double* detection_ranges;
    double* detection_powers;
} DetectionResult;

// Signal functions
Signal* signal_create(int length, double sampling_rate) {
    Signal* signal = malloc(sizeof(Signal));
    if (!signal) return NULL;
    
    signal->data = malloc(length * sizeof(ComplexNumber));
    signal->time_axis = malloc(length * sizeof(double));
    
    if (!signal->data || !signal->time_axis) {
        free(signal->data);
        free(signal->time_axis);
        free(signal);
        return NULL;
    }
    
    signal->length = length;
    signal->sampling_rate = sampling_rate;
    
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

// Signal generation
Signal* generate_chirp_signal(const RadarConfig* config) {
    Signal* signal = signal_create(config->num_samples, config->sampling_rate);
    if (!signal) return NULL;
    
    double dt = 1.0 / config->sampling_rate;
    double bandwidth = config->sampling_rate / 2.0;
    double chirp_rate = bandwidth / config->pulse_width;
    
    for (int i = 0; i < config->num_samples; i++) {
        double t = i * dt;
        signal->time_axis[i] = t;
        
        if (t <= config->pulse_width) {
            double phase = 2.0 * PI * (config->frequency * t + 0.5 * chirp_rate * t * t);
            signal->data[i] = cos(phase) + I * sin(phase);
        } else {
            signal->data[i] = 0.0 + I * 0.0;
        }
    }
    
    return signal;
}

void add_target_echo(Signal* signal, const Target* target, const RadarConfig* config) {
    if (!signal || !target || !config) return;
    
    double delay = (2.0 * target->range) / LIGHT_SPEED;
    int delay_samples = (int)(delay * config->sampling_rate);
    
    if (delay_samples >= signal->length) return;
    
    for (int i = delay_samples; i < signal->length; i++) {
        int original_index = i - delay_samples;
        if (original_index < signal->length) {
            ComplexNumber echo = signal->data[original_index] * target->amplitude;
            ComplexNumber phase_shift = cos(target->phase) + I * sin(target->phase);
            echo *= phase_shift;
            signal->data[i] += echo;
        }
    }
}

void add_gaussian_noise(Signal* signal, double snr_db) {
    if (!signal) return;
    
    double snr_linear = pow(10.0, snr_db / 10.0);
    
    double signal_power = 0.0;
    for (int i = 0; i < signal->length; i++) {
        signal_power += creal(signal->data[i]) * creal(signal->data[i]) + 
                       cimag(signal->data[i]) * cimag(signal->data[i]);
    }
    signal_power /= signal->length;
    
    double noise_power = signal_power / snr_linear;
    double noise_std = sqrt(noise_power / 2.0);
    
    srand((unsigned int)time(NULL));
    for (int i = 0; i < signal->length; i++) {
        double u1 = ((double)rand() / RAND_MAX);
        double u2 = ((double)rand() / RAND_MAX);
        
        double noise_real = sqrt(-2.0 * log(u1)) * cos(2.0 * PI * u2) * noise_std;
        double noise_imag = sqrt(-2.0 * log(u1)) * sin(2.0 * PI * u2) * noise_std;
        
        signal->data[i] += noise_real + I * noise_imag;
    }
}

// Window functions
void apply_hamming_window(Signal* signal) {
    if (!signal || !signal->data) return;
    
    for (int i = 0; i < signal->length; i++) {
        double coeff = 0.54 - 0.46 * cos(2.0 * PI * i / (signal->length - 1));
        signal->data[i] *= coeff;
    }
}

const char* get_window_name(WindowType window_type) {
    switch (window_type) {
        case WINDOW_HAMMING:
            return "Hamming";
        case WINDOW_BLACKMAN:
            return "Blackman";
        case WINDOW_RECTANGULAR:
        default:
            return "Rectangular";
    }
}

// FFT functions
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
        ComplexNumber wlen = cos(angle) + I * sin(angle);
        
        for (int i = 0; i < n; i += len) {
            ComplexNumber w = 1.0 + I * 0.0;
            
            for (int j = 0; j < len / 2; j++) {
                ComplexNumber u = data[i + j];
                ComplexNumber v = data[i + j + len / 2] * w;
                
                data[i + j] = u + v;
                data[i + j + len / 2] = u - v;
                
                w *= wlen;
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
        free(result);
        return NULL;
    }
    
    result->length = fft_size;
    
    for (int i = 0; i < fft_size; i++) {
        if (i < signal->length) {
            result->frequency_domain[i] = signal->data[i];
        } else {
            result->frequency_domain[i] = 0.0 + I * 0.0;
        }
    }
    
    fft_iterative(result->frequency_domain, fft_size);
    
    // Calculate magnitude and range axis
    double range_bin = (LIGHT_SPEED * config->sampling_rate) / (2.0 * fft_size * config->sampling_rate);
    
    for (int i = 0; i < fft_size; i++) {
        result->magnitude[i] = sqrt(creal(result->frequency_domain[i]) * creal(result->frequency_domain[i]) + 
                                   cimag(result->frequency_domain[i]) * cimag(result->frequency_domain[i]));
        result->range_axis[i] = i * range_bin;
    }
    
    return result;
}

// Target detection
DetectionResult* detect_targets(const FFTResult* fft_result, const DetectionParams* params) {
    if (!fft_result || !params) return NULL;
    
    DetectionResult* result = malloc(sizeof(DetectionResult));
    if (!result) return NULL;
    
    result->targets = malloc(MAX_PEAKS * sizeof(Target));
    result->detection_ranges = malloc(MAX_PEAKS * sizeof(double));
    result->detection_powers = malloc(MAX_PEAKS * sizeof(double));
    
    if (!result->targets || !result->detection_ranges || !result->detection_powers) {
        free(result);
        return NULL;
    }
    
    result->num_targets = 0;
    result->max_targets = MAX_PEAKS;
    
    // Simple peak detection
    double threshold = pow(10.0, params->threshold_db / 10.0);
    
    for (int i = 1; i < fft_result->length - 1; i++) {
        double range = fft_result->range_axis[i];
        
        if (range < params->min_range || range > params->max_range) {
            continue;
        }
        
        if (fft_result->magnitude[i] > fft_result->magnitude[i-1] && 
            fft_result->magnitude[i] > fft_result->magnitude[i+1] &&
            fft_result->magnitude[i] > threshold) {
            
            if (result->num_targets < result->max_targets) {
                result->targets[result->num_targets].range = range;
                result->targets[result->num_targets].amplitude = fft_result->magnitude[i];
                result->targets[result->num_targets].detected = true;
                result->detection_ranges[result->num_targets] = range;
                result->detection_powers[result->num_targets] = 10.0 * log10(fft_result->magnitude[i] + 1e-12);
                result->num_targets++;
            }
        }
    }
    
    return result;
}

void print_results(const DetectionResult* result) {
    printf("=== HEDEF TESPİT SONUÇLARI ===\n\n");
    
    if (result->num_targets == 0) {
        printf("Hiçbir hedef tespit edilmedi.\n\n");
        return;
    }
    
    printf("Tespit edilen hedef sayısı: %d\n\n", result->num_targets);
    
    for (int i = 0; i < result->num_targets; i++) {
        printf("Hedef %d:\n", i + 1);
        printf("  Mesafe: %.1f metre\n", result->targets[i].range);
        printf("  Genlik: %.3f\n", result->targets[i].amplitude);
        printf("  Güç: %.1f dB\n\n", result->detection_powers[i]);
    }
    
    if (result->num_targets == 1) {
        printf(">>> 1 hedef tespit edildi, mesafe: %.1f metre <<<\n\n", 
               result->targets[0].range);
    } else {
        printf(">>> %d hedef tespit edildi <<<\n\n", result->num_targets);
    }
}

// Main function
int main() {
    printf("=== MİNİ RADAR SİNYAL İŞLEME SİMÜLASYONU ===\n\n");
    
    // Radar configuration
    RadarConfig config = {
        .frequency = 10e9,        // 10 GHz
        .sampling_rate = 100e6,   // 100 MHz
        .pulse_width = 1e-6,      // 1 µs
        .num_samples = 1024       // 1024 samples
    };
    
    config.range_resolution = (LIGHT_SPEED * config.sampling_rate) / (2.0 * config.num_samples * config.sampling_rate);
    config.max_range = (LIGHT_SPEED * config.num_samples) / (2.0 * config.sampling_rate);
    
    // Detection parameters
    DetectionParams detection_params = {
        .threshold_db = 15.0,
        .min_range = 50.0,
        .max_range = 800.0
    };
    
    // Simulation parameters
    double target_range = 250.0;
    double target_amplitude = 0.8;
    double snr_db = 20.0;
    
    printf("SİMÜLASYON PARAMETRELERİ:\n");
    printf("  Hedef mesafesi: %.1f m\n", target_range);
    printf("  Hedef genliği: %.2f\n", target_amplitude);
    printf("  SNR: %.1f dB\n", snr_db);
    printf("  Pencere fonksiyonu: Hamming\n\n");
    
    // 1. Generate transmitted signal
    printf("1. Gönderilen sinyal üretiliyor...\n");
    Signal* transmitted_signal = generate_chirp_signal(&config);
    if (!transmitted_signal) {
        printf("HATA: Sinyal üretilemedi!\n");
        return -1;
    }
    printf("   ✓ Chirp sinyali üretildi\n\n");
    
    // 2. Create received signal (copy of transmitted)
    Signal* received_signal = signal_create(transmitted_signal->length, transmitted_signal->sampling_rate);
    memcpy(received_signal->data, transmitted_signal->data, 
           transmitted_signal->length * sizeof(ComplexNumber));
    memcpy(received_signal->time_axis, transmitted_signal->time_axis, 
           transmitted_signal->length * sizeof(double));
    
    // 3. Add target echo
    printf("2. Hedef yankısı ekleniyor...\n");
    printf("   Hedef mesafesi: %.1f metre\n", target_range);
    printf("   Hedef genliği: %.3f\n", target_amplitude);
    Target* target = target_create(target_range, target_amplitude);
    add_target_echo(received_signal, target, &config);
    printf("   ✓ Hedef yankısı eklendi\n\n");
    
    // 4. Add noise
    printf("3. Gürültü ekleniyor...\n");
    printf("   SNR: %.1f dB\n", snr_db);
    add_gaussian_noise(received_signal, snr_db);
    printf("   ✓ Gaussian gürültü eklendi\n\n");
    
    // 5. Apply window function
    printf("4. Pencere fonksiyonu uygulanıyor...\n");
    printf("   Pencere tipi: Hamming\n");
    apply_hamming_window(received_signal);
    printf("   ✓ Hamming penceresi uygulandı\n\n");
    
    // 6. Perform FFT
    printf("5. FFT işleniyor...\n");
    FFTResult* fft_result = perform_fft(received_signal, &config);
    if (!fft_result) {
        printf("HATA: FFT işlenemedi!\n");
        return -1;
    }
    printf("   ✓ FFT tamamlandı\n\n");
    
    // 7. Detect targets
    printf("6. Hedef tespiti yapılıyor...\n");
    DetectionResult* detection_result = detect_targets(fft_result, &detection_params);
    if (!detection_result) {
        printf("HATA: Hedef tespiti yapılamadı!\n");
        return -1;
    }
    printf("   ✓ Hedef tespiti tamamlandı\n\n");
    
    // Print results
    print_results(detection_result);
    
    // Cleanup
    signal_destroy(transmitted_signal);
    signal_destroy(received_signal);
    target_destroy(target);
    free(fft_result->frequency_domain);
    free(fft_result->magnitude);
    free(fft_result->range_axis);
    free(fft_result);
    free(detection_result->targets);
    free(detection_result->detection_ranges);
    free(detection_result->detection_powers);
    free(detection_result);
    
    printf("Program başarıyla tamamlandı.\n");
    return 0;
}