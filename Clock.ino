// CyberWatch - Copyright (C) 2026 Giovanna Cardoso Takingami
// Licensed under the GNU GPL v3.0. See the LICENSE file for details.

#include <Arduino.h>
#include "Arduino_GFX_Library.h"
#include "pin_config.h"
#include <Wire.h>
#include "HWCDC.h"
#include "SensorPCF85063.hpp"
#include "secrets.h"
#include <WiFi.h>
#include "Arduino_DriveBus_Library.h"
#include "XPowersLib.h"
#include "ESP_I2S.h"
#include "esp_check.h"
#include "es8311.h"
#include "config.h"
#if SERVER_MONITOR_ENABLED
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#endif
#include <NimBLEDevice.h>
#include <Preferences.h>

Preferences prefs;
HWCDC USBSerial;
SensorPCF85063 rtc;
XPowersPMU power;
static NimBLEServer *pServer;

// Cria a comunicação com a tela (QSPI, pinos do pin_config.h)
Arduino_DataBus *bus = new Arduino_ESP32QSPI(
  LCD_CS /* CS */, LCD_SCLK /* SCK */, LCD_SDIO0 /* SDIO0 */, LCD_SDIO1 /* SDIO1 */,
  LCD_SDIO2 /* SDIO2 */, LCD_SDIO3 /* SDIO3 */);

// Traduz os comandos de desenho pro chip da tela (CO5300)
Arduino_CO5300 *gfx = new Arduino_CO5300(bus, LCD_RESET /* RST */,
                                         0 /* rotation */, LCD_WIDTH, LCD_HEIGHT,
                                         22 /* col_offset1 */,
                                         0 /* row_offset1 */,
                                         0 /* col_offset2 */,
                                         0 /* row_offset2 */);

// Cria o "fio" I2C para conversar com o chip de toque (o mesmo fio do RTC)
std::shared_ptr<Arduino_IIC_DriveBus> IIC_Bus = std::make_shared<Arduino_HWIIC>(IIC_SDA, IIC_SCL, &Wire);
// Avisa o compilador que essa função existe (ela é escrita mais abaixo)
void Arduino_IIC_Touch_Interrupt(void);
// Cria o chip de toque (FT3168): por qual fio ele conversa, por qual pino avisa do toque e qual função chamar quando isso acontecer
std::unique_ptr<Arduino_IIC> FT3168(new Arduino_FT3x68(IIC_Bus, FT3168_DEVICE_ADDRESS, DRIVEBUS_DEFAULT_VALUE, TP_INT, Arduino_IIC_Touch_Interrupt));

// Chamada automaticamente quando a tela é tocada -> levanta a bandeirinha
void Arduino_IIC_Touch_Interrupt(void) {
  if (FT3168) {
    FT3168->IIC_Interrupt_Flag = true;
  }
}

// Áudio (ES8311 + amplificador)
#define EXAMPLE_SAMPLE_RATE 16000
#define EXAMPLE_VOICE_VOLUME 60                  // 0 - 100
#define EXAMPLE_MIC_GAIN (es8311_mic_gain_t)(3)  // 0 - 7
#define I2C_NUM 0

I2SClass i2s;
es8311_handle_t es_handle = nullptr;
const char *TAG = "cyberwatch_audio";
int16_t powerUp[9600];  // som de power-up (0,3 s em estéreo)

// Configurações do relógio
const char *WEEKDAYS[] = { "DOM", "SEG", "TER", "QUA", "QUI", "SEX", "SAB" };
const int BOLT_START[] = { 4, 3, 2, 1, 0, 2, 1, 0 };
const int BOLT_LEN[] = { 2, 2, 2, 5, 5, 2, 2, 2 };

const int CLOCK_PAGE_ID = 0;
const int SERVER_PAGE_ID = 1;
const int MEDIA_PAGE_ID = 2;
const int NOTIFICATION_PAGE_ID = 3;
const int SETTINGS_PAGE_ID = 4;
const int PASSKEY_PAGE_ID = 5;
const int FORGET_PAGE_ID = 6;
const int SLIDER_PAGE_ID = 7;

