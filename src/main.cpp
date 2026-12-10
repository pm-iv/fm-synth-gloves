#include <Arduino.h>
#include "driver/gpio.h"
#include "driver/i2s_std.h"

#define SAMPLE_RATE 44100
#define BUFFER_SIZE 512
#define FREQ_REF    440.0f
#define FREQ_MIN    20.0f
#define FREQ_MAX    22000.0f

#define POT     A0
#define POT_MAX 4095

#define B0 34
#define B1 0
#define B2 35

//direct memory access buffer (samples are written to in loop())
int16_t i16_DMA_buffer[BUFFER_SIZE];

//each controller supports single RX or TX simplex communication
//main control unit of the i2s driver's I2S event callback
i2s_chan_handle_t tx_chan_handle; 
i2s_chan_config_t tx_chan_config = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_AUTO, 
                                                              I2S_ROLE_MASTER
                                                              );

//i2s standard clock/slot/gpio configuration
i2s_std_config_t std_config= 
{
  .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(SAMPLE_RATE),
  .slot_cfg = 
  {
    .data_bit_width = I2S_DATA_BIT_WIDTH_16BIT,
    .slot_bit_width = I2S_SLOT_BIT_WIDTH_AUTO,
    .slot_mode = I2S_SLOT_MODE_MONO,
    .slot_mask = I2S_STD_SLOT_BOTH,
    .ws_width = I2S_DATA_BIT_WIDTH_16BIT,
    .ws_pol = false,
    .bit_shift = false,
    .msb_right = true,
  },
  .gpio_cfg =
  {
    .mclk = I2S_GPIO_UNUSED,
    .bclk = GPIO_NUM_33,
    .ws = GPIO_NUM_32, //synonym for lrc
    .dout = GPIO_NUM_23,
    .din = I2S_GPIO_UNUSED,
    .invert_flags=
    {
      .mclk_inv = false,
      .bclk_inv = false,
      .ws_inv = false,
    },
  },
};

enum oscType_t {CARRIER, MODULATOR};

typedef struct osc
{
  float amplitude;
  float baseFrequency;
  float effectiveFrequency;;
  float phase;
  oscType_t type;
} osc;

void osc_init (osc *pOsc,
              oscType_t type  = CARRIER,
              float amplitude = 0.5f,
              float frequency = 440.0f,
              float phase     = 0.0f )
{
  pOsc->amplitude = amplitude;
  pOsc->effectiveFrequency = pOsc->baseFrequency = frequency;
  pOsc->phase = phase;
  pOsc->type = type;
}

osc Carrier;
osc Modulator;

float f32_generateSamples(osc *pOsc, float sampleRate)
{
  float sample;
  sample = pOsc->amplitude*sinf(pOsc->phase);

  if(pOsc->type == CARRIER) 
    pOsc->phase += (float)TWO_PI*pOsc->effectiveFrequency/sampleRate;
  else if(pOsc->type == MODULATOR)
    pOsc->phase += (float)TWO_PI*pOsc->baseFrequency/sampleRate;

  if(pOsc->phase >= (float)TWO_PI)
    pOsc->phase -= (float)TWO_PI;
  return sample;
}

void setup(void) 
{
  Serial.begin(115200);
  pinMode(B0, INPUT_PULLUP);
  pinMode(B1, INPUT_PULLUP);
  pinMode(B2, INPUT_PULLUP);
  pinMode(A0, INPUT);
  //allocate & enable new TX channel 
  ESP_ERROR_CHECK(i2s_new_channel(&tx_chan_config,&tx_chan_handle,NULL));
  ESP_ERROR_CHECK(i2s_channel_init_std_mode(tx_chan_handle,&std_config));
  ESP_ERROR_CHECK(i2s_channel_enable(tx_chan_handle));

  osc_init(&Carrier, CARRIER);
  osc_init(&Modulator, MODULATOR);
}

uint64_t lastMillis = 0UL;
void loop(void)
{ 
  int octIndex = 0;
  
  if(digitalRead(B0) == 0x0 && octIndex < 5)
  {
    if(millis()> lastMillis+1000UL)
    {
      octIndex+=1;
      Carrier.baseFrequency *= 2.0f;
      lastMillis = millis();
    } 
  }
  if(digitalRead(B2) == 0x0 && octIndex > -5)
  {
    if(millis()> lastMillis+1000UL)
    {
      octIndex-=1;
      Carrier.baseFrequency /= 2.0f;
      lastMillis = millis();
    } 
  }

  float POT_f32 = ((float)analogRead(POT)/(float)POT_MAX); 
  Modulator.baseFrequency = POT_f32*22100.0f;

  //load samples
  for(size_t i = 0; i<BUFFER_SIZE; i++)
  {
    if(digitalRead(B1) == 0x1) i16_DMA_buffer[i] = 0;
    else
    {
      //convert float to i16 & bitshift 4 to convert to 12bit for our boards
      Carrier.effectiveFrequency = Carrier.baseFrequency*(1.0f+f32_generateSamples(&Modulator, SAMPLE_RATE));
      int16_t sample = (int16_t)(f32_generateSamples(&Carrier, SAMPLE_RATE)*INT16_MAX)>>4;
      i16_DMA_buffer[i] = sample;
    }
  }

  size_t bytes_written = 0; 
  ESP_ERROR_CHECK(i2s_channel_write(tx_chan_handle,
                                    &i16_DMA_buffer,
                                    sizeof(i16_DMA_buffer),
                                    &bytes_written,
                                    portMAX_DELAY // Block until write completes
                                    ));
  
}
