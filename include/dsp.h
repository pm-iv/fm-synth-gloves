#pragma once 

enum modVarient {CARRIER, MODULATOR};

//struct containing variable characteristics of a waveform
typedef struct
{
  modVarient var;
  float      amp;
  float      effAmp;
  float      baseFreq;
  float      effFreq;;
  float      phase;
  float      effPhase;
} osc;

//initialize variables in struct "osc"
void osc_init (osc *pOsc,
              modVarient var = CARRIER,
              float amplitude  = 0.5f,
              float frequency  = 440.0f,
              float phase      = 0.0f )
{
  pOsc->amp = amplitude;
  pOsc->effFreq = pOsc->baseFreq = frequency;
  pOsc->phase = phase;
  pOsc->var = var;
}

//generates a sine wave from osc data
float f32_generateSine(osc *pOsc, float sampleRate)
{
  float sample;
  sample = pOsc->amp*sinf(pOsc->phase);

  if(pOsc->var == CARRIER) 
    pOsc->phase += (float)TWO_PI*pOsc->effFreq/sampleRate;
  else if(pOsc->var == MODULATOR)
    pOsc->phase += (float)TWO_PI*pOsc->baseFreq/sampleRate;

  if(pOsc->phase >= (float)TWO_PI)
    pOsc->phase -= (float)TWO_PI;
  return sample;
}