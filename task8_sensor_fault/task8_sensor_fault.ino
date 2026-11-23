
#include <WiFi.h>
#include <WebServer.h>
#include "DHT.h"
#include "index.h"

#define DHT_PIN 12
#define GAS_PIN 4

WebServer server(80);

bool useFakeData = true;
bool sensorOK = false;

DHT dht(DHT_PIN, DHT22);
unsigned long lastDhtTime = 0;

float temperature = 0.0;
int humidity = 0;
int gas = 0;
unsigned long lastValueTime = 0;
char buffer[128];

bool tempHighState = false;
float limitTemp = 27.0;
int gasLimit = 80;
float gap = 1.0;

bool alarmActive = false;

unsigned long lastTime = 0;
unsigned long lastPrintTime = 0;
int counter = 0;
bool ledState = false;

const char *ssid = "INFINITUMA2B6";
const char *password = "g";


void handleRoot() {
  server.send(200, "text/html", PAGE);
}
// in setup(): server.on("/", handleRoot);

void handleHello(){
  server.send(200, "text/plain", "Hello from my ESP32");
}

void handleData(){
  snprintf(buffer, sizeof(buffer), "{\"temperature\":%.1f,\"humidity\":%d,\"gas\":%d, \"alarm\":%s, \"sensorOK\":%s}", temperature, humidity, gas, alarmActive ? "true" : "false", sensorOK ? "true" : "false" );
  server.send(200, "application/json", buffer);
}

void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED){
    delay(500);
    Serial.print(".");
  }
  Serial.println(WiFi.localIP());

  server.on("/hello", handleHello);
  server.on("/data", handleData);
  server.on("/", handleRoot);
  server.begin();

  dht.begin();


}

void loop() {
  // put your main code here, to run repeatedly:
  server.handleClient();
  
  unsigned long now = millis();
  
  if(now - lastValueTime >= 2000){
    lastValueTime = now;
    
    if(useFakeData){
      temperature = random(240, 281)/10.0;
      humidity = random(50, 71);
      gas = random(0, 101);
      sensorOK = true;
      
    } else{
      float temp = dht.readTemperature();
      float hum = dht.readHumidity();
      if(isnan(temp) || isnan(hum)){
        Serial.println("Sensor read failed");
        sensorOK = false;
      } else{
        temperature = temp;
        humidity = hum;
        sensorOK = true;
      }
      gas = map(analogRead(GAS_PIN), 0, 4095, 0, 100);
      
    }

    if(temperature >= limitTemp){
      tempHighState = true;
    } else if (temperature <= (limitTemp - gap)){
      tempHighState = false;
    }
    alarmActive = tempHighState || (gas >= gasLimit);
  }

  if(now - lastTime >= 500){
    lastTime = now;
    if(!sensorOK){
      neopixelWrite(RGB_BUILTIN, 20, 20 ,0);
    } else if(alarmActive){
  
      if(ledState == false){
        neopixelWrite(RGB_BUILTIN, 50, 0, 0);
      } else{
        neopixelWrite(RGB_BUILTIN, 0, 0 ,0);
      }
      ledState = !ledState;
    } else{
      neopixelWrite(RGB_BUILTIN, 0, 20 ,0);
    }
  }

  
  
  if(now - lastPrintTime >= 1000){
    lastPrintTime = now;
    counter ++;
    Serial.printf("Seconds: %d\n", counter);
    
  }
}
