#include "sd_loader.h"
#include "network_parameters.h"
#include <SPI.h>
#include <SD.h>
#include <Arduino.h>

static bool tryMount(int sck, int miso, int mosi, int cs, uint32_t freq) {
  Serial0.printf("LOG,tryMount: SCK=%d, MISO=%d, MOSI=%d, CS=%d, freq=%u\n", sck, miso, mosi, cs, freq);
  SPI.end();
  pinMode(miso, INPUT_PULLUP);
  pinMode(cs, OUTPUT);
  digitalWrite(cs, HIGH);
  SPI.begin(sck, miso, mosi, cs);
  delay(50);
  if (SD.begin(cs, SPI, freq)) {
    Serial0.printf("LOG,SD Mounted! CS=%d, freq=%u\n", cs, freq);
    return true;
  }
  return false;
}

bool initSD() {
  Serial0.println("LOG,Starting initSD()...");

  // Try gen4-ESP32 hardware SPI pins: SCK=12, MISO=13, MOSI=11, CS=10
  if (tryMount(PIN_SPI_SCK, PIN_SPI_MISO, PIN_SPI_MOSI, CS_PIN, 4000000)) {
    sdReady = true;
    return true;
  }
  if (tryMount(PIN_SPI_SCK, PIN_SPI_MISO, PIN_SPI_MOSI, CS_PIN, 400000)) {
    sdReady = true;
    return true;
  }

  sdReady = false;
  Serial0.println("LOG,SD Card Failed to mount on SPI bus.");
  return false;
}

int readDoubles(const char* path, double* array, int maxCount) {
  if (!sdReady) {
    return 0;
  }
  File file = SD.open(path);
  if (!file) {
    Serial0.printf("LOG,ERROR: Cannot open file %s!\n", path);
    return 0;
  }

  int count = 0;
  String buffer = "";

  while (file.available() && count < maxCount) {
    char c = file.read();
    if (c == ',' || c == '\n' || c == '\r' || c == ' ' || c == '\t') {
      if (buffer.length() > 0) {
        array[count++] = strtod(buffer.c_str(), NULL);
        buffer = "";
      }
    } else {
      buffer += c;
    }
  }
  
  if (buffer.length() > 0 && count < maxCount) {
    array[count++] = strtod(buffer.c_str(), NULL);
  }

  file.close();
  return count;
}

bool loadIW() {
  int count = readDoubles(FILE_IW, (double*)w, NUM_HIDDEN * NUM_INPUTS);
  if (count != NUM_HIDDEN * NUM_INPUTS) {
    Serial0.printf("LOG,ERROR: Failed to load %s. Read %d of %d values.\n", FILE_IW, count, NUM_HIDDEN * NUM_INPUTS);
    return false;
  }
  Serial0.printf("LOG,Loaded %s successfully.\n", FILE_IW);
  return true;
}

bool loadB1() {
  int count = readDoubles(FILE_B1, b, NUM_HIDDEN);
  if (count != NUM_HIDDEN) {
    Serial0.printf("LOG,ERROR: Failed to load %s. Read %d of %d values.\n", FILE_B1, count, NUM_HIDDEN);
    return false;
  }
  Serial0.printf("LOG,Loaded %s successfully.\n", FILE_B1);
  return true;
}

bool loadLW() {
  int count = readDoubles(FILE_LW, (double*)w2, NUM_CLASSES * NUM_HIDDEN);
  if (count != NUM_CLASSES * NUM_HIDDEN) {
    Serial0.printf("LOG,ERROR: Failed to load %s. Read %d of %d values.\n", FILE_LW, count, NUM_CLASSES * NUM_HIDDEN);
    return false;
  }
  Serial0.printf("LOG,Loaded %s successfully.\n", FILE_LW);
  return true;
}

bool loadB2() {
  int count = readDoubles(FILE_B2, b2, NUM_CLASSES);
  if (count != NUM_CLASSES) {
    Serial0.printf("LOG,ERROR: Failed to load %s. Read %d of %d values.\n", FILE_B2, count, NUM_CLASSES);
    return false;
  }
  Serial0.printf("LOG,Loaded %s successfully.\n", FILE_B2);
  return true;
}

bool loadNetworkParameters() {
  bool ok = true;
  ok &= loadIW();
  ok &= loadB1();
  ok &= loadLW();
  ok &= loadB2();
  return ok;
}

bool loadNormalizationParameters() {
  bool ok = true;

  int countOffset = readDoubles(FILE_OFFSET, offsetVal, NUM_INPUTS);
  if (countOffset != NUM_INPUTS) {
    Serial0.printf("LOG,ERROR: Failed to load %s. Read %d of %d values.\n", FILE_OFFSET, countOffset, NUM_INPUTS);
    ok = false;
  } else {
    Serial0.printf("LOG,Loaded %s successfully.\n", FILE_OFFSET);
  }

  int countGain = readDoubles(FILE_GAIN, gainVal, NUM_INPUTS);
  if (countGain != NUM_INPUTS) {
    Serial0.printf("LOG,ERROR: Failed to load %s. Read %d of %d values.\n", FILE_GAIN, countGain, NUM_INPUTS);
    ok = false;
  } else {
    Serial0.printf("LOG,Loaded %s successfully.\n", FILE_GAIN);
  }

  int countYmin = readDoubles(FILE_YMIN, yminVal, NUM_INPUTS);
  if (countYmin != NUM_INPUTS) {
    Serial0.printf("LOG,ERROR: Failed to load %s. Read %d of %d values.\n", FILE_YMIN, countYmin, NUM_INPUTS);
    ok = false;
  } else {
    Serial0.printf("LOG,Loaded %s successfully.\n", FILE_YMIN);
  }

  return ok;
}

#include "embedded_parameters.h"

bool loadFallbackParameters() {
  memcpy(w, DEFAULT_IW, sizeof(w));
  memcpy(b, DEFAULT_B1, sizeof(b));
  memcpy(w2, DEFAULT_LW, sizeof(w2));
  memcpy(b2, DEFAULT_B2, sizeof(b2));
  memcpy(offsetVal, DEFAULT_OFFSET, sizeof(offsetVal));
  memcpy(gainVal, DEFAULT_GAIN, sizeof(gainVal));
  memcpy(yminVal, DEFAULT_YMIN, sizeof(yminVal));
  Serial0.println("LOG,Loaded parameters from flash fallback successfully.");
  return true;
}
