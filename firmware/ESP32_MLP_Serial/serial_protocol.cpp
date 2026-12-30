#include "serial_protocol.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>

int format_error_response(char* out_buf, size_t out_buf_len, uint32_t id, const char* err_code) {
    if (!out_buf || out_buf_len == 0) return 0;
    return snprintf(out_buf, out_buf_len, "ERR,%lu,%s", (unsigned long)id, err_code ? err_code : "UNKNOWN");
}

int format_out_response(char* out_buf, size_t out_buf_len, const OutResult* res) {
    if (!out_buf || out_buf_len == 0 || !res) return 0;
    return snprintf(
        out_buf,
        out_buf_len,
        "OUT,%lu,%d,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%lu",
        (unsigned long)res->id,
        res->predicted_class,
        res->confidence,
        res->prob[0],
        res->prob[1],
        res->prob[2],
        res->prob[3],
        res->prob[4],
        (unsigned long)res->time_us
    );
}

CommandType parse_protocol_line(const char* line, InCommand* in_cmd, char* err_msg_out, size_t err_msg_max) {
    if (!line) {
        format_error_response(err_msg_out, err_msg_max, 0, "UNKNOWN");
        return CMD_TYPE_ERROR;
    }

    size_t raw_len = strlen(line);
    if (raw_len > MAX_LINE_LEN) {
        format_error_response(err_msg_out, err_msg_max, 0, "TOO_LONG");
        return CMD_TYPE_ERROR;
    }

    // Strip trailing CR and LF
    char buf[MAX_LINE_LEN + 1];
    size_t clean_len = 0;
    while (clean_len < raw_len && line[clean_len] != '\r' && line[clean_len] != '\n') {
        buf[clean_len] = line[clean_len];
        clean_len++;
    }
    buf[clean_len] = '\0';

    if (clean_len == 0) {
        format_error_response(err_msg_out, err_msg_max, 0, "UNKNOWN");
        return CMD_TYPE_ERROR;
    }

    // Check for PING command
    if (strcmp(buf, "PING") == 0) {
        return CMD_TYPE_PING;
    }

    // Must start with "IN," for sample forward pass
    if (strncmp(buf, "IN,", 3) != 0) {
        format_error_response(err_msg_out, err_msg_max, 0, "UNKNOWN");
        return CMD_TYPE_ERROR;
    }

    const char* p = buf + 3;

    // Parse unsigned integer ID
    while (isspace((unsigned char)*p)) p++;

    if (*p == '\0') {
        format_error_response(err_msg_out, err_msg_max, 0, "BAD_COUNT");
        return CMD_TYPE_ERROR;
    }
    if (*p == '-' || !isdigit((unsigned char)*p)) {
        format_error_response(err_msg_out, err_msg_max, 0, "BAD_VALUE");
        return CMD_TYPE_ERROR;
    }

    char* endptr = NULL;
    unsigned long parsed_id = strtoul(p, &endptr, 10);
    if (endptr == p) {
        format_error_response(err_msg_out, err_msg_max, 0, "BAD_VALUE");
        return CMD_TYPE_ERROR;
    }

    while (isspace((unsigned char)*endptr)) endptr++;

    if (*endptr != ',') {
        if (*endptr == '\0') {
            format_error_response(err_msg_out, err_msg_max, (uint32_t)parsed_id, "BAD_COUNT");
            return CMD_TYPE_ERROR;
        }
        format_error_response(err_msg_out, err_msg_max, 0, "BAD_VALUE");
        return CMD_TYPE_ERROR;
    }

    uint32_t id = (uint32_t)parsed_id;
    if (in_cmd) {
        in_cmd->id = id;
    }

    p = endptr + 1;

    // Parse 8 inputs
    for (int i = 0; i < PROTOCOL_NUM_INPUTS; i++) {
        while (isspace((unsigned char)*p)) p++;

        if (*p == '\0') {
            format_error_response(err_msg_out, err_msg_max, id, "BAD_COUNT");
            return CMD_TYPE_ERROR;
        }

        endptr = NULL;
        float val = strtof(p, &endptr);

        if (endptr == p) {
            format_error_response(err_msg_out, err_msg_max, id, "BAD_VALUE");
            return CMD_TYPE_ERROR;
        }

        while (isspace((unsigned char)*endptr)) endptr++;

        if ((*endptr != ',' && *endptr != '\0') || !isfinite(val)) {
            format_error_response(err_msg_out, err_msg_max, id, "BAD_VALUE");
            return CMD_TYPE_ERROR;
        }

        if (in_cmd) {
            in_cmd->x[i] = val;
        }

        if (i < PROTOCOL_NUM_INPUTS - 1) {
            if (*endptr != ',') {
                format_error_response(err_msg_out, err_msg_max, id, "BAD_COUNT");
                return CMD_TYPE_ERROR;
            }
            p = endptr + 1;
        } else {
            // 8th value must conclude with end of string
            if (*endptr != '\0') {
                format_error_response(err_msg_out, err_msg_max, id, "BAD_COUNT");
                return CMD_TYPE_ERROR;
            }
        }
    }

    return CMD_TYPE_IN;
}
