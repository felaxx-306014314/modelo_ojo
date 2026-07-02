#include "esp_camera.h"
#include <TFT_eSPI.h>  // Hardware-specific library
#include <SPI.h>
#include <WiFi.h>
#include "picture/img_gatito.h"
#include "picture/img_retina.h"
#include "picture/img_Omiope.h"
#include "picture/img_qr_wifi.h"

/*#########################################################################
 ###### TODO EL CÓDIGO RELACIONADO CON LA CÁMARA ######
 #########################################################################*/

#define CAMERA_MODEL_ESP32S3_EYE

#define PWDN_GPIO_NUM -1
#define RESET_GPIO_NUM -1
#define XCLK_GPIO_NUM 15
#define SIOD_GPIO_NUM 4
#define SIOC_GPIO_NUM 5

#define Y2_GPIO_NUM 11
#define Y3_GPIO_NUM 9
#define Y4_GPIO_NUM 8
#define Y5_GPIO_NUM 10
#define Y6_GPIO_NUM 12
#define Y7_GPIO_NUM 18
#define Y8_GPIO_NUM 17
#define Y9_GPIO_NUM 16

#define VSYNC_GPIO_NUM 6
#define HREF_GPIO_NUM 7
#define PCLK_GPIO_NUM 13

TaskHandle_t Task1;

TFT_eSPI tft = TFT_eSPI();
TFT_eSprite spr = TFT_eSprite(&tft);

camera_config_t config;

uint16_t* scr;

long initalTime = 0;
long frameTime = 1;
volatile bool screenRefreshFlag = true;

camera_config_t wifiConfig;
IPAddress IP;

const char* ssid = "ESP32-S3";
const char* password = "12345678";

//*************************************CÓDIGO RELACIONADO CON EL ENCODER*******************************************************//
/*  
 Test the tft.print() viz. embedded tft.write() function

 This sketch used font 2, 4, 7
 
 Make sure all the display driver and pin connections are correct by
 editing the User_Setup.h file in the TFT_eSPI library folder.

 Note that yield() or delay(0) must be called in long duration for/while
 loops to stop the ESP8266 watchdog triggering.

 #########################################################################
 ###### DON'T FORGET TO UPDATE THE User_Setup.h FILE IN THE LIBRARY ######
 #########################################################################
 */

//#include <TFT_eSPI.h> // Graphics and font library for ST7735 driver chip
//#include <SPI.h>
#define SW 45
#include <Encoder.h>

Encoder myEnc(39, 38);
long oldPosition = -999;

//TFT_eSPI tft = TFT_eSPI();  // Invoke library, pins defined in User_Setup.h
bool encHab = true;
int opcion = 0;

//#########################################CONFIGURACIÓN DE LA CAMARA WIFI##################################

void Configuracion_camaraWifi() {

  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 13000000;
  config.frame_size = FRAMESIZE_HVGA;
  config.pixel_format = PIXFORMAT_JPEG;  // for streaming
  config.grab_mode = CAMERA_GRAB_LATEST;
  config.fb_location = CAMERA_FB_IN_PSRAM;
  config.jpeg_quality = 12;
  config.fb_count = 2;

  if (psramFound()) {
    config.jpeg_quality = 10;
    config.fb_count = 3;
    config.grab_mode = CAMERA_GRAB_LATEST;
  } else {
    config.frame_size = FRAMESIZE_QVGA;
    config.fb_location = CAMERA_FB_IN_DRAM;
  }
}

//#########################################INICIALIZACIÓN DE LA CAMARA WIFI##################################

void Inicializacion_camaraWifi() {
  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Camera init failed with error 0x%x", err);
    return;
  }
}

//#########################################AJUSTES DE LA CAMARA WIFI##################################

