// CyberWatch - Copyright (C) 2026 Giovanna Cardoso Takingami
// Licensed under the GNU GPL v3.0. See the LICENSE file for details.

static NimBLEUUID amsServiceUUID("89D3502B-0F36-433A-8EF4-C502AD55F8DC");
static NimBLEUUID amsRemoteCommandUUID("9B3C81D8-57B1-4A8A-B8DF-0E56F7CA51C2");
static NimBLEUUID amsEntityUpdateUUID("2F7CABCE-808D-411F-9A0C-BB92BA96C102");
static NimBLEUUID ancsServiceUUID("7905F431-B5CE-4E99-A40F-4B1E122D00D0");
static NimBLEUUID ancsNotificationSourceUUID("9FBF120D-6301-42D9-8C58-25E699A21DBD");
static NimBLEUUID ancsControlPointUUID("69D1D8F3-45E1-49A8-9821-9BBDFDAAD9D9");
static NimBLEUUID ancsDataSourceUUID("22EAC6E9-24D6-4BB5-BE44-B36ACE7C7BFB");
const uint8_t AMS_TRACK_REQUEST[] = { 2, 0, 2 };                   // solicita o artista e o título da música atual
const uint8_t AMS_PLAYER_REQUEST[] = { 0, 1 };                     // solicita as informações de reprodução de mídia
const uint8_t ANCS_EVENT_REMOVED = 2;                              // tipo de evento da Notification Source: a notificação foi apagada no iPhone
const uint8_t ANCS_CATEGORY_MISSED_CALL = 2;                       // categoria de chamada perdida
const uint8_t ANCS_FLAG_PRE_EXISTING = 0x04;                       // já existia antes de conectar?
NimBLERemoteCharacteristic* volatile pAncsControlPoint = nullptr;  // onde o relógio pede os detalhes de uma notificação

// solicita o serviço ANCS no pacote principal de advertising BLE
const uint8_t ANCS_SOLICITATION[] = {
  0x11,
  0x15,
  0xD0, 0x00, 0x2D, 0x12, 0x1E, 0x4B, 0x0F, 0xA4, 0x99, 0x4E, 0xCE, 0xB5, 0x31, 0xF4, 0x05, 0x79
};
// Apps em que o "último pedaço" do identificador não dá um nome bom
struct AppName {
  const char* bundleId;  // o identificador que chega do iPhone
  const char* name;      // o nome que aparece na tela
};

const AppName KNOWN_APPS[] = {
  { "com.arlo.app", "ARLO" },
  { "com.alibaba.iAliexpress", "ALIEXPRESS" },
  { "com.duolingo.DuolingoMobile", "DUOLINGO" },
};

char remove_accent(uint8_t code) {
  if ((code >= 0x80) && (code <= 0x85)) return 'A';  // À Á Â Ã Ä Å → 'A'
  if (code == 0x87) return 'C';                      // Ç → 'C'
  if ((code >= 0x88) && (code <= 0x8B)) return 'E';  // È É Ê Ë → 'E'
  if ((code >= 0x8C) && (code <= 0x8F)) return 'I';  // Ì Í Î Ï → 'I'
  if (code == 0x91) return 'N';                      // Ñ → 'N'
  if ((code >= 0x92) && (code <= 0x96)) return 'O';  // Ò Ó Ô Õ Ö → 'O'
  if ((code >= 0x99) && (code <= 0x9C)) return 'U';  // Ù Ú Û Ü → 'U'
  if ((code >= 0xA0) && (code <= 0xA5)) return 'a';  // à á â ã ä å  → 'a'
  if (code == 0xA7) return 'c';                      // ç → 'c'
  if ((code >= 0xA8) && (code <= 0xAB)) return 'e';  // è é ê ë → 'e'
  if ((code >= 0xAC) && (code <= 0xAF)) return 'i';  // ì í î ï → 'i'
  if (code == 0xB1) return 'n';                      // ñ → 'n'
  if ((code >= 0xB2) && (code <= 0xB6)) return 'o';  // ò ó ô õ ö → 'o'
  if ((code >= 0xB9) && (code <= 0xBC)) return 'u';  // ù ú û ü → 'u'
  return '?';                                        // não está na tabela
}

