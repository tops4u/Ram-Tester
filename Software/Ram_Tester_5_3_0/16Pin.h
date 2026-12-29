// 16Pin.h - Header for 16-Pin DRAM functions and definitions
//=======================================================================================
//
// This header defines all constants, macros, and function prototypes for testing
// 16-pin DRAM packages including:
// - 4164 (64Kx1, 2ms refresh)
// - 41256 (256Kx1, 4ms refresh)
// - 41257 (256Kx1 Nibble Mode, 4ms refresh)
// - 41258 (256Kx1 Static Column, e.g. HM51258, 4ms refresh; 5.3.0, patterns 4-5 in static
//   column mode, everything else as the 41256)
// - 4816 (16Kx1, 2ms refresh, no -5V/+12V required)
// - TMS4532 (-3/-4) and MSM3732 (-L/-H) (half-good 4164 variants, 32Kx1 usable)
// - 82S16 / 82S17 (256x1 bipolar SRAM, rotated; 5.2.0 — driver and test are static in
//   16Pin.cpp, the march is marchC_SRAM in common.cpp)
//
// Key features:
// - Optimized split lookup tables for fast address setting
// - 4532 detection logic for half-functional chips
// - Page mode read/write operations
// - Checkerboard coupling, pseudo-random, and retention testing
//
//=======================================================================================

#ifndef PIN16_H
#define PIN16_H

#include "common.h"
#include <avr/io.h>       // for SBI/CBI macros
#include <avr/pgmspace.h> // for PROGMEM

void writeRow_16Pin(uint16_t row, uint16_t cols, uint8_t patNr);
void checkRow_16Pin(uint16_t cols, uint16_t row, uint8_t patNr, uint8_t error);
//=======================================================================================
// 16-PIN SPECIFIC DEFINES AND MACROS
//=======================================================================================

// RAS/CAS Pin definitions for 16-pin interface
extern const uint8_t RAS_16PIN;  // Row Address Strobe - Digital Pin 9 (PB1)
extern const uint8_t CAS_16PIN;  // Column Address Strobe - Analog Pin 3 / Digital Pin 17 (PC3)

// Control signal macros for fast DRAM signaling
// These use direct port manipulation via SBI/CBI for minimal timing overhead
#define CAS_LOW16  CBI(PORTC, 3)  // Assert Column Address Strobe (active low)
#define CAS_HIGH16 SBI(PORTC, 3)  // Deassert Column Address Strobe
#define RAS_LOW16  CBI(PORTB, 1)  // Assert Row Address Strobe (active low)
#define RAS_HIGH16 SBI(PORTB, 1)  // Deassert Row Address Strobe
#define WE_LOW16   CBI(PORTB, 3)  // Assert Write Enable (active low)
#define WE_HIGH16  SBI(PORTB, 3)  // Deassert Write Enable

// 16-Pin DRAM Signal Mapping and Timing Specifications
// Supports 4164 (2ms refresh), 41256/257 (4ms refresh), 4816, and 4532 variants
//
// Address Lines (multiplexed row/column):
//   A0 = PC4   A1 = PD1   A2 = PD0   A3 = PB2
//   A4 = PB4   A5 = PD7   A6 = PB0   A7 = PD6
//   A8 = PC0 (41256/257 only, NC on 4164/4816/4532)
//
// Control Lines:
//   RAS = PB1 (Row Address Strobe)
//   CAS = PC3 (Column Address Strobe)
//   WE  = PB3 (Write Enable)
//
// Data Lines:
//   Din  = PC1 (Data Input to DRAM)
//   Dout = PC2 (Data Output from DRAM)
//
// Critical Timing (per DRAM datasheets):
//   t_RAS->CAS: 150-200ns minimum (RAS to CAS delay)
//   t_CAS->Out: 75-100ns minimum (CAS to data valid)
//   Max pulse width: 10,000ns for both RAS and CAS

