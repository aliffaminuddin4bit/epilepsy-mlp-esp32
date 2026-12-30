#include "hidden_layer.h"
#include "network_parameters.h"
#include <math.h>

void computeHiddenLayer() {
  for (int n = 0; n < NUM_HIDDEN; n++) {
    double sum = 0.0;
    for (int i = 0; i < NUM_INPUTS; i++) {
      sum += x[i] * w[n][i];
    }
    hiddenNet[n] = sum + b[n];
    hiddenOutput[n] = tanh(hiddenNet[n]);
  }
}