const int SETTING_BLUETOOTH_INDEX = 0;
const int SETTING_VOLUME_INDEX = 1;
const int SETTING_BRIGHTNESS_INDEX = 2;
const int SETTING_FORGET_INDEX = 3;

// Variáveis do relógio
uint16_t colorGreen = gfx->color565(0x30, 0xD1, 0x58);
uint16_t colorYellow = gfx->color565(0xFF, 0xD6, 0x0A);
uint16_t colorRed = gfx->color565(0xCD, 0x2C, 0x25);
uint16_t colorGrey = gfx->color565(0x60, 0x60, 0x66);
uint16_t colorWhite = gfx->color565(0xD8, 0xD8, 0xDD);
unsigned long lastMillis = 0;               // momento da última atualização da tela
unsigned long lastWarningMillis = 0;        // momento do último aviso
unsigned long lastTouchMillis = 0;          // momento do último toque -> detecta o duplo
unsigned long lastScreenRefresh = 0;        // momento que a tela foi acesa
bool screenOn = true;                       // tela está ligada?
int lastDisplayedDay = 0;                   // último dia exibido na tela
int lastPercent = 101;                      // última porcentagem de bateria exibida
bool lastChargingState = false;             // último estado de carregamento registrado para usar na bateria
bool isTouching = false;                    // há um toque ativo na tela?
int xStart = 0;                             // posição X onde o dedo encostou
int yStart = 0;                             // posição Y onde o dedo encostou
int xEnd = 0;                               // posição X final do deslize
int yEnd = 0;                               // posição Y final do deslize
int lastSyncDay = 0;                        // último dia que a data e o horário foi sincronizado pelo NTP server
unsigned long lastSyncCheck = 0;            // momento da última checagem do horário pra sincronização agendada
bool wasCharging = false;                   // estava carregando?
unsigned long lastChargeCheck = 0;          // momento da última checagem do cabo
int currentPage = 0;                        // página atualmente exibida na tela
unsigned long lastBatteryUpdateMillis = 0;  // momento da última atualização da bateria
int lastDisplayedMinute = 60;               // último minuto exibido na tela
volatile uint16_t iphoneConnHandle = BLE_HS_CONN_HANDLE_NONE;
volatile bool bluetoothIconPending = false;  // o ícone do Bluetooth precisa ser redesenhado?
volatile bool wifiIconPending = false;       // o ícone do WiFi precisa ser redesenhado?
#if SERVER_MONITOR_ENABLED
volatile bool serverCheckPending = false;               // verificação do servidor pendente
volatile bool serverResultPending = false;              // resultado aguardando exibição
volatile uint16_t lastServerLedColor = colorGrey;       // cor que representa o estado atual do servidor
const char *volatile lastServerStatus = "CHECKING...";  // texto que representa o estado atual do servidor
#endif
const int TRACK_TEXT_SIZE = 64;                                    // capacidade dos buffers de texto (63 bytes + '\0')
char trackTitle[TRACK_TEXT_SIZE];                                  // título da música atual
char trackArtist[TRACK_TEXT_SIZE];                                 // artista da música atual
volatile bool isPlaying = false;                                   // indica se a música está sendo reproduzida
volatile bool mediaUpdatePending = false;                          // indica que há informações de mídia aguardando atualização na tela
volatile bool servicesSearchPending = false;                       // indica se a busca pelos serviços BLE está pendente
NimBLERemoteCharacteristic *volatile pAmsRemoteCommand = nullptr;  // ponteiro para a característica de controle da reprodução de mídia
volatile unsigned long lastMediaUpdateTime = 0;                    // momento da última atualização da mídia
const unsigned long MEDIA_DEBOUNCE_MS = 100;                       // espera depois da última mudança antes de mostrar a música (o nome e o artista chegam separados)
const int MIN_SWIPE_DISTANCE = 100;                                // distância mínima em pixels para reconhecer um deslize
const int MEDIA_SKIP_OFFSET = 116;                                 // distância do ⏮ e do ⏭ até o centro
const int MEDIA_BUTTONS_Y = 366;                                   // y do centro da fileira de botões
const int MEDIA_PLAY_X = (LCD_WIDTH / 2);                          // o x do centro do botão do meio
const int MEDIA_PREVIOUS_X = MEDIA_PLAY_X - MEDIA_SKIP_OFFSET;     // o x do centro do ⏮
const int MEDIA_NEXT_X = MEDIA_PLAY_X + MEDIA_SKIP_OFFSET;         // o x do centro do ⏭
const int MEDIA_PLAY_RADIUS = 48;                                  // o raio do botão do meio
const int MEDIA_SKIP_TOUCH_SIZE = 40;                              // metade do lado da área de toque do ⏮ e do ⏭ (maior que o ícone, pra caber o dedo)
const int NOTIFICATION_APP_SIZE = 16;                              // capacidade do nome do app (15 letras + '\0')
const int NOTIFICATION_TITLE_SIZE = 32;                            // capacidade do título (31 letras + '\0')
const int NOTIFICATION_MESSAGE_SIZE = 64;                          // capacidade da mensagem (63 letras + '\0')
const int NOTIFICATION_TIME_SIZE = 6;                              // "HH:MM" (5 letras + '\0')
const int MAX_NOTIFICATIONS = 9;                                   // quantas notificações a lista guarda
int notificationCount = 0;                                         // quantidade de notificações armazenadas
const int NOTIFICATIONS_PER_PAGE = 3;                              // quantas notificações cabem na tela de uma vez
SemaphoreHandle_t notificationsMutex = nullptr;                    // chave da lista de notificações: só uma tarefa mexe por vez
volatile bool notificationsUpdatePending = false;                  // indica que há notificações aguardando atualização na tela
int notificationPageIndex = 0;                                     // índice da página de notificações atualmente exibida
int furthestPageIndex = 0;                                         // a página mais longe que foi vista desde que a página de notificações abriu
bool notificationWakePending = false;                              // indica se a tela precisa ser acesa devido à chegada de uma nova notificação

