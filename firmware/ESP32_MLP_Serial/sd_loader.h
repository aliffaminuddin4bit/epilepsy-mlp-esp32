#ifndef SD_LOADER_H
#define SD_LOADER_H

#include "config.h"

// Initialize SD Card
bool initSD();

// Robust CSV read helper
int readDoubles(const char* path, double* array, int maxCount);

// Parameter loaders
bool loadIW();
bool loadB1();
bool loadLW();
bool loadB2();
bool loadNetworkParameters();
bool loadNormalizationParameters();
bool loadFallbackParameters();

#endif // SD_LOADER_H
