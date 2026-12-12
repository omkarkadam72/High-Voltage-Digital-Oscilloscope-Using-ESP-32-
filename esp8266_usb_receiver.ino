#include <ESP8266WiFi.h>
#include <espnow.h>

struct __attribute__((packed)) TelemetryPacket {
  float waveValue;      
  float scopeVoltage;   
  float dmmVoltage;     
  float capReading;     
};

TelemetryPacket incomingData;

struct __attribute__((packed)) GeneratorPacket {
  int waveType;
  float frequency;
};

GeneratorPacket waveCmd;

uint8_t esp32_Mac[] = {0xB0, 0xCB, 0xD8, 0xE2, 0xE2, 0x88};

void onDataRecv(uint8_t * mac, uint8_t *incomingDataBuffer, uint8_t len) {
  if (len == sizeof(TelemetryPacket)) {
    memcpy(&incomingData, incomingDataBuffer, sizeof(TelemetryPacket));
    
    Serial.print("{");
    Serial.print("\"dac_v\":");    Serial.print(incomingData.waveValue, 2);      Serial.print(",");
    Serial.print("\"scope_v\":");  Serial.print(incomingData.scopeVoltage, 2);    Serial.print(",");
    Serial.print("\"dmm_v\":");    Serial.print(incomingData.dmmVoltage, 2);      Serial.print(",");
    Serial.print("\"cap_uf\":");   Serial.print(incomingData.capReading, 2);
    Serial.println("}");
  }
}

void setup() {
  Serial.begin(250000);
  delay(500);

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  
  if (esp_now_init() != 0) {
    Serial.println("{\"error\":\"ESP-NOW Init Failed\"}");
    return;
  }
  
  esp_now_set_self_role(ESP_NOW_ROLE_COMBO); 
  esp_now_register_recv_cb(onDataRecv);
  esp_now_add_peer(esp32_Mac, ESP_NOW_ROLE_COMBO, 1, NULL, 0);
}

void loop() {
  if (Serial.available() > 0) {
    String input = Serial.readStringUntil('\n');
    input.trim();
    
    if (input.startsWith("W") && input.indexOf("F") > 0) {
      int fIndex = input.indexOf("F");
      waveCmd.waveType = input.substring(1, fIndex).toInt();
      waveCmd.frequency = input.substring(fIndex + 1).toFloat();
      
      esp_now_send(esp32_Mac, (uint8_t *) &waveCmd, sizeof(waveCmd));
    }
  }
  delay(1);
}
