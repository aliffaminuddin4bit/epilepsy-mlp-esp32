# Epilepsy detection on an ESP32-S3

A small neural network that sorts EEG recordings into five classes, including seizure activity, running on a microcontroller. I trained it in MATLAB, wrote the inference in C++, and built a web dashboard to test the board live over USB.

This was my final year project for the Bachelor of Electronics Engineering Technology (Industrial Electronics) at Universiti Teknikal Malaysia Melaka (UTeM), 2026.

**[Open the live dashboard](https://aliffaminuddin4bit.github.io/epilepsy-mlp-esp32/dashboard/)**

![Results page of the dashboard, with the confusion matrix and accuracy scores](docs/images/dashboard_results.png)

## Results

| Measure | All 500 segments | Unseen segments |
| --- | --- | --- |
| Accuracy, five classes | 80.8% | 72.8% |
| Seizure sensitivity | 97.0% | 95.0% |
| Seizure specificity | 99.5% | 98.9% |

The "all 500" column tests the deployed network and includes segments it was trained on. The "unseen" column estimates how the same design does on new data, using 5-fold cross-validation repeated 10 times.

- The ESP32-S3 predicts the same class as MATLAB on all 500 segments.
- One forward pass takes 0.795 ms on average at 240 MHz.
- Most mistakes are between Z3 and Z4, the two seizure-free classes recorded from people with epilepsy.

![Seizure ROC curve](docs/images/Seizure_ROC_Curve.png)

## How it works

```mermaid
flowchart LR
    A[EEG segment] --> B[Wavelet transform<br/>8 sub-bands]
    B --> C[Standard deviation<br/>of each band]
    C --> D[Normalise]
    D --> E[25 tanh neurons]
    E --> F[Softmax<br/>5 classes]
    subgraph MATLAB
        B
        C
    end
    subgraph ESP32-S3
        D
        E
        F
    end
```

The network is an 8-25-5 multilayer perceptron with 355 weights and biases. The data is the Bonn University EEG dataset: 500 single-channel segments of 23.6 s, 100 per class.

| Class | Recording |
| --- | --- |
| Z1, Z2 | Healthy volunteers |
| Z3, Z4 | People with epilepsy, between seizures |
| Z5 | People with epilepsy, during a seizure |

## A bug worth mentioning

An earlier version of the firmware reset in a loop as soon as it opened the SD card. The crash address pointed at the cache error handler. The cause was the SPI pins: I had used GPIO 35 to 37, which this ESP32-S3 module already uses for its PSRAM. Moving SPI to GPIO 10 to 13 fixed it. The network parameters are now also stored in flash, so the board works without an SD card.

## Try it

### Dashboard

Open the [live version](https://aliffaminuddin4bit.github.io/epilepsy-mlp-esp32/dashboard/), or [`dashboard/index.html`](dashboard/index.html) from a copy of this repo. The trained network runs in the page, so you can pick a recorded segment and see the prediction without any hardware. It loads Chart.js and fonts from the internet.

To connect a real board, serve the page locally and open it in desktop Chrome or Edge:

```
cd dashboard
python -m http.server 8000
```

Then go to `http://localhost:8000` and choose **Connect ESP32**.

### Firmware

Open [`firmware/ESP32_MLP_Serial`](firmware/ESP32_MLP_Serial) in the Arduino IDE. I used a 4D Systems gen4-ESP32 (ESP32-S3R8N16) with the `esp32` board package 3.3.12. The serial port runs at 115200 baud:

```
PING                          -> READY,MLP-8-25-5
IN,<id>,x1,...,x8             -> OUT,<id>,<class>,<confidence>,p1,...,p5,<time_us>
```

### Tests without a board

The network and the serial protocol also compile on a PC. From the repo root:

```
g++ -Ifirmware/ESP32_MLP_Serial firmware/pc_test/pc_test_runner.cpp firmware/ESP32_MLP_Serial/serial_protocol.cpp firmware/ESP32_MLP_Serial/network_parameters.cpp firmware/ESP32_MLP_Serial/normalization.cpp firmware/ESP32_MLP_Serial/hidden_layer.cpp firmware/ESP32_MLP_Serial/output_layer.cpp -o pc_test
./pc_test firmware/pc_test/params
```

### MATLAB analysis

Run these from the `matlab` folder. None of them needs the Deep Learning Toolbox.

| Script | What it does |
| --- | --- |
| `prediction_comparison.m` | Compares MATLAB and ESP32 predictions |
| `error_metrics.m` | Measures the difference between their Softmax outputs |
| `classification_performance.m` | Accuracy, precision, recall and confusion matrix |
| `cross_validation.m` | Estimates accuracy on unseen segments |

## Compared with an FPGA

A separate UTeM project put the same trained network on an FPGA [2]. I emulated its number format to see where the two differ. With 16-bit fixed-point numbers alone, 498 of 500 predictions match MATLAB. Adding the FPGA's simplified tanh and exponential functions lowers that to 449.

![Dashboard page comparing the ESP32-S3 with the FPGA](docs/images/dashboard_fpga.png)

## Limits

- Feature extraction still runs in MATLAB, so the board does not process raw EEG yet.
- The dataset is small and has one channel.
- I did not measure the power consumption.
- This is a student project, not a medical device.

## Credits

The original feature extraction and training script was written by several people, including my supervisor, so it is not included here. This repo has the trained parameters, the extracted features and my own work built on them.

1. R. G. Andrzejak et al., "Indications of nonlinear deterministic and finite-dimensional structures in time series of brain electrical activity," *Physical Review E*, vol. 64, 061907, 2001. (Bonn EEG dataset)
2. M. Y. A. Jumaat, *FPGA-Based Implementation of a Multilayer Perceptron for Epilepsy Detection*, bachelor's degree project report, UTeM, 2026.