// Uma notificação do iPhone, do jeito que aparece na lista
struct Notification {
  uint32_t uid;                             // identificador único dado pelo iPhone (usado pra achar a notificação quando ela é removida)
  bool isNew;                               // chegou depois de conectar? (as antigas já estavam no iPhone)
  uint8_t categoryId;                       // identificador da categoria da notificação
  char app[NOTIFICATION_APP_SIZE];          // nome do app, ex.: "WHATSAPP"
  char title[NOTIFICATION_TITLE_SIZE];      // título, ex.: "Eliel"
  char message[NOTIFICATION_MESSAGE_SIZE];  // mensagem, ex.: "Opa, tudo bem?"
  char time[NOTIFICATION_TIME_SIZE];        // hora em que chegou, ex.: "20:12"
};

// "Bilhetinho" da fila: só o necessário pra pedir os detalhes depois (não confundir com a Notification, que é a notificação completa)
struct AncsNotification {
  uint32_t uid;        // identificador único dado pelo iPhone
  bool isNew;          // chegou depois de conectar? (as antigas já estavam no iPhone)
  bool isRemoval;      // indica se o evento é de remoção da notificação
  uint8_t categoryId;  // identificador da categoria da notificação
};

QueueHandle_t ancsUidQueue = nullptr;  // fila de notificações esperando ter os detalhes pedidos

// tipos de interação das opções de configuração
enum SettingType {
  SETTING_TYPE_TOGGLE,  // alterna entre ativado e desativado
  SETTING_TYPE_SLIDER,  // abre o controle deslizante
  SETTING_TYPE_ACTION   // executa uma ação ao tocar
};

// representa uma opção da tela de configurações
struct SettingRow {
  const char *label;  // nome exibido na tela
  SettingType type;   // tipo de interação da opção
  int value;          // valor atual da configuração
  int minValue;       // valor mínimo permitido
  int maxValue;       // valor máximo permitido
};

