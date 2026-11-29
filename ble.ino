// CyberWatch - Copyright (C) 2026 Giovanna Cardoso Takingami
// Licensed under the GNU GPL v3.0. See the LICENSE file for details.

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
    //servicesSearchPending = false;
    //pAmsRemoteCommand = nullptr;
    //pAncsControlPoint = nullptr;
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
    //servicesSearchPending = true;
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