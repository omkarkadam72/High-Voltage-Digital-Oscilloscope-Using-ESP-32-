#include <Wire.h>
#include <Adafruit_ADS1X15.h>
#include <WiFi.h>
#include <esp_now.h>
#include "esp_wifi.h"

#define CH1_WALL_RATIO 91.00  
#define ADS_PIN 0
#define CH2_SCOPE_RATIO 11.00  
#define CH2_ESP32_PIN 35       // Scope Intake Pin
#define GEN_DAC_PIN 25         

// --- CAPACITOR TESTER PINS & VARIABLES ---
#define CAP_CHARGE_PIN 26      // Pin used to charge the capacitor through 10k resistor
const float resistorValue = 10000.0; // Precise 10k Ohm resistor
unsigned long capStartTime = 0;
unsigned long capElapsedTime = 0;
float capacitanceMicroFarads = 0.0;
bool capTestingActive = false;
unsigned long lastCapTestTime = 0;

uint8_t esp8266_Mac[] = {0x80, 0x7D, 0x3A, 0x17, 0xB9, 0xEB};

struct __attribute__((packed)) TelemetryPacket {
  float waveValue;      
  float scopeVoltage;   
  float dmmVoltage;     
  float capReading;     
} myData;

struct __attribute__((packed)) GeneratorPacket {
  int waveType;
  float frequency;
};

Adafruit_ADS1115 ads;

float dmm_high_voltage = 0.0;
float scope_waveform = 0.0;
int ads_sample_timer = 0;

int activeWaveType = 2;       
float activeFrequency = 10.0;  
unsigned long lastWaveUpdate = 0;
float wavePhase = 0.0;

void onDataRecv(const esp_now_recv_info_t * recvInfo, const uint8_t *incomingBuffer, int len) {
  if (len == sizeof(GeneratorPacket)) {
    GeneratorPacket cmd;
    memcpy(&cmd, incomingBuffer, sizeof(GeneratorPacket));
    if(cmd.frequency < 1) cmd.frequency = 1;
    if(cmd.frequency > 150) cmd.frequency = 150;
    activeWaveType = cmd.waveType;
    activeFrequency = cmd.frequency;
  }
}

void setup() {
  Serial.begin(250000);
  analogSetWidth(12);   
  analogSetAttenuation((adc_attenuation_t)3); 
  
  pinMode(CH2_ESP32_PIN, INPUT);   
  pinMode(CAP_CHARGE_PIN, OUTPUT);
  digitalWrite(CAP_CHARGE_PIN, LOW); // Start discharged

  WiFi.disconnect(true);
  WiFi.mode(WIFI_AP_STA); 
  delay(100);
  
  esp_wifi_set_promiscuous(true);
  esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE);
  esp_wifi_set_promiscuous(false);
  delay(100);
  
  if (esp_now_init() != ESP_OK) return;
  esp_now_register_recv_cb(onDataRecv);
  
  esp_now_peer_info_t peerInfo = {};
  memcpy(peerInfo.peer_addr, esp8266_Mac, 6);
  peerInfo.channel = 1;  
  peerInfo.encrypt = false;
  esp_now_add_peer(&peerInfo);
  
  Wire.begin(22, 21);
  ads.begin(0x48);
  ads.setGain(GAIN_ONE);
}

void loop() {
  // ---------------------------------------------------------------
  // LIVE BROADCAST FREQUENCY WAVE SYNTHESIZER ENGINE
  // ---------------------------------------------------------------
  unsigned long now = micros();
  float deltaTime = (now - lastWaveUpdate) / 1000000.0;
  lastWaveUpdate = now;
  
  wavePhase += 2.0 * PI * activeFrequency * deltaTime;
  if (wavePhase >= 2.0 * PI) wavePhase -= 2.0 * PI;
  
  int dacOutputRaw = (activeWaveType == 0) ? (wavePhase / (2.0 * PI) < 0.5 ? (wavePhase / (2.0 * PI) * 2.0 * 255) : ((1.0 - (wavePhase / (2.0 * PI))) * 2.0 * 255)) : (activeWaveType == 1 ? (wavePhase < PI ? 255 : 0) : (127 + 127 * sin(wavePhase)));
  dacWrite(GEN_DAC_PIN, dacOutputRaw);

  // ---------------------------------------------------------------
  // AUTOMATED CAPACITANCE TESTER SUB-ENGINE (Runs every 2 seconds)
  // ---------------------------------------------------------------
  unsigned long currentMillis = millis();
  if (!capTestingActive && (currentMillis - lastCapTestTime > 2000)) {
    capTestingActive = true;
    digitalWrite(CAP_CHARGE_PIN, LOW); 
    delay(50); 
    
    capStartTime = micros();
    digitalWrite(CAP_CHARGE_PIN, HIGH); 
  }

  int rawCH2 = analogRead(CH2_ESP32_PIN); 
  float voltsCH2 = (rawCH2 / 4095.0) * 3.3;

  if (capTestingActive) {
    // 63.2% of 3.3V = 2.083V
    if (voltsCH2 >= 2.083) {
      capElapsedTime = micros() - capStartTime;
      float capacitanceFarads = ((float)capElapsedTime / 1000000.0) / resistorValue;
      capacitanceMicroFarads = capacitanceFarads * 1000000.0;
      
      digitalWrite(CAP_CHARGE_PIN, LOW);
      capTestingActive = false;
      lastCapTestTime = millis();
    }
    else if (micros() - capStartTime > 500000) {
      digitalWrite(CAP_CHARGE_PIN, LOW);
      capacitanceMicroFarads = 0.0;
      capTestingActive = false;
      lastCapTestTime = millis();
    }
  }

  if (!capTestingActive) {
    scope_waveform = voltsCH2 * CH2_SCOPE_RATIO;
    if (scope_waveform < 0.20) scope_waveform = 0.00;
  } else {
    scope_waveform = 0.00; 
  }

  // ---------------------------------------------------------------
  // TELEMETRY BROADCAST PIPELINES
  // ---------------------------------------------------------------
  ads_sample_timer++;
  if (ads_sample_timer >= 20) {
    int16_t rawADS = ads.readADC_SingleEnded(ADS_PIN);
    dmm_high_voltage = ads.computeVolts(rawADS) * CH1_WALL_RATIO;
    if (dmm_high_voltage < 0.40) dmm_high_voltage = 0.00;
    
    ads_sample_timer = 0;
    
    myData.waveValue = (dacOutputRaw / 255.0) * 3.3;
    myData.scopeVoltage = scope_waveform; 
    myData.dmmVoltage = dmm_high_voltage;
    myData.capReading = capacitanceMicroFarads; 
    
    esp_now_send(esp8266_Mac, (uint8_t *) &myData, sizeof(myData));
  }
  delay(1);
}