// Copia um texto UTF-8 pra caixa: tira os acentos, ignora símbolos que a fonte
// não tem, para no "•" e tira os espaços do final. Nunca passa do tamanho da caixa.
void copy_display_text(char* dest, size_t destSize, const uint8_t* text, size_t textLength) {
  size_t writeIndex = 0;
  for (size_t readIndex = 0; (readIndex < textLength) && (writeIndex < (destSize - 1)); readIndex++) {
    if (text[readIndex] == 0xC3) {
      if (readIndex + 1 >= textLength) {  // o acento chegou cortado: não tem o segundo byte
        break;
      }
      dest[writeIndex] = remove_accent(text[readIndex + 1]);
      readIndex += 1;
    } else if ((text[readIndex] == 0xE2) && (readIndex + 2 < textLength) && (text[readIndex + 1] == 0x80) && (text[readIndex + 2] == 0xA2)) {  // "•": o resto é informação extra do app (ex.: "• Vídeo disponível")
      break;
    } else if (text[readIndex] >= 0x80) {
      size_t extraBytes = 0;
      if (text[readIndex] >= 0xF0) {
        extraBytes = 3;
      } else if (text[readIndex] >= 0xE0) {
        extraBytes = 2;
      } else if (text[readIndex] >= 0xC0) {
        extraBytes = 1;
      }
      if (readIndex + extraBytes >= textLength) {
        break;
      }
      readIndex += extraBytes;
      continue;
    } else {
      dest[writeIndex] = text[readIndex];
    }
    writeIndex++;
  }
  while (writeIndex > 0 && dest[writeIndex - 1] == ' ') {  // tira os espaços que sobraram no final
    writeIndex--;
  }
  dest[writeIndex] = '\0';
}


// Transforma o identificador do app (ex.: "net.whatsapp.WhatsApp") num nome curto em maiúsculas (ex.: "WHATSAPP")
void copy_app_name(char* dest, size_t destSize, const uint8_t* text, size_t textLength, uint8_t categoryId) {
  if (textLength == 0) {
    if (categoryId == ANCS_CATEGORY_MISSED_CALL) {
      snprintf(dest, destSize, "%s", "CHAMADA");
    } else {
      snprintf(dest, destSize, "%s", "NOTIFICACAO");
    }
    return;
  }
  size_t knownAppsCount = sizeof(KNOWN_APPS) / sizeof(KNOWN_APPS[0]);
  for (size_t i = 0; i < knownAppsCount; i++) {
    const char* bundleId = KNOWN_APPS[i].bundleId;
    if ((strlen(bundleId) == textLength) && (memcmp(text, bundleId, textLength) == 0)) {
      snprintf(dest, destSize, "%s", KNOWN_APPS[i].name);  // achou na tabela: usa o nome dela
      return;
    }
  }
  int lastDot = -1;  // ainda não achou nenhum ponto
  for (int i = textLength - 1; i >= 0; i--) {
    if (text[i] == '.') {
      lastDot = i;  // achou! guarda a posição
      break;        // e para, porque é o último ponto
    }
  }
  int start = lastDot + 1;  // o pedaço começa logo depois do ponto
  copy_display_text(dest, destSize, text + start, textLength - start);
  for (int i = 0; dest[i] != '\0'; i++) {
    dest[i] = toupper(dest[i]);
  }
}

void on_ams_entity_update(NimBLERemoteCharacteristic* pChar, uint8_t* pData, size_t length, bool isNotify) {
  if (length < 3) {
    USBSerial.printf("(%lu) [AMS] Invalid Entity Update: payload too short (%zu bytes).\n", millis(), length);
    return;
  }
  uint8_t entity = pData[0];
  uint8_t attribute = pData[1];
  size_t valueLength = length - 3;

  if (entity == 2 && attribute == 2) {
    copy_display_text(trackTitle, TRACK_TEXT_SIZE, pData + 3, valueLength);
  } else if (entity == 2 && attribute == 0) {
    copy_display_text(trackArtist, TRACK_TEXT_SIZE, pData + 3, valueLength);
  } else if (entity == 0 && attribute == 1) {
    if (valueLength == 0) {
      USBSerial.printf("(%lu) [AMS] Empty playback info\n", millis());
      return;
    }
    bool newIsPlaying = (pData[3] == '1');
    if (newIsPlaying == isPlaying) {
      return;
    }
    isPlaying = newIsPlaying;
  } else {
    USBSerial.printf("(%lu) [AMS] Unhandled Entity Update | Entity: %u | Attribute: %u\n", millis(), entity, attribute);
    return;
  }
  lastMediaUpdateTime = millis();
  mediaUpdatePending = true;
}

