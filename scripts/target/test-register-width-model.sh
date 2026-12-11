#!/bin/bash
#
# (C) 2026 Nokia
# Licensed under the GNU General Public License v2.0 only
# SPDX-License-Identifier: GPL-2.0-only


# Test script for register-width model
# This script tests transaction size enforcement behavior

# Color codes for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Base address for the register-width model
BASE_ADDR=0x16000000
REG1_ADDR=$BASE_ADDR           # reg64_32_enforced at offset 0x00
REG2_ADDR=$((BASE_ADDR + 8))   # reg8_flexible at offset 0x08

# Test counters
TOTAL_TESTS=0
PASSED_TESTS=0
FAILED_TESTS=0

print_header() {
    echo -e "${BLUE}====================================================${NC}"
    echo -e "${BLUE}  Register Width Model Test Script${NC}"
    echo -e "${BLUE}====================================================${NC}"
    echo -e "Testing address: ${YELLOW}0x$(printf %x $BASE_ADDR)${NC}"
    echo -e "reg64_32_enforced: ${YELLOW}0x$(printf %x $REG1_ADDR)${NC}"
    echo -e "reg8_flexible:     ${YELLOW}0x$(printf %x $REG2_ADDR)${NC}"
    echo ""
}

test_transaction() {
    local addr=$1
    local width=$2
    local value=$3
    local expected_result=$4  # "pass" or "fail"
    local description=$5
    
    TOTAL_TESTS=$((TOTAL_TESTS + 1))
    
    echo -n "Test $TOTAL_TESTS: $description... "
    
    # Attempt the transaction and capture output/error
    if [ -n "$value" ]; then
        # Write transaction
        result=$(devmem 0x$(printf %x $addr) $width $value 2>&1)
        exit_code=$?
    else
        # Read transaction
        result=$(devmem 0x$(printf %x $addr) $width 2>&1)
        exit_code=$?
    fi
    
    # Check if the result matches expectation
    if [ "$expected_result" = "pass" ]; then
        if [ $exit_code -eq 0 ]; then
            echo -e "${GREEN}PASS${NC}"
            PASSED_TESTS=$((PASSED_TESTS + 1))
            if [ -z "$value" ]; then
                echo -e "  Read value: ${YELLOW}$result${NC}"
            fi
        else
            echo -e "${RED}FAIL${NC} (expected to pass but failed)"
            echo -e "  Error: $result"
            FAILED_TESTS=$((FAILED_TESTS + 1))
        fi
    else
        if [ $exit_code -ne 0 ]; then
            echo -e "${GREEN}PASS${NC} (correctly rejected)"
            PASSED_TESTS=$((PASSED_TESTS + 1))
        else
            echo -e "${RED}FAIL${NC} (expected to fail but passed)"
            echo -e "  Unexpected result: $result"
            FAILED_TESTS=$((FAILED_TESTS + 1))
        fi
    fi
}

read_initial_values() {
    echo -e "${BLUE}Reading initial register values:${NC}"
    echo -n "reg64_32_enforced: "
    devmem 0x$(printf %x $REG1_ADDR) 64 2>/dev/null || echo "Failed to read"
    echo -n "reg8_flexible:     "
    devmem 0x$(printf %x $REG2_ADDR) 64 2>/dev/null || echo "Failed to read"
    echo ""
}

test_reg64_32_enforced() {
    echo -e "${BLUE}Testing reg64_32_enforced (0x$(printf %x $REG1_ADDR)) - Should accept 64-bit and 32-bit only:${NC}"
    
    # Valid transactions (should pass)
    test_transaction $REG1_ADDR 64 0x1234567890ABCDEF "pass" "64-bit write"
    test_transaction $REG1_ADDR 64 "" "pass" "64-bit read"
    test_transaction $REG1_ADDR 32 0x12345678 "pass" "32-bit write"
    test_transaction $REG1_ADDR 32 "" "pass" "32-bit read"
    
    # Invalid transactions (should fail due to enforcement)
    test_transaction $REG1_ADDR 8 0x12 "fail" "8-bit write (should be rejected)"
    test_transaction $REG1_ADDR 8 "" "fail" "8-bit read (should be rejected)"
    test_transaction $REG1_ADDR 16 0x1234 "fail" "16-bit write (should be rejected)"
    test_transaction $REG1_ADDR 16 "" "fail" "16-bit read (should be rejected)"
    
    echo ""
}

test_reg8_flexible() {
    echo -e "${BLUE}Testing reg8_flexible (0x$(printf %x $REG2_ADDR)) - Configured for 8-bit but accepts any:${NC}"
    
    # All transactions should pass (no enforcement)
    test_transaction $REG2_ADDR 8 0x42 "pass" "8-bit write (preferred size)"
    test_transaction $REG2_ADDR 8 "" "pass" "8-bit read (preferred size)"
    test_transaction $REG2_ADDR 16 0x1234 "pass" "16-bit write (should work, no enforcement)"
    test_transaction $REG2_ADDR 16 "" "pass" "16-bit read (should work, no enforcement)"
    test_transaction $REG2_ADDR 32 0x12345678 "pass" "32-bit write (should work, no enforcement)"
    test_transaction $REG2_ADDR 32 "" "pass" "32-bit read (should work, no enforcement)"
    test_transaction $REG2_ADDR 64 0xFEDCBA9876543210 "pass" "64-bit write (should work, no enforcement)"
    test_transaction $REG2_ADDR 64 "" "pass" "64-bit read (should work, no enforcement)"
    
    echo ""
}

verify_writes() {
    echo -e "${BLUE}Verifying final register values:${NC}"
    echo -n "reg64_32_enforced: "
    devmem 0x$(printf %x $REG1_ADDR) 64 2>/dev/null || echo "Failed to read"
    echo -n "reg8_flexible:     "
    devmem 0x$(printf %x $REG2_ADDR) 64 2>/dev/null || echo "Failed to read"
    echo ""
}

print_summary() {
    echo -e "${BLUE}====================================================${NC}"
    echo -e "${BLUE}  Test Summary${NC}"
    echo -e "${BLUE}====================================================${NC}"
    echo -e "Total tests:  ${YELLOW}$TOTAL_TESTS${NC}"
    echo -e "Passed tests: ${GREEN}$PASSED_TESTS${NC}"
    echo -e "Failed tests: ${RED}$FAILED_TESTS${NC}"
    
    if [ $FAILED_TESTS -eq 0 ]; then
        echo -e "\n${GREEN}All tests passed! 🎉${NC}"
        exit 0
    else
        echo -e "\n${RED}Some tests failed! ❌${NC}"
        exit 1
    fi
}

# Check if devmem is available
if ! command -v devmem &> /dev/null; then
    echo -e "${RED}Error: devmem command not found!${NC}"
    echo "This script requires devmem to access memory-mapped registers."
    exit 1
fi

# Main test execution
print_header
read_initial_values
test_reg64_32_enforced
test_reg8_flexible
verify_writes
print_summary