SettingRow settings[] = {
  { "BLUETOOTH", SETTING_TYPE_TOGGLE, 1, 0, 1 },
  { "VOLUME", SETTING_TYPE_SLIDER, 60, 0, 100 },
  { "BRILHO", SETTING_TYPE_SLIDER, 100, 20, 100 },
  { "ESQUECER IPHONE", SETTING_TYPE_ACTION }
};

const int SETTINGS_COUNT = sizeof(settings) / sizeof(settings[0]);

Notification notifications[MAX_NOTIFICATIONS];  // notificações armazenadas

const int SETTINGS_FONT_SIZE = 2;
const int SETTINGS_FIRST_Y = 190;
const int SETTINGS_GAP = 28;
const int SETTINGS_MARGIN = 30;
const int SETTINGS_SEPARATOR_HEIGHT = 2;
const int SETTINGS_TEXT_HEIGHT = 7 * SETTINGS_FONT_SIZE;
const int SETTINGS_ROW_HEIGHT = SETTINGS_TEXT_HEIGHT + 2 * SETTINGS_GAP + SETTINGS_SEPARATOR_HEIGHT;
const int SETTINGS_MAX_WIDTH = 23 * SETTINGS_FONT_SIZE;
const int SETTINGS_RIGHT_EDGE = LCD_WIDTH - SETTINGS_MARGIN;
const char *SETTINGS_NAMESPACE = "settings";
volatile uint32_t passkey = 0;
volatile bool passkeyDisplayPending = false;
volatile bool passkeyHidePending = false;
const int FORGET_BUTTON_WIDTH = 160;
const int FORGET_BUTTON_HEIGHT = 56;
const int FORGET_CANCEL_X = 30;                                      // x do botão CANCELAR
const int FORGET_CONFIRM_X = 220;                                    // x do botão ESQUECER
const int FORGET_BUTTONS_Y = 306;                                    // y dos dois botões
int sliderIndex = -1;                                                // índice do ajuste aberto no slider (-1 = nenhum)
const int SLIDER_BAR_Y = 310;                                        // topo da barra
const int SLIDER_BAR_HEIGHT = 4;                                     // grossura da barra
const int SLIDER_KNOB_RADIUS = 12;                                   // raio da bolinha
const int SLIDER_BAR_CENTER = SLIDER_BAR_Y + SLIDER_BAR_HEIGHT / 2;  // centro da barra
const int SLIDER_TOUCH_MARGIN = 40;

int read_touch_x() {
  return FT3168->IIC_Read_Device_Value(FT3168->Arduino_IIC_Touch::Value_Information::TOUCH_COORDINATE_X);
}

int read_touch_y() {
  return FT3168->IIC_Read_Device_Value(FT3168->Arduino_IIC_Touch::Value_Information::TOUCH_COORDINATE_Y);
}

bool is_touch_inside(int touchX, int touchY, int centerX, int centerY, int halfSize) {
  return (abs(touchX - centerX) <= halfSize) && (abs(touchY - centerY) <= halfSize);
}

bool is_touch_in_rect(int touchX, int touchY, int rectX, int rectY, int rectWidth, int rectHeight) {
  return ((touchX >= rectX) && (touchX < (rectWidth + rectX)) && (touchY >= rectY) && (touchY < rectHeight + rectY));
}

