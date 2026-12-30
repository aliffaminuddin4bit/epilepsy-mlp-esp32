#include "network_parameters.h"

// Definition of global raw and normalized inputs
double xRaw[NUM_INPUTS];
double x[NUM_INPUTS];

// Definition of dynamically loaded weights and biases
double w[NUM_HIDDEN][NUM_INPUTS];
double b[NUM_HIDDEN];
double w2[NUM_CLASSES][NUM_HIDDEN];
double b2[NUM_CLASSES];

// Definition of dynamically loaded normalization parameters
double offsetVal[NUM_INPUTS];
double gainVal[NUM_INPUTS];
double yminVal[NUM_INPUTS];

// Definition of intermediate arrays for storing neural network states
double hiddenNet[NUM_HIDDEN];
double hiddenOutput[NUM_HIDDEN];
double logits[NUM_CLASSES];
double zMinusMax[NUM_CLASSES];
double expValue[NUM_CLASSES];
double prob[NUM_CLASSES];

int predictedClass = 0;
double confidence = 0.0;

bool sdReady = false;
bool networkReady = false;

const char* classLabel[NUM_CLASSES] = {
  "Z1", "Z2", "Z3", "Z4", "Z5"
};
