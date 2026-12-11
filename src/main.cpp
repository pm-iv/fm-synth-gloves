#include <Arduino.h>

#include <Wire.h>
#include <SSD1306Wire.h>

#include <WiFi.h>
#include <esp_wifi.h>
#include <esp_now.h>

#include "driver/gpio.h"
#include "driver/i2s_std.h"
#include "dsp.h"

#define SAMPLE_RATE     44100
#define BUFFER_SIZE     512

#define REFERENCE_FREQ  440.0f
#define REFERENCE_NOTE  49

#define FREQ_MIN        20.0f
#define FREQ_MAX        22000.0f

#define OLED_WIDTH      128
#define OLED_HEIGHT     64

#define B0              34
#define B1              0
#define B2              35

#define POT             A0
#define POT_MAX         4095


enum displayState {RIGHT, LEFT, STANDARD};

//initialize OLED
SSD1306Wire lcd(0x3C, SDA, SCL);

// Create a new MACAddress for the receiver board (self).
uint8_t MACAddress[] = {0x02, 0x00, 0x00, 0x00, 0x00, 0x01};

// Data structure to send to the receiver.
typedef struct 
{
  int id; // Unique id for each sender board.
  struct // Struct for 3-axis measurements.
  {
    float x;
    float y;
    float z;
  } accel, gyro;
  
  float temperature;
} struct_message;

struct_message myData;
struct_message rightHand; //right hand glove
struct_message leftHand; //left hand glove

void onData(const uint8_t* mac_addr, 
            const uint8_t* incomingData, 
            int len) 
{
  memcpy(&myData, incomingData, sizeof(myData));
  if(myData.id == 1)
  {
    rightHand.id          = myData.id;
    rightHand.accel.x     = myData.accel.x;
    rightHand.accel.y     = myData.accel.y;
    rightHand.accel.z     = myData.accel.z;
    rightHand.gyro.x      = myData.gyro.x;
    rightHand.gyro.y      = myData.gyro.y;
    rightHand.gyro.z      = myData.gyro.z;
    rightHand.temperature = myData.temperature;
  }
  if(myData.id == 2)
  {
    leftHand.id          = myData.id;
    leftHand.accel.x     = myData.accel.x;
    leftHand.accel.y     = myData.accel.y;
    leftHand.accel.z     = myData.accel.z;
    leftHand.gyro.x      = myData.gyro.x;
    leftHand.gyro.y      = myData.gyro.y;
    leftHand.gyro.z      = myData.gyro.z;
    leftHand.temperature = myData.temperature;
  }
}

//direct memory access buffer (samples are written to in loop())
int16_t i16_DMA_buffer[BUFFER_SIZE];

//each controller supports single RX or TX simplex communication
//main control unit of the i2s driver's I2S event callback
i2s_chan_handle_t tx_chan_handle; 
i2s_chan_config_t tx_chan_config = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_AUTO, 
                                                              I2S_ROLE_MASTER
                                                              );

//i2s standard clock/slot/gpio configuration
i2s_std_config_t std_config = {
  .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(SAMPLE_RATE),
  .slot_cfg = 
  {
    .data_bit_width = I2S_DATA_BIT_WIDTH_16BIT,
    .slot_bit_width = I2S_SLOT_BIT_WIDTH_AUTO,
    .slot_mode      = I2S_SLOT_MODE_MONO,
    .slot_mask      = I2S_STD_SLOT_BOTH,
    .ws_width       = I2S_DATA_BIT_WIDTH_16BIT,
    .ws_pol         = false,
    .bit_shift      = false,
    .msb_right      = true, 
  },
  .gpio_cfg = 
  {
    .mclk           = I2S_GPIO_UNUSED,
    .bclk           = GPIO_NUM_33,
    .ws    /*LRC*/  = GPIO_NUM_32, 
    .dout           = GPIO_NUM_23,
    .din            = I2S_GPIO_UNUSED, 
    .invert_flags   = 
    {
      .mclk_inv     = false,
      .bclk_inv     = false,
      .ws_inv       = false,
    },
  },
};

osc Carrier;
osc Modulator;

void setup(void) 
{
  Serial.begin(115200);
  pinMode(B0, INPUT_PULLUP);
  pinMode(B1, INPUT_PULLUP);
  pinMode(B2, INPUT_PULLUP);
  pinMode(A0, INPUT);

  //init OLED
  lcd.init();
  lcd.flipScreenVertically();
  lcd.setColor(WHITE);
  lcd.setTextAlignment(TEXT_ALIGN_LEFT);
  lcd.clear();

  //allocate & enable new TX channel 
  ESP_ERROR_CHECK(i2s_new_channel(&tx_chan_config,&tx_chan_handle,NULL));
  ESP_ERROR_CHECK(i2s_channel_init_std_mode(tx_chan_handle,&std_config));
  ESP_ERROR_CHECK(i2s_channel_enable(tx_chan_handle));

  // Wifi.
  WiFi.mode(WIFI_STA);

  // Set new MAC address.
  esp_err_t err = esp_wifi_set_mac(WIFI_IF_STA, &MACAddress[0]);
  if (err == ESP_OK) Serial.println("Successfully set MAC");

  // Initialize ESP-NOW.
  if (esp_now_init() != ESP_OK) 
  {
    Serial.println("ESP-NOW failed to initialize.");
    return;
  }

  esp_now_register_recv_cb(esp_now_recv_cb_t(onData));

  //Print new MAC address.
  Serial.print("NEW MAC ADDRESS: ");
  Serial.println(WiFi.macAddress());

  //initialize oscillators
  osc_init(&Carrier, CARRIER);
  osc_init(&Modulator, MODULATOR);
}

