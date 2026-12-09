// CyberWatch - Copyright (C) 2026 Giovanna Cardoso Takingami
// Licensed under the GNU GPL v3.0. See the LICENSE file for details.

esp_err_t es8311_codec_init(void) {
  es_handle = es8311_create(I2C_NUM, ES8311_ADDRRES_0);
  ESP_RETURN_ON_FALSE(es_handle, ESP_FAIL, TAG, "es8311 create failed");
  const es8311_clock_config_t es_clk = {
    .mclk_inverted = false,
    .sclk_inverted = false,
    .mclk_from_mclk_pin = true,
    .mclk_frequency = EXAMPLE_SAMPLE_RATE * 256,
    .sample_frequency = EXAMPLE_SAMPLE_RATE
  };

  ESP_ERROR_CHECK(es8311_init(es_handle, &es_clk, ES8311_RESOLUTION_16, ES8311_RESOLUTION_16));
  ESP_RETURN_ON_ERROR(es8311_sample_frequency_config(es_handle, es_clk.mclk_frequency, es_clk.sample_frequency), TAG, "set es8311 sample frequency failed");
  ESP_RETURN_ON_ERROR(es8311_microphone_config(es_handle, false), TAG, "set es8311 microphone failed");

  ESP_RETURN_ON_ERROR(es8311_voice_volume_set(es_handle, EXAMPLE_VOICE_VOLUME, NULL), TAG, "set es8311 volume failed");
  ESP_RETURN_ON_ERROR(es8311_microphone_gain_set(es_handle, EXAMPLE_MIC_GAIN), TAG, "set es8311 microphone gain failed");
  return ESP_OK;
}

void setup_audio() {
  i2s.setPins(I2S_SCLK, I2S_LRCK, I2S_DSDIN, -1, I2S_MCLK);
  if (!i2s.begin(I2S_MODE_STD, EXAMPLE_SAMPLE_RATE, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO, I2S_STD_SLOT_BOTH)) {
    USBSerial.printf("(%lu) [AUDIO] Failed to initialize I2S bus!", millis());
    return;
  }

  pinMode(PA_CTRL, OUTPUT);
  digitalWrite(PA_CTRL, LOW);

  if (es8311_codec_init() != ESP_OK) {
    USBSerial.printf("(%lu) [AUDIO] Failed to initialize ES8311 codec.\n", millis());
  }

  USBSerial.printf("(%lu) [AUDIO] Audio ready", millis());

  float angle = 0;
  for (int i = 0; i < 4800; i++) {
    angle += (2 * PI) * (400 + 1200 * (i / 4800.0)) / EXAMPLE_SAMPLE_RATE;
    int16_t sample = 8000 * sin(angle);
    powerUp[i * 2] = sample;      // lado esquerdo
    powerUp[i * 2 + 1] = sample;  // lado direito
  }
}

void play_power_up() {
  digitalWrite(PA_CTRL, HIGH);
  i2s.write((uint8_t *)powerUp, sizeof(powerUp));
  delay(50);
  digitalWrite(PA_CTRL, LOW);
}

void apply_volume() {
  if (es_handle == nullptr) {
    USBSerial.printf("(%lu) [AUDIO] Cannot apply volume: codec not initialized\n", millis());
    return;
  }
  es8311_voice_volume_set(es_handle, settings[SETTING_VOLUME_INDEX].value, NULL);
}