void setup_ams(NimBLEClient* pClient) {
  NimBLERemoteService* pAmsService = pClient->getService(amsServiceUUID);  // procura a sala AMS
  if (!pAmsService) {
    USBSerial.printf("(%lu) [AMS] Service not found\n", millis());
    return;
  }
  pAmsRemoteCommand = pAmsService->getCharacteristic(amsRemoteCommandUUID);
  if (!pAmsRemoteCommand) {
    USBSerial.printf("(%lu) [AMS] Remote Command characteristic not found\n", millis());
    return;
  }
  NimBLERemoteCharacteristic* pAmsEntityUpdate = pAmsService->getCharacteristic(amsEntityUpdateUUID);
  if (!pAmsEntityUpdate) {
    USBSerial.printf("(%lu) [AMS] Entity Update characteristic not found\n", millis());
    return;
  }
  bool amsEntityUpdateSubscribed = pAmsEntityUpdate->subscribe(true, on_ams_entity_update);
  if (!amsEntityUpdateSubscribed) {
    USBSerial.printf("(%lu) [AMS] Failed to subscribe to Entity Update characteristic\n", millis());
    return;
  }
  bool amsTrackRequestSent = pAmsEntityUpdate->writeValue(AMS_TRACK_REQUEST, sizeof(AMS_TRACK_REQUEST), true);
  if (!amsTrackRequestSent) {
    USBSerial.printf("(%lu) [AMS] Failed to request track information\n", millis());
    return;
  }
  bool amsPlayerRequestSent = pAmsEntityUpdate->writeValue(AMS_PLAYER_REQUEST, sizeof(AMS_PLAYER_REQUEST), true);
  if (!amsPlayerRequestSent) {
    USBSerial.printf("(%lu) [AMS] Failed to request player information\n", millis());
    return;
  }
  USBSerial.printf("(%lu) [AMS] Ready\n", millis());
}

void send_ams_command(uint8_t command) {
  if (pAmsRemoteCommand == nullptr) {
    USBSerial.printf("(%lu) [AMS] Remote Command characteristic unavailable.\n", millis());
    return;
  }
  bool amsCommandSent = pAmsRemoteCommand->writeValue(&command, 1, true);
  if (!amsCommandSent) {
    USBSerial.printf("(%lu) [AMS] Failed to send remote command: %u\n", millis(), command);
  }
}

// Procura a notificação com essa UID na lista. Devolve a posição dela, ou -1 se não estiver na lista
int find_notification_index(uint32_t uid) {
  for (int i = 0; i < notificationCount; i++) {
    if (notifications[i].uid == uid) {
      return i;
    }
  }
  return -1;
}

