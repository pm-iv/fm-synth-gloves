#include <Arduino.h>
#include "driver/gpio.h"
#include "driver/i2s_std.h"

#define SAMPLE_RATE 16000
#define BUFFER_SIZE 500
#define A5 440.0f
#define AMP_MAX 8000.0f

float phase = 0.0f;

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
    .ws = GPIO_NUM_32,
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

void setup(void) 
{
  Serial.begin(115200);
  //allocate & enable new TX channel 
  //get the handle of channel
  //check for errors
  ESP_ERROR_CHECK(i2s_new_channel(&tx_chan_config, 
                                  &tx_chan_handle, 
                                  NULL
                                  ));
  ESP_ERROR_CHECK(i2s_channel_init_std_mode(tx_chan_handle,
                                            &std_config
                                            ));
  ESP_ERROR_CHECK(i2s_channel_enable(tx_chan_handle));
}

void i16_loadBuffer(int16_t buffer[], 
                    float frequency, 
                    float sampleRate
                    )
{
  for (int i = 0; i < BUFFER_SIZE; i++)
  {
    //generate 16bit signed pcm
    buffer[i] = (int16_t)(AMP_MAX*sinf(phase));
    phase += TWO_PI*frequency/sampleRate;
    if(phase >= TWO_PI) phase -= TWO_PI;
  }
}

void loop(void) 
{ 
  i16_loadBuffer(i16_DMA_buffer, A4, (float)SAMPLE_RATE);
  size_t bytes_written = 0;
  ESP_ERROR_CHECK(i2s_channel_write(tx_chan_handle,
                                    i16_DMA_buffer,
                                    sizeof(i16_DMA_buffer),
                                    &bytes_written,
                                    portMAX_DELAY // Block until write completes
                                    ));
}
