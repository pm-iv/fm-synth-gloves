#pragma once
#include <iostream>
#include <cmath>

enum waveform_t {SINE, TRIANGLE, SQUARE, SAW};

class Oscillator {
private:
    float frequency;
    float amplitude;
    float phase;
    waveform_t waveform;
public:
    Oscillator();

    void setPhase(float phase);
    void setFrequency(float frequency);
    void setAmplitude(float amplitude);
    void setWaveform(waveform_t waveform);

    float generateSamples(float sampleRate);

    float getPhase() {return phase;}
    float getFequency() {return frequency;}
    float getAmplitude() {return amplitude;}
    waveform_t getWaveform() {return waveform;}
};