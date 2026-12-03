#include "includes.h"

static int is_ascii_alnum(unsigned char c) {
    return (c >= 'A' && c <= 'Z') ||
           (c >= 'a' && c <= 'z') ||
           (c >= '0' && c <= '9');
}

int valid_port(const char *port) {
    if (port == NULL || *port == '\0') {
        return 0;
    }

    for (int i = 0; port[i] != '\0'; i++) {
        if (port[i] < '0' || port[i] > '9') {
            return 0;
        }
    }

    long value = strtol(port, NULL, 10);

    if (value < 1 || value > 65535) {
        return 0;
    }

    return 1;
}

int valid_uid(const char *uid) {
    int len = strlen(uid);

    if (len != 6) {
        return 0;
    }

    // Only digits
    for (int i = 0; i < len; i++) {
        if (uid[i] < '0' || uid[i] > '9') {
            return 0;
        }
    }

    return 1;
}

int valid_password(const char *password) {
    if (strlen(password) != 8) {
        return 0;
    }

    // Only letters, digits, '-' and '_'
    for (int i = 0; i < 8; i++) {
        if (!is_ascii_alnum((unsigned char)password[i])) {
            return 0;
        }
    }

    return 1;
}

int valid_filename(const char *filename) {
    int len = strlen(filename);

    // Maximum 24 characters
    if (len > 24) {
        return 0;
    }

    // Find the dot
    const char *dot = strrchr(filename, '.');
    if (dot == NULL) {
        return 0;
    }
    if (dot == filename) {
        return 0;
    }

    // Extension must have exactly 3 characters
    if (strlen(dot + 1) != 3) {
        return 0;
    }

    // Check filename base
    for (const char *p = filename; p < dot; p++) {
        if (!is_ascii_alnum((unsigned char)*p) && *p != '-' && *p != '_') {
            return 0;
        }
    }

    // Check extension
    for (const char *p = dot + 1; *p != '\0'; p++) {
        if (!is_ascii_alnum((unsigned char)*p)) {
            return 0;
        }
    }

    return 1;
}

int valid_label(const char *label) {
    int len = strlen(label);

    // Length must be between 1 and 20
    if (len < 1 || len > 20) {
        return 0;
    }

    // Only letters, digits, '-' and '_'
    for (int i = 0; i < len; i++) {
        if (!is_ascii_alnum((unsigned char)label[i]) && label[i] != '-' && label[i] != '_') {
            return 0;
        }
    }

    return 1;
}

bool is_file_published(const char *filename, const char *uid, const char *dsip, const char *dsport, int *fd) {
    char msg[128];
    char response[128];

    snprintf(msg, sizeof(msg), "WHR %s %s\n", filename, uid);

    if (send_receive_udp(fd, dsip, dsport, msg, response, sizeof(response)) != 0) {
        return false;
    }

    return strncmp(response, "RWH OK ", 7) == 0;
}