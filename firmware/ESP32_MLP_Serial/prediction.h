#ifndef PREDICTION_H
#define PREDICTION_H

#include "serial_protocol.h"

// Compute predicted class and confidence from probabilities
void computePrediction();

// Run silent forward pass (normalize, hidden layer, output layer, predict) and track performance
void forwardPassSilent();

// Perform validation reporting for Mode 1 (Verbose Manual Mode)
void calculate();

// Run one forward pass for live serial mode and measure timing around forward pass only
void runSingleInference(const InCommand* cmd, OutResult* res);

#endif // PREDICTION_H
