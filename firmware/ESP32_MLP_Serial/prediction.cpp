#include "prediction.h"
#include "network_parameters.h"
#include "normalization.h"
#include "hidden_layer.h"
#include "output_layer.h"
#include "performance.h"
#include <Arduino.h>

void computePrediction() {
  predictedClass = 0;
  confidence = prob[0];
  for (int c = 1; c < NUM_CLASSES; c++) {
    if (prob[c] > confidence) {
      confidence = prob[c];
      predictedClass = c;
    }
  }
}

void forwardPassSilent() {
  unsigned long startTime = micros();

  // 1. Normalize input
  normalizeInput();

  // 2. Compute Hidden Layer
  computeHiddenLayer();

  // 3. Compute Output Layer (logits, zMinusMax, expValue, prob)
  computeOutputLayer();

  // 4. Compute Prediction and Confidence
  computePrediction();

  unsigned long endTime = micros();
  updatePerformance(endTime - startTime);
}

void runSingleInference(const InCommand* cmd, OutResult* res) {
  if (!cmd || !res) return;

  for (int i = 0; i < NUM_INPUTS; i++) {
    xRaw[i] = (double)cmd->x[i];
  }

  // =========================================================================
  // TIMED REGION: The forward pass calculation ONLY.
  // Includes:
  //   1. Normalization of raw inputs: xn = (x - offset) * gain + ymin
  //   2. Hidden layer computation: sum = W*x + b, activation = tanh(sum)
  //   3. Output layer computation: logits = W2*y + b2, Softmax with zMinusMax
  //   4. Argmax prediction and confidence extraction
  // Excludes:
  //   Serial reception, ASCII parsing, string formatting, and serial printing.
  // =========================================================================
  unsigned long startTime = micros();

  normalizeInput();
  computeHiddenLayer();
  computeOutputLayer();
  computePrediction();

  unsigned long endTime = micros();
  // =========================================================================
  // END OF TIMED REGION
  // =========================================================================

  res->id = cmd->id;
  res->predicted_class = predictedClass + 1; // 1-based class index (1 to 5)
  res->confidence = confidence;
  for (int c = 0; c < NUM_CLASSES; c++) {
    res->prob[c] = prob[c];
  }
  res->time_us = (uint32_t)(endTime - startTime);
}

void calculate() {
  resetPerformance();

  Serial0.println("\nProcessing...\n");

  forwardPassSilent();

  // Input Normalization Details
  Serial0.println("\n===== INPUT NORMALIZATION =====");
  Serial0.println("Input\tRaw x\t\tNormalized x");
  for (int i = 0; i < NUM_INPUTS; i++) {
    Serial0.printf("x%d\t%.12f\t%.12f\n", i + 1, xRaw[i], x[i]);
  }

  // Hidden Layer Neuron Details
  Serial0.println("\n===== HIDDEN LAYER =====");
  for (int n = 0; n < NUM_HIDDEN; n++) {
    Serial0.printf("Neuron %d | Sum = %.7f | Tanh = %.7f\n", n + 1, hiddenNet[n], hiddenOutput[n]);
  }

  // Full Output Table
  Serial0.println("\n===== FULL OUTPUT TABLE =====");
  Serial0.println("Class\tz = W*y + b\tz - zmax\te(zi-zmax)\tsoftmax(zi)");
  for (int c = 0; c < NUM_CLASSES; c++) {
    Serial0.printf(
      "%s\t%.8f\t%.9f\t%.9f\t%.9f\n",
      classLabel[c],
      logits[c],
      zMinusMax[c],
      expValue[c],
      prob[c]
    );
  }

  // Final Seizure/Non-seizure Prediction
  Serial0.println("\n===== FINAL PREDICTION =====");
  Serial0.printf("Predicted Class = %s\n", classLabel[predictedClass]);
  Serial0.printf("Confidence = %.9f\n", confidence);
  Serial0.printf("Result = %s\n", classLabel[predictedClass]);

  printPerformanceReport();
}