displayState state = STANDARD;
uint64_t lastMillis_B = 0UL;
uint64_t lastMillis_F = 0UL;

void loop(void)
{ 
  Modulator.baseFreq = Carrier.baseFreq*2.0f;
  float modVal;

  //load samples
  for(size_t i = 0; i<BUFFER_SIZE; i++)
  {
    modVal = 10.0f*(f32_generateSine(&Modulator,SAMPLE_RATE));
    //convert float to i16 & bitshift 4 to convert to 12bit for our boards
    i16_DMA_buffer[i] = (int16_t)(f32_generateSine(&Carrier, SAMPLE_RATE)*INT16_MAX)>>4;
  }

  //write to soundcard
  size_t bytes_written = 0; 
  ESP_ERROR_CHECK(i2s_channel_write(tx_chan_handle,
                                    &i16_DMA_buffer,
                                    sizeof(i16_DMA_buffer),
                                    &bytes_written,
                                    portMAX_DELAY // Block until write completes
                                    ));
  
  //RIGHT GLOVE CONTROLS
  Carrier.amp = abs(rightHand.accel.x);
  if(abs(Carrier.amp)>1.0f) Carrier.amp = 1.0f;
  Carrier.effFreq *= modVal;
  if(millis()>lastMillis_F+100)
  {
    Carrier.effFreq = 880.0f*powf(2.0f, 2.0f*(rightHand.accel.y));
    lastMillis_F = millis();
  }
  
  //LEFT GLOVE CONTROLS
  Modulator.amp = abs(leftHand.accel.y);
  if(abs(Modulator.amp)>1.0f) Modulator.amp = 1.0f;

  Modulator.baseFreq = 220.0f*powf(2.0f, 2.0f*(leftHand.accel.x)); 

  
  //OLED displays
  {
    String text;
  switch(state)
  {
    case STANDARD:
      //wifi & general
      lcd.clear();
      lcd.setFont(ArialMT_Plain_16);
      text = "STD INFO: ";
      lcd.drawString(0,0,text);
      lcd.setFont(ArialMT_Plain_10);
      text = "MAC: ";
      text += WiFi.macAddress();
      lcd.drawString(0,24,text);
      text = rightHand.temperature;
      text += "˚C";
      lcd.drawString(OLED_WIDTH - 45, +4, text);
      text = "right.ID = 1  left.ID = 2";
      lcd.drawString(5, OLED_HEIGHT-21, text);
      break;

    case RIGHT:
      //Carrier data
      lcd.clear();
      text = "RIGHTHAND OSCILLATOR:";
      lcd.drawString(0,0, text);
      text = "Carrier:";
      text += " amp.0.";  text += (int)(Carrier.amp*10);
      text += " frq.";    text += (int)Carrier.effFreq;
      lcd.drawString(0,15,text);
      text = "Acc:";
      text += " x.";      text += rightHand.accel.x;
      text += " y.";      text += rightHand.accel.y;
      text += " z.";      text += rightHand.accel.y;
      lcd.drawString(0,30,text);
      text = "Gyr:";
      text += " x.";      text += rightHand.gyro.x;
      text += " y.";      text += rightHand.gyro.y;
      text += " z.";      text += rightHand.gyro.y;
      lcd.drawString(0,45,text);
      break;
    case LEFT:
      //Modulator data
      lcd.clear();
      text = "LEFTHAND OSCILLATOR:";
      lcd.drawString(0,0,text);
      text = "Modulator:";
      text += " amp.0."; text += (int)(Modulator.amp*10);
      text += " frq.";   text += (int)Modulator.baseFreq;
      lcd.drawString(0,15,text);
      text = "Acc:";
      text += " x.";      text += leftHand.accel.x;
      text += " y.";      text += leftHand.accel.y;
      text += " z.";      text += leftHand.accel.y;
      lcd.drawString(0,30,text);
      text = "Gyr:";
      text += " x.";      text += leftHand.gyro.x;
      text += " y.";      text += leftHand.gyro.y;
      text += " z.";      text += leftHand.gyro.y;
      lcd.drawString(0,45,text);
      break;
  }
  }
  //switch to standard display
  if(digitalRead(B1) == 0x0)
  {
    if(millis()> lastMillis_B+1000UL)
    {
      state = STANDARD;
      lastMillis_B = millis();
    } 
  }
  //switch to right display
  if(digitalRead(B0) == 0x0)
  {
    if(millis()> lastMillis_B+1000UL)
    {
      state = RIGHT;
      lastMillis_B = millis();
    } 
  }
  //switch to left display
  if(digitalRead(B2) == 0x0) 
  {
    if(millis()> lastMillis_B+1000UL)
    {
      state = LEFT;
      lastMillis_B = millis();
    } 
  }
  lcd.display();     

  Serial.println("-------------------------");

  Serial.println("Accelerometer (g)");
  Serial.print("X: ");    Serial.print(rightHand.accel.x, 3);
  Serial.print("  Y: ");  Serial.print(rightHand.accel.y, 3);
  Serial.print("  Z: ");  Serial.println(rightHand.accel.z, 3);

  Serial.println("Gyroscope (deg/s)");
  Serial.print("X: ");    Serial.print(rightHand.gyro.x, 3);
  Serial.print("  Y: ");  Serial.print(rightHand.gyro.y, 3);
  Serial.print("  Z: ");  Serial.println(rightHand.gyro.z, 3);

  Serial.print("Temperature: ");
  Serial.print(rightHand.temperature, 1);
  Serial.println(" °C");                         
}