void on_ancs_data_source(NimBLERemoteCharacteristic* pChar, uint8_t* pData, size_t length, bool isNotify) {
  if (length < 5) {
    USBSerial.printf("(%lu) [ANCS] Invalid Data Source: payload too short (%zu bytes)\n", millis(), length);
    return;
  }
  size_t pos = 5;
  uint32_t uid = (uint32_t)pData[1]
                 | ((uint32_t)pData[2] << 8)
                 | ((uint32_t)pData[3] << 16)
                 | ((uint32_t)pData[4] << 24);
  xSemaphoreTake(notificationsMutex, portMAX_DELAY);
  int index = find_notification_index(uid);
  if (index == -1) {
    xSemaphoreGive(notificationsMutex);
    USBSerial.printf("(%lu) [ANCS] Notification not found | UID: %" PRIu32 "\n", millis(), uid);
    return;
  }
  while (pos + 3 <= length) {
    uint8_t attrId = pData[pos];
    uint16_t attrLen = (uint16_t)pData[pos + 1] | ((uint16_t)pData[pos + 2] << 8);
    if (pos + 3 + attrLen > length) {
      USBSerial.printf("(%lu) [ANCS] Incomplete Data Source attribute | Expected: %u bytes | Available: %zu bytes\n", millis(), attrLen, length - pos - 3);
      break;
    }
    if (attrId == 0) {
      copy_app_name(notifications[index].app, NOTIFICATION_APP_SIZE, pData + pos + 3, attrLen, notifications[index].categoryId);
    } else if (attrId == 1) {
      copy_display_text(notifications[index].title, NOTIFICATION_TITLE_SIZE, pData + pos + 3, attrLen);
    } else if (attrId == 3) {
      copy_display_text(notifications[index].message, NOTIFICATION_MESSAGE_SIZE, pData + pos + 3, attrLen);
    } else if (attrId == 5) {
      if (attrLen >= 13) {
        const uint8_t* date = pData + pos + 3;  // começo do texto da data
        notifications[index].time[0] = date[9];
        notifications[index].time[1] = date[10];
        notifications[index].time[2] = ':';
        notifications[index].time[3] = date[11];
        notifications[index].time[4] = date[12];
        notifications[index].time[5] = '\0';
      } else {
        notifications[index].time[0] = '\0';
      }
    }
    pos += 3 + attrLen;
  }
  xSemaphoreGive(notificationsMutex);
  notificationsUpdatePending = true;
}

void on_ancs_notification_source(NimBLERemoteCharacteristic* pChar, uint8_t* pData, size_t length, bool isNotify) {
  if (length < 8) {
    USBSerial.printf("(%lu) [ANCS] Invalid Notification Source: payload too short (%zu bytes)\n", millis(), length);
    return;
  }
  uint32_t uid = (uint32_t)pData[4]
                 | ((uint32_t)pData[5] << 8)
                 | ((uint32_t)pData[6] << 16)
                 | ((uint32_t)pData[7] << 24);
  uint8_t eventType = pData[0];
  AncsNotification notif;
  notif.uid = uid;
  notif.isNew = !(pData[1] & ANCS_FLAG_PRE_EXISTING);
  notif.isRemoval = (eventType == ANCS_EVENT_REMOVED);
  notif.categoryId = pData[2];
  if (xQueueSend(ancsUidQueue, &notif, 0) != pdTRUE) {
    USBSerial.printf("(%lu) [ANCS] Queue full, notification dropped | UID: %" PRIu32 "\n", millis(), uid);
    return;
  }
}

void setup_ancs(NimBLEClient* pClient) {
  NimBLERemoteService* pAncsService = pClient->getService(ancsServiceUUID);  // procura a sala ANCS
  if (!pAncsService) {
    USBSerial.printf("(%lu) [ANCS] Service not found\n", millis());
    return;
  }
  NimBLERemoteCharacteristic* pAncsNotificationSource = pAncsService->getCharacteristic(ancsNotificationSourceUUID);
  if (!pAncsNotificationSource) {
    USBSerial.printf("(%lu) [ANCS] Notification Source characteristic not found\n", millis());
    return;
  }
  pAncsControlPoint = pAncsService->getCharacteristic(ancsControlPointUUID);
  if (!pAncsControlPoint) {
    USBSerial.printf("(%lu) [ANCS] Control Point characteristic not found\n", millis());
    return;
  }
  NimBLERemoteCharacteristic* pAncsDataSource = pAncsService->getCharacteristic(ancsDataSourceUUID);
  if (!pAncsDataSource) {
    USBSerial.printf("(%lu) [ANCS] Data Source characteristic not found\n", millis());
    return;
  }
  bool ancsDataSourceSubscribed = pAncsDataSource->subscribe(true, on_ancs_data_source);
  if (!ancsDataSourceSubscribed) {
    USBSerial.printf("(%lu) [ANCS] Failed to subscribe to Data Source characteristic\n", millis());
    return;
  }
  bool ancsNotificationSourceSubscribed = pAncsNotificationSource->subscribe(true, on_ancs_notification_source);
  if (!ancsNotificationSourceSubscribed) {
    USBSerial.printf("(%lu) [ANCS] Failed to subscribe to Notification Source characteristic\n", millis());
    return;
  }
  USBSerial.printf("(%lu) [ANCS] Ready\n", millis());
}


