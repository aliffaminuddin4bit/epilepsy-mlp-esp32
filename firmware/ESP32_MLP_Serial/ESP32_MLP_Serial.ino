#include <SPI.h>
#include <SD.h>
#include "config.h"
#include "network_parameters.h"
#include "sd_loader.h"
#include "prediction.h"
#include "serial_protocol.h"

// Non-blocking serial line buffer
static char rxLineBuffer[MAX_LINE_LEN + 2];
static size_t rxLineIndex = 0;
static bool rxLineOverflow = false;

static void processLine(const char* line) {
  InCommand inCmd;
  char errBuf[64];
  CommandType cmd = parse_protocol_line(line, &inCmd, errBuf, sizeof(errBuf));

  if (cmd == CMD_TYPE_PING) {
    Serial0.println(MSG_READY);
  } else if (cmd == CMD_TYPE_IN) {
    if (!networkReady) {
      Serial0.println(MSG_ERR_LOAD_FAILED);
      return;
    }

    OutResult res;
    runSingleInference(&inCmd, &res);

    char outBuf[MAX_LINE_LEN + 1];
    format_out_response(outBuf, sizeof(outBuf), &res);
    Serial0.println(outBuf);
  } else if (cmd == CMD_TYPE_ERROR) {
    Serial0.println(errBuf);
  }
}

void setup() {
  // Retain exact serial port object (Serial0) and baud rate (115200)
  Serial0.begin(115200);
  delay(1000);

  bool sdOk = initSD();
  bool ready = false;
  if (sdOk && sdReady) {
    bool netOk = loadNetworkParameters();
    bool normOk = loadNormalizationParameters();
    if (netOk && normOk) {
      networkReady = true;
      ready = true;
    } else {
      networkReady = false;
    }
  } else {
    // If SD card is not detected or parameters fail to load from SD, fall back to embedded parameters
    Serial0.println("LOG,SD card not ready. Loading parameters from flash fallback...");
    if (loadFallbackParameters()) {
      networkReady = true;
      ready = true;
    } else {
      networkReady = false;
    }
  }

  if (ready) {
    Serial0.println(MSG_READY);
  } else {
    Serial0.println(MSG_ERR_LOAD_FAILED);
  }
}

void loop() {
  // Non-blocking loop reading incoming ASCII lines up to MAX_LINE_LEN (256) chars
  while (Serial0.available() > 0) {
    char c = (char)Serial0.read();
    if (c == '\n') {
      if (rxLineOverflow) {
        Serial0.println(MSG_ERR_TOO_LONG);
        rxLineOverflow = false;
        rxLineIndex = 0;
      } else {
        rxLineBuffer[rxLineIndex] = '\0';
        processLine(rxLineBuffer);
        rxLineIndex = 0;
      }
    } else if (c == '\r') {
      // Ignore carriage return; newline triggers line completion
      continue;
    } else {
      if (rxLineIndex < MAX_LINE_LEN) {
        rxLineBuffer[rxLineIndex++] = c;
      } else {
        rxLineOverflow = true;
      }
    }
  }
}
