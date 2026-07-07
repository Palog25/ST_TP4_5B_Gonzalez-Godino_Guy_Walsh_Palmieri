// Grupo 8: Guy, Gonzalez Godino, Palmieri


#include <ArduinoJson.h>
#include <Preferences.h>
#include <U8g2lib.h>
#include <U8x8lib.h>


#include <DHT.h>
#include <DHT_U.h>
#include <Adafruit_Sensor.h>


#define PIN_LED 25
#define PIN_SWITCH1 35
#define PIN_SWITCH2 34


#define DHTPIN 23
#define DHTTYPE DHT11


Preferences preferences;


const char* ssid = "MECA-IoT-V2";
const char* password = "IoT$2026";
//WiFiClientSecure client;


unsigned long tiempoInicioBoton2 = 0;
unsigned long TiempoUltimoCambio = 0;
const long IntervaloPantalla = 5000;
const long IntervaloTemperatura = 1000;


void medirTemperatura();
void imprimirTemperaturas(float umb, float temp);
void maquinaEstadosTemperatura();
void controlLed();


typedef enum {
  p1,
  p2,
  intermedioP1P2,
  tiempoSuperadoP1P2,
  aumentarUmbral,
  disminuirUmbral,
  tiempoSuperadoP2P1
} EstadoMaquina_t;


//config
DHT dht(DHTPIN, DHTTYPE);
U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, /* reset=*/U8X8_PIN_NONE);
EstadoMaquina_t estadoMaquina = p1;


int estadoBoton1;
int estadoBoton2;


volatile float umbral = 28;
volatile float temperatura;
float hic;


void setup() {
  Serial.begin(9600);


  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_SWITCH1, INPUT);
  pinMode(PIN_SWITCH2, INPUT);
  dht.begin();
  u8g2.begin();


  //memoria
  preferences.begin("configUmb", false);
  umbral = preferences.getFloat("umbral", 28);  
  preferences.end();                            
}




void loop() {
  unsigned long TiempoAhora = millis();


  estadoBoton1 = digitalRead(PIN_SWITCH1);
  estadoBoton2 = digitalRead(PIN_SWITCH2);


  medirTemperatura();
  controlLed();


  maquinaEstadosTemperatura();
  Serial.println(estadoMaquina);
}


void maquinaEstadosTemperatura() { 
  switch (estadoMaquina) {
    case p1:
      {
        unsigned long TiempoAhora = millis();
        if (TiempoAhora - TiempoUltimoCambio >= IntervaloTemperatura) {
          TiempoUltimoCambio = TiempoAhora;
          imprimirTemperaturas(umbral, temperatura);
        }
        if (estadoBoton1 == LOW && estadoBoton2 == HIGH) {
          estadoMaquina = intermedioP1P2;
        }
      }
      break;


    case intermedioP1P2:
      {
        unsigned long TiempoAhora = millis();
        if (TiempoAhora - TiempoUltimoCambio >= IntervaloPantalla) {
          TiempoUltimoCambio = TiempoAhora;
          estadoMaquina = tiempoSuperadoP1P2;
        }
        if ((TiempoAhora - TiempoUltimoCambio < IntervaloPantalla) && (estadoBoton1 == HIGH)) {
          TiempoUltimoCambio = TiempoAhora;
          estadoMaquina = p1;
        }
      }
      break;


    case tiempoSuperadoP1P2:
      {
        if (estadoBoton1 == HIGH) {
          estadoMaquina = p2;
        }
      }
      break;


    case p2:
      {
        imprimirTemperaturas(umbral, temperatura);
        if (estadoBoton1 == LOW && estadoBoton2 == HIGH) {
          estadoMaquina = aumentarUmbral;
        }
        if (estadoBoton2 == LOW && estadoBoton1 == HIGH) {
          tiempoInicioBoton2 = millis();
          estadoMaquina = disminuirUmbral;
        }
      }
      break;


    case aumentarUmbral:
      {


        if (estadoBoton1 == HIGH && estadoBoton2 == HIGH) {
          umbral++;
          estadoMaquina = p2;
        }
      }
      break;


    case disminuirUmbral:
      {
        unsigned long TiempoAhora = millis();
        if (estadoBoton2 == HIGH) {
          if (TiempoAhora - tiempoInicioBoton2 < IntervaloPantalla) {
            umbral--;
            estadoMaquina = p2;
          }
        }
        if (TiempoAhora - tiempoInicioBoton2 >= IntervaloPantalla) {
          estadoMaquina = tiempoSuperadoP2P1;
        }
      }
      break;


    case tiempoSuperadoP2P1:
      {
        if (estadoBoton2 == HIGH) {
          preferences.begin("configUmb", false);
          preferences.putFloat("umbral", umbral); 
          preferences.end();                       
          estadoMaquina = p1;
        }
      }
      break;
  }
}


void medirTemperatura() { //mide la temperatura en una función para que no se trabe el
  float t = dht.readTemperature();
  float h = dht.readHumidity();
  if (isnan(t) || isnan(h)) {
    return;
  } else {
    hic = dht.computeHeatIndex(t, h, false);
  }
}




void imprimirTemperaturas(float umb, float temp) {
  char stringTempUmbP1[10];
  char stringTempUmbP2[10];
  char stringTemp[10];
  if (estadoMaquina == p2) {
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_ncenB14_tr);
    u8g2.drawStr(0, 20, "TU: ");
    sprintf(stringTempUmbP2, "%.2f", umb);  // convierte el valor float a string
    u8g2.drawStr(30, 20, stringTempUmbP2);
    u8g2.drawStr(70, 20, "C");
    u8g2.sendBuffer();
  }


  if (estadoMaquina == p1) {
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_ncenB14_tr);
    u8g2.drawStr(0, 20, "TA: ");
    sprintf(stringTemp, "%.2f", temp);  // convierte el valor float a string
    u8g2.drawStr(30, 20, stringTemp);
    u8g2.drawStr(70, 20, "C");


    u8g2.drawStr(0, 40, "TU: ");
    sprintf(stringTempUmbP1, "%.2f", umb);  // convierte el valor float a string
    u8g2.drawStr(30, 40, stringTempUmbP1);
    u8g2.drawStr(70, 40, "C");


    u8g2.sendBuffer();
  }
}


void controlLed() {
  temperatura = hic;


  if (temperatura > umbral) {
    digitalWrite(PIN_LED, HIGH);
  } else {
    digitalWrite(PIN_LED, LOW);
  }
}


