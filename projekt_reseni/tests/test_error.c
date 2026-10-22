/*
 * File: test_runner.c
 * Description: Runner for testing error_exit and exit codes.
 */

#include "../src/error.h"
#include "../src/cleanup.h"
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <error_code>\n", argv[0]);
        return 1;
    }

    int code = atoi(argv[1]);

    // Call error_exit with the provided error code and a custom message for ERR_TYPE
    if (code == ERR_TYPE) {
        error_exit((ErrorCode)code, 10, "Custom type error message");
    } else {
        error_exit((ErrorCode)code, 0, NULL);
    }

    return 0; //This line should never be reached after error_exit.
}