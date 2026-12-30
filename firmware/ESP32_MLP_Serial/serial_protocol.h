#ifndef SERIAL_PROTOCOL_H
#define SERIAL_PROTOCOL_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#define MAX_LINE_LEN 256
#define PROTOCOL_NUM_INPUTS 8
#define PROTOCOL_NUM_CLASSES 5

#define MSG_READY "READY,MLP-8-25-5"
#define MSG_ERR_LOAD_FAILED "ERR,0,LOAD_FAILED"
#define MSG_ERR_TOO_LONG "ERR,0,TOO_LONG"
#define MSG_ERR_UNKNOWN "ERR,0,UNKNOWN"

typedef enum {
    CMD_TYPE_NONE = 0,
    CMD_TYPE_PING,
    CMD_TYPE_IN,
    CMD_TYPE_ERROR
} CommandType;

typedef struct {
    uint32_t id;
    float x[PROTOCOL_NUM_INPUTS];
} InCommand;

typedef struct {
    uint32_t id;
    int predicted_class; // 1 to 5
    double confidence;
    double prob[PROTOCOL_NUM_CLASSES];
    uint32_t time_us;
} OutResult;

#ifdef __cplusplus
extern "C" {
#endif

// Parses an incoming line buffer.
// Returns CMD_TYPE_PING if "PING" was sent.
// Returns CMD_TYPE_IN and populates in_cmd if "IN,<id>,x1..x8" was valid.
// Returns CMD_TYPE_ERROR and populates err_msg_out with the error string if invalid.
CommandType parse_protocol_line(const char* line, InCommand* in_cmd, char* err_msg_out, size_t err_msg_max);

// Formats an OUT response line using snprintf.
// OUT,<id>,<class 1-5>,<confidence>,<p1>,<p2>,<p3>,<p4>,<p5>,<time_us>
// Confidence and class probabilities are formatted with 9 decimal places.
int format_out_response(char* out_buf, size_t out_buf_len, const OutResult* res);

// Formats an ERR response line using snprintf.
// ERR,<id>,<error_code>
int format_error_response(char* out_buf, size_t out_buf_len, uint32_t id, const char* err_code);

#ifdef __cplusplus
}
#endif

#endif // SERIAL_PROTOCOL_H
