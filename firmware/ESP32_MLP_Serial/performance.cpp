#include "performance.h"
#include "network_parameters.h"
#include <SD.h>

// Definitions of the global variables
unsigned long totalInferenceTime = 0;
int totalSamples = 0;

double inferenceTimesMs[500];
double minInferenceTimeMs = 99999999.0;
double maxInferenceTimeMs = 0.0;

// Reset all performance metrics
void resetPerformance() {
  totalInferenceTime = 0;
  totalSamples = 0;
  minInferenceTimeMs = 99999999.0;
  maxInferenceTimeMs = 0.0;
  for (int i = 0; i < 500; i++) {
    inferenceTimesMs[i] = 0.0;
  }
}

// Update stats with a single sample's execution time in microseconds
void updatePerformance(unsigned long inferenceTimeUs) {
  double timeMs = (double)inferenceTimeUs / 1000.0;
  if (totalSamples < 500) {
    inferenceTimesMs[totalSamples] = timeMs;
  }
  totalInferenceTime += inferenceTimeUs;
  totalSamples++;

  if (timeMs < minInferenceTimeMs) {
    minInferenceTimeMs = timeMs;
  }
  if (timeMs > maxInferenceTimeMs) {
    maxInferenceTimeMs = timeMs;
  }
}

// Print standard summary to the Serial monitor
void printPerformanceReport() {
  double avgMs = getAverageInferenceTimeMs();
  double avgUs = avgMs * 1000.0;

  Serial0.println("====================================");
  Serial0.println("PERFORMANCE ANALYSIS");
  Serial0.println("====================================");
  Serial0.printf("Total Samples = %d\n", totalSamples);
  Serial0.printf("Average Inference Time = %f us\n", avgUs);
  Serial0.printf("Average Inference Time = %f ms\n", avgMs);
  Serial0.println("====================================");
}

// Calculate the average inference time in ms
double getAverageInferenceTimeMs() {
  if (totalSamples == 0) return 0.0;
  return ((double)totalInferenceTime / totalSamples) / 1000.0;
}

// Get the minimum inference time in ms
double getMinInferenceTimeMs() {
  if (totalSamples == 0) return 0.0;
  return minInferenceTimeMs;
}

// Get the maximum inference time in ms
double getMaxInferenceTimeMs() {
  if (totalSamples == 0) return 0.0;
  return maxInferenceTimeMs;
}

// Calculate throughput (samples per second)
double getThroughput() {
  double avgMs = getAverageInferenceTimeMs();
  if (avgMs == 0.0) return 0.0;
  return 1000.0 / avgMs;
}

// Writes the collected inference times to a CSV file on the SD card
void writeInferenceTimesCSV(const char* filename) {
  if (!sdReady) {
    Serial0.println("WARNING: SD card not ready. Cannot write inference times.");
    return;
  }

  if (SD.exists(filename)) {
    SD.remove(filename);
  }

  File file = SD.open(filename, FILE_WRITE);
  if (file) {
    file.println("Sample,InferenceTime_ms");
    for (int i = 0; i < totalSamples; i++) {
      file.printf("%d,%.6f\n", i + 1, inferenceTimesMs[i]);
    }
    file.close();
    Serial0.printf("Inference times successfully written to: %s\n", filename);
  } else {
    Serial0.printf("ERROR: Failed to open %s for writing inference times!\n", filename);
  }
}