void process_ancs_queue() {
  AncsNotification notif;
  while (xQueueReceive(ancsUidQueue, &notif, 0) == pdTRUE) {  // tira o bilhetinho
    xSemaphoreTake(notificationsMutex, portMAX_DELAY);
    if (notif.isRemoval) {
      int index = find_notification_index(notif.uid);
      if (index != -1) {
        for (int i = index; i < notificationCount - 1; i++) {
          notifications[i] = notifications[i + 1];
        }
        notificationCount--;
        notificationsUpdatePending = true;
      }
      xSemaphoreGive(notificationsMutex);
      continue;  // era uma remoção: não tem ficha pra criar nem detalhes pra pedir
    }
    int index = find_notification_index(notif.uid);

    if (index != -1) {  // já está na lista? pula
      xSemaphoreGive(notificationsMutex);
      USBSerial.printf("(%lu) [ANCS] Duplicated notification detected | UID: %" PRIu32 "\n", millis(), notif.uid);
      continue;
    }
    int start = (notificationCount == MAX_NOTIFICATIONS) ? MAX_NOTIFICATIONS - 1 : notificationCount;
    for (int i = start; i > 0; i--) {  // empurra as fichas e coloca a nova na posição 0, com os textos vazios
      notifications[i] = notifications[i - 1];
    }
    notifications[0].uid = notif.uid;
    notifications[0].isNew = notif.isNew;
    notifications[0].categoryId = notif.categoryId;
    notifications[0].app[0] = '\0';
    notifications[0].title[0] = '\0';
    notifications[0].message[0] = '\0';
    notifications[0].time[0] = '\0';
    if (notificationCount < MAX_NOTIFICATIONS) {
      notificationCount++;  // conta mais uma (se cabia)
    }
    xSemaphoreGive(notificationsMutex);
    notificationsUpdatePending = true;
    if (notif.isNew) {
      notificationWakePending = true;
    }
    // pede os detalhes pro iPhone
    uint8_t ancsDetailsRequest[] = {
      0,                                    // comando: "me manda os atributos"
      (uint8_t)((notif.uid) & 0xFF),        // UID byte 0: a parte pequena
      (uint8_t)((notif.uid >> 8) & 0xFF),   // byte 1
      (uint8_t)((notif.uid >> 16) & 0xFF),  // byte 2
      (uint8_t)((notif.uid >> 24) & 0xFF),  // byte 3: a parte grande
      0,                                    // atributo: identificador do app
      1, 32, 0,                             // atributo: título, no máximo 32
      3, 64, 0,                             // atributo: mensagem, no máximo 64
      5                                     // atributo: data e horário da notificação
    };
    if (pAncsControlPoint == nullptr) {
      USBSerial.printf("(%lu) [ANCS] Cannot request notification details: Control Point characteristic unavailable\n", millis());
      continue;
    }
    bool ancsDetailsRequestSent = pAncsControlPoint->writeValue(ancsDetailsRequest, sizeof(ancsDetailsRequest), true);
    if (!ancsDetailsRequestSent) {
      USBSerial.printf("(%lu) [ANCS] Failed to request notification details | UID: %" PRIu32 "\n", millis(), notif.uid);
      continue;
    }
  }
}

void update_bluetooth_icon() {
  gfx->fillRect(60, 38, 14, 22, BLACK);               // apaga a área do Bluetooth
  if (iphoneConnHandle != BLE_HS_CONN_HANDLE_NONE) {  // se o bluetooth estiver conectado
    draw_bluetooth_icon(60, 38, colorGreen);
  } else {
    draw_bluetooth_icon(60, 38, colorGrey);
  }
}

void cleanup_ble() {
  iphoneConnHandle = BLE_HS_CONN_HANDLE_NONE;
  bluetoothIconPending = true;
  servicesSearchPending = false;
  pAmsRemoteCommand = nullptr;
  pAncsControlPoint = nullptr;
  trackTitle[0] = '\0';
  trackArtist[0] = '\0';
  isPlaying = false;
  mediaUpdatePending = true;
}

