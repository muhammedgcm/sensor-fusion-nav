#ifndef WINDOW_FUNCTIONS_H
#define WINDOW_FUNCTIONS_H

#include "radar_types.h"

// Pencere fonksiyonları
void apply_hamming_window(Signal* signal);
void apply_blackman_window(Signal* signal);
void apply_window(Signal* signal, WindowType window_type);

// Pencere fonksiyonu bilgileri
const char* get_window_name(WindowType window_type);

#endif // WINDOW_FUNCTIONS_H