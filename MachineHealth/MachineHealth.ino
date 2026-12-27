// Machine Health Monitor | Sivasahoo | ESP32 DevKit
#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <DHT.h>
#include <math.h>
#define CLOUD_ENABLED 0
#if CLOUD_ENABLED
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <time.h>
// Fill locally only. Leave the switch off until a trusted PEM root CA is supplied.
const char SSID[]="", PASSWORD[]="", WRITE_KEY[]="";
const char ROOT_CA[] = R"PEM()PEM";
QueueHandle_t uploads=nullptr;
struct Reading { float vib,temp,rh,rpm; unsigned int status,missing; };
void cloudWorker(void*) {
  WiFi.mode(WIFI_STA);
  WiFi.begin(SSID,PASSWORD);
  configTime(0,0,"pool.ntp.org","time.google.com");
  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(20000));
    if (WiFi.status()!=WL_CONNECTED) { WiFi.reconnect(); continue; }
    Reading r;
    if (time(nullptr)<1700000000 || xQueueReceive(uploads,&r,0)!=pdTRUE) continue;
    WiFiClientSecure client;
    client.setCACert(ROOT_CA);
    HTTPClient http;
    if (!http.begin(client,"https://api.thingspeak.com/update")) continue;
    http.setTimeout(5000);
    http.addHeader("Content-Type","application/x-www-form-urlencoded");
    http.addHeader("THINGSPEAKAPIKEY",WRITE_KEY);
    char body[180];
    snprintf(body,sizeof body,"field4=%.1f&field5=%u&field6=%u",r.rpm,r.status,r.missing);
    if (!(r.missing & 1)) {
      size_t n=strlen(body);
      snprintf(body+n,sizeof body-n,"&field1=%.5f",r.vib);
    }
    if (!(r.missing & 2)) {
      size_t n=strlen(body);
      snprintf(body+n,sizeof body-n,"&field2=%.1f&field3=%.1f",r.temp,r.rh);
    }
    int status=http.POST(String(body));
    Serial.println(status==200 && http.getString().toInt()>0 ? "Cloud OK" : "Cloud update failed");
    http.end();
  }
}
#endif

constexpr uint8_t CLK_PIN=32, ACK_PIN=25, LED_PIN=27, BUZZ_PIN=14;
constexpr unsigned PULSES_PER_REV=20;
constexpr float WARN_G=0.0575f, CRIT_G=0.065f;
constexpr float WARN_C=35, CRIT_C=45;
static_assert(PULSES_PER_REV>0,"Encoder calibration must be positive");
Adafruit_ILI9341 tft(5,2,4);
Adafruit_MPU6050 imu;
DHT dht(15,DHT22);
volatile uint32_t pulses=0;
uint32_t lastPulses=0, windowStart=0, lastDht=0, lastAccel=0;
bool online=false, muted=false;
float tempC=NAN, humidity=NAN, vibration=NAN, rpm=0;
unsigned statusCode=0, missing=0;
const char* labels[]={"NORMAL","WARNING","CRITICAL","SENSOR FAULT"};

void IRAM_ATTR countPulse() { ++pulses; }

// Sum of per-axis variances removes constant gravity from a stationary mount.
struct MotionWindow {
  uint32_t count=0;
  float mean[3]={}, energy=0;
  void add(float x,float y,float z) {
    const float xyz[]={x,y,z};
    ++count;
    for (int k=0;k<3;++k) {
      float delta=xyz[k]-mean[k];
      mean[k]+=delta/count;
      energy+=delta*(xyz[k]-mean[k]);
    }
  }
  float rms() const {
    return count>=75 ? sqrtf(energy/count)/9.80665f : NAN;
  }
} motion;

bool beginSensor() {
  if (!imu.begin(0x68,&Wire)) return false;
  imu.setAccelerometerRange(MPU6050_RANGE_4_G);
  imu.setFilterBandwidth(MPU6050_BAND_21_HZ);
  return true;
}

void sampleMotion() {
  if (!online) return;
  Wire.beginTransmission(0x68);
  if (Wire.endTransmission()!=0) { online=false; return; }
  sensors_event_t a={},g={},t={};
  if (!imu.getEvent(&a,&g,&t)) { online=false; return; }
  motion.add(a.acceleration.x,a.acceleration.y,a.acceleration.z);
}

void assess() {
  missing=(!isfinite(vibration)?1:0) | ((!isfinite(tempC)||!isfinite(humidity))?2:0);
  unsigned previous=statusCode;
  if (vibration>=CRIT_G || tempC>=CRIT_C) statusCode=2;
  else if (missing) statusCode=3;
  else if (vibration>=WARN_G || tempC>=WARN_C) statusCode=1;
  else statusCode=0;
  if (previous!=statusCode) muted=false;
}