void Ajustes_camaraWifi() {
  sensor_t* s = esp_camera_sensor_get();
  // initial sensors are flipped vertically and colors are a bit saturated
   s->set_brightness(s, 0);
  s->set_contrast(s, 0);
  s->set_saturation(s, 1);

  s->set_whitebal(s, 1);
  s->set_awb_gain(s, 1);
  s->set_wb_mode(s, 0);

  s->set_exposure_ctrl(s, 1);
  s->set_aec2(s, 0);
  s->set_ae_level(s, 2);
  s->set_aec_value(s, 204);

  s->set_gain_ctrl(s, 1);
  s->set_agc_gain(s, 0);
  s->set_gainceiling(s, (gainceiling_t)0);

  s->set_bpc(s, 0);
  s->set_wpc(s, 1);
  s->set_raw_gma(s, 1);
  s->set_lenc(s, 1);

  s->set_hmirror(s, 0);
  s->set_vflip(s, 0);
  s->set_dcw(s, 1);
  s->set_colorbar(s, 0);

  WiFi.softAP(ssid, password);

  IP = WiFi.softAPIP();
  Serial.print("AP IP address: ");
  Serial.println(IP);

  void startCameraServer();

  Serial.begin(115200);
  Serial.print("Camera Ready! Use 'http://");
  Serial.print(IP);
  Serial.println("' to connect");

  startCameraServer();
}
//#########################################CONSTRUYE LA FUNCIÓN DE LA CAMARA CON WIFI##################################

void CamaraWifi() {
  Configuracion_camaraWifi();
  Inicializacion_camaraWifi();
  Ajustes_camaraWifi();

  static byte paso = 1;
  static unsigned long t = 0;
  static bool qrMostrado = false;

  while (1) {
    if (paso == 1) {

      if (t == 0) {
        tft.fillScreen(TFT_BLACK);
        tft.setCursor(40, 45, 4);
        tft.setTextSize(2);
        tft.setTextColor(TFT_WHITE);
        tft.println("Paso 1");
        tft.setCursor(30, 105, 2);
        tft.setTextSize(1);
        tft.setTextColor(TFT_WHITE);
        tft.println("Conectate a...");
        tft.setCursor(30, 135, 4);
        tft.setTextSize(1);
        tft.setTextColor(TFT_RED);
        tft.print("Wifi: ESP32-S3");
        tft.setCursor(30, 165, 4);
        tft.setTextSize(1);
        tft.setTextColor(TFT_RED);
        tft.print("PW: 12345678");
        t = millis();
      }

      if (millis() - t > 10000) {
        paso = 2;
        t = 0;
      }
    }

    if (paso == 2) {

      if (t == 0) {
        tft.fillScreen(TFT_BLACK);
        tft.setCursor(40, 45, 4);
        tft.setTextSize(2);
        tft.setTextColor(TFT_WHITE);
        tft.println("Paso 2");
        tft.setCursor(30, 105, 2);
        tft.setTextSize(1);
        tft.setTextColor(TFT_WHITE);
        tft.println("Ingresa a...");
        tft.setCursor(30, 135, 4);
        tft.setTextSize(1);
        tft.setTextColor(TFT_RED);
        tft.println("http://192.168.");
        tft.setCursor(30, 165, 4);
        tft.setTextSize(1);
        tft.print("4.1:81/stream");
        tft.setCursor(55, 205, 2);
        tft.setTextSize(1);
        tft.setTextColor(TFT_WHITE);
        tft.println("O escanea el QR...");
        t = millis();
      }

      if (millis() - t > 10000) {
        paso = 3;
        t = 0;
      }
    }

    if (paso == 3 && !qrMostrado) {
      tft.fillScreen(TFT_BLACK);
      tft.pushImage(0, 0, 240, 240, img_qr_wifi);
      qrMostrado = true;
    }

    if (digitalRead(SW))
      encHab = true;

    if (!digitalRead(SW) && encHab) {
      WiFi.softAPdisconnect(true);
      esp_camera_deinit();
      paso = 1;
      t = 0;
      qrMostrado = false;
      break;
    }
  }
}

