#include "normalization.h"
#include "network_parameters.h"

void normalizeInput() {
  for (int i = 0; i < NUM_INPUTS; i++) {
    x[i] = ((xRaw[i] - offsetVal[i]) * gainVal[i]) + yminVal[i];
  }
}
