#!/bin/bash
# Test script for dupfind
# Run from the dupfind directory

set -e

# Auto-detect binary (Linux vs Windows)
if [ -x "./dupfind" ]; then
    DUPFIND="./dupfind"
elif [ -x "./dupfind.exe" ]; then
    DUPFIND="./dupfind.exe"
else
    echo "Error: dupfind binary not found. Run 'make' first."
    exit 1
fi

TESTDIR="test_tmp"

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
NC='\033[0m' # No Color

passed=0
failed=0

pass() {
    echo -e "${GREEN}PASS${NC}: $1"
    ((passed++)) || true
}

fail() {
    echo -e "${RED}FAIL${NC}: $1"
    ((failed++)) || true
}

# Cleanup function
cleanup() {
    rm -rf "$TESTDIR"
}

trap cleanup EXIT

# Create test directory
mkdir -p "$TESTDIR"

echo "=== dupfind Test Suite ==="
echo

# Test 1: Help flag
echo "Test 1: --help flag"
if $DUPFIND --help > /dev/null 2>&1; then
    pass "--help exits successfully"
else
    fail "--help should exit with code 0"
fi

# Test 2: Version flag
echo "Test 2: --version flag"
if $DUPFIND --version | grep -q "dupfind"; then
    pass "--version prints program name"
else
    fail "--version should print 'dupfind'"
fi

# Test 3: Invalid flag
echo "Test 3: Invalid flag handling"
$DUPFIND -z 2>/dev/null && exit_code=0 || exit_code=$?
if [ "$exit_code" -eq 2 ]; then
    pass "Invalid flag exits with code 2"
elif [ "$exit_code" -eq 0 ]; then
    fail "Invalid flag should exit non-zero"
else
    fail "Invalid flag should exit with code 2, got $exit_code"
fi

# Test 4: Create duplicate files and detect them
echo "Test 4: Duplicate detection"
echo "hello world" > "$TESTDIR/file1.txt"
echo "hello world" > "$TESTDIR/file2.txt"
echo "different content" > "$TESTDIR/file3.txt"

output=$($DUPFIND "$TESTDIR/file1.txt" "$TESTDIR/file2.txt" "$TESTDIR/file3.txt")
if echo "$output" | grep -q "file1.txt" && echo "$output" | grep -q "file2.txt"; then
    if ! echo "$output" | grep -q "file3.txt"; then
        pass "Correctly identified duplicates"
    else
        fail "file3.txt should not be in output"
    fi
else
    fail "Should find file1.txt and file2.txt as duplicates"
fi

# Test 5: Recursive mode
echo "Test 5: Recursive mode"
mkdir -p "$TESTDIR/subdir"
echo "nested content" > "$TESTDIR/subdir/nested1.txt"
echo "nested content" > "$TESTDIR/subdir/nested2.txt"

output=$($DUPFIND -r "$TESTDIR/subdir")
if echo "$output" | grep -q "nested1.txt" && echo "$output" | grep -q "nested2.txt"; then
    pass "Recursive mode finds nested duplicates"
else
    fail "Recursive mode should find nested duplicates"
fi

# Test 6: No duplicates
echo "Test 6: No duplicates case"
echo "unique1" > "$TESTDIR/unique1.txt"
echo "unique2" > "$TESTDIR/unique2.txt"

output=$($DUPFIND "$TESTDIR/unique1.txt" "$TESTDIR/unique2.txt")
if [ -z "$output" ]; then
    pass "No output when no duplicates"
else
    fail "Should produce no output when no duplicates"
fi

# Test 7: stdin input
echo "Test 7: stdin input"
output=$(echo -e "$TESTDIR/file1.txt\n$TESTDIR/file2.txt" | $DUPFIND)
if echo "$output" | grep -q "file1.txt"; then
    pass "Reads paths from stdin"
else
    fail "Should read paths from stdin"
fi

# Test 8: Size-only mode
echo "Test 8: Size-only mode"
echo "aaaa" > "$TESTDIR/size1.txt"  # 5 bytes with newline
echo "bbbb" > "$TESTDIR/size2.txt"  # 5 bytes with newline

output=$($DUPFIND -s "$TESTDIR/size1.txt" "$TESTDIR/size2.txt")
if echo "$output" | grep -q "size1.txt" && echo "$output" | grep -q "size2.txt"; then
    pass "Size-only mode groups by size"
else
    fail "Size-only mode should group files with same size"
fi

# Test 9: Empty directory
echo "Test 9: Empty directory"
mkdir -p "$TESTDIR/empty"
output=$($DUPFIND -r "$TESTDIR/empty")
if [ -z "$output" ]; then
    pass "Handles empty directory"
else
    fail "Empty directory should produce no output"
fi

# Test 10: Quiet mode
echo "Test 10: Quiet mode"
output=$($DUPFIND -q "$TESTDIR/file1.txt" "$TESTDIR/file2.txt")
if [ -z "$output" ]; then
    pass "Quiet mode produces no output"
else
    fail "Quiet mode should produce no output"
fi

echo
echo "=== Results ==="
echo -e "Passed: ${GREEN}$passed${NC}"
echo -e "Failed: ${RED}$failed${NC}"

if [ $failed -eq 0 ]; then
    echo -e "\n${GREEN}All tests passed!${NC}"
    exit 0
else
    echo -e "\n${RED}Some tests failed.${NC}"
    exit 1
fi