void serviceAlarm(uint32_t now) {
  static bool raw=false, stable=false;
  static uint32_t changed=0;
  bool down=digitalRead(ACK_PIN)==LOW;
  if (down!=raw) {raw=down; changed=now;}
  if (stable!=raw && now-changed>=40) {
    stable=raw;
    if (stable && statusCode>=2) muted=true;
  }
  bool blink=(now/350)%2;
  digitalWrite(LED_PIN,(statusCode==2 || (statusCode!=0 && blink))?HIGH:LOW);
  digitalWrite(BUZZ_PIN,statusCode>=2 && !muted && now%2000<150 ? HIGH:LOW);
}

void row(int y,const char* key,float value,const char* unit,int decimals) {
  char line[40];
  if (isfinite(value)) snprintf(line,sizeof line,"%-9s %8.*f %s",key,decimals,value,unit);
  else snprintf(line,sizeof line,"%-9s  UNAVAILABLE",key);
  tft.fillRect(8,y,304,18,ILI9341_BLACK);
  tft.setCursor(10,y); tft.print(line);
}

void render() {
  const uint16_t colors[]={ILI9341_GREEN,ILI9341_ORANGE,ILI9341_RED,ILI9341_YELLOW};
  tft.fillRect(0,0,320,40,colors[statusCode]);
  tft.setTextColor(ILI9341_BLACK); tft.setCursor(10,12); tft.print(labels[statusCode]);
  tft.setTextColor(ILI9341_WHITE);
  row(55,"RMS",vibration,"g",4);
  row(88,"Ambient",tempC,"C",1);
  row(121,"Humidity",humidity,"%",1);
  row(154,"Speed",rpm,"RPM",0);
  tft.fillRect(0,192,320,48,ILI9341_BLACK);
  tft.setCursor(10,194);
  tft.print(muted?"Alarm muted":statusCode>=2?"Press SW to mute":"Machine monitor");
  tft.setCursor(10,218);
  if (missing&1) tft.print("MPU fault ");
  if (missing&2) tft.print("DHT fault");
  Serial.printf("%s RMS=%.4fg T=%.1fC RH=%.1f%% RPM=%.1f missing=%u\n",
                labels[statusCode],vibration,tempC,humidity,rpm,missing);
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN,OUTPUT); pinMode(BUZZ_PIN,OUTPUT);
  digitalWrite(LED_PIN,LOW); digitalWrite(BUZZ_PIN,LOW);
  pinMode(ACK_PIN,INPUT_PULLUP); pinMode(CLK_PIN,INPUT_PULLUP);
  Wire.begin(21,22);
  online=beginSensor();
  dht.begin();
  tft.begin(); tft.setRotation(1); tft.fillScreen(ILI9341_BLACK);
  tft.setTextSize(2); tft.setTextColor(ILI9341_WHITE);
  tft.setCursor(12,105); tft.print("Collecting samples...");
#if CLOUD_ENABLED
  if (SSID[0] && WRITE_KEY[0] && ROOT_CA[0]) {
    uploads=xQueueCreate(1,sizeof(Reading));
    if (uploads && xTaskCreate(cloudWorker,"upload",12288,nullptr,1,nullptr)!=pdPASS)
      Serial.println("Cloud task unavailable");
  } else Serial.println("Cloud disabled: missing configuration");
#endif
  delay(2200);
  tempC=dht.readTemperature(); humidity=dht.readHumidity();
  attachInterrupt(digitalPinToInterrupt(CLK_PIN),countPulse,FALLING);
  windowStart=lastAccel=lastDht=millis();
}

void loop() {
  uint32_t now=millis();
  serviceAlarm(now);
  if (now-lastAccel>=10) { lastAccel=now; sampleMotion(); }
  if (now-lastDht>=2500) {
    lastDht=now;
    tempC=dht.readTemperature(); humidity=dht.readHumidity();
  }
  uint32_t elapsed=now-windowStart;
  if (elapsed>=1000) {
    uint32_t total=pulses;
    rpm=(total-lastPulses)*60000.0f/(PULSES_PER_REV*(float)elapsed);
    lastPulses=total; windowStart=now;
    vibration=online?motion.rms():NAN;
    motion=MotionWindow{};
    assess(); render();
#if CLOUD_ENABLED
    if (uploads) {
      Reading sample={vibration,tempC,humidity,rpm,statusCode,missing};
      xQueueOverwrite(uploads,&sample);
    }
#endif
    if (!online) online=beginSensor();
  }
  delay(1);
}