//#########################################CONFIGURACIÓN DE LA CAMARA##################################
void Configura_camara() {
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;

  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;

  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;

  config.pin_sscb_sda = SIOD_GPIO_NUM;
  config.pin_sscb_scl = SIOC_GPIO_NUM;

  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;

  config.xclk_freq_hz = 20000000;
  config.frame_size = FRAMESIZE_240X240;
  config.pixel_format = PIXFORMAT_RGB565;
  config.grab_mode = CAMERA_GRAB_LATEST;
  config.fb_location = CAMERA_FB_IN_PSRAM;
  config.jpeg_quality = 12;
  config.fb_count = 2;
}
//#########################################INICIALIZACIÓN DE LA CAMARA##################################
void Inicializa_camara() {
  esp_err_t err = esp_camera_init(&config);
  sensor_t* s = esp_camera_sensor_get();

  s->set_brightness(s, 0);
  s->set_contrast(s, 0);
  s->set_saturation(s, 0);
  s->set_special_effect(s, 0);

  s->set_whitebal(s, 1);
  s->set_awb_gain(s, 1);
  s->set_wb_mode(s, 0);

  s->set_exposure_ctrl(s, 1);
  s->set_aec2(s, 1);
  s->set_ae_level(s, 1);
  s->set_aec_value(s, 300);

  s->set_gain_ctrl(s, 1);
  s->set_agc_gain(s, 0);
  s->set_gainceiling(s, (gainceiling_t)0);

  s->set_bpc(s, 1);
  s->set_wpc(s, 1);
  s->set_raw_gma(s, 1);
  s->set_lenc(s, 1);

  s->set_hmirror(s, 1);
  s->set_vflip(s, 0);
  s->set_dcw(s, 1);
  s->set_colorbar(s, 0);
}
//#########################################CAPTURA DE FAMES DE LA CAMARA##################################
void Captura_frames() {
  for (;;) {

    camera_fb_t* fb = NULL;
    fb = esp_camera_fb_get();
    for (size_t i = 0; i < 57600; i++) {

      byte first_byte = fb->buf[i * 2];
      byte second_byte = fb->buf[i * 2 + 1];
      scr[i] = (second_byte << 8) + first_byte;
    }

    screenRefreshFlag = true;
    esp_camera_fb_return(fb);
  }
}
//#########################################INICIALIZA LA TAREA DE LA CAMARA##################################
void Task1code(void* pvParameters) {
  Configura_camara();
  Inicializa_camara();
  Captura_frames();
}

//******************************************FUNCIÓN DEL TEXTO DEL MENÚ***********************************************//
void Menu() {

  tft.fillScreen(TFT_BLACK);

  // Título
  tft.setTextFont(4);
  tft.setTextColor(TFT_CYAN);
  tft.drawCentreString("MENU", 120, 20, 4);

  //Opciones
  tft.setTextFont(2);
  tft.setTextColor(TFT_WHITE);

  tft.drawString("Imagen Retina", 70, 70);
  tft.drawString("Imagen Gatito", 70, 100);
  tft.drawString("Imagen Ojo Miope", 70, 130);
  tft.drawString("Camara", 70, 160);
  tft.drawString("Camara Wifi", 70, 190);
}

//***************************************FUNCIÓN DE LA IMÁGEN DEL GATITO*****************************************//
void Gatito() {

  tft.init();
  tft.fillScreen(TFT_BLACK);                  //clear screen
  tft.setSwapBytes(true);                     //required for displaying images
  tft.pushImage(0, 0, 240, 240, img_gatito);  //x,y,width,height,imageFile
  while (digitalRead(SW) && !encHab) {};
}

//***************************************FUNCIÓN DE LA IMÁGEN OJO MIOPE*****************************************//
void Ojo_miope() {

  tft.init();
  tft.fillScreen(TFT_BLACK);                  //clear screen
  tft.setSwapBytes(true);                     //required for displaying images
  tft.pushImage(0, 0, 240, 240, img_Omiope);  //x,y,width,height,imageFile
  while (digitalRead(SW) && !encHab) {};
}


//***************************************FUNCIÓN DE LA IMÁGEN DE LA RETINA*****************************************//
void Img_Retina() {

  tft.init();
  tft.fillScreen(TFT_BLACK);
  tft.setSwapBytes(true);
  tft.pushImage(0, 0, 240, 240, img_retina);
  while (digitalRead(SW) && !encHab) {};
}

