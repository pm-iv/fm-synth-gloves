#include "Oscillator.h"

Oscillator::Oscillator(){}

void Oscillator::setPhase(float phase)
{
    //clamp to 2pi
    if(phase > 2.0f*3.14159f) phase = 0.0f;
    if(phase < 0.0f) phase = 2.0f*3.14159f;
    this->phase = phase;
}

void Oscillator::setAmplitude(float amplitude)
{
    //clamp to +- 1 
    if(amplitude>1.0f) amplitude= 1.0f;
    if(amplitude< -1.0f) amplitude= -1.0f;
    this->amplitude = amplitude;
}

void Oscillator::setFrequency(float frequency)
{
    //clamp range (lower bound 0.1 for use as an LFO)
    if(frequency>2205.0f) frequency= 2205.0f;
    if(frequency< 0.1f) frequency= 0.1f;
    this->frequency = frequency;
}

void Oscillator::setWaveform(waveform_t waveform)
{
    //waveforms enum - 0 min 3 max
    if(waveform < 0) waveform = SINE;
    if(waveform > 3) waveform = SAW;
    this->waveform = waveform;
}

float Oscillator::generateSamples(float sampleRate) 
{
    float sample = 0.0f;

    //where actual sample generation happens
    switch (waveform)
    {
        case SINE:
            sample = amplitude*sinf(phase);
        case TRIANGLE:
            if(phase <= 3.14159f)
                sample = -(1.0f/(3.14159f/2.0f))* abs(phase-(3.14159f/2.0f)) + 1.0f;
            else 
                sample = (1.0/(3.14159f/2.0))* abs(phase-(1.5f*3.14159f)) - 1.0f;
            break;
        case SQUARE:
            sample = (phase < 3.14159f) ? 1.0f : -1.0f;
            break;
        case SAW:
            sample = (1.0f/3.14159f)*phase - 1.0f;
            break;
    }
    /* 
     * update phase 
     * phase = (2pi/freq)*time
     * time incriments by 1/sampleRate, 
     */
    phase += ((2.0f*3.14159f)/frequency)/sampleRate;

    //wrap phase 
    while(phase >= 2.0f*3.14159f) phase -= 2.0f * 3.14159f;

    return amplitude*sample;
}

