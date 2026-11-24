#!/bin/bash

# ==============================================================================
# File: tests/test_semantic.sh
# Description: Automated test runner for semantic analysis (test_semantic.c)
# Author: Adéla Machová (xmachoa00)
# ==============================================================================

# Executable binary produced by Makefile inside the tests folder
TEST_BINARY="./test_runner_semantic"
SRC_DIR="../src"

# --- COLOR DEFINITIONS FOR TERMINAL OUTPUT ---
GREEN='\033[0;32m'
RED='\033[0;31m'
NC='\033[0m' # No Color

echo "=========================================="
echo "   Running Semantic Analysis Test Suite   "
echo "=========================================="

# Compile
gcc -std=c11 -Wall -Wextra -I"$SRC_DIR" test_semantic.c "$SRC_DIR/semantic.c" "$SRC_DIR/error.c" "$SRC_DIR/cleanup.c" "$SRC_DIR/hashtable.c" "$SRC_DIR/symtable.c" -o test_runner_semantic
if [ $? -ne 0 ]; then
    echo -e "${RED}Compilation failed! Check C syntax errors.${NC}"
    exit 1
fi

# 2. Define test case mapping
# Format: Test case numbers matching the switch statement in test_semantic.c
CASES=(1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 21 22 23 24 25 26)

# Expected exit codes according to IFJ26 specification:
# 0  = OK (No error)
# 3  = Undefined function/variable or missing @main
# 4  = Unallowed redefinition of function, variable or type; multiple @main.
# 5  = Incorrect number or type of arguments; @main with parameters.
# 6  = Type compatibility or type inference error.
# 7  = Assignment to a val or a function parameter.
# 10 = Other semantic error (e.g. invalid return)
EXPECTED_EXITS=(0 3 0 3 7 0 0 6 4 4 5 5 5 6 6 0 0 0 7 10 6 3 6 3 6 4)

PASSED=0
FAILED=0

# 3. Iterate over all test cases
for i in "${!CASES[@]}"; do
    CASE="${CASES[$i]}"
    EXPECTED="${EXPECTED_EXITS[$i]}"

    # Execute binary with case number and capture both output streams
    OUTPUT=$(valgrind --leak-check=full --error-exitcode=99 "$TEST_BINARY" "$CASE" 2>&1)
    ACTUAL_EXIT=$?

    echo -n "Test Case $CASE (Expected exit code: $EXPECTED)... "

    # Check 1: Validate exit code
    if [ "$ACTUAL_EXIT" -ne "$EXPECTED" ]; then
        echo -e "${RED}FAIL${NC} (Got exit status $ACTUAL_EXIT, expected $EXPECTED)"
        FAILED=$((FAILED + 1))
        continue
    fi

    # Check 2: If an error was expected, verify stderr was not empty
    if [ "$EXPECTED" -ne 0 ] && [ -z "$OUTPUT" ]; then
        echo -e "${RED}FAIL${NC} (Expected error report on stderr, but output was empty)"
        FAILED=$((FAILED + 1))
        continue
    fi

    echo -e "${GREEN}OK${NC}"
    PASSED=$((PASSED + 1))
done

# Clean up binary after test run
rm -f "$TEST_BINARY"

echo "=========================================="
echo -e "Summary: ${GREEN}$PASSED passed${NC}, ${RED}$FAILED failed${NC}"
echo "=========================================="

if [ "$FAILED" -eq 0 ]; then
    exit 0
else
    exit 1
fi