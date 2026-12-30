#include "output_layer.h"
#include "network_parameters.h"
#include <math.h>

void computeOutputLayer() {
  // 3. Output layer calculation (logits = Wy + b)
  for (int c = 0; c < NUM_CLASSES; c++) {
    double sum = 0.0;
    for (int h = 0; h < NUM_HIDDEN; h++) {
      sum += hiddenOutput[h] * w2[c][h];
    }
    logits[c] = sum + b2[c];
  }

  // 4. Find zmax (for numerical stability in softmax)
  double zmax = logits[0];
  for (int c = 1; c < NUM_CLASSES; c++) {
    if (logits[c] > zmax) {
      zmax = logits[c];
    }
  }

  // 5. Calculate zMinusMax, expValue, and expSum
  double expSum = 0.0;
  for (int c = 0; c < NUM_CLASSES; c++) {
    zMinusMax[c] = logits[c] - zmax;
    expValue[c] = exp(zMinusMax[c]);
    expSum += expValue[c];
  }

  // 6. Calculate Softmax probabilities
  for (int c = 0; c < NUM_CLASSES; c++) {
    prob[c] = expValue[c] / expSum;
  }
}
