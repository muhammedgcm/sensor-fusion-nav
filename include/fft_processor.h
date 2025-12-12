#ifndef FFT_PROCESSOR_H
#define FFT_PROCESSOR_H

#include "radar_types.h"

// FFT işleme sonucu
typedef struct {
    ComplexNumber* frequency_domain;
    double* magnitude;
    double* range_axis;
    int length;
} FFTResult;

// FFT işlemleri
FFTResult* perform_fft(const Signal* signal, const RadarConfig* config);
void fft_result_destroy(FFTResult* result);

#endif // FFT_PROCESSOR_H