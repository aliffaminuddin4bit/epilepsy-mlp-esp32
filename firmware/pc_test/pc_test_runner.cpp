#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <chrono>

#include "serial_protocol.h"
#include "network_parameters.h"
#include "normalization.h"
#include "hidden_layer.h"
#include "output_layer.h"

// Helper to read doubles from CSV file on PC
static int readDoublesFromFile(const char* path, double* array, int maxCount) {
    FILE* f = fopen(path, "r");
    if (!f) {
        printf("ERROR: Cannot open %s\n", path);
        return 0;
    }

    int count = 0;
    char buffer[128];
    int bufIndex = 0;

    int c;
    while ((c = fgetc(f)) != EOF && count < maxCount) {
        if (c == ',' || c == '\n' || c == '\r' || c == ' ' || c == '\t') {
            if (bufIndex > 0) {
                buffer[bufIndex] = '\0';
                array[count++] = strtod(buffer, NULL);
                bufIndex = 0;
            }
        } else {
            if (bufIndex < (int)sizeof(buffer) - 1) {
                buffer[bufIndex++] = (char)c;
            }
        }
    }
    if (bufIndex > 0 && count < maxCount) {
        buffer[bufIndex] = '\0';
        array[count++] = strtod(buffer, NULL);
    }

    fclose(f);
    return count;
}

static bool loadParametersFromFolder(const char* dir) {
    char path[512];

    snprintf(path, sizeof(path), "%s/IW.csv", dir);
    if (readDoublesFromFile(path, (double*)w, NUM_HIDDEN * NUM_INPUTS) != NUM_HIDDEN * NUM_INPUTS) return false;

    snprintf(path, sizeof(path), "%s/b1.csv", dir);
    if (readDoublesFromFile(path, b, NUM_HIDDEN) != NUM_HIDDEN) return false;

    snprintf(path, sizeof(path), "%s/LW.csv", dir);
    if (readDoublesFromFile(path, (double*)w2, NUM_CLASSES * NUM_HIDDEN) != NUM_CLASSES * NUM_HIDDEN) return false;

    snprintf(path, sizeof(path), "%s/b2.csv", dir);
    if (readDoublesFromFile(path, b2, NUM_CLASSES) != NUM_CLASSES) return false;

    snprintf(path, sizeof(path), "%s/offset.csv", dir);
    if (readDoublesFromFile(path, offsetVal, NUM_INPUTS) != NUM_INPUTS) return false;

    snprintf(path, sizeof(path), "%s/gain.csv", dir);
    if (readDoublesFromFile(path, gainVal, NUM_INPUTS) != NUM_INPUTS) return false;

    snprintf(path, sizeof(path), "%s/ymin.csv", dir);
    if (readDoublesFromFile(path, yminVal, NUM_INPUTS) != NUM_INPUTS) return false;

    return true;
}

static void computePrediction() {
    predictedClass = 0;
    confidence = prob[0];
    for (int c = 1; c < NUM_CLASSES; c++) {
        if (prob[c] > confidence) {
            confidence = prob[c];
            predictedClass = c;
        }
    }
}

static void runPcForwardPass(const InCommand* cmd, OutResult* res) {
    for (int i = 0; i < NUM_INPUTS; i++) {
        xRaw[i] = (double)cmd->x[i];
    }

    // =========================================================================
    // TIMED REGION: The forward pass calculation ONLY.
    // (normalisation, hidden layer, output layer, Softmax, argmax prediction)
    // =========================================================================
    auto tStart = std::chrono::high_resolution_clock::now();

    normalizeInput();
    computeHiddenLayer();
    computeOutputLayer();
    computePrediction();

    auto tEnd = std::chrono::high_resolution_clock::now();
    // =========================================================================
    // END OF TIMED REGION
    // =========================================================================

    uint32_t elapsed_us = (uint32_t)std::chrono::duration_cast<std::chrono::microseconds>(tEnd - tStart).count();

    res->id = cmd->id;
    res->predicted_class = predictedClass + 1;
    res->confidence = confidence;
    for (int c = 0; c < NUM_CLASSES; c++) {
        res->prob[c] = prob[c];
    }
    res->time_us = elapsed_us;
}

