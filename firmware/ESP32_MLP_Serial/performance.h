#ifndef PERFORMANCE_H
#define PERFORMANCE_H

#include <Arduino.h>

// Existing global tracking variables
extern unsigned long totalInferenceTime;
extern int totalSamples;

// Extended global variables for tracking detailed inference times
extern double inferenceTimesMs[500];
extern double minInferenceTimeMs;
extern double maxInferenceTimeMs;

// Reset profiling counters
void resetPerformance();

// Update profiling counters with latest inference time (in microseconds)
void updatePerformance(unsigned long inferenceTimeUs);

// Output average performance report to Serial
void printPerformanceReport();

// Getters for processed speed metrics
double getAverageInferenceTimeMs();
double getMinInferenceTimeMs();
double getMaxInferenceTimeMs();
double getThroughput();

// Writes the collected inference times to a CSV file on the SD card
void writeInferenceTimesCSV(const char* filename);

#endif // PERFORMANCE_H
