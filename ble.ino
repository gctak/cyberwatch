// CyberWatch - Copyright (C) 2026 Giovanna Cardoso Takingami
// Licensed under the GNU GPL v3.0. See the LICENSE file for details.

static NimBLEUUID amsServiceUUID("89D3502B-0F36-433A-8EF4-C502AD55F8DC");
static NimBLEUUID amsRemoteCommandUUID("9B3C81D8-57B1-4A8A-B8DF-0E56F7CA51C2");
static NimBLEUUID amsEntityUpdateUUID("2F7CABCE-808D-411F-9A0C-BB92BA96C102");

const uint8_t AMS_TRACK_REQUEST[] = { 2, 0, 2 };  // solicita o artista e o título da música atual
const uint8_t AMS_PLAYER_REQUEST[] = { 0, 1 };    // solicita as informações de reprodução de mídia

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

// Copia um texto do AMS (UTF-8) pra caixa: tira os acentos, ignora símbolos que a fonte
// não tem, para no "•" e tira os espaços do final. Nunca passa do tamanho da caixa.
void copy_ams_text(char* dest, const uint8_t* text, size_t textLength) {
  size_t writeIndex = 0;
  for (size_t readIndex = 0; (readIndex < textLength) && (writeIndex < (TRACK_TEXT_SIZE - 1)); readIndex++) {
    if (text[readIndex] == 0xC3) {
      if (readIndex + 1 >= textLength) {  // o acento chegou cortado: não tem o segundo byte
        break;
      }
      dest[writeIndex] = remove_accent(text[readIndex + 1]);
      readIndex += 1;
    } else if ((text[readIndex] == 0xE2) && (readIndex + 2 < textLength) && (text[readIndex + 1] == 0x80) && (text[readIndex + 2] == 0xA2)) {
      break;
    } else if (text[readIndex] >= 0x80) {  // "•": o resto é informação extra do app (ex.: "• Vídeo disponível")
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

void on_ams_entity_update(NimBLERemoteCharacteristic* pChar, uint8_t* pData, size_t length, bool isNotify) {
  if (length < 3) {
    USBSerial.printf("(%lu) [AMS] Invalid Entity Update: payload too short (%zu bytes).\n", millis(), length);
    return;
  }
  uint8_t entity = pData[0];
  uint8_t attribute = pData[1];
  size_t valueLength = length - 3;

  if (entity == 2 && attribute == 2) {
    copy_ams_text(trackTitle, pData + 3, valueLength);
  } else if (entity == 2 && attribute == 0) {
    copy_ams_text(trackArtist, pData + 3, valueLength);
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
  if(!amsCommandSent) {
    USBSerial.printf("(%lu) [AMS] Failed to sendo remote command: %u\n", millis(), command);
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

class ServerCallbacks : public NimBLEServerCallbacks {

  void onConnect(NimBLEServer* pServer, NimBLEConnInfo& connInfo) override {
    USBSerial.printf("(%lu) BLE client connected | Address: %s | Handle: %u\n", millis(), connInfo.getIdAddress().toString().c_str(), connInfo.getConnHandle());
    pServer->updateConnParams(connInfo.getConnHandle(), 24, 48, 0, 180);
    NimBLEDevice::startSecurity(connInfo.getConnHandle());  // pede ao iPhone para iniciar o pareamento (não espera; o resultado chega no onAuthenticationComplete)
  }

  void onDisconnect(NimBLEServer* pServer, NimBLEConnInfo& connInfo, int reason) override {
    USBSerial.printf("(%lu) Client disconnected - start advertising\n", millis());
    iphoneConnHandle = BLE_HS_CONN_HANDLE_NONE;
    bluetoothIconPending = true;
    servicesSearchPending = false;
    pAmsRemoteCommand = nullptr;
    //pAncsControlPoint = nullptr;
    trackTitle[0] = '\0';
    trackArtist[0] = '\0';
    isPlaying = false;
    mediaUpdatePending = true;
    NimBLEDevice::startAdvertising();
  }

  uint32_t onPassKeyDisplay() override {
    uint32_t passkey = random(100000, 1000000);
    USBSerial.printf("Passkey: %06" PRIu32 "\n", passkey);
    return passkey;
  }

  void onAuthenticationComplete(NimBLEConnInfo& connInfo) override {
    /** Check that encryption was successful, if not we disconnect the client */
    if (!connInfo.isEncrypted()) {
      NimBLEDevice::getServer()->disconnect(connInfo.getConnHandle());
      USBSerial.printf("Encrypt connection failed - disconnecting client\n");
      return;
    }
    iphoneConnHandle = connInfo.getConnHandle();
    bluetoothIconPending = true;
    servicesSearchPending = true;
    USBSerial.printf("(%lu) Secured connection to: %s\n", millis(), connInfo.getIdAddress().toString().c_str());
  }

} serverCallbacks;

void setup_ble() {
  //ancsUidQueue = xQueueCreate(16, sizeof(AncsNotification));

  // etapa 1 = liga o BLE com o nome CYBERWATCH e define as regras de segurança (mostra senha na tela, exige vínculo, autenticação e conexão segura)
  NimBLEDevice::init("CYBERWATCH");
  NimBLEDevice::setSecurityIOCap(BLE_HS_IO_DISPLAY_ONLY);
  NimBLEDevice::setSecurityAuth(true, true, true);

  // etapa 2 = cria o servidor (o "balcão" que vai aceitar as conexões)
  pServer = NimBLEDevice::createServer();

  // etapa 3 = entrega o atendente (callbacks) pro servidor
  pServer->setCallbacks(&serverCallbacks);

  // etapa 4 = abre a porta mandando o anúncio pela primeira vez
  NimBLEAdvertising* pAdvertising = NimBLEDevice::getAdvertising();  // letreiro da loja
  pAdvertising->setName("CYBERWATCH");                               // escreve o nome no letreiro
  pAdvertising->enableScanResponse(true);                            // espaço extra de informações que não couberam no anúncio principal
  pAdvertising->start();                                             // abre a porta, mandando o anúncio.
  USBSerial.printf("(%lu) Advertising Started\n", millis());
}