class ServerCallbacks : public NimBLEServerCallbacks {

  void onConnect(NimBLEServer* pServer, NimBLEConnInfo& connInfo) override {
    USBSerial.printf("(%lu) [BLE] Client connected | Address: %s | Handle: %u\n", millis(), connInfo.getIdAddress().toString().c_str(), connInfo.getConnHandle());
    // solicita a atualização dos parâmetros da conexão BLE
    pServer->updateConnParams(connInfo.getConnHandle(), 24, 48, 0, 180);
    // inicia o procedimento de segurança da conexão de forma assíncrona
    if (!NimBLEDevice::startSecurity(connInfo.getConnHandle())) {
      USBSerial.printf("(%lu) [BLE] Failed to initiate security procedure.\n", millis());
    }
  }

  void onDisconnect(NimBLEServer* pServer, NimBLEConnInfo& connInfo, int reason) override {
    USBSerial.printf("(%lu) [BLE] Client disconnected | Reason: %d\n", millis(), reason);
    passkeyHidePending = true;
    cleanup_ble();
    if (settings[SETTING_BLUETOOTH_INDEX].value == 1) {
      // reinicia o advertising somente se o Bluetooth estiver habilitado
      if (NimBLEDevice::startAdvertising()) {
        USBSerial.printf("(%lu) [BLE] Advertising restarted successfully.\n", millis());
      } else {
        USBSerial.printf("(%lu) [BLE] Failed to restart advertising.\n", millis());
      }
    }
  }

  uint32_t onPassKeyDisplay() override {
    passkey = random(100000, 1000000);
    passkeyDisplayPending = true;
    return passkey;
  }

  void onAuthenticationComplete(NimBLEConnInfo& connInfo) override {
    // verifica se a conexão foi criptografada com sucesso
    if (!connInfo.isEncrypted()) {
      USBSerial.printf("(%lu) [BLE] Failed to encrypt connection. Disconnecting client.\n", millis());
      NimBLEDevice::getServer()->disconnect(connInfo.getConnHandle());
      return;
    }
    // armazena o identificador da conexão com o iPhone
    iphoneConnHandle = connInfo.getConnHandle();
    // sinaliza a atualização do ícone e a busca pelos serviços BLE
    bluetoothIconPending = true;
    servicesSearchPending = true;
    passkeyHidePending = true;
    USBSerial.printf("(%lu) [BLE] Connection secured | Address: %s | Handle: %u\n", millis(), connInfo.getIdAddress().toString().c_str(), connInfo.getConnHandle());
  }

} serverCallbacks;

void enable_ble() {
  // etapa 1 = liga o BLE com o nome CYBERWATCH e define as regras de segurança (mostra senha na tela, exige vínculo, autenticação e conexão segura)
  NimBLEDevice::init("CYBERWATCH");
  NimBLEDevice::setSecurityIOCap(BLE_HS_IO_DISPLAY_ONLY);
  NimBLEDevice::setSecurityAuth(true, true, true);

  // etapa 2 = cria o servidor (o "balcão" que vai aceitar as conexões)
  pServer = NimBLEDevice::createServer();

  // etapa 3 = entrega o atendente (callbacks) pro servidor
  pServer->setCallbacks(&serverCallbacks, false);

  // etapa 4 = abre a porta mandando o anúncio pela primeira vez
  NimBLEAdvertising* pAdvertising = NimBLEDevice::getAdvertising();  // letreiro da loja
  NimBLEAdvertisementData advData;                                   // envelope vazio do anúncio principal
  NimBLEAdvertisementData scanData;                                  // envelope vazio do scan response
  advData.setFlags(BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP);
  advData.addData(ANCS_SOLICITATION, sizeof(ANCS_SOLICITATION));
  pAdvertising->setAdvertisementData(advData);
  scanData.setName("CYBERWATCH");
  pAdvertising->setScanResponseData(scanData);
  pAdvertising->start();  // abre a porta, mandando o anúncio.
  USBSerial.printf("(%lu) [BLE] Advertising Started\n", millis());
}

void disable_ble() {
  NimBLEDevice::deinit(false);
  cleanup_ble();
}