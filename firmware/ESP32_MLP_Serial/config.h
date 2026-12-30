#ifndef CONFIG_H
#define CONFIG_H

// SPI Pin Definitions for 4D Systems gen4-ESP32
#define CS_PIN 10
#define PIN_SPI_SCK 12
#define PIN_SPI_MISO 13
#define PIN_SPI_MOSI 11

// Network Dimensions
#define NUM_INPUTS 8
#define NUM_HIDDEN 25
#define NUM_CLASSES 5

// SD File Paths
#define FILE_IW "/IW.csv"
#define FILE_B1 "/b1.csv"
#define FILE_LW "/LW.csv"
#define FILE_B2 "/b2.csv"
#define FILE_OFFSET "/offset.csv"
#define FILE_GAIN "/gain.csv"
#define FILE_YMIN "/ymin.csv"
#define FILE_DATASET "/dataset.txt"
#define FILE_INPUT "/input.txt"
#define FILE_VALIDATION "/VALIDATION_SAMPLE_1_TO_10.csv"
#define FILE_OUTPUT "/OUTPUT_6_ESP32.csv"

// Mode 1 Output Files
#define FILE_M1_OUTPUT "/1_Output_Manual.csv"
#define FILE_M1_TIME "/1_Inference_Time.csv"
#define FILE_M1_REPORT "/1_Implementation_Complexity.txt"

// Mode 2 Output Files
#define FILE_M2_OUTPUT "/2_Output_Sample_1_to_10.csv"
#define FILE_M2_TIME "/2_Inference_Time.csv"
#define FILE_M2_REPORT "/2_Implementation_Complexity.txt"

// Mode 3 Output Files
#define FILE_M3_OUTPUT "/3_Output_Sample_500.csv"
#define FILE_M3_TIME "/3_Inference_Time.csv"
#define FILE_M3_REPORT "/3_Implementation_Complexity.txt"

#endif // CONFIG_H