void setup(void) {
  USBSerial.begin(115200);

  // Cria o mutex para proteger o acesso às notificações
  notificationsMutex = xSemaphoreCreateMutex();

  // Cria a fila de eventos de notificações ANCS
  ancsUidQueue = xQueueCreate(16, sizeof(AncsNotification));

  // Carrega os ajustes
  load_settings();



#ifdef GFX_EXTRA_PRE_INIT
  GFX_EXTRA_PRE_INIT();
#endif

  // Liga a tela
  if (!gfx->begin()) {
    USBSerial.println("gfx->begin() failed!");
  }

  // Aplica o brilho
  apply_brightness();

  gfx->fillScreen(BLACK);
  show_status_bar();

  // Liga o RTC
  Wire.begin(IIC_SDA, IIC_SCL);
  if (!rtc.begin(Wire, IIC_SDA, IIC_SCL)) {
    USBSerial.println("RTC unavailable; continuing without clock updates.");
  }

  // Liga o toque
  FT3168->begin();

  // Liga o chip de energia
  if (!power.begin(Wire, AXP2101_SLAVE_ADDRESS, IIC_SDA, IIC_SCL)) {
    USBSerial.println("AXP2101 unavailable; continuing without battery info.");
  }

  // Liga o áudio
  setup_audio();

  // Aplica o volume
  apply_volume();

  // Mostra a data a hora e a bateria
  show_clock_page();
  int percent = power.getBatteryPercent();
  bool chargingState = power.isCharging();
  show_battery(percent, chargingState);
  lastPercent = percent;
  lastChargingState = chargingState;

  // Sincroniza a hora pela internet
  if (connect_any()) {
    sync_time();
  }

  disconnect_wifi();

  FT3168->IIC_Interrupt_Flag = false;  // abaixa a bandeirinha

  lastScreenRefresh = millis();  // inicia o timer da tela

  wasCharging = power.isCharging();

  // Liga o Bluetooth e começa a anunciar (caso o Bluetooth esteja ON)
  if (settings[SETTING_BLUETOOTH_INDEX].value == 1) {
    enable_ble();
  }

// Cria a task pra checar o servidor
#if SERVER_MONITOR_ENABLED
  BaseType_t serverTaskCreationResult = xTaskCreate(check_server_task, "check_server", 8192, nullptr, 1, nullptr);
  if (serverTaskCreationResult != pdPASS) {
    USBSerial.printf("(%lu) [ERROR] Failed to create server check task.\n", millis());
  }
#endif
}