int main(int argc, char** argv) {
    const char* paramsDir = (argc > 1) ? argv[1] : "test_params";
    printf("Loading parameters from: %s\n", paramsDir);

    if (!loadParametersFromFolder(paramsDir)) {
        printf("FAILED to load parameter CSV files from %s!\n", paramsDir);
        return 1;
    }
    printf("Parameters loaded successfully.\n\n");

    int failedTests = 0;

    printf("====================================================\n");
    printf("RUNNING TEST T1: Protocol & Forward-Pass Precision\n");
    printf("====================================================\n");

    // Sample 1
    const char* line1 = "IN,1,15.523,9.5639,12.582,16.978,21.987,18.489,10.131,4.1957";
    InCommand cmd1;
    char errBuf1[64];
    CommandType t1_1 = parse_protocol_line(line1, &cmd1, errBuf1, sizeof(errBuf1));
    if (t1_1 != CMD_TYPE_IN) {
        printf("T1 FAIL: Line 1 failed parsing: %s\n", errBuf1);
        failedTests++;
    } else {
        OutResult res1;
        runPcForwardPass(&cmd1, &res1);

        char outLine1[256];
        format_out_response(outLine1, sizeof(outLine1), &res1);
        printf("Line 1 Output: %s\n", outLine1);

        int exp_class1 = 1;
        double exp_p1[5] = {0.656512813, 0.190735269, 0.070706969, 0.081915036, 0.000129912};
        double exp_conf1 = 0.656512813;

        bool ok1 = true;
        if (res1.predicted_class != exp_class1) {
            printf("  Class mismatch: got %d, expected %d\n", res1.predicted_class, exp_class1);
            ok1 = false;
        }
        double conf_diff = fabs(res1.confidence - exp_conf1);
        if (conf_diff >= 1e-6) {
            printf("  Confidence diff too large: %.10f (diff: %.2e)\n", res1.confidence, conf_diff);
            ok1 = false;
        }
        for (int c = 0; c < 5; c++) {
            double p_diff = fabs(res1.prob[c] - exp_p1[c]);
            if (p_diff >= 1e-6) {
                printf("  p%d diff too large: got %.10f, expected %.10f, diff: %.2e\n", c + 1, res1.prob[c], exp_p1[c], p_diff);
                ok1 = false;
            } else {
                printf("  p%d: got %.9f, expected %.9f, diff: %.2e (PASS)\n", c + 1, res1.prob[c], exp_p1[c], p_diff);
            }
        }
        if (ok1) {
            printf("Sample 1: PASS (all diffs < 1e-6)\n\n");
        } else {
            printf("Sample 1: FAIL\n\n");
            failedTests++;
        }
    }

    // Sample 2
    const char* line2 = "IN,2,16.238,6.9481,16.997,16.363,25.067,25.343,13.698,5.4901";
    InCommand cmd2;
    char errBuf2[64];
    CommandType t1_2 = parse_protocol_line(line2, &cmd2, errBuf2, sizeof(errBuf2));
    if (t1_2 != CMD_TYPE_IN) {
        printf("T1 FAIL: Line 2 failed parsing: %s\n", errBuf2);
        failedTests++;
    } else {
        OutResult res2;
        runPcForwardPass(&cmd2, &res2);

        char outLine2[256];
        format_out_response(outLine2, sizeof(outLine2), &res2);
        printf("Line 2 Output: %s\n", outLine2);

        int exp_class2 = 2;
        double exp_p2[5] = {0.355224582, 0.584450628, 0.022847894, 0.036871782, 0.000605114};
        double exp_conf2 = 0.584450628;

        bool ok2 = true;
        if (res2.predicted_class != exp_class2) {
            printf("  Class mismatch: got %d, expected %d\n", res2.predicted_class, exp_class2);
            ok2 = false;
        }
        double conf_diff = fabs(res2.confidence - exp_conf2);
        if (conf_diff >= 1e-6) {
            printf("  Confidence diff too large: %.10f (diff: %.2e)\n", res2.confidence, conf_diff);
            ok2 = false;
        }
        for (int c = 0; c < 5; c++) {
            double p_diff = fabs(res2.prob[c] - exp_p2[c]);
            if (p_diff >= 1e-6) {
                printf("  p%d diff too large: got %.10f, expected %.10f, diff: %.2e\n", c + 1, res2.prob[c], exp_p2[c], p_diff);
                ok2 = false;
            } else {
                printf("  p%d: got %.9f, expected %.9f, diff: %.2e (PASS)\n", c + 1, res2.prob[c], exp_p2[c], p_diff);
            }
        }
        if (ok2) {
            printf("Sample 2: PASS (all diffs < 1e-6)\n\n");
        } else {
            printf("Sample 2: FAIL\n\n");
            failedTests++;
        }
    }

    printf("====================================================\n");
    printf("RUNNING TEST T2: Error Handling & Robustness\n");
    printf("====================================================\n");

    struct TestCase {
        const char* description;
        const char* input;
        const char* expected_output;
    };

    char longLine[320];
    memset(longLine, 'A', 310);
    longLine[310] = '\0';

    TestCase cases[] = {
        {"PING command", "PING", "READY,MLP-8-25-5"},
        {"PING with CRLF", "PING\r\n", "READY,MLP-8-25-5"},
        {"Wrong number of values (7 values)", "IN,42,1.1,2.2,3.3,4.4,5.5,6.6,7.7", "ERR,42,BAD_COUNT"},
        {"Wrong number of values (9 values)", "IN,42,1,2,3,4,5,6,7,8,9", "ERR,42,BAD_COUNT"},
        {"Non-numeric value (text)", "IN,42,1.1,text,3.3,4.4,5.5,6.6,7.7,8.8", "ERR,42,BAD_VALUE"},
        {"Non-numeric value (trailing text on number)", "IN,42,1.1,2.2abc,3.3,4.4,5.5,6.6,7.7,8.8", "ERR,42,BAD_VALUE"},
        {"Non-finite value (NaN)", "IN,42,1.1,NaN,3.3,4.4,5.5,6.6,7.7,8.8", "ERR,42,BAD_VALUE"},
        {"Non-finite value (Infinity)", "IN,42,1.1,inf,3.3,4.4,5.5,6.6,7.7,8.8", "ERR,42,BAD_VALUE"},
        {"Line longer than 256 characters (310 chars)", longLine, "ERR,0,TOO_LONG"},
        {"Unknown command", "HELLO_WORLD", "ERR,0,UNKNOWN"},
        {"Empty command", "", "ERR,0,UNKNOWN"},
        {"CRLF on valid IN command", "IN,10,15.523,9.5639,12.582,16.978,21.987,18.489,10.131,4.1957\r\n", "OUT,10,"},
        {"CRLF on BAD_COUNT command", "IN,5,1.1,2.2\r\n", "ERR,5,BAD_COUNT"},
        {"CRLF on BAD_VALUE command", "IN,5,1.1,bad,3,4,5,6,7,8\r\n", "ERR,5,BAD_VALUE"}
    };

    int numCases = sizeof(cases) / sizeof(cases[0]);
    for (int i = 0; i < numCases; i++) {
        InCommand cmd;
        char errBuf[128];
        CommandType ct = parse_protocol_line(cases[i].input, &cmd, errBuf, sizeof(errBuf));

        char actual[256];
        if (ct == CMD_TYPE_PING) {
            snprintf(actual, sizeof(actual), "%s", MSG_READY);
        } else if (ct == CMD_TYPE_IN) {
            OutResult res;
            runPcForwardPass(&cmd, &res);
            format_out_response(actual, sizeof(actual), &res);
        } else {
            snprintf(actual, sizeof(actual), "%s", errBuf);
        }

        bool match = false;
        if (strncmp(cases[i].expected_output, "OUT,", 4) == 0) {
            match = (strncmp(actual, cases[i].expected_output, strlen(cases[i].expected_output)) == 0);
        } else {
            match = (strcmp(actual, cases[i].expected_output) == 0);
        }

        if (match) {
            printf("[PASS] %s -> %s\n", cases[i].description, actual);
        } else {
            printf("[FAIL] %s: Expected '%s', got '%s'\n", cases[i].description, cases[i].expected_output, actual);
            failedTests++;
        }
    }

    printf("\n====================================================\n");
    if (failedTests == 0) {
        printf("ALL TESTS PASSED (T1 and T2: 100%% SUCCESS)\n");
    } else {
        printf("TOTAL FAILURES: %d\n", failedTests);
    }
    printf("====================================================\n");

    return failedTests;
}
