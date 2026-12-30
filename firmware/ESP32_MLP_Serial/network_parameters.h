#ifndef NETWORK_PARAMETERS_H
#define NETWORK_PARAMETERS_H

#include "config.h"

// Global raw and normalized inputs
extern double xRaw[NUM_INPUTS];
extern double x[NUM_INPUTS];

// Dynamically loaded weights and biases
extern double w[NUM_HIDDEN][NUM_INPUTS];
extern double b[NUM_HIDDEN];
extern double w2[NUM_CLASSES][NUM_HIDDEN];
extern double b2[NUM_CLASSES];

// Dynamically loaded normalization parameters
extern double offsetVal[NUM_INPUTS];
extern double gainVal[NUM_INPUTS];
extern double yminVal[NUM_INPUTS];

// Intermediate arrays for storing neural network states
extern double hiddenNet[NUM_HIDDEN];
extern double hiddenOutput[NUM_HIDDEN];
extern double logits[NUM_CLASSES];
extern double zMinusMax[NUM_CLASSES];
extern double expValue[NUM_CLASSES];
extern double prob[NUM_CLASSES];

extern int predictedClass;
extern double confidence;

extern bool sdReady;
extern bool networkReady;

extern const char* classLabel[NUM_CLASSES];

#endif // NETWORK_PARAMETERS_H
