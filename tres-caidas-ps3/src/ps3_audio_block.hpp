#pragma once
#include <stdint.h>

// El mezclador produce PCM mono a 22050 Hz. El puerto PS3 consume
// 256 cuadros estereo a 48000 Hz. Mantener la fase entre bloques.
class Ps3AudioBlock {
    int phase = 0;
public:
    bool write(float *dst, const int16_t *fifo, int capacity, int &read, int &available) {
        constexpr int inputRate = 22050, outputRate = 48000;
        constexpr int frames = 256;
        if (available < (phase + (frames - 1) * inputRate) / outputRate + 2)
            return false;
        for (int i = 0; i < frames; ++i) {
            const float a = fifo[read], b = fifo[(read + 1) % capacity];
            const float sample = (a + (b - a) * (float(phase) / outputRate)) / 32768.0f;
            dst[2*i] = dst[2*i+1] = sample;
            phase += inputRate;
            if (phase >= outputRate) {
                phase -= outputRate;
                read = (read + 1) % capacity;
                --available;
            }
        }
        return true;
    }
};