// Legacy address setting macro (replaced by optimized LUT in implementation)
// This macro directly manipulates port registers to set a 9-bit address
#define SET_ADDR_PIN16(addr) \
  { \
    PORTB = ((PORTB & 0xEA) | (addr & 0x0010) | ((addr & 0x0008) >> 1) | ((addr & 0x0040) >> 6)); \
    PORTC = ((PORTC & 0xE8) | ((addr & 0x0001) << 4) | ((addr & 0x0100) >> 8)); \
    PORTD = ((addr & 0x0080) >> 1) | ((addr & 0x0020) << 2) | ((addr & 0x0004) >> 2) | (addr & 0x0002); \
  }

//=======================================================================================
// 16-PIN LOOKUP TABLES
//=======================================================================================
// Address translation uses SPLIT lookup tables (lut_16_low[32], a struct array in RAM
// with the PORTB/C/D bits of one entry side by side, + lut_16_high_b/c/d[16] in
// PROGMEM, all defined in 16Pin.cpp) instead of a combined 512-entry table — saves
// ~1.4 KB flash.

//=======================================================================================
// 16-PIN FUNCTION PROTOTYPES
//=======================================================================================

// Main test functions

/**
 * Main entry point for 16-pin DRAM testing
 *
 * Performs complete test sequence for 16-pin DRAM chips including:
 * 1. RAM presence detection
 * 2. Chip type identification (4164/41256/41257/4816)
 * 3. Address line verification
 * 4. Pattern testing (checkerboard coupling 0-1 + pseudo-random 4-5)
 * 5. Retention time testing; in loop mode every 10th run also the ~60 s CBR
 *    refresh-counter test (41256/41257/41258)
 * 6. TMS4532/MSM3732 detection via quadrant error tracking
 *
 * The function never returns: error() blinks its code forever, and so does testOK()
 * in single mode; in loop mode testOK() returns and the test runs again.
 */
void test_16Pin(void);

/**
 * Detect RAM capacity and type for 16-pin DRAMs
 *
 * Differentiates between chip types by testing address line A8:
 * - 4164/4532: 64K/32K (8 address lines, A8 not connected)
 * - 41256: 256K (9 address lines, A8 connected)
 * - 41257: 256K Nibble Mode (9 address lines, special access mode; separate probe)
 * - 41258: 256K Static Column (separate probe after the 41257 one)
 * - 4816: 16K (7 address lines effectively used)
 *
 * Sets the global 'type' variable to the detected RAM type constant.
 */
void sense41256_16Pin(void);

/**
 * Verify all address lines and decoders function correctly
 *
 * 1. checkAddressShorts: every address pin is driven low in turn; another one reading
 *    low too is a short between two address lines (error 6).
 * 2. Decoder-alias march (marchAxes with march16Pin, MATS+ over the row axis, then the
 *    column axis): a dead or stuck A<b> trips at address 2^b ("Addressline A<b>"),
 *    any other alias reads "Decoder Alias R/C".
 *
 * Special handling for a 4164 with 32K detection on: the march result is held
 * (marchScan) until the quadrant evaluation can tell a half-good 4532/3732 from a
 * faulty 4164.
 */
void checkAddressing_16Pin(void);

/**
 * Check if RAM chip is present in the socket
 *
 * Performs presence detection by:
 * 1. Writing test patterns to DRAM
 * 2. Attempting to read back the data
 * 3. Verifying data lines respond (not floating)
 *
 * @return true if RAM detected, false if socket empty or chip not responding
 */
bool ram_present_16Pin(void);


// Address and data handling

/**
 * Perform RAS-only refresh cycle for specified row
 *
 * Executes a RAS-only refresh (ROR) cycle to maintain data integrity
 * during retention testing. The ROR cycle asserts RAS with the row address
 * without asserting CAS, refreshing all columns in that row simultaneously.
 * RAS stays LOW on return: the caller raises it (or runs page accesses first).
 *
 * @param row Row address to refresh (0-255 for 4164, 0-511 for 41256)
 */
void rasHandling_16Pin(uint16_t row);

// Write/Read functions: writeRow_16Pin / checkRow_16Pin
// (prototypes at the top of this header; random patterns 4-5 + retention)

#endif // PIN16_H