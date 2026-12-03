#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <WiFi.h>
#include <WebServer.h>
#include "DHT.h"
#include "index.h"
#include "secrets.h"   // NEW: ssid, password, SERVER_URL, API_KEY

#define DHT_PIN 12
#define GAS_PIN 4


WebServer server(80); // Initialize port 80 for the server.

bool useFakeData = false; // Activates a DEMO mode
bool sensorOK = false; // Flag that indicates if the sensor is failing

DHT dht(DHT_PIN, DHT22);


// These values are to initialize temp, hum, gas
// additionaly we declare a timer for usage in void loop with the buffer size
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
unsigned long lastPostTime = 0;   // NEW: timer for sending to the server
int counter = 0;
bool ledState = false;


// (ssid and password were removed from here: they are now in secrets.h)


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

void sendReading(){
  if(WiFi.status() != WL_CONNECTED) return;

  char body[200];
  snprintf(body, sizeof(body),
    "{\"temperature_c\":%.1f,\"humidity_pct\":%d,\"gas_level\":%d,\"sensor_ok\":%s,\"alarm_active\":%s}",
    temperature, humidity, gas,
    sensorOK ? "true" : "false",
    alarmActive ? "true" : "false");

  WiFiClientSecure client;
  client.setInsecure();      // encrypts, but does not verify the server's certificate

  HTTPClient http;
  http.begin(client, SERVER_URL);
  http.addHeader("Content-Type", "application/json");
  http.addHeader("x-api-key", API_KEY);
  http.setTimeout(5000);     // the secure handshake takes longer

  int code = http.POST(body);
  Serial.printf("POST -> %d\n", code);
  http.end();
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

  pinMode(GAS_PIN, INPUT);
  analogSetPinAttenuation(GAS_PIN, ADC_11db);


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
      int mv = analogReadMilliVolts(GAS_PIN);
      if(isnan(temp) || isnan(hum)){
        Serial.println("Sensor read failed");
        sensorOK = false;
      } else{
        temperature = temp;
        humidity = hum;
        sensorOK = true;
      }
      gas = constrain(map(mv, 450, 1750, 0 , 100), 0 , 100);
      Serial.printf("gas pin: %d mV -> index %d\n", mv, gas);
      
    }

    if(temperature >= limitTemp){
      tempHighState = true;
    } else if (temperature <= (limitTemp - gap)){
      tempHighState = false;
    }
    alarmActive = tempHighState || (gas >= gasLimit);
  }


  // NEW: send to the server every 10 s
  if(now - lastPostTime >= 10000){
    lastPostTime = now;
    sendReading();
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