void loop() {
  // Dorme enquanto a tela está apagada e o Bluetooth está desligado nos ajustes
  // (acorda com toque ou a cada 2s; com o Bluetooth ligado fica acordado, porque dormindo o anúncio para e o iPhone não consegue conectar)
  if (!screenOn && (settings[SETTING_BLUETOOTH_INDEX].value == 0)) {
    esp_sleep_enable_timer_wakeup(2000000ULL);                    // acorda depois de 2s
    gpio_wakeup_enable((gpio_num_t)TP_INT, GPIO_INTR_LOW_LEVEL);  // acorda quando o pino do toque for pra LOW
    esp_sleep_enable_gpio_wakeup();                               // liga o "despertador por pino"
    esp_light_sleep_start();                                      // dorme aqui... e continua desta linha ao acordar
    gpio_wakeup_disable((gpio_num_t)TP_INT);                      // desliga o "despertador por pino"
    gpio_set_intr_type((gpio_num_t)TP_INT, GPIO_INTR_NEGEDGE);    // volta a avisar só no momento em que vai pra LOW
  }

  // Cuida dos toques
  if (FT3168->IIC_Interrupt_Flag) {           // a bandeirinha do chip está levantada?
    FT3168->IIC_Interrupt_Flag = false;       // abaixa a bandeirinha do chip
    if (millis() - lastWarningMillis > 50) {  // é um toque novo
      xStart = read_touch_x();
      yStart = read_touch_y();
      isTouching = true;
      if (millis() - lastTouchMillis <= 500) {  // é toque duplo
        lastTouchMillis = 0;
        if (!screenOn) {
          gfx->displayOn();  // liga a tela
          show_clock_page();
          show_status_bar();
          screenOn = true;
        }
        lastScreenRefresh = millis();
      } else {
        lastTouchMillis = millis();
      }
    }
    xEnd = read_touch_x();
    yEnd = read_touch_y();
    if ((currentPage == SLIDER_PAGE_ID) && screenOn && (abs(yStart - SLIDER_BAR_CENTER) <= SLIDER_TOUCH_MARGIN)) {
      handle_slider_drag(xEnd);
    }
    lastWarningMillis = millis();
  }

  // Apaga a tela depois de 15s (menos na tela do código de pareamento)
  // Se estiver nas notificações, marca as vistas como lidas e volta pro relógio antes de apagar
  if (screenOn && ((millis() - lastScreenRefresh) > 15000) && (currentPage != PASSKEY_PAGE_ID)) {
    if (currentPage == NOTIFICATION_PAGE_ID) {
      show_clock_page();
    }
    gfx->displayOff();
    screenOn = false;
  }

  // Atualiza a hora e a data
  if ((millis() - lastMillis > 1000) && screenOn && currentPage == CLOCK_PAGE_ID) {
    lastMillis = millis();
    RTC_DateTime datetime = rtc.getDateTime();

    int minute = datetime.getMinute();
    if (lastDisplayedMinute != minute) {
      show_time();
      lastDisplayedMinute = minute;
    }

    int day = datetime.getDay();
    if (lastDisplayedDay != day) {
      show_date();
      lastDisplayedDay = day;
    }
  }

  // Atualiza a bateria
  if ((millis() - lastBatteryUpdateMillis > 1000) && screenOn) {
    lastBatteryUpdateMillis = millis();
    int percent = power.getBatteryPercent();
    bool chargingState = power.isCharging();
    if ((percent != lastPercent) || (chargingState != lastChargingState)) {
      show_battery(percent, chargingState);
      lastPercent = percent;
      lastChargingState = chargingState;
    }
  }

  // Atualiza o ícone do Bluetooth
  if (bluetoothIconPending) {
    bluetoothIconPending = false;
    update_bluetooth_icon();
  }

  // Mostra o código de pareamento
  if (passkeyDisplayPending) {
    passkeyDisplayPending = false;
    if (!screenOn) {
      gfx->displayOn();
      show_status_bar();
      screenOn = true;
    }
    show_passkey_page();
    lastScreenRefresh = millis();
  }

  // Esconde o código de pareamento e volta pro relógio (só se ele ainda estiver na tela)
  if (passkeyHidePending) {
    passkeyHidePending = false;
    if (currentPage == PASSKEY_PAGE_ID) {
      show_clock_page();
    }
  }

  // Atualiza o ícone do WiFi
  if (wifiIconPending) {
    wifiIconPending = false;
    update_wifi_icon();
  }

// Mostra o resultado da verificação do servidor (só se ainda estiver na página dele)
#if SERVER_MONITOR_ENABLED
  if (serverResultPending) {
    serverResultPending = false;
    if (currentPage == SERVER_PAGE_ID) {
      show_server_result();
    }
  }
#endif

  // Cuida do deslize e do toque nos botões
  if ((isTouching) && ((millis() - lastWarningMillis) > 50)) {
    lastScreenRefresh = millis();  // reinicia o temporizador após qualquer toque
    int xCourse = xEnd - xStart;
    int yCourse = yEnd - yStart;
    bool isHorizontal = (abs(xCourse) > abs(yCourse));
    bool swipedLeft = isHorizontal && (xCourse < -MIN_SWIPE_DISTANCE);
    bool swipedRight = isHorizontal && (xCourse > MIN_SWIPE_DISTANCE);
    bool swipedUp = (!isHorizontal) && (yCourse < -MIN_SWIPE_DISTANCE);
    bool swipedDown = (!isHorizontal) && (yCourse > MIN_SWIPE_DISTANCE);
    bool isTap = (!swipedLeft) && (!swipedRight) && (!swipedUp) && (!swipedDown);
    // Salva o valor do slider ao soltar o dedo (fora da corrente de else if, pra salvar mesmo se o toque virar um deslize)
    if (currentPage == SLIDER_PAGE_ID) {
      save_setting(sliderIndex);
    }
    if (swipedLeft && (currentPage == CLOCK_PAGE_ID) && screenOn) {
      show_media_page();
    } else if (swipedRight && (currentPage == MEDIA_PAGE_ID) && screenOn) {
      show_clock_page();
    } else if (isTap && (currentPage == MEDIA_PAGE_ID) && screenOn) {
      handle_media_tap(xStart, yStart);
    } else if (swipedDown && (currentPage == CLOCK_PAGE_ID) && screenOn) {
      show_notification_page();
    } else if (swipedUp && (currentPage == NOTIFICATION_PAGE_ID) && screenOn) {
      show_clock_page();
    } else if (swipedRight && (currentPage == NOTIFICATION_PAGE_ID) && screenOn) {
      if (notificationPageIndex > 0) {
        notificationPageIndex--;
        show_notification_list();
      }
    } else if (swipedLeft && (currentPage == NOTIFICATION_PAGE_ID) && screenOn) {
      notificationPageIndex++;
      show_notification_list();
    } else if (swipedUp && (currentPage == CLOCK_PAGE_ID) && screenOn) {
      show_settings_page();
    } else if (swipedDown && (currentPage == SETTINGS_PAGE_ID) && screenOn) {
      show_clock_page();
    } else if (isTap && (currentPage == SETTINGS_PAGE_ID) && screenOn) {
      handle_settings_tap(xStart, yStart);
    } else if (isTap && (currentPage == FORGET_PAGE_ID) && screenOn) {
      handle_forget_tap(xStart, yStart);
    } else if (swipedDown && (currentPage == SLIDER_PAGE_ID) && screenOn) {
      show_settings_page();
    }
#if SERVER_MONITOR_ENABLED
    else if (swipedLeft && (currentPage == SERVER_PAGE_ID) && screenOn) {
      show_clock_page();
    } else if (swipedRight && (currentPage == CLOCK_PAGE_ID) && screenOn) {
      show_server_page();
    }
#endif
    isTouching = false;
  }

  // Atualiza a data e hora todo dia às 4h
  if ((millis() - lastSyncCheck) > 60000) {
    lastSyncCheck = millis();
    RTC_DateTime datetime = rtc.getDateTime();
    if ((datetime.getDay() != lastSyncDay) && (datetime.getHour() == 4)) {
      if (connect_any()) {
        sync_time();
      }

      disconnect_wifi();

      lastSyncDay = datetime.getDay();
    }
  }

  // Detecta se o cabo foi conectado
  if ((millis() - lastChargeCheck) > 1000) {
    lastChargeCheck = millis();
    bool chargingState = power.isCharging();  //agora
    if (!wasCharging && chargingState) {
      if (!screenOn) {
        gfx->displayOn();
        screenOn = true;
        show_current_page();
        show_status_bar();
      }
      play_power_up();
      lastScreenRefresh = millis();
    }
    wasCharging = chargingState;
  }

  // Verifica se a busca pode começar
  if (servicesSearchPending) {
    servicesSearchPending = false;
    NimBLEClient *pClient = pServer->getClient(iphoneConnHandle);
    if (!pClient) {
      USBSerial.printf("(%lu) [BLE] Service discovery failed: client not found\n", millis());
    } else {
      setup_ams(pClient);
      setup_ancs(pClient);
    }
  }

  // Pede os detalhes das notificações que chegaram
  process_ancs_queue();

  // Mostra as notificações
  if (notificationsUpdatePending) {
    notificationsUpdatePending = false;
    if (currentPage == NOTIFICATION_PAGE_ID) {
      show_notification_list();
    } else if (currentPage == CLOCK_PAGE_ID) {
      update_notification_bell();
    }
  }

  if (notificationWakePending) {
    notificationWakePending = false;
    if (!screenOn) {
      gfx->displayOn();
      show_clock_page();
      show_status_bar();
      screenOn = true;
    }
    lastScreenRefresh = millis();
  }

  // Mostra as informações da música
  if (mediaUpdatePending && ((millis() - lastMediaUpdateTime) >= MEDIA_DEBOUNCE_MS)) {
    mediaUpdatePending = false;
    if (currentPage == MEDIA_PAGE_ID) {  // só desenha se a página estiver aberta
      show_media_info();
    }
  }
}