//***************************************MOSTRAR IMAGEN DE LA CAMARA EN LA PANTALLA*****************************************//
void CamaraEnPantalla() {
  xTaskCreatePinnedToCore(
    Task1code,
    "Task1",
    100000,
    NULL,
    1,
    &Task1,
    0);

  delay(1000);

  while (1) {

    if (digitalRead(SW))
      encHab = true;

    if (screenRefreshFlag) {
      initalTime = millis();

      spr.drawString(String(frameTime), 100, 220, 2);
      spr.drawString("ms", 125, 220, 2);
      spr.pushSprite(0, 0);

      screenRefreshFlag = false;
      frameTime = millis() - initalTime;
    }
    if (!digitalRead(SW) && encHab) {
      vTaskDelete(Task1);
      esp_camera_deinit();
      break;
    }
  }
}

//***************************************MOSTRAR MENÚ UNA VEZ EN EL SETUP*****************************************//
void setup(void) {
  tft.init();
  tft.setRotation(1);
  tft.fillScreen(TFT_BLACK);
  scr = (uint16_t*)spr.createSprite(240, 240);

  // xTaskCreatePinnedToCore(
  //   Task1code,   // Task function.
  //   "Task1",     // name of task.
  //   100000,      // Stack size of task
  //   NULL,        // parameter of the task
  //   1,           // priority of the task
  //   &Task1,      // Task handle to keep track of created task
  //   0);          // pin task to core 0
  // delay(1000);
  pinMode(SW, INPUT_PULLUP);
  Menu();
}

//******************************************LOOP DE MI PROGRAMA**************************************//

void loop() {

  tft.setCursor(40, 165, 4);
  tft.setTextColor(TFT_RED);
  tft.setTextFont(4);
  long newPosition = abs(myEnc.read());

  if (newPosition != oldPosition) {
    oldPosition = newPosition;
    tft.fillRect(40, 70, 20, 240, TFT_BLACK);  // x, y, ancho, alto
    tft.setCursor(40, (70 + ((newPosition / 4) % 5) * 30), 4);
    //tft.println("*");
    tft.fillTriangle(40,(70 + ((newPosition/4)%5)*30), 40, (70 + ((newPosition/4)%5)*30)+10, 50, (70 +((newPosition/4)%5)*30) + 5, TFT_CYAN);
  }

  if ((newPosition / 4) % 5 == 0) {
    tft.setTextColor(TFT_WHITE, TFT_BLUE);
  } else {
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
  }
  tft.drawString("Imagen Retina", 70, 70, 2);

  if ((newPosition / 4) % 5 == 1) {
    tft.setTextColor(TFT_WHITE, TFT_BLUE);
  } else {
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
  }
  tft.drawString("Imagen Gatito", 70, 100, 2);

  if ((newPosition / 4) % 5 == 2) {
    tft.setTextColor(TFT_WHITE, TFT_BLUE);
  } else {
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
  }
  tft.drawString("Imagen Ojo Miope", 70, 130, 2);

  if ((newPosition / 4) % 5 == 3) {
    tft.setTextColor(TFT_WHITE, TFT_BLUE);
  } else {
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
  }
  tft.drawString("Camara", 70, 160, 2);

  if ((newPosition / 4) % 5 == 4) {
    tft.setTextColor(TFT_WHITE, TFT_BLUE);
  } else {
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
  }
  tft.drawString("Camara Wifi", 70, 190, 2);

  if (digitalRead(SW) == LOW && encHab) {
    encHab = false;

    switch ((newPosition / 4) % 5) {
      case 0:
        Img_Retina();
        break;

      case 1:
        Gatito();
        break;

      case 2:
        Ojo_miope();
        break;

      case 3:
        CamaraEnPantalla();
        break;

      case 4:
        CamaraWifi();
        break;
    }
    setup();
  }

  if (digitalRead(SW) == HIGH && !encHab) {
    encHab = true;
  }
}
