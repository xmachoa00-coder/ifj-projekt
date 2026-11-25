#!/bin/bash
GREEN='\033[0;32m'
RED='\033[0;31m'
NC='\033[0m'

echo "======================================================"
echo "   Testing error handling and cleanup functionality   "
echo "======================================================"

# way to the source directory
SRC_DIR="../src"

# Compile the test program
gcc -std=c11 -Wall -Wextra -I"$SRC_DIR" test_error.c "$SRC_DIR/error.c" "$SRC_DIR/cleanup.c" -o test_runner

if [ $? -ne 0 ]; then
    echo -e "${RED}Kompilace selhala!${NC}"
    exit 1
fi

# Define the error codes to test and their expected exit codes
CODES=(1 2 3 4 5 6 7 10 99 0)
EXPECTED_EXITS=(1 2 3 4 5 6 7 10 99 99)

PASSED=0
FAILED=0

for i in "${!CODES[@]}"; do
    CODE="${CODES[$i]}"
    EXPECTED="${EXPECTED_EXITS[$i]}"

    # Run the test program with the current error code and capture stderr
    STDERR_OUTPUT=$(./test_runner "$CODE" 2>&1)
    ACTUAL_EXIT=$?

    echo -n "Test for error code $CODE (Expected exit $EXPECTED)... "

    # Check if the actual exit code matches the expected exit code
    if [ "$ACTUAL_EXIT" -ne "$EXPECTED" ]; then
        echo -e "${RED}FAIL${NC} (Actual exit status $ACTUAL_EXIT, Expected $EXPECTED)"
        FAILED=$((FAILED + 1))
        continue
    fi

    # Check if cleanup_all() was called by looking for the "[CLEANUP OK]" message in stderr
    if ! echo "$STDERR_OUTPUT" | grep -q "\[CLEANUP OK\]"; then
        echo -e "${RED}FAIL${NC} (Cleanup neproběhl!)"
        FAILED=$((FAILED + 1))
        continue
    fi

    # Check if there was any output to stderr
    if [ -z "$STDERR_OUTPUT" ]; then
        echo -e "${RED}FAIL${NC} (Stderr byl prázdný!)"
        FAILED=$((FAILED + 1))
        continue
    fi

    echo -e "${GREEN}OK${NC}"
    PASSED=$((PASSED + 1))
done

# Clean up the test runner
rm -f test_runner

echo "=========================================="
echo -e "Result: ${GREEN}$PASSED passed${NC}, ${RED}$FAILED failed${NC}"
echo "=========================================="

if [ "$FAILED" -eq 0 ]; then
    exit 0
else
    exit 1
fi