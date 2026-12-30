// 16Pin.cpp - Implementation of 16-Pin DRAM testing functions
//=======================================================================================
//
// This file contains all test logic for 16-pin DRAM packages. It implements:
// - Optimized split lookup tables for fast address setting (saves ~1.4KB flash)
// - Checkerboard coupling test (passes 0-1, up/down) + pseudo-random patterns (4-5)
// - 4532 half-functional chip detection and handling
// - Page mode read/write operations with minimal timing overhead
//
// Supported chips:
// - 4164 (64Kx1, 256 rows x 256 cols; early parts 2ms refresh, later ones 4ms — the
//   tester ages at 4 ms and falls back to T_4164_2MS if that fails)
// - 41256 (256Kx1, 512 rows x 512 cols, 4ms refresh)
// - 41257 (256Kx1 Nibble Mode, 512 rows x 512 cols, 4ms refresh)
// - 41258 (256Kx1 Static Column, e.g. HM51258, 512 rows x 512 cols, 4ms refresh; 5.3.0 —
//   detected after the 41257 probe; checkerboard, march and CBR test as the 41256,
//   patterns 4-5 in static column mode through rowSC_16Pin)
// - 4816 (16Kx1, 128 rows x 128 cols, 2ms refresh, no -5V/+12V)
// - TMS4532 (32Kx1, RAS-split half-good 4164, 128 rows x 256 cols, 4ms refresh)
// - MSM3732 (32Kx1, CAS-split half-good 4164, 256 rows x 256 cols, 4ms refresh, -L/-H)
// - 82S16 / 82S17 (256x1 bipolar SRAM, three-state / open collector, rotated; 5.2.0)
//
//=======================================================================================

#include "16Pin.h"

//=======================================================================================
// 16-PIN PORT MAPPINGS
//=======================================================================================

// Port bit to physical pin mappings for ground short detection
// Format: [bit0, bit1, ..., bit7] where EOL=End of List, NC=Not Connected
// PB4 = A4 (socket pin 11), shared with the green LED / OLED SDA — included since
// 5.0.9: setup() releases PB4 to input+pull-up right before checkGNDShort (the OLED
// driver parks PB4/PB5 as OUTPUT after each transfer, which would mask the short).
// If A4 IS shorted to GND the OLED (shared SDA) is dead anyway — the LED blink code
// 3 red + 11 orange still reports it.
const uint8_t CPU_16PORTB[] = { 13, 4, 12, 3, 11, EOL, EOL, EOL };  // PB0-PB4 used
const uint8_t CPU_16PORTC[] = { 1, 2, 14, 15, 5, EOL, EOL, EOL };    // PC0-PC4 used
const uint8_t CPU_16PORTD[] = { 6, 7, 8, NC, NC, NC, 9, 10 };        // PD0-PD2, PD6-PD7 used

// Control signal pin assignments
const uint8_t RAS_16PIN = 9;   // Row Address Strobe on Digital Pin 9 (PB1)
const uint8_t CAS_16PIN = 17;  // Column Address Strobe on Analog Pin 3 / Digital Pin 17 (PC3)


//=======================================================================================
// 16-PIN SPLIT LOOKUP TABLE GENERATION (Optimized)
// Flash savings: ~1.4 KB compared to full 512-entry table
//=======================================================================================

// Bit extraction macros - convert address bits to port configurations
// These map the 9-bit address (A0-A8) to the scattered port pin assignments
#define GET_PB(a) ((((a)&0x0010)) | (((a)&0x0008) >> 1) | (((a)&0x0040) >> 6))                      // Extract A4, A3, A6
#define GET_PC(a) ((((a)&0x0001) << 4) | (((a)&0x0100) >> 8))                                       // Extract A0, A8
#define GET_PD(a) ((((a)&0x0080) >> 1) | (((a)&0x0020) << 2) | (((a)&0x0004) >> 2) | ((a)&0x0002))  // Extract A7, A5, A2, A1

// Helper macros for generating 8-entry rows in lookup tables
#define ROW8_PB(b) GET_PB(b + 0), GET_PB(b + 1), GET_PB(b + 2), GET_PB(b + 3), GET_PB(b + 4), GET_PB(b + 5), GET_PB(b + 6), GET_PB(b + 7)
#define ROW8_PC(b) GET_PC(b + 0), GET_PC(b + 1), GET_PC(b + 2), GET_PC(b + 3), GET_PC(b + 4), GET_PC(b + 5), GET_PC(b + 6), GET_PC(b + 7)
#define ROW8_PD(b) GET_PD(b + 0), GET_PD(b + 1), GET_PD(b + 2), GET_PD(b + 3), GET_PD(b + 4), GET_PD(b + 5), GET_PD(b + 6), GET_PD(b + 7)

// Helper macros for generating 32-entry rows (4x8)
#define ROW32_PB(b) ROW8_PB(b), ROW8_PB(b + 8), ROW8_PB(b + 16), ROW8_PB(b + 24)
#define ROW32_PC(b) ROW8_PC(b), ROW8_PC(b + 8), ROW8_PC(b + 16), ROW8_PC(b + 24)
#define ROW32_PD(b) ROW8_PD(b), ROW8_PD(b + 8), ROW8_PD(b + 16), ROW8_PD(b + 24)

// LOW (inner / per-column) LUT: 32 entries for address bits A0-A4. INTERLEAVED into one
// struct array in RAM so the three scattered port bytes of a column share ONE address
// computation (&lut_16_low[c]) + ldd Z+0/+1/+2, instead of recomputing base+c three times
// (the separate-array form forced movw+subi+sbci per read). 96 B RAM (same as the former
// 3x 32 B); not PROGMEM (lpm forces Z and cannot use the +offset form). The high LUTs stay
// PROGMEM (read only once per 32-col chunk).
struct LutLow16 { uint8_t pb, pc, pd; };
#define LUT16_ENTRY(i) { (uint8_t)GET_PB(i), (uint8_t)GET_PC(i), (uint8_t)GET_PD(i) }
#define ROW8_LUT16(b)  LUT16_ENTRY(b + 0), LUT16_ENTRY(b + 1), LUT16_ENTRY(b + 2), LUT16_ENTRY(b + 3), \
                       LUT16_ENTRY(b + 4), LUT16_ENTRY(b + 5), LUT16_ENTRY(b + 6), LUT16_ENTRY(b + 7)
#define ROW32_LUT16(b) ROW8_LUT16(b), ROW8_LUT16(b + 8), ROW8_LUT16(b + 16), ROW8_LUT16(b + 24)
const struct LutLow16 lut_16_low[32] = { ROW32_LUT16(0) };

// HIGH TABLE: 16 entries for address bits A5-A8 (steps of 32)
// Used for outer loop in page mode access
const uint8_t lut_16_high_b[16] PROGMEM = {
  GET_PB(0), GET_PB(32), GET_PB(64), GET_PB(96), GET_PB(128), GET_PB(160), GET_PB(192), GET_PB(224),
  GET_PB(256), GET_PB(288), GET_PB(320), GET_PB(352), GET_PB(384), GET_PB(416), GET_PB(448), GET_PB(480)
};
const uint8_t lut_16_high_c[16] PROGMEM = {
  GET_PC(0), GET_PC(32), GET_PC(64), GET_PC(96), GET_PC(128), GET_PC(160), GET_PC(192), GET_PC(224),
  GET_PC(256), GET_PC(288), GET_PC(320), GET_PC(352), GET_PC(384), GET_PC(416), GET_PC(448), GET_PC(480)
};
const uint8_t lut_16_high_d[16] PROGMEM = {
  GET_PD(0), GET_PD(32), GET_PD(64), GET_PD(96), GET_PD(128), GET_PD(160), GET_PD(192), GET_PD(224),
  GET_PD(256), GET_PD(288), GET_PD(320), GET_PD(352), GET_PD(384), GET_PD(416), GET_PD(448), GET_PD(480)
};

//=======================================================================================
// CORE HELPER FUNCTIONS (OPTIMIZED)
//=======================================================================================

/**
 * Set address for random access using split lookup tables
 *
 * This function sets a 9-bit address on the multiplexed address bus by looking up
 * pre-calculated port values from split tables. It's faster than bit manipulation
 * and preserves control signal pins (RAS, CAS, WE) and data input pin (DIN).
 *
 * @param a Address to set (0-511 for 41256, 0-255 for 4164)
 */
static inline void setAddr16_Random(uint16_t a) {
  uint8_t idx_low = a & 0x1F;  // Lower 5 bits (0-31) for inner loop
  uint8_t idx_high = a >> 5;   // Upper 4 bits for outer loop

  // Fetch low address bits — one struct -> one address calc + ldd Z+0/+1/+2
  const struct LutLow16 *ll = &lut_16_low[idx_low];
  uint8_t lb = ll->pb;
  uint8_t lc = ll->pc;
  uint8_t ld = ll->pd;

  // Fetch high address bits from tables
  uint8_t hb = pgm_read_byte(&lut_16_high_b[idx_high]);
  uint8_t hc = pgm_read_byte(&lut_16_high_c[idx_high]);
  uint8_t hd = pgm_read_byte(&lut_16_high_d[idx_high]);

  // Apply to ports while preserving DIN (PC1) and control pins
  PORTB = (PORTB & 0xEA) | lb | hb;  // Preserve PB1(RAS), PB3(WE), PB5(LED)
  PORTC = (PORTC & 0xEE) | lc | hc;  // Preserve PC1(DIN), PC3(CAS)
  PORTD = (PORTD & 0x3C) | ld | hd;  // Preserve PD2-PD5
}

// Macro for high-speed inner loop address setting
// Expects base_b, base_c, base_d to be defined in local scope
// This eliminates the need to recalculate high bits on every column
#define SET_ADDR_16_LOW(idx) \
  PORTB = base_b | lut_16_low[idx].pb; \
  PORTC = base_c | lut_16_low[idx].pc; \
  PORTD = base_d | lut_16_low[idx].pd

// Macro for setting data input pin (PC1)
#define SET_DIN_16(d) \
  if (d & 0x04) PORTC |= 0x02; \
  else PORTC &= ~0x02;

// Wrapper function for compatibility with address checking code
// Combines address setting and data input in one call
static inline void setAddrData(uint16_t addr, uint8_t dataVal) {
  setAddr16_Random(addr);
  SET_DIN_16(dataVal);
}

// Redefine header macro to use optimized version
#undef SET_ADDR_PIN16
#define SET_ADDR_PIN16(row) setAddr16_Random(row)


//=======================================================================================
// 82S16 / 82S17 (256x1 BIPOLAR SRAM) — 5.2.0
//=======================================================================================

// 256x1 bipolar RAM with separate DIN and /DOUT and three active-low chip enables:
// Signetics 82S16 (three-state output) and 82S17 (open collector). The Signetics cross
// reference (May 1982) lists as the same part: 74S200 (TI, National), Intel 3106/3107,
// AMD 2700/2701, MMI 6531/6530, Intersil 5523A/5533A, Motorola 4256 (three-state /
// open collector). Other 256x1 parts (74S201, 74S301, 93411/93421) are not in it: their
// pinout is unchecked. Pinout from the N82S16 datasheet (May 1982):
//   A0=2 A1=1 A2=15 A3=14 A4=7 A5=9 A6=10 A7=11  /CE1=3 /CE2=4 /CE3=5
//   /DOUT=6  /WE=12  DIN=13  GND=8  Vcc=16
// Vcc on 16 and GND on 8: it goes into the 16-pin socket ROTATED, like the 2114/2147 in
// the 18-pin one, and takes the 16-pin Vcc setting. Mapping through ((p+7) % 16) + 1:
//   A0=PD7 A1=PD6 A2=PD1 A3=PD0 A4=PC3 A5=PC0 A6=PC1 A7=PB3
//   /CE1=PB4 /CE2=PB2 /CE3=PB0  /DOUT=PC2  R/W=PB1  DIN=PC4
// Dout lands on the DRAM Dout line, which the MCU never drives in DRAM mode, so this part
// and the DRAM probes can never drive one line from both ends. Its probe still runs first,
// because the DRAM probes would write and read an 82S16 as if it were a DRAM.
//
// /CE1 is PB4, the OLED's SDA, and serves as the per-access select (high between
// accesses); /CE2 and /CE3 stay low. Display traffic only toggles /CE1 while R/W is high,
// which are reads.
//
// Polarity: the datasheet names the output /DOUT ("output follows complement of data input
// during Write"), so pin 6 returns the complement of the level written, and the equivalents
// are not all documented. The probe measures it once (s82pol) and s82_read returns
// Dout ^ s82pol, so the march sees true data either way.
//
// Reads with precharge: the 82S17's open collector cannot drive high, and the 20-50k
// pull-up alone needs ~1 us and loses against a leaky output. So every read starts with
// the output off (/CE1 high), drives Dout high for two cycles, releases it to the pull-up
// and only then selects: a 0 is pulled down within the access time, a 1 keeps the
// precharged level. The three-state 82S16 reads the same way, and the precharge also covers
// its TTL high level: VOH is only 2.6 V min, under the ATmega's VIH of 3.0 V, but a totem
// pole cannot pull a line that already sits at 5 V down, so a 1 reads as 5 V.
//
// Address order: bits 0-7 on PD0 PD1 PD6 PD7 PC0 PC1 PC3 PB3 (chip A3 A2 A1 A0 A5 A6 A4
// A7). A march needs only some fixed order and its reverse (see the 2147), which also
// covers equivalents that number the same address pins differently.
//
// Timing (N82S16 datasheet): tAA 50 ns, tCE 40 ns, tWP 30 ns, data setup to /WE 40 ns,
// address and /CE setup 15 / 10 ns. Counted on the 5.3.0 binary: R/W is low for 6 cycles
// (375 ns); DIN is set 4 cycles (250 ns) and /CE1 2 cycles (125 ns) before it falls, the
// address before both, and all of them are held until after it rises; Dout is sampled
// 2.5-3.5 cycles (156-219 ns, PIN synchronizer included) after /CE1 falls, the precharge
// drives it for 2 cycles before that. No speed grade: the tester cannot resolve these
// access times.
#define S82_B 0x08  // PB3       = A7
#define S82_C 0x0B  // PC0 PC1 PC3 = A5 A6 A4
#define S82_D 0xC3  // PD0 PD1 PD6 PD7 = A3 A2 A1 A0
#define CE1_82 (1 << PB4)
#define CE2_82 (1 << PB2)
#define CE3_82 (1 << PB0)
#define RW_82 (1 << PB1)
#define DOUT_82 (1 << PC2)
#define DIN_82 (1 << PC4)
// Probe address: bit 6 (PC3, the DRAMs' CAS) high, so a DRAM in the socket sees no CAS
// edge and keeps its Dout off while the 82S16 is probed. The R/W pulses on PB1 are RAS
// pulses for it: RAS-only refreshes.
#define PROBE_82 0x55
static uint8_t s82pol;  // 1 = Dout returns the complement of the written level

/**
 * Port setup: R/W and /CE1 high (deselected) and /CE2, /CE3 low BEFORE they become
 * outputs; Dout an input with its pull-up on, which the reads rely on.
 */
static void s82_init(void) {
  PORTB = (PORTB & ~(CE2_82 | CE3_82)) | CE1_82 | RW_82;
  PORTC |= DOUT_82;
  DDRB |= S82_B | CE1_82 | CE2_82 | CE3_82 | RW_82;
  DDRC = (DDRC & ~DOUT_82) | S82_C | DIN_82;
  DDRD |= S82_D;
}

static void s82_addr(uint16_t a) {
  PORTD = (PORTD & ~S82_D) | (a & 0x03) | ((a << 4) & 0xC0);         // bits 0-1, 2-3
  PORTC = (PORTC & ~S82_C) | ((a >> 4) & 0x03) | ((a >> 3) & 0x08);  // bits 4-5, 6
  PORTB = (PORTB & ~S82_B) | ((a >> 4) & 0x08);                      // bit 7
}

/**
 * Write the level d to DIN (s82_read undoes the inversion of /DOUT). The address stays on the bus
 * and /CE1 high afterwards.
 */
static void __attribute__((noinline)) s82_write(uint16_t a, uint8_t d) {
  s82_addr(a);
  if (d & 1) PORTC |= DIN_82;
  else PORTC &= ~DIN_82;
  PORTB &= ~CE1_82;
  PORTB &= ~RW_82;
  __builtin_avr_delay_cycles(4);
  PORTB |= RW_82;
  PORTB |= CE1_82;
}

/**
 * Read one bit with precharge (see above): /CE1 is high on entry, so the output is off
 * while Dout is driven high.
 */
static uint8_t __attribute__((noinline)) s82_read(uint16_t a) {
  s82_addr(a);
  DDRC |= DOUT_82;   // precharge high (the PORTC bit is set)
  DDRC &= ~DOUT_82;  // release to the pull-up
  PORTB &= ~CE1_82;
  __builtin_avr_delay_cycles(4);
  uint8_t pc = PINC;
  PORTB |= CE1_82;
  return ((pc >> 2) ^ s82pol) & 0x01;
}

/**
 * Presence: write 0, read, write 1, read; only a RAM answers with two different levels.
 * An empty socket and a DRAM (Dout off, no CAS) read the precharged 1 both times. The
 * first answer is the polarity: an inverting part returns 1 for the 0 written.
 */
static bool __attribute__((noinline)) ram_present_82S16(void) {
  s82_init();  // s82pol is still 0 here: the reads return the raw Dout level
  s82_write(PROBE_82, 0);
  uint8_t r0 = s82_read(PROBE_82);
  s82_write(PROBE_82, 1);
  if (s82_read(PROBE_82) == r0) return false;
  s82pol = r0;
  return true;
}

/**
 * Three-state or open collector: store a 1 on the output, precharge Dout LOW with the
 * pull-up off and select. Only a three-state output lifts the line; next to an open
 * collector it keeps its 0 (a released line holds its level for hundreds of us, the VCC
 * short probe relies on the same). Returns non-zero for a three-state output.
 */
static uint8_t s82_drivesHigh(uint8_t a) {
  s82_write(a, s82pol ^ 1);  // Dout = level ^ s82pol = 1
  PORTC &= ~DOUT_82;         // pull-up off
  DDRC |= DOUT_82;           // precharge low
  DDRC &= ~DOUT_82;          // float
  PORTB &= ~CE1_82;
  __builtin_avr_delay_cycles(16);  // 1 us (delayMicroseconds(1) returns at once at 16 MHz)
  uint8_t pc = PINC;
  PORTB |= CE1_82;
  PORTC |= DOUT_82;          // pull-up back on
  return pc & DOUT_82;
}

/**
 * Control lines: each chip enable on its own must turn the output off (Dout stores a 0,
 * which both output types drive, so a dead enable shows as a 0 after the precharge ->
 * "SRAM Error 1") and must block a write ("SRAM Error 2"), like the 2147's check.
 */
static void check_CE_82S16(void) {
  const uint8_t T = 0x3C;
  const uint8_t CE_ALL = CE1_82 | CE2_82 | CE3_82;
  s82_write(T, s82pol);                   // Dout = 0
  for (uint8_t m = CE1_82; m; m >>= 2) {  // /CE1 PB4, /CE2 PB2, /CE3 PB0
    PORTB = (PORTB & ~CE_ALL) | m;        // only this enable inactive
    DDRC |= DOUT_82;                      // precharge high, release to the pull-up
    DDRC &= ~DOUT_82;
    __builtin_avr_delay_cycles(4);
    uint8_t off = PINC & DOUT_82;
    if (s82pol) PORTC &= ~DIN_82;         // try to store the complement ...
    else PORTC |= DIN_82;
    PORTB &= ~RW_82;                      // ... while deselected
    __builtin_avr_delay_cycles(4);
    PORTB |= RW_82;
    PORTB = (PORTB & ~CE_ALL) | CE1_82;   // idle: /CE1 high, /CE2 and /CE3 low
    if (!off) error(1, 7);
    if (s82_read(T) != s82pol) error(2, 7);
  }
}

/**
 * 82S16/82S17 test. Never returns: test_16Pin calls it only when the probe found one,
 * and it runs its own loop (one pass per loop-mode run). Output type from two cells, so
 * one bad cell cannot turn an 82S16 into an 82S17. An 82S16 whose output cannot drive
 * high any more does show up as an 82S17 and passes: a name that does not match the
 * print points at exactly that fault.
 */
static void __attribute__((noinline, noreturn)) test_82S16(void) {
  type = (s82_drivesHigh(0x55) | s82_drivesHigh(0xAA)) ? T_82S16 : T_82S17;
  writeRAMType(RAM_NAME());
  for (;;) {
    checkAddressShorts(S82_B, S82_C, S82_D);
    s82_init();  // checkAddressShorts left the address pins as inputs
    check_CE_82S16();
    marchC_SRAM(s82_read, s82_write, 256);
    testOK();
  }
}


//=======================================================================================
// MAIN TEST FUNCTION
//=======================================================================================

// Forward declarations
static void run_16Pin_tests();
static void detect41257_16Pin();        // Nibble mode detection after 41256 sensing
static void detect41258_16Pin();        // Static column detection after the 41257 probe
static void casBeforeRasRefresh_16Pin();  // CBR ("hidden") refresh (defined below)
static uint8_t march16Pin(uint16_t r, uint16_t c, uint8_t op);  // march accessor (below)
static void fastPatternTest_16Pin(uint8_t passNr, bool runCBR);  // 41256 checkerboard (FPM)
static void fastPatternNibble_16Pin(uint8_t passNr, bool runCBR);  // 41257 checkerboard (nibble)

// Quadrant error tracking for TMS4532/MSM3732 detection
// Bits 0-3 = Q1-Q4: qbit = ((row>=128)?2:0) | ((col>=128)?1:0)
static uint8_t quadrantErrors;              // Accumulated quadrant error bitmap
static uint8_t quadrantErrorsAfterChecker;  // Snapshot after checkerboard passes (before retention)
// Baseline quadrant pattern captured at the end of the first do-while iteration
// (loop / stress-test guard). 0xFF acts as a "not yet captured" sentinel — any
// real quadrant-errors value is at most 0x0F so 0xFF cannot collide with one.
// Any quadrant bit lit up in a later iteration that was NOT in this baseline
// means a previously-good quadrant has newly failed → stress test aborts.
static uint8_t loopQuadrantSnapshot = 0xFF;
static uint8_t retryActive;  // 0=normal, 1=retry armed (T_4164 4ms), 2=failure intercepted
// Deferred march verdict for T_4164 with 32K detection on (see checkAddressing_16Pin and
// the quadrant evaluation in test_16Pin). marchScan encoding; 0 = the part passed 256x256.
static uint16_t march4164;

void test_16Pin() {
  // 82S16/82S17 first (5.2.0): its probe leaves every DRAM quiet (CAS stays high, RAS
  // only pulses), while the DRAM probes below would treat an 82S16 as a DRAM.
  if (ram_present_82S16()) test_82S16();  // never returns

  // Configure I/O for 16-pin DRAM interface
  // DDRB: Set PB0-PB5 as outputs (A3, A4, A6, WE, RAS, LED)
  // PORTB: Initialize with RAS=HIGH, WE=HIGH, PB5 (LED) HIGH, others LOW
  DDRB = 0b00111111;
  PORTB = 0b00101010;

  // DDRC: Set PC0-PC4 as outputs, PC2 as input (data out from DRAM)
  // PORTC: Initialize with CAS=HIGH
  DDRC = 0b00011011;
  PORTC = 0b00001000;

  // DDRD: Set PD0, PD1, PD6, PD7 as outputs (address lines; PD2 = socket pin 8 = Vcc)
  DDRD = 0b11000011;
  PORTD = 0x00;

  // Verify RAM is present in socket
  if (!ram_present_16Pin())
    error(0, 0);  // No RAM detected - trigger error display

  // Determine chip type by testing address lines A7 and A8
  // Detects: T_41256, T_4164, T_4816 (4532/3732 detected via quadrant errors)
  sense41256_16Pin();

  // If 41256 detected, check for nibble mode (41257), then for static column (41258)
  if (type == T_41256) {
    detect41257_16Pin();
    if (type == T_41256) detect41258_16Pin();
  }

  // Display chip type on OLED (4164 shown initially; half-good identified after tests)
  // Runtime gated: only show "or 32Kx1" hint when 32K detection is enabled
  if (CFG_32K_ACTIVE && type == T_4164)
    writeRAMType((const __FlashStringHelper *)F("4164 or 32Kx1"));
  else
    writeRAMType(RAM_NAME());

  // Restore I/O configuration after chip sensing
  DDRB = 0b00111111;
  PORTB = 0b00101010;

  // Arm the T_4164 4ms->2ms retention retry ONCE per RESET (5.0.9; was re-armed
  // every loop iteration inside run_16Pin_tests). In loop mode only iteration 1
  // may downgrade to T_4164_2MS; a chip that passes 4 ms cold but fails it warm
  // in a later stress iteration now ABORTS (32K off: immediate retention error;
  // 32K on: the loopQuadrantSnapshot guard below) instead of silently being
  // retested at 2 ms under the stale iteration-1 "4ms" OLED label.
  if (type == T_4164) retryActive = 1;

  // ===== TEST LOOP (single pass or stress loop, depending on CFG_LOOP_ACTIVE) =====
  // For half-good chips (4532/3732), quadrant tracking is re-evaluated every
  // iteration; a stable half-good chip reports the same quadrant pattern each
  // pass. run_16Pin_tests() resets quadrantErrors internally; retryActive is
  // armed once above and consumed/cleared by the pat45 retry logic.
  do {
    // Address test INSIDE the loop (5.1.1): loop mode is the warm/soak test, so the march
    // has to run warm too -- a decoder that only aliases after the part has been busy for
    // twenty minutes, or a cell in the marched line that stops holding, is exactly what
    // this mode exists for. It also brings 16-pin in line with 18-pin, which has always
    // run its address test per iteration. Costs ~45 ms on a ~10 s iteration.
    checkAddressing_16Pin();

    // Run comprehensive pattern tests
    run_16Pin_tests();

    if (CFG_32K_ACTIVE && (type == T_4164 || type == T_4164_2MS)) {
      // ===== QUADRANT EVALUATION (T_4164/T_4164_2MS) =====
      // qbit = ((row>=128)?2:0) | ((col>=128)?1:0)  →  Q1=bit0, Q2=bit1, Q3=bit2, Q4=bit3
      //
      // Two-quadrant (definitive):
      //   0x03 = Q1+Q2 (row-half A7=0) → TMS4532-4
      //   0x0C = Q3+Q4 (row-half A7=1) → TMS4532-3
      //   0x05 = Q1+Q3 (col-half A7=0) → MSM3732-H
      //   0x0A = Q2+Q4 (col-half A7=1) → MSM3732-L
      //
      // Single-quadrant (ambiguous — can't distinguish RAS-split from CAS-split):
      //   0x01 = Q1 only → 4532-4 or 3732-H
      //   0x02 = Q2 only → 4532-4 or 3732-L
      //   0x04 = Q3 only → 4532-3 or 3732-H
      //   0x08 = Q4 only → 4532-3 or 3732-L
      //
      // Diagonal or 3+: defective
      if (loopQuadrantSnapshot == 0xFF) {
        // ----- FIRST ITERATION: classify + capture baseline -----
        // Runs whether the chip is half-good or a plain 4164 (baseline=0).
        if (quadrantErrors) {
          const char *qs;
          switch (quadrantErrors) {
            case 0x03: qs = qs_4532_4; break;  // Definitive TMS4532-4
            case 0x0C: qs = qs_4532_3; break;  // Definitive TMS4532-3
            case 0x05: qs = qs_3732_H; break;  // Definitive MSM3732-H
            case 0x0A: qs = qs_3732_L; break;  // Definitive MSM3732-L
            case 0x01: qs = qs_Q1; break;      // Ambiguous Q1
            case 0x02: qs = qs_Q2; break;      // Ambiguous Q2
            case 0x04: qs = qs_Q3; break;      // Ambiguous Q3
            case 0x08: qs = qs_Q4; break;      // Ambiguous Q4
            default: error(0, 2);              // Diagonal/3+ → defective
          }
          typeSuffix = (const __FlashStringHelper *)qs;

          // Set LED blink code: 1=4532 (1G-5O), 2=3732 (1G-6O), 3=ambig (1G-5O+1G-6O)
          halfGoodBlink = (quadrantErrors & (quadrantErrors - 1))
                            ? ((quadrantErrors == 0x03 || quadrantErrors == 0x0C) ? 1 : 2)
                            : 3;

          // ===== MARCH THE HALF THIS PART CAN ACTUALLY DO (5.1.1) =====
          // The full-array scan in checkAddressing_16Pin was bound to fail here -- half
          // the array is dead by design -- and its verdict was just discarded. But the
          // part is sold on the promise that its GOOD half is a working 16K, and nothing
          // has checked THAT half for decoder aliases either: the checkerboard and the
          // random passes are LAG-2 pipelines and structurally cannot see one (see
          // checkAddressing_16Pin). So march the good quadrant pair.
          // Only the four DEFINITIVE splits (two quadrant bits) — with a single ambiguous
          // quadrant the good region is not a half and there is nothing safe to hold.
          //   0x03: rows 0..127 dead   -> rows 128..255 x cols 0..255, origin (128, 0)
          //   0x0C: rows 128..255 dead -> rows 0..127   x cols 0..255, origin (0, 0)
          //   0x05: cols 0..127 dead   -> rows 0..255   x cols 128..255, origin (0, 128)
          //   0x0A: cols 128..255 dead -> rows 0..255   x cols 0..127, origin (0, 0)
          // The origin doubles as the held coordinate of the other axis (see marchOrgR/C),
          // so the probe never touches a dead row or column. A failure here means the part
          // is not usable as a 16K device either, and IS reported: the relative address is
          // the right one to name, because the good half is this part's whole array.
          // Restore the address-test port state — the pattern passes leave RAS/CAS/WE and
          // the PC1 (Din) direction wherever their last access happened to end.
          if (quadrantErrors & (quadrantErrors - 1)) {
            uint8_t rowSplit = (quadrantErrors == 0x03 || quadrantErrors == 0x0C);
            DDRB = 0b00111111;
            PORTB = 0b00101010;  // RAS=HIGH, WE=HIGH
            DDRC = 0b00011011;
            PORTC = 0b00001000;  // CAS=HIGH
            DDRD = 0b11000011;
            PORTD = 0x00;
            marchOrgR = (quadrantErrors == 0x03) ? 128 : 0;
            marchOrgC = (quadrantErrors == 0x05) ? 128 : 0;
            marchAxes(rowSplit ? 128 : 256, rowSplit ? 256 : 128, &march16Pin);
          }
        } else if (march4164) {
          // ===== DEFERRED MARCH VERDICT — plain 4164 =====
          // No quadrant errors, so this is not a half-good part: the 256x256 march that
          // checkAddressing_16Pin ran really did find a fault, and now it can be named.
          if (march4164 & 0x8000) error(0, 2);         // dead cell, not an address fault
          else error((uint8_t)(march4164 - 1), 1);     // "Addressline A<b>" / "Decoder Alias"
        }
        // Capture the baseline regardless of value — 0 for a plain 4164 means
        // no quadrant is allowed to fail in subsequent stress iterations.
        loopQuadrantSnapshot = quadrantErrors;
      } else {
        // ----- SUBSEQUENT ITERATION: stress-test guard -----
        // Any bit set in quadrantErrors that was NOT in the iter-1 baseline
        // is a previously-good quadrant that just failed → abort.
        // Covers all cases:
        //   plain 4164 (baseline=0) → ANY new quadrant failure aborts
        //   4532-4   (baseline=0x03) → Q3 or Q4 newly failing aborts
        //   ambig Q1 (baseline=0x01) → Q2/Q3/Q4 newly failing aborts
        // Same-or-subset is tolerated (a once-failing quadrant passing this
        // run is normal stress-test jitter, not a degradation).
        if (quadrantErrors & ~loopQuadrantSnapshot) {
          error(0, 2);  // Previously-good quadrant just failed → defective
        }
        // The march reruns every iteration now, so read its verdict here too -- but only
        // for a part the baseline established as a plain 4164. On a half-good one it
        // fails by design, exactly as in iteration 1, and is discarded the same way.
        if (loopQuadrantSnapshot == 0 && march4164) {
          if (march4164 & 0x8000) error(0, 2);
          else error((uint8_t)(march4164 - 1), 1);
        }
      }
    }

    // CBR refresh-counter test AFTER the full regular test (run_16Pin_tests above did the
    // checkerboard + retention), loop mode only, every 10th run, 41256/41257/41258 only.
    // fastPatternTest_16Pin(0,true): re-write + ~60 s CBR (own "CBR:<sec>" screen + LED off)
    // + verify -> the success screen is not shown prematurely.
    if (cbrDue()) {
      if (type == T_41257) {
        cbrScreenPrep();  // render BEFORE the write phase (~190 ms zero-refresh)
        fastPatternNibble_16Pin(0, true);
      } else if (type == T_41256 || type == T_41258) {  // HM51258: CBR per datasheet
        cbrScreenPrep();
        fastPatternTest_16Pin(0, true);
      }
    }

    // All tests passed.
    // In loop mode testOK() updates the OLED (RUN counter) and returns so the
    // next stress iteration can start. In single-pass mode it never returns.
    testOK();
  } while (CFG_LOOP_ACTIVE);
}

/*
 * Checkerboard coupling passes (0-1), 16-pin: the port-ordered column iteration shared
 * by checkerQuadrant_16Pin (4164/4532/3732/4816, LAG-2 pipeline) and
 * fastPatternTest_16Pin (41256/41258, write-all -> read-all with hidden refresh).
 * The 41257 runs fastPatternNibble_16Pin instead.
 *
 * Instead of translating logical addresses through lookup tables (3 port writes
 * + 3 PROGMEM reads per CAS cycle), these passes iterate column addresses in
 * "port-natural order" — nesting loops by port register so the innermost loop
 * needs only ONE port write per CAS cycle.
 *
 * Loop nesting (innermost first):
 *   PORTD: 16 combinations (A1, A2, A5, A7)  → 1 port write per CAS
 *   PORTB:  8 combinations (A3, A4, A6)       → 1 port write per 16 CAS
 *   PORTC:  2-4 combinations (A0, [A8])       → 1 port write per 128 CAS
 *   (idealized: the row recycle after every burst -- 2 cells in checkerQuadrant_16Pin,
 *   4 in fastPatternTest_16Pin -- is followed by a rewrite of PORTB and PORTC)
 *
 * Total: 16 × 8 × 2 = 256 (4164) or 16 × 8 × 4 = 512 (41256/41258)
 *
 * Inner loop cost: ~10 cycles/col vs ~39 cycles/col with LUT → ~4× speedup
 *
 * Data: CHECKERBOARD background  bit = ((row ^ col) & 1) ^ passNr.
 *   Adjacent cells (row±1 or col±1) hold opposite values → inter-cell / row /
 *   column coupling coverage (much stronger than the former solid 0/F and
 *   A0-only patterns). The column LSB A0 == (pc_i & 1), so the written bit
 *   depends only on (row & 1) ^ (pc_i & 1) ^ passNr and is folded into the
 *   per-row PORTC value with zero inner-loop overhead.
 *
 * Two passes (called from run_16Pin_tests) give full SAF coverage and both
 * vertical aggressor/victim orderings:
 *   passNr 0: ascending  row scan, normal background.
 *   passNr 1: descending row scan, inverted background.
 */

/**
 * RAS recycle WITH a CAS-before-RAS ("hidden") refresh — used only by the 5.0.3
 * write-all -> read-all checkerboard. It precharges the current row (tRAS reset +
 * refresh), issues ONE CBR refresh (the chip's internal counter sweeps all rows,
 * keeping every row alive across the long write/read sweeps), then re-opens the
 * current row to continue the page.
 *
 * Entry expects CAS LOW (see the body). WE is left untouched: the
 * write phase raises WE before calling and lowers it after (clean refresh, no
 * spurious write); the read phase keeps WE high throughout.
 *
 * Cadence: one CBR per ~9.5 µs burst recycle sweeps all rows in ~2.5 ms, well
 * inside the 4 ms retention window. NOTE: relies on plain CBR (no WCBR test mode
 * on vintage 4164/41256). HW-verify on a logic analyser.
 */
static void __attribute__((noinline)) rasHandlingHidden_16Pin(uint16_t row) {
  // Entry: CAS LOW. True hidden refresh — toggle RAS while CAS stays low so the
  // CBR runs with NO extra CAS edges (and a read's DOUT would stay valid) — then
  // re-open the current row. The WRITE path enters here with CAS already low from
  // the burst (= real hidden refresh). The READ path samples DOUT after CAS rises
  // (settling fix), so it lowers CAS itself (CAS_LOW16) before calling — there it
  // is an ordinary CBR. Either way one counter row is refreshed per call.
  RAS_HIGH16;             // precharge the active row (refresh R); CAS stays LOW
  NOP;                    // tRP
  RAS_LOW16;              // RAS down with CAS low -> CBR (hidden) refresh
  NOP;
  NOP;
  RAS_HIGH16;             // end the refresh
  CAS_HIGH16;             // finish the cycle (raise CAS)
  setAddr16_Random(row);  // re-address the current row (CAS/RAS/WE preserved)
  RAS_LOW16;              // re-open it for the next burst
}

/**
 * Checkerboard passes (0-1) for the QUADRANT / small group:
 *   4164 / 4164_2MS / 4532 / 3732 (quadrant-tracked) and 4816 (no quadrant).
 *
 * Inter-row coupling test via a 2-row write/read LAG pipeline: write row N, then read
 * row N-LAG (LAG=2). When a victim row is read, BOTH of its vertical neighbours have
 * already been written, so inter-row coupling is exercised — yet at most LAG rows are
 * ever "pending" (written-but-not-read), so each row's write->read window stays well
 * under the 2/4 ms refresh period and no extra refresh is needed. (The 41256/41257 use
 * CBR / hidden refresh in fastPatternTest_16Pin; these older types predate it.) tRAS
 * (NMOS max 10 us, no page-mode allowance) is bounded by 2-cell bursts with the inline
 * row-snapshot recycle (5.0.5 — the former 8-cell bursts measured up to 19 us).
 *
 * Two passes give both directions: pass 0 ascending, pass 1 descending (background
 * inverted). Quadrant tracking (TMS4532/MSM3732 detection) is only valid for the full
 * 4164 geometry; other types fail immediately on the first mismatch.
 */
static void __attribute__((hot)) checkerQuadrant_16Pin(uint8_t passNr) {
  uint16_t total_rows = ramTypes[type].rows;
  uint8_t num_pc = (ramTypes[type].columns > 256) ? 4 : 2;
  bool track_quadrants = CFG_32K_ACTIVE && (type == T_4164 || type == T_4164_2MS);

  uint8_t inv = passNr & 1;        // background inversion for pass 1
  bool ascending = (passNr == 0);  // pass 0 up, pass 1 down
  const uint8_t LAG = 2;           // read trails write by 2 rows (both neighbours set)

  // --- Build PORTD LUT: 16 entries for A2(PD0), A1(PD1), A7(PD6), A5(PD7) ---
  uint8_t pd_base = PORTD & 0x3C;  // Preserve PD2-PD5 (inputs)
  uint8_t pd_lut[16];
  for (uint8_t i = 0; i < 16; i++)
    pd_lut[i] = pd_base | (i & 0x03) | ((i & 0x0C) << 4);

  // --- PORTB address parts: 8 entries for A6(PB0), A3(PB2), A4(PB4) (compile-time const) ---
  uint8_t pb_addr[8] = { 0, 1, 4, 5, 16, 17, 20, 21 };

  // --- PORTC read LUT (A0=PC4, A8=PC0, CAS=PC3=HIGH); also the write base ---
  uint8_t pc_r[4];
  pc_r[0] = 0x08;
  pc_r[1] = 0x08 | 0x10;
  pc_r[2] = 0x08 | 0x01;
  pc_r[3] = 0x08 | 0x11;

  CAS_HIGH16;
  cli();
  for (uint16_t i = 0; i < total_rows + LAG; i++) {
    // ---------- WRITE row_w (write index i, while rows remain) ----------
    if (i < total_rows) {
      uint16_t row_w = ascending ? i : (uint16_t)(total_rows - 1 - i);
      uint8_t rowbit = ((uint8_t)row_w & 1) ^ inv;
      uint8_t din0 = rowbit ? 0x02 : 0x00;
      uint8_t din1 = din0 ^ 0x02;
      uint8_t pc_w[4];
      pc_w[0] = pc_r[0] | din0;
      pc_w[1] = pc_r[1] | din1;
      pc_w[2] = pc_r[2] | din0;
      pc_w[3] = pc_r[3] | din1;

      DDRC |= 0x02;  // DIN as OUTPUT
      rasHandling_16Pin(row_w);
      WE_LOW16;
      // Row-port snapshot for the inline tRAS recycle (same scheme as writeRow_16Pin,
      // HW-validated there): NMOS tRAS max = 10 us, the former 8-cell bursts measured
      // up to 19 us. 2-cell bursts + cheap snapshot recycle -> window ~2 us. row_b
      // (RAS LOW) feeds pb_base for the cells; row_b_hi (RAS HIGH) is the restore.
      uint8_t row_b = PORTB, row_c = PORTC, row_d = PORTD;
      uint8_t row_b_hi = row_b | 0x02;
      uint8_t pb_base = row_b & 0xEA;  // loop-invariant (recycle restores the snapshot)
      for (uint8_t pc_i = 0; pc_i < num_pc; pc_i++) {
        uint8_t pcw = pc_w[pc_i];
        for (uint8_t pb_i = 0; pb_i < 8; pb_i++) {
          uint8_t pbv = pb_base | pb_addr[pb_i];
          for (uint8_t q = 0; q < 16; q += 2) {  // 2-cell bursts through pd_lut
            PORTB = pbv;  // re-assert column-phase ports after the previous recycle
            PORTC = pcw;
            for (uint8_t k = 0; k < 2; k++) {
              CAS_HIGH16;
              PORTD = pd_lut[q | k];
              CAS_LOW16;
            }
            CAS_HIGH16;        // end the write strobe
            RAS_HIGH16;        // inline row-snapshot recycle (RAS-only, no CBR)
            PORTB = row_b_hi;  // restore with RAS kept HIGH (~375 ns precharge)
            PORTC = row_c;
            PORTD = row_d;
            RAS_LOW16;         // real falling edge: full row address on all ports
          }
        }
      }
      WE_HIGH16;
      RAS_HIGH16;
    }

    // ---------- READ row_r (trails write by LAG: index i-LAG) ----------
    if (i >= LAG) {
      uint16_t jr = i - LAG;
      uint16_t row_r = ascending ? jr : (uint16_t)(total_rows - 1 - jr);
      uint8_t rowbit = ((uint8_t)row_r & 1) ^ inv;
      uint8_t exp0 = rowbit ? 0x04 : 0x00;
      uint8_t exp1 = exp0 ^ 0x04;
      uint8_t exp_a0[4];
      exp_a0[0] = exp_a0[2] = exp0;
      exp_a0[1] = exp_a0[3] = exp1;

      PORTC &= ~0x02;
      DDRC &= ~0x02;  // DIN as INPUT (shared Din/Dout chips)
      rasHandling_16Pin(row_r);
      // Row-port snapshot recycle, 2-cell bursts (see write phase above; WE stays high).
      uint8_t row_b = PORTB, row_c = PORTC, row_d = PORTD;
      uint8_t row_b_hi = row_b | 0x02;
      uint8_t pb_base = row_b & 0xEA;  // loop-invariant (recycle restores the snapshot)
      // 5.0.10 (HW-measured): same tRAS fix as checkRow_16Pin — re-open the row after
      // the snapshot so it is not inside the first burst's RAS-low window. Measured
      // before the fix: 169 cycles (10.6 us) once per row read, 512 per run (256 rows
      // x 2 passes) — past the NMOS tRAS max of 10 us. The write phase above needs no
      // such fix (measured max 152 cycles / 9.5 us).
      // No port restore needed here: nothing has written PORTB/C/D since the row
      // address was placed (rasHandling_16Pin, or the previous burst recycle), so
      // the ports still hold it — only RAS has to be cycled. The NOP keeps tRP at
      // ~187 ns (spec min 100-120 ns; the burst recycle measures ~314 ns).
      RAS_HIGH16;
      NOP;
      RAS_LOW16;
      for (uint8_t pc_i = 0; pc_i < num_pc; pc_i++) {
        uint8_t pcr = pc_r[pc_i];
        uint8_t exp = exp_a0[pc_i];
        for (uint8_t pb_i = 0; pb_i < 8; pb_i++) {
          uint8_t pbv = pb_base | pb_addr[pb_i];
          for (uint8_t q = 0; q < 16; q += 2) {  // 2-cell bursts through pd_lut
            PORTB = pbv;  // re-assert column-phase ports after the previous recycle
            PORTC = pcr;
            for (uint8_t k = 0; k < 2; k++) {
              PORTD = pd_lut[q | k];
              CAS_LOW16;
              NOP;  // tCAC
              CAS_HIGH16;
              if ((PINC ^ exp) & 0x04) {
                if (track_quadrants) {
                  uint8_t qbit = ((row_r >= 128) ? 2 : 0) | ((PORTD & 0x40) ? 1 : 0);
                  quadrantErrors |= (1 << qbit);
                  if (quadrantErrors != 0x0F)
                    continue;  // record the quadrant, keep scanning (k-loop semantics)
                }
                sei();
                RAS_HIGH16;
                DDRC |= 0x02;
                error(passNr, 2);
                return;
              }
            }
            RAS_HIGH16;        // inline row-snapshot recycle (CAS already high)
            PORTB = row_b_hi;  // restore with RAS kept HIGH (~375 ns precharge)
            PORTC = row_c;
            PORTD = row_d;
            RAS_LOW16;         // real falling edge: full row address on all ports
          }
        }
      }
      RAS_HIGH16;
    }
  }
  sei();
  DDRC |= 0x02;
}

// Checkerboard passes (0-1) for the 41256 ONLY (large page-mode type; dispatched
// from run_16Pin_tests). Write-all -> read-all so inter-row coupling is caught;
// each 4-CAS burst is followed by a RAS phase — a true HIDDEN refresh on writes
// (CAS stays low) and a CBR on reads (DOUT sampled after CAS rises). That counter
// sweep keeps the long sweeps alive and, at the tuned cadence, doubles as the
// retention check. No quadrant logic (41256 is not a half-good type — 4164/4532/
// 3732 use checkerQuadrant_16Pin).
static void __attribute__((hot)) fastPatternTest_16Pin(uint8_t passNr, bool runCBR) {
  uint16_t total_rows = ramTypes[type].rows;
  uint8_t num_pc = (ramTypes[type].columns > 256) ? 4 : 2;

  uint8_t inv = passNr & 1;        // background inversion for pass 1
  bool ascending = (passNr == 0);  // pass 0 up, pass 1 down

  // --- Build PORTD LUT: 16 entries for A2(PD0), A1(PD1), A7(PD6), A5(PD7) ---
  uint8_t pd_base = PORTD & 0x3C;  // Preserve PD2-PD5 (inputs)
  uint8_t pd_lut[16];
  for (uint8_t i = 0; i < 16; i++) {
    // i bits 0,1 → PD0,PD1 (A2,A1);  i bits 2,3 → PD6,PD7 (A7,A5)
    pd_lut[i] = pd_base | (i & 0x03) | ((i & 0x0C) << 4);
  }

  // --- PORTB address parts: 8 entries for A6(PB0), A3(PB2), A4(PB4) (compile-time const) ---
  uint8_t pb_addr[8] = { 0, 1, 4, 5, 16, 17, 20, 21 };

  // --- PORTC read LUT (A0=PC4, A8=PC0, CAS=PC3=HIGH); also the write base.
  // DIN (PC1) is OR-ed in per row to form pc_w (checkerboard, see loop). ---
  uint8_t pc_r[4];
  pc_r[0] = 0x08;         // A8=0 A0=0
  pc_r[1] = 0x08 | 0x10;  // A8=0 A0=1
  pc_r[2] = 0x08 | 0x01;  // A8=1 A0=0
  pc_r[3] = 0x08 | 0x11;  // A8=1 A0=1

  uint8_t pc_w[4];    // write PORTC values (pc_r | DIN), rebuilt per row
  uint8_t exp_a0[4];  // expected DOUT (PC2 = 0x04) per A0 state, per row

  // ============= WRITE-ALL ROWS, then READ-ALL ROWS (5.0.3) =============
  // All rows are written first, then all read back, so a fault where writing
  // one row disturbs another (inter-row coupling) is caught — the per-row
  // write-then-read of earlier versions could not see this. To keep every row
  // alive across the two long sweeps, the per-burst RAS recycle also issues a
  // refresh (rasHandlingHidden_16Pin) whose internal counter sweeps all rows well
  // inside the retention window — hidden on writes (CAS stays low), CBR on reads.

  CAS_HIGH16;
  cli();

  // ---------------------- WRITE ALL ROWS ----------------------
  DDRC |= 0x02;  // DIN as OUTPUT
  for (uint16_t i = 0; i < total_rows; i++) {
    uint16_t row = ascending ? i : (uint16_t)(total_rows - 1 - i);

    // Per-row checkerboard data: bit = (row & 1) ^ A0 ^ inv
    uint8_t rowbit = ((uint8_t)row & 1) ^ inv;
    uint8_t din0 = rowbit ? 0x02 : 0x00;  // DIN (PC1) for A0=0 columns
    uint8_t din1 = din0 ^ 0x02;           // complement for A0=1 columns
    pc_w[0] = pc_r[0] | din0;             // A8=0 A0=0
    pc_w[1] = pc_r[1] | din1;             // A8=0 A0=1
    pc_w[2] = pc_r[2] | din0;             // A8=1 A0=0
    pc_w[3] = pc_r[3] | din1;             // A8=1 A0=1

    rasHandling_16Pin(row);
    WE_LOW16;
    uint8_t pb_base = PORTB & 0xEA;

    for (uint8_t pc_i = 0; pc_i < num_pc; pc_i++) {
      PORTC = pc_w[pc_i];
      for (uint8_t pb_i = 0; pb_i < 8; pb_i++) {
        // 4-CAS bursts, each followed by a true hidden refresh (CAS stays low).
        for (uint8_t q = 0; q < 16; q += 4) {
          PORTB = pb_base | pb_addr[pb_i];
          const uint8_t *pd = &pd_lut[q];  // hoist base: the k-loop then reads via ld Z+
          for (uint8_t k = 0; k < 4; k++) {  // (was ~8 cyc/iter recomputing &pd_lut[q|k])
            CAS_HIGH16;
            PORTD = *pd++;
            CAS_LOW16;
          }
          // CAS is LOW here -> true hidden refresh (no extra CAS edge)
          WE_HIGH16;                  // WE high so the CBR cannot write
          rasHandlingHidden_16Pin(row);
          WE_LOW16;                   // resume write
          pb_base = PORTB & 0xEA;
          PORTC = pc_w[pc_i];
        }
      }
    }
    WE_HIGH16;
    RAS_HIGH16;
  }

  // CBR refresh-COUNTER test (~60 s, loop mode): refresh the just-written array via
  // CAS-before-RAS only, then the read-all below verifies it survived (tests the on-chip
  // refresh counter). Shared helper: millis-bounded 60 s + LED off + "R:<sec>" countdown.
  if (runCBR) cbrRefreshPhase(&casBeforeRasRefresh_16Pin);

  // ---------------------- READ ALL ROWS ----------------------
  PORTC &= ~0x02;
  DDRC &= ~0x02;  // DIN as INPUT (shared Din/Dout chips)
  for (uint16_t i = 0; i < total_rows; i++) {
    uint16_t row = ascending ? i : (uint16_t)(total_rows - 1 - i);

    uint8_t rowbit = ((uint8_t)row & 1) ^ inv;
    uint8_t exp0 = rowbit ? 0x04 : 0x00;  // expected DOUT (PC2) for A0=0
    uint8_t exp1 = exp0 ^ 0x04;
    exp_a0[0] = exp_a0[2] = exp0;
    exp_a0[1] = exp_a0[3] = exp1;

    rasHandling_16Pin(row);
    uint8_t pb_base = PORTB & 0xEA;

    for (uint8_t pc_i = 0; pc_i < num_pc; pc_i++) {
      PORTC = pc_r[pc_i];
      uint8_t exp = exp_a0[pc_i];
      for (uint8_t pb_i = 0; pb_i < 8; pb_i++) {
        // 4-CAS read bursts; CBR refresh between them (read ends CAS-high).
        for (uint8_t q = 0; q < 16; q += 4) {
          PORTB = pb_base | pb_addr[pb_i];
          const uint8_t *pd = &pd_lut[q];  // hoist base (read via ld Z+, see write phase)
          for (uint8_t k = 0; k < 4; k++) {
            PORTD = *pd++;
            CAS_LOW16;
            NOP;  // tCAC: CAS access time
            CAS_HIGH16;
            if ((PINC ^ exp) & 0x04) {
              sei();
              RAS_HIGH16;
              DDRC |= 0x02;
              error(passNr, runCBR ? 5 : 2);  // 5 = "CBR Timer fault" (CBR run); else checkerboard
              return;
            }
          }
          // read burst ends CAS-high -> lower CAS, then CBR via the shared helper
          CAS_LOW16;
          rasHandlingHidden_16Pin(row);
          pb_base = PORTB & 0xEA;
          PORTC = pc_r[pc_i];
        }
      }
    }
    RAS_HIGH16;
  }
  sei();
  DDRC |= 0x02;
}

// Checkerboard passes (0-1) for the 41257 (NIBBLE mode). The FPM path above leaves
// colA1/colA2 = 0 for the 41257 because its nibble counter ignores the external column
// after the 1st CAS (it cycles {rowA8, colA8}); so that path only reaches 1/4 of the
// columns. This nibble-aware path instead sweeps EVERY nibble base (rowA0-7 x colA0-7
// via setAddr16_Random) and lets the 4 CAS toggles cover the {rowA8, colA8} nibble ->
// full cell coverage. The 4 nibble cells differ only in A8, so (row^col)&1 (the LSB
// parity) is identical for all 4 -> the same DIN is written to the whole nibble (that is
// correct; intra-nibble coupling, which a checkerboard cannot express here, is covered by
// the random/retention path 4-5). write-all -> read-all for inter-row/col coupling; a CBR
// after every base keeps all rows alive across the long sweep (WE high around it -> WCBR
// guard). data/exp bit = PC2 (0x04); DIN via SET_DIN_16 (PC1).
static void __attribute__((hot)) fastPatternNibble_16Pin(uint8_t passNr, bool runCBR) {
  uint8_t inv = passNr & 1;
  bool ascending = (passNr == 0);
  uint16_t nrows = ramTypes[type].rows / 2;      // rowA8 is part of the nibble -> 256
  uint16_t ncols = ramTypes[type].columns / 2;   // colA8 is part of the nibble -> 256

  CAS_HIGH16;
  DDRC |= 0x02;  // DIN as OUTPUT
  cli();
  // ---------------------- WRITE ALL NIBBLE BASES ----------------------
  for (uint16_t r = 0; r < nrows; r++) {
    uint16_t row = ascending ? r : (uint16_t)(nrows - 1 - r);
    for (uint16_t col = 0; col < ncols; col++) {
      uint8_t bit = (uint8_t)((((uint8_t)(row ^ col) & 1) ^ inv) << 2);  // 0x04 or 0x00
      setAddr16_Random(row);
      RAS_LOW16;
      setAddr16_Random(col);
      SET_DIN_16(bit);
      WE_LOW16;
      CAS_LOW16; NOP; CAS_HIGH16;  // nibble bit 0  (rowA8=0,colA8=0)
      CAS_LOW16; NOP; CAS_HIGH16;  // bit 1
      CAS_LOW16; NOP; CAS_HIGH16;  // bit 2
      CAS_LOW16; NOP; CAS_HIGH16;  // bit 3
      WE_HIGH16;                   // WE high BEFORE the CBR (WCBR guard)
      RAS_HIGH16;                  // reset the nibble counter
      casBeforeRasRefresh_16Pin(); // keep all rows alive during the long sweep
    }
  }

  // CBR refresh-COUNTER test (~60 s, loop mode): shared helper (LED off + countdown).
  if (runCBR) cbrRefreshPhase(&casBeforeRasRefresh_16Pin);

  // ---------------------- READ ALL NIBBLE BASES ----------------------
  PORTC &= ~0x02;
  DDRC &= ~0x02;  // DIN as INPUT (WE stays HIGH = read)
  for (uint16_t r = 0; r < nrows; r++) {
    uint16_t row = ascending ? r : (uint16_t)(nrows - 1 - r);
    for (uint16_t col = 0; col < ncols; col++) {
      uint8_t exp = (uint8_t)((((uint8_t)(row ^ col) & 1) ^ inv) << 2);  // 0x04 or 0x00
      setAddr16_Random(row);
      RAS_LOW16;
      setAddr16_Random(col);
      // Sample DOUT AFTER CAS_HIGH16 (tCAC = NOP + CAS_HIGH16 settle, ~3 cyc),
      // identical to the proven FPM read above; sampling between NOP and CAS_HIGH16
      // is ~1 cyc too early -> tCAC violation -> stale data -> false Pattern-0 fail.
      CAS_LOW16; NOP; CAS_HIGH16; uint8_t a = PINC;  // nibble bit 0  (rowA8=0,colA8=0)
      CAS_LOW16; NOP; CAS_HIGH16; uint8_t b = PINC;  // bit 1
      CAS_LOW16; NOP; CAS_HIGH16; uint8_t c = PINC;  // bit 2
      CAS_LOW16; NOP; CAS_HIGH16; uint8_t d = PINC;  // bit 3
      RAS_HIGH16;
      if (((a ^ exp) | (b ^ exp) | (c ^ exp) | (d ^ exp)) & 0x04) {
        sei();
        DDRC |= 0x02;
        error(passNr, runCBR ? 5 : 2);  // 5 = "CBR Timer fault" (CBR run); else checkerboard
        return;
      }
      casBeforeRasRefresh_16Pin();
    }
  }
  sei();
  DDRC |= 0x02;
}

/**
 * Run all test patterns on detected RAM chip
 *
 * Passes 0-1: Checkerboard coupling test, per-row write-then-read (ascending +
 *             descending, normal + inverted background). Replaces the former
 *             solid 0/F + A0-checkerboard constant patterns.
 * Patterns 4-5: Pseudo-random with retention testing (ordered access required)
 *
 * Quadrant error tracking:
 *   For T_4164, errors are tracked by quadrant (row A7 × col A7).
 *   After the checkerboard passes, quadrantErrors bitmap is evaluated by caller
 *   to identify TMS4532/MSM3732 variants.
 *   4ms→2ms retention fallback restores quadrant snapshot from the passes.
 */

static void run_16Pin_tests() {
  uint16_t total_rows = ramTypes[type].rows;

  if (CFG_32K_ACTIVE)
    quadrantErrors = 0;


  // Passes 0-1: checkerboard coupling test (ascending/normal + descending/inverted)
  // Path split:
  //  - 41256/41258: write-all -> read-all FPM path (fastPatternTest_16Pin, hidden CBR;
  //    the HM51258 supports hidden refresh, and its column address only changes while
  //    /CS is high here, so the missing column latch does not matter).
  //  - 41257: nibble-aware write-all -> read-all (fastPatternNibble_16Pin) — sweeps
  //    every nibble base; the 4 CAS toggles cover the {rowA8, colA8} nibble (the FPM
  //    path would leave colA1/A2 stuck at 0 -> 1/4 coverage on this chip).
  //  - 4164/4164_2MS/4532/3732/4816 use the per-row quadrant path (no CBR).
  for (uint8_t passNr = 0; passNr < 2; passNr++) {
    if (type == T_41257)
      fastPatternNibble_16Pin(passNr, false);  // nibble-aware: full column coverage
    else if (type == T_41256 || type == T_41258)
      fastPatternTest_16Pin(passNr, false);    // FPM page-mode
    else
      checkerQuadrant_16Pin(passNr);
  }

  if (CFG_32K_ACTIVE)
    // Snapshot after the checkerboard passes (before retention testing)
    quadrantErrorsAfterChecker = quadrantErrors;

  // ---- Patterns 4-5: pseudo-random WITH retention testing (ALL 16-pin types) ----
  // 5.0.3 revert: 41256 + 41257 use the SAME retention pipeline as the 4164 group
  // (writeRow_16Pin writes a whole row — WE stays low throughout — then, delayRows
  // rows later / after the retention delay, reads it back via checkRow_16Pin). The
  // checkerboard passes 0-1 above keep the new coupling path.
  if (ramTypes[type].flags & RAM_FLAG_NIBBLE_MODE) total_rows /= 2;  // A8 = nibble bit
  // T_4164 4ms->2ms retry: retryActive is armed ONCE per reset in test_16Pin
  // (5.0.9) — no longer here. Re-arming every loop iteration let a warm-degrading
  // chip downgrade silently mid-stress-test and keep "passing" at 2 ms.

  // Patterns 4-5: Pseudo-random with retention testing (needs sequential access)
pat45_start:
  for (uint8_t patNr = 4; patNr <= 5; patNr++) {
    if (patNr == 5) invertRandomTable();
    for (uint16_t row = 0; row < total_rows; row++) {
      writeRow_16Pin(row, ramTypes[type].columns, patNr);
      if (retryActive == 2) goto pat45_failed;
    }
  }
  goto pat45_done;

pat45_failed:
  // 4ms retention failed → retry with 2ms
  retryActive = 0;
  type = T_4164_2MS;
  if (CFG_32K_ACTIVE)
    quadrantErrors = quadrantErrorsAfterChecker;  // Discard 4ms retention errors

  generateRandomTable();
  goto pat45_start;

pat45_done:
  retryActive = 0;
}

//=======================================================================================
// DETECTION & SENSING LOGIC
//=======================================================================================

/**
 * Write a single bit to a specific row/column address
 *
 * @param row Row address to write to
 * @param col Column address to write to
 * @param data Data bit to write (0 or 1)
 */
static inline void write16Pin(uint16_t row, uint16_t col, uint8_t data) {
  DDRC |= 0x02;  // Ensure PC1 (Din) is OUTPUT for shared Din/Dout chips
  SET_ADDR_PIN16(row);
  // 5.0.10: shield the RAS-low window from the millis() timer ISR. Measured on a 4164:
  // exactly one window per run at 209 instead of 112 cycles (13.06 us, over the NMOS
  // tRAS max of 10 us) — the ISR fires every 1.024 ms and lands once in the ~1.5 ms
  // detection + address-test phase, which unlike the main loops ran unprotected.
  // setAddr16_Random is constant-time, so nothing else could stretch this window.
  // All five callers run with interrupts enabled, so a plain cli/sei pair is safe.
  cli();
  RAS_LOW16;
  WE_LOW16;
  // DIN back to OUTPUT: read16Pin releases it (shared Din/Dout parts) and SET_DIN_16
  // only drives PORTC, so every write after a read used to reach the chip through the
  // internal pull-up alone -- and a '0' through nothing at all, latching whatever the
  // ~5 pF DIN node still held. Harmless in the old walking-1 order (writes came first),
  // but the march reads and writes the same cell back to back. WE is already LOW, so the
  // chip's output is disabled and driving the shared pin here cannot contend.
  DDRC |= 0x02;
  setAddrData(col, data ? 0x04 : 0);
  CAS_LOW16;
  NOP;
  CAS_HIGH16;
  WE_HIGH16;
  RAS_HIGH16;
  sei();
}

/**
 * Read a single bit from a specific row/column address
 *
 * NOTE: For chips where Din/Dout are connected (e.g., 41256 in A501),
 * PC1 (Din) must be switched to INPUT before reading to avoid bus contention.
 *
 * @param row Row address to read from
 * @param col Column address to read from
 * @return Data bit read (0 or 1)
 */
static inline uint8_t read16Pin(uint16_t row, uint16_t col) {
  // Set Din to Input - fix for in-circuit testing
  PORTC &= ~0x02;
  DDRC &= ~0x02;
  SET_ADDR_PIN16(row);
  cli();  // see write16Pin: keep the millis ISR out of the RAS-low window
  RAS_LOW16;
  setAddrData(col, 0);
  CAS_LOW16;
  NOP;
  CAS_HIGH16;  // tCAC: sample only AFTER CAS_HIGH16 (94-156 ns), like checkRow_16Pin.
  uint8_t result = (PINC & 0x04) >> 2;  // was 2 NOPs then read = 31-94 ns, under tCAC
  RAS_HIGH16;
  sei();

  return result;
}

/**
 * Cell accessor for the decoder-alias march (see marchDecoder in common.h).
 *
 * 5.1.3: a rolling RAS-only refresh, four rows before EVERY access, replaces the former
 * CBR after each write. Counted on the 5.1.2 binary, a read+write step takes 34.3 us, and
 * on the row axis the cell of row 0 is written at the start of the up-element and read at
 * the end of the down-element: 510 steps = 17.5 ms on a 4164, 8.7 ms on a 4816, against a
 * tREF of 2-4 ms. The CBR did nothing for exactly those parts -- 4164 and 4816 have no
 * refresh counter (this file treats them that way everywhere else) -- and on the 41256,
 * where it works, one CBR per step still only came round every 8.8 ms. A part with
 * marginal retention was therefore reported as "Decoder Alias R", an address fault.
 * RAS-only works on every 16-pin type, like march18Pin and march4116 do it.
 *
 * Four rows per access: all 256 row addresses come round every 64 accesses = 1.7 ms
 * (counted: 842 cycles per read+write step). That is inside the 2 ms of the 2 ms/128-cycle
 * parts even without counting that A7 is a don't-care for their refresh, and the 4816
 * (A7 not connected) sees each of its 128 rows twice per sweep. A8 is not driven: 41256
 * and 41257 refresh on A0-A7.
 *
 * The row address is the counter scattered straight onto the port pins. A refresh sweep
 * only has to reach all 256 addresses, the order is free, so any one-to-one mapping will
 * do and the bits that already sit at their port position are used in place -- 2.4 us a
 * row, where setAddr16_Random() alone takes 5.7 us for its table lookups.
 *   bit 0 -> PD0 (A2)   bit 1 -> PD1 (A1)   bit 2 -> PB2 (A3)   bit 3 -> PB0 (A6)
 *   bit 4 -> PB4 (A4)   bit 5 -> PC4 (A0)   bit 6 -> PD6 (A7)   bit 7 -> PD7 (A5)
 * RAS stays low for 6 cycles = 375 ns (tRAS min is 150-250 ns on these parts). No cli:
 * an ISR landing in the pulse stretches it to ~7 us, still under the 10 us tRAS max.
 *
 * Cost: the march of a 4164 takes 68 ms instead of 45, that of a 41256 135 instead of 89.
 */
static uint8_t march16Ref;

static uint8_t march16Pin(uint16_t r, uint16_t c, uint8_t op) {
  for (uint8_t i = 4; i; i--) {
    uint8_t n = march16Ref++;
    PORTD = (PORTD & 0x3C) | (n & 0xC3);
    PORTB = (PORTB & 0xEA) | (n & 0x14) | ((n >> 3) & 0x01);
    if (n & 0x20) SBI(PORTC, 4);
    else CBI(PORTC, 4);
    RAS_LOW16;   // CAS is HIGH here (every access ends that way) -> RAS-only refresh
    NOP;
    NOP;
    NOP;
    NOP;
    RAS_HIGH16;
  }
  if (op == 2) return read16Pin(r, c);
  write16Pin(r, c, op);
  return 0;
}

/**
 * Check if RAM chip is present in socket
 *
 * Performs basic presence detection by writing and reading test patterns:
 * 1. Writes 0 to address 0
 * 2. Writes 1 to address 1
 * 3. Reads back both addresses and verifies values
 * 4. Re-reads address 0 to ensure data was retained
 *
 * This test confirms:
 * - Data lines are not floating (chip is inserted)
 * - Basic write/read functionality works
 * - Different addresses can hold different values
 *
 * @return true if RAM detected and responding, false if socket empty or chip faulty
 */
bool ram_present_16Pin(void) {
  // Write test pattern: 0 to row 0, 1 to row 1
  // Half-good chips (4532/3732) still respond here — they alias A7 but rows 0/1 are fine
  write16Pin(0, 0, 0);
  write16Pin(1, 0, 1);

  uint8_t r0 = read16Pin(0, 0);  // Should be 0
  uint8_t r1 = read16Pin(1, 0);  // Should be 1

  // for half good RAMs make sure we did not hit a broken col/row/bit so check another location
  // 5.1.3: the second pair sits in the DIAGONAL quadrant (rows and columns >= 128). Both
  // pairs used to lie in Q1, which is in the dead half of a TMS4532-4 (rows < 128) and of
  // an MSM3732-H (columns < 128) alike. Q1 and Q4 never share a dead half, so one pair is
  // always in the good one. A 4816 ignores A7 and sees these as (4,32) / (8,64) as before.
  write16Pin(132, 160, 0);
  write16Pin(136, 192, 1);

  uint8_t r2 = read16Pin(132, 160);  // Should be 0
  uint8_t r3 = read16Pin(136, 192);  // Should be 1

  return ((r0 == 0 && r1 == 1) || (r2 == 0 && r3 == 1));
}

// One alias probe relative to the base cell (b, b): 0 into the base, 1 into the peer,
// then read the base. Returns 0 if the peer is a different cell, 1 if it is the same one.
static uint8_t aliased16(uint16_t b, uint16_t prow, uint16_t pcol) {
  write16Pin(b, b, 0);
  write16Pin(prow, pcol, 1);
  return read16Pin(b, b);
}

/**
 * Detect RAM capacity and type for 16-pin DRAMs
 *
 * Detection sequence (all probes relative to one base cell, see aliased16):
 *   1. Pick the base: (0,0), or (170,170) if that cell does not hold both 0 and 1
 *   2. A8 alias test: base row vs base row + 256 → 41256 if distinct, else 4164-class
 *   3. A7 alias test on the row AND the column axis → 4816 if both alias
 *   4. Otherwise → T_4164 (TMS4532/MSM3732 detected via quadrant errors)
 *
 * Sets global 'type' to T_4164, T_41256, or T_4816.
 */
void sense41256_16Pin() {
  CAS_HIGH16;

  // ========== STEP 1: PICK A BASE CELL THAT WORKS ==========
  // 5.1.3: every alias test below reads ONE cell, so that cell has to be a good one. The
  // former step 1 only checked that (0,0) reads 0 and, if not, that (0,192) does -- and
  // steps 2 and 3 then used (0,0) regardless. A cell stuck at 0 there made step 2 read
  // "A8 decoded" and turned a 4164 into a 41256; stuck at 1 made it a 4816. And (0,0) is
  // in the dead half of a TMS4532-4 and of an MSM3732-H.
  // Two candidates in diagonal quadrants -- Q1 and Q4 never share a dead half -- and the
  // first one that holds a 1 AND a 0 becomes the base for all three probes. aliased16
  // with the base as its own peer writes 0 then 1 and reads 1; the plain write/read
  // after it covers the 0.
  uint16_t b = 0;                       // (0,0), Q1
  for (;;) {
    if (aliased16(b, b, b)) {           // holds a 1 ...
      write16Pin(b, b, 0);
      if (!read16Pin(b, b)) break;      // ... and a 0
    }
    if (b) error(0, 0);                 // neither candidate works: no functional RAM
    b = 0xAA;                           // (170,170), Q4. A 4816 folds it to (42,42).
  }

  // ========== STEP 2: A8 (4164 vs 41256) ==========
  if (!aliased16(b, b | 0x100, b)) {
    type = T_41256;  // A8 decoded → 256Kx1
    return;
  }

  // ========== STEP 3: A7, ROW AND COLUMN (4164 vs 4816) ==========
  // Only a part that ignores A7 on BOTH axes is a 4816. A7 aliased on one axis alone is
  // left as T_4164: the march and the quadrant evaluation decide what that is.
  type = T_4164;
  if (aliased16(b, b ^ 0x80, b) && aliased16(b, b, b ^ 0x80))
    type = T_4816;  // 128 rows x 128 columns → 16Kx1
}

/**
 * Detect if a 41256 is actually a 41257 (nibble mode DRAM)
 *
 * Uses nibble mode for BOTH writing and reading, making the detection
 * robust against CAS timing margins. Since write and read use the same
 * CAS toggle mechanism, the internal nibble counter behaves identically
 * in both phases — even if CAS HIGH time is borderline and causes counter
 * resets, both phases reset symmetrically and the pattern still matches.
 *
 * Detection sequence:
 *   1. Clear cols 0-3 to 0 (standard single writes)
 *   2. Nibble WRITE: 1,0,1,0 via 4 CAS toggles (WE low, address fixed at 0)
 *   3. Nibble READ: 4 CAS toggles (WE high), capture Dout after each CAS↓
 *   4. Evaluate captured values
 *
 * Expected results:
 *   41257 (nibble mode): Write reaches cols 0-3, read returns [1,0,1,0] ✓
 *   41256 (no nibble):   All CAS hits col 0 only
 *                        Write: col 0 overwritten 4× with last value 0
 *                        Read:  col 0 read 4× → [0,0,0,0]
 *
 * CAS timing note:
 *   Din for the next nibble is pre-loaded while CAS is still LOW (data is
 *   latched at CAS↓). This minimizes CAS HIGH time to ~125ns.
 *
 * Must be called after sense41256_16Pin() detects T_41256.
 */
static void detect41257_16Pin() {
  // ===== STEP 1: Clear all 4 A8 row/col combinations =====
  // A8 is shared for row and column addressing. On 41257, A8 maps to nibble counter.
  // Must clear all combinations to ensure nibble test reads known-zero state.
  write16Pin(0, 0, 0);      // row_A8=0, col_A8=0
  write16Pin(0, 256, 0);    // row_A8=0, col_A8=1
  write16Pin(256, 0, 0);    // row_A8=1, col_A8=0
  write16Pin(256, 256, 0);  // row_A8=1, col_A8=1

  // ===== STEP 2: Nibble mode WRITE — 1,0,1,0 to cols 0-3 =====
  // Din pre-loaded during CAS LOW to keep CAS HIGH minimal (tNCH)
  DDRC |= 0x02;       // Ensure DIN is OUTPUT
  SET_ADDR_PIN16(0);  // Address bus = 0 (row 0, column 0)
  RAS_LOW16;          // Latch row 0
  WE_LOW16;           // Write mode

  // Nibble 0 → col 0: Din=1
  PORTC |= 0x02;   // Din=1
  NOP;             // tDS: data setup before CAS↓
  CAS_LOW16;       // CAS↓: latch write, counter starts at col 0
  NOP;             // tCAS: CAS low pulse width
  CAS_HIGH16;      // CAS↑: counter → col 1
  PORTC &= ~0x02;  // Pre-load Din=0 for nibble
  NOP;             // tNRH: nibble recovery
  // Nibble 1 → col 1: Din=0
  CAS_LOW16;      // CAS↓: latch write to col 1
  NOP;            // tCAS
  CAS_HIGH16;     // counter → col 2
  PORTC |= 0x02;  // Pre-load Din=1 for nibble 2
  NOP;            // tNRH
  // Nibble 2 → col 2: Din=1
  CAS_LOW16;       // CAS↓: latch write to col 2
  NOP;             // tCAS
  CAS_HIGH16;      // counter → col 3
  PORTC &= ~0x02;  // Pre-load Din=0 for nibble 3
  NOP;             // tNRH
  // Nibble 3 → col 3: Din=0
  CAS_LOW16;  // CAS↓: latch write to col 3
  NOP;
  NOP;  // tCAS: ensure last write completes
  CAS_HIGH16;
  NOP;  // tWR: write recovery
  WE_HIGH16;
  NOP;  // tRWL: WE-to-RAS recovery
  RAS_HIGH16;
  // ===== STEP 3: Nibble mode READ — 4× CAS toggle, capture Dout =====
  PORTC &= ~0x02;
  DDRC &= ~0x02;  // Din as INPUT (shared Din/Dout chips)

  SET_ADDR_PIN16(0);  // Address bus = 0 (row 0, column 0)
  RAS_LOW16;          // Latch row 0
  NOP;                // tRCD: RAS-to-CAS delay

  // Nibble 0 → read col 0
  // All four nibble reads sample AFTER CAS_HIGH16 (aperture 94-156 ns), matching
  // fastPatternNibble_16Pin. They used to read 2 NOPs after CAS↓ = 31-94 ns, under the
  // tCAC of a slow grade -> v0 reads 0 -> a good 41257 is demoted to 41256 and then
  // driven in page mode, which this part does not support.
  CAS_LOW16;   // CAS↓: latch col 0
  NOP;
  CAS_HIGH16;  // CAS↑: counter → col 1
  uint8_t v0 = PINC;  // Capture Dout (bit 2)
  NOP;                // tNRH

  // Nibble 1 → read col 1
  CAS_LOW16;
  NOP;  // tNCAC: nibble CAS access time
  CAS_HIGH16;
  uint8_t v1 = PINC;
  NOP;

  // Nibble 2 → read col 2
  CAS_LOW16;
  NOP;
  CAS_HIGH16;
  uint8_t v2 = PINC;
  NOP;

  // Nibble 3 → read col 3
  CAS_LOW16;
  NOP;
  CAS_HIGH16;
  uint8_t v3 = PINC;

  RAS_HIGH16;
  DDRC |= 0x02;  // Restore Din as OUTPUT

  // ===== STEP 4: Evaluate — check Dout (PC2 = 0x04) =====
  // 41257: [1,0,1,0] → nibble mode confirmed
  // 41256: [0,0,0,0] → no nibble mode (col 0 = 0, read 4×)
  if ((v0 & 0x04) && !(v1 & 0x04) && (v2 & 0x04) && !(v3 & 0x04)) {
    type = T_41257;
  }
}

/**
 * Detect a static column 256Kx1 (41258, e.g. HM51258) among the 41256s (5.3.0).
 *
 * A static column part does not latch the column address: while RAS and /CS (its CAS pin)
 * are low, Dout follows the column address after tAA. A page-mode 41256 latches the column
 * at the CAS fall and keeps showing that cell. So two cells of row 0 get opposite levels,
 * the row is opened at column 0 with CAS low, and the column is switched to 0xA6 with CAS
 * still low. Only a static column part answers with the second level. Run with both
 * polarities, so neither a stuck Dout nor one weak cell can fake it; anything else leaves
 * the part a 41256, which every path here tests correctly.
 *
 * Column 0xA6 = A1 A2 A5 A7 = PD1 PD0 PD7 PD6: the switch is ONE PORTD write and every
 * other address pin stays where row 0 / column 0 put it. WE stays high, so on a page-mode
 * part the address change under a low CAS is a plain don't-care.
 * Timing, counted on the binary (HM51258: tRAC 85-150 ns, tCAC 25-35 ns, tAA 40-70 ns):
 * the PINC reads sample 2-2.5 cycles (125-156 ns) after the CAS fall and after the column
 * switch, 4.5 cycles (280 ns) after the RAS fall -- the same aperture read16Pin uses. RAS
 * stays low 15 cycles (0.94 us; LA on an HM51258: 0.935 us) under cli, far inside the
 * 10 us tRAS max. A slow page-mode 41256 (tCAC 100 ns, tRAC 200 ns) that misread here
 * could only fail the first check, which leaves it a 41256: the probe cannot turn a
 * page-mode part into a 41258.
 * Must be called after detect41257_16Pin() left the type at T_41256.
 */
static void __attribute__((noinline)) detect41258_16Pin() {
  uint8_t sc = 1;
  for (uint8_t v = 0; v < 2; v++) {
    write16Pin(0, 0, v);
    write16Pin(0, 0xA6, v ^ 1);
    PORTC &= ~0x02;  // Din as input, like read16Pin
    DDRC &= ~0x02;
    SET_ADDR_PIN16(0);                     // row 0 = column 0: all address pins low
    uint8_t pd = (PORTD & 0x3C) | 0xC3;    // the same with column 0xA6
    cli();
    RAS_LOW16;
    CAS_LOW16;
    NOP;
    NOP;
    NOP;
    uint8_t a = PINC;  // column 0: v on every part
    PORTD = pd;        // column 0xA6 with CAS still low
    NOP;
    NOP;
    NOP;
    uint8_t b = PINC;  // static column: v ^ 1, page mode: still v
    CAS_HIGH16;
    RAS_HIGH16;
    sei();
    if (((a >> 2) & 1) != v || ((b >> 2) & 1) == v) sc = 0;
  }
  DDRC |= 0x02;  // Din back to output, as detect41257_16Pin leaves it
  if (sc) type = T_41258;
}

/**
 * Verify all address lines and decoder logic function correctly
 *
 * 1. checkAddressShorts: every address pin is driven low in turn; another one reading
 *    low too is a short between two address lines (error 6).
 * 2. Decoder-alias march (marchAxes with march16Pin, MATS+ over the row axis, then the
 *    column axis): a dead or stuck A<b> trips at address 2^b ("Addressline A<b>"),
 *    any other alias reads "Decoder Alias R/C".
 *
 * Special 4532 Handling:
 * On a 4164 with 32K detection on, the march result is held (marchScan) until the
 * quadrant evaluation can tell a half-good 4532/3732 from a faulty 4164; only the
 * results a half-good part produces by design wait for it, every other one is
 * reported at once.
 */
void checkAddressing_16Pin(void) {
  checkAddressShorts(0x15, (type == T_41256 || type == T_41257 || type == T_41258) ? 0x11 : 0x10, 0xC3);

  // Restore I/O direction: checkAddressShorts leaves all address pins as inputs with pull-ups
  DDRB = 0b00111111;
  PORTB = 0b00101010;  // RAS=HIGH, WE=HIGH
  DDRC = 0b00011011;
  PORTC = 0b00001000;  // CAS=HIGH
  DDRD = 0b11000011;
  PORTD = 0x00;

  uint16_t max_rows = ramTypes[type].rows;
  uint16_t max_cols = ramTypes[type].columns;

  CAS_HIGH16;
  RAS_HIGH16;

  // ========== DECODER-ALIAS MARCH (replaces the walking-1 address test) ==========
  // 5.1.1: the old walking-1 loops only compared address 0 against the 2^b peers, so an
  // alias between two arbitrary rows (or columns) walked straight through them -- and
  // through the pattern tests too, because those verify a row before the aliasing row
  // has been written. MATS+ over each axis closes that completely and still names the
  // line for the fault the walking-1 test was there for: a dead or stuck A<b> makes a
  // and a^2^b alias, so the up-element trips at exactly a = 2^b (see marchAxes).
  // 4164 with 32K detection on: scan the FULL array, but do not act on the result yet.
  // A plain 4164 must pass all 256x256 by definition; a half-good 4532/3732 must NOT,
  // because half of its array is dead or aliased BY DESIGN. So the march is itself the
  // sharpest 32K indicator there is -- what it cannot do is tell which of the two it is
  // looking at, and reporting here would throw out a good 4532 before the quadrant
  // evaluation ever gets to classify it (a TMS4532-4 has rows 0..127 dead and would fail
  // at the very first address). The verdict is therefore held until that evaluation:
  //   quadrantErrors != 0 -> half-good part, the march failure is explained, discard it
  //   quadrantErrors == 0 -> a plain 4164, so the failure was real -> report it there
  // This is the same deferral the old walking-1 A7 step used, just with full coverage.
  // It also matters that NOTHING ELSE on this type can see a decoder alias: the
  // checkerboard (checkerQuadrant_16Pin, LAG 2) and the random passes (delayRows 2) read
  // row j at step j+2, i.e. before an aliasing row j+k (k > 2) has been written, so
  // neither read ever sees wrong data -- which is equally why a genuine alias leaves
  // quadrantErrors at 0 and lands in the branch that reports it.
  // 5.1.3: T_4164_2MS belongs here as well. The 4 ms -> 2 ms downgrade happens inside
  // iteration 1, AFTER this function ran, so from iteration 2 on a downgraded part arrives
  // as T_4164_2MS. With only T_4164 in the condition it fell through to marchAxes() below,
  // which reports at once -- and a half-good part that had just been classified and passed
  // then failed its second loop run on the half that is dead by design. The evaluation in
  // test_16Pin has always handled both types; only this gate did not.
  if (CFG_32K_ACTIVE && (type == T_4164 || type == T_4164_2MS)) {
    march4164 = marchScan(256, 256, &march16Pin);
    // Report NOW unless the failure is one a half-good part produces BY DESIGN. Exactly
    // three results are ambiguous: the row A7 boundary (code 7 -> 8 here), the column A7
    // boundary (code 23 -> 24) and a dead cell (0x8000) — a TMS4532 is split at A7
    // row-wise, an MSM3732 column-wise, and a dead half surfaces as a dead cell. Nothing
    // else can be a clean split, so it is a real fault and has to be named here.
    // 5.1.1 fix: deferring EVERY failure to the quadrant evaluation was wrong — the
    // pattern passes run first and abort on their own, so a stuck address line on any
    // pin but A7 was reported as the far vaguer "Error Checkerboard"/"Error RandomData"
    // while the march had already identified the line.
    if (march4164 && march4164 != 0x8000 && march4164 != 8 && march4164 != 24)
      error((uint8_t)(march4164 - 1), 1);
    return;
  }

  // 41257 marches its FULL 512x512 like a 41256 (owner-confirmed): A8 is only unusable in
  // NIBBLE mode, where the chip cycles it internally row- and column-wise. write16Pin and
  // read16Pin are single accesses -- one CAS toggle per RAS cycle -- so A8 addresses
  // normally there, and checkAddressShorts already drives it (PORTC mask 0x11 for this
  // type). Only the pattern and retention paths stay nibble-based at 256x256.
  marchAxes(max_rows, max_cols, &march16Pin);
}

//=======================================================================================
// CORE READ/WRITE FUNCTIONS (OPTIMIZED WITH NESTED LOOPS)
//=======================================================================================

/**
 * Open the specified row (RAS-only, no CAS)
 *
 * 1. Deasserts RAS (precharge)
 * 2. Sets row address on multiplexed bus
 * 3. Asserts RAS to latch row address
 *
 * RAS stays LOW on return: the caller either runs page accesses on the open row or
 * raises RAS, which completes a RAS-only refresh of the row (all its columns).
 *
 * @param row Row address to refresh (0-255 for 4164, 0-511 for 41256)
 */
void rasHandling_16Pin(uint16_t row) {
  RAS_HIGH16;             // Deassert RAS
  setAddr16_Random(row);  // Set row address on bus
  RAS_LOW16;              // Assert RAS to latch address
}

// Retention read-back thunk for the shared retentionTail (patterns 4-5)
static void retCheck_16Pin(uint16_t row, uint8_t patNr) {
  checkRow_16Pin(ramTypes[type].columns, row, patNr, 3);
}

//=======================================================================================
// 41258 STATIC COLUMN ROW PATH (patterns 4-5) — 5.3.0
//=======================================================================================
// Like the 514258/514402 in the 20-pin socket, the 41258 writes and reads its random rows
// in static column mode: /CS (the CAS pin) goes low once per RAS window and every column
// after that is reached by changing the address alone -- read after tAA, written by a
// /WE pulse (the HM51258 write is edge-triggered on the later of /CS and /WE falling).
// So every cell of every row goes through the column path that has no latch, which the
// page-mode checkerboard and the march never use. Checkerboard, march and CBR test stay
// the 41256 ones.
// RAS windows: SC_BURST columns each, the row re-opened from a port snapshot in between
// (RAS-only, CAS and /WE high at every RAS fall). The HM51258 allows 75 us of RAS low in
// static column mode, but other 41258s are not documented here, so the windows stay
// under the 10 us of a normal cycle. Counted on the 5.3.0 binary (cycle-exact simulation):
// 256 windows per row, 71 cycles (4.44 us) reading and 72-74 (4.62 us) writing -- with 4
// columns a window would be 177 cycles = 11 us. The read samples Dout 2.5 cycles
// (156 ns) after the last port write of the column (tAA 40-70 ns on the HM51258); /WE is
// low for 2 cycles (tWP 15-30 ns) and the next address change comes >= 1 us after it
// (tPWH 80-140 ns). Row: 1468.8 us reading, 1500.7 us writing, first to last RAS edge
// (see the ramTypes[] note for T_41258). The LA on an HM51258 (28.12.2026) shows the same
// windows (4.435-4.437 / 4.498-4.625 us) and rows (1468.8 / 1500.5-1501.0 us).
// Port masks: B 0xE8 keeps WE (PB3, high) and clears RAS (PB1) and A3/A4/A6, so a
// column write keeps the row open; C 0xE4 clears CAS (PC3), DIN (PC1), A0 and A8.
#define SC_BURST 2

/**
 * One row of patterns 4-5 in static column mode: wr != 0 writes it, wr == 0 reads it back
 * and reports a mismatch. One function for both, so the setup and the register save exist
 * once; the column loop is spelled out per direction, so neither tests wr per column.
 */
static void __attribute__((noinline)) rowSC_16Pin(uint16_t row, uint8_t patNr, uint8_t wr) {
  if (wr) {
    DDRC |= 0x02;    // Din output
  } else {
    PORTC &= ~0x02;  // Din input, as checkRow_16Pin
    DDRC &= ~0x02;
  }
  uint16_t row_mix = row + (row >> 4);
  uint8_t err = 0;
  cli();
  RAS_HIGH16;
  CAS_HIGH16;
  WE_HIGH16;
  setAddr16_Random(row);
  uint8_t row_b = PORTB, row_c = PORTC, row_d = PORTD;  // RAS, CAS, WE high
  for (uint8_t chunk = 0; chunk < 16; chunk++) {
    uint8_t base_b = (row_b & 0xE8) | pgm_read_byte(&lut_16_high_b[chunk]);
    uint8_t base_c = (row_c & 0xE4) | pgm_read_byte(&lut_16_high_c[chunk]);
    uint8_t base_d = (row_d & 0x3C) | pgm_read_byte(&lut_16_high_d[chunk]);
    uint16_t vb = (uint16_t)(chunk << 5) ^ row_mix;
    uint8_t K = (uint8_t)(vb ^ (vb >> 8));  // same data as writeRow_16Pin (mix8)
    const struct LutLow16 *ll = &lut_16_low[32];
    uint8_t c = 32;
    do {
      PORTB = row_b;  // row address, RAS still high (precharge)
      PORTC = row_c;
      PORTD = row_d;
      RAS_LOW16;
      CAS_LOW16;      // /CS low with the row address on the bus; from here the column
                      // follows the address
      if (wr) {
        for (uint8_t k = SC_BURST; k; k--) {
          c--;
          ll--;
          uint8_t vc = base_c | ll->pc;
          if (randomTable[(uint8_t)(K ^ c)] & 0x04) vc |= 0x02;  // Din
          PORTB = base_b | ll->pb;  // /WE high while the address changes
          PORTD = base_d | ll->pd;
          PORTC = vc;
          WE_LOW16;  // the write: falling /WE with /CS low
          WE_HIGH16;
        }
      } else {
        for (uint8_t k = SC_BURST; k; k--) {
          c--;
          ll--;
          uint8_t e = randomTable[(uint8_t)(K ^ c)];
          PORTB = base_b | ll->pb;
          PORTD = base_d | ll->pd;
          PORTC = base_c | ll->pc;  // column complete: Dout follows after tAA
          NOP;
          NOP;
          err |= PINC ^ e;
        }
      }
      CAS_HIGH16;
      RAS_HIGH16;
    } while (c);
  }
  sei();
  DDRC |= 0x02;
  if (err & 0x04) error(patNr + 1, 3);  // "Error RandomData", as checkRow_16Pin
}

static void checkRowSC_16Pin(uint16_t row, uint8_t patNr) {  // retentionTail callback
  rowSC_16Pin(row, patNr, 0);
}

static void __attribute__((noinline)) writeRowSC_16Pin(uint16_t row, uint8_t patNr) {
  rowSC_16Pin(row, patNr, 1);
  retentionTail(row, ramTypes[type].rows - 1, patNr, checkRowSC_16Pin);
}

/**
 * Write test pattern to entire row using optimized page mode
 *
 * This function performs high-speed page mode writes using split lookup tables
 * and nested loops for maximum performance. Marked with __attribute__((hot))
 * for compiler optimization.
 *
 * Only used for the pseudo-random patterns 4-5 (the checkerboard passes 0-1 run
 * through checkerQuadrant_16Pin, fastPatternTest_16Pin or fastPatternNibble_16Pin).
 * Writes the whole row, then performs retention testing by reading a row written
 * `delayRows` iterations earlier. A 41258 is handed to the static column path
 * (writeRowSC_16Pin) at the start.
 *
 * Operation Sequence:
 * 1. Asserts RAS with row address
 * 2. Asserts WE for write mode
 * 3. For each column: sets column address + random data, pulses CAS
 * 4. Writes the complete row before any read-back, ensuring proper RAS cycling
 *    between write and read (required by chips like the Toshiba 41257).
 *
 * Optimization Strategy:
 * - Outer loop handles high address bits (A5-A8) in 32-column chunks
 * - Inner loop handles low address bits (A0-A4) for fast sequential access
 * - Pre-calculates base port values to minimize operations in inner loop
 * - Disables interrupts during critical timing sections
 *
 * Data Bit Mapping:
 * - Data is checked against bit 2 (0x04) to match DOUT on PC2
 * - DIN is set on bit 1 (0x02) on PC1
 * - IMPORTANT: base_c is masked with 0xEC to clear DIN bit, allowing clean setting
 *
 * 4532 Detection:
 * All pattern errors are detected by checkRow_16Pin which tracks column
 * position for half-functional chip detection (4532/3732 variants).
 *
 * @param row Row address to write (0-255 for 4164, 0-511 for 41256)
 * @param cols Number of columns in row (256 for 4164, 512 for 41256)
 * @param patNr Pattern number (4 = pseudo-random, 5 = inverted pseudo-random)
 */
void __attribute__((hot)) writeRow_16Pin(uint16_t row, uint16_t cols, uint8_t patNr) {
  if (type == T_41258) {  // 5.3.0: static column write/read, see above
    writeRowSC_16Pin(row, patNr);
    return;
  }
  // Last row for retention testing
  // For nibble mode, only half the rows are iterated (A8 selects nibble, not row)
  uint16_t total_rows = ramTypes[type].rows;
  if (ramTypes[type].flags & RAM_FLAG_NIBBLE_MODE) total_rows /= 2;
  uint16_t last_row = total_rows - 1;

  // Ensure PC1 (Din) is OUTPUT for writing (required for shared Din/Dout chips)
  DDRC |= 0x02;
  CAS_HIGH16;

  // Calculate number of 32-column chunks
  uint8_t num_chunks = cols >> 5;
  bool is_nibble = (ramTypes[type].flags & RAM_FLAG_NIBBLE_MODE);

  if (!is_nibble) {
    // ====== Non-nibble (4164/4164_2MS/4816/4532/3732/41256): page-mode write with
    // an INLINE ROW-SNAPSHOT tRAS recycle. The NMOS generation specs tRAS max =
    // 10 us with NO page-mode allowance; the old 4/8-col cadence measured
    // 11.8-23.9 us. Restoring the three snapshotted ports + a RAS toggle re-opens
    // the row in ~0.4 us (vs ~2.5 us via setAddr16_Random), so the recycle runs
    // every 2 columns -> window ~6.0-6.6 us. Designed calibration-neutral (cheap
    // recycle x higher frequency ~ the old per-row recycle total). WE stays LOW
    // for the whole row write. ======
    uint16_t row_mix = row + (row >> 4);  // mix8 row part, hoisted per row
    cli();  // BEFORE the row open: an ISR landing between RAS_LOW and a later cli()
            // stretches that RAS window by ~6-7 us (LA: ~15 us spikes, ~2 per ms)
    rasHandling_16Pin(row);
    WE_LOW16;
    // Snapshot AFTER row open + WE low: a port restore reproduces the full row-open
    // state (stale DIN bit is don't-care — the next cell rewrites PORTC before CAS).
    // TWO PORTB variants are needed because mask 0xEA keeps the RAS bit (PB1):
    //  - row_b (RAS LOW, as snapshotted) feeds base_b -> the CELLS keep the row open;
    //  - row_b_hi (RAS forced HIGH) is the RECYCLE restore -> RAS must stay high while
    //    the ports are restored; a low RAS bit would re-latch the row one cycle after
    //    RAS_HIGH16 with PORTC/PORTD still holding COLUMN state (garbage row, ~62 ns
    //    tRP). The trailing RAS_LOW16 is the real, full-address falling edge.
    uint8_t row_b = PORTB, row_c = PORTC, row_d = PORTD;
    uint8_t row_b_hi = row_b | 0x02;
    for (uint8_t chunk = 0; chunk < num_chunks; chunk++) {
      uint8_t hb = pgm_read_byte(&lut_16_high_b[chunk]);
      uint8_t hc = pgm_read_byte(&lut_16_high_c[chunk]);
      uint8_t hd = pgm_read_byte(&lut_16_high_d[chunk]);
      // Bases derived from the SNAPSHOT (the recycle restores the ports to exactly
      // this state) -> loop-invariant per chunk, no PORTx re-reads after recycles.
      uint8_t base_b = (row_b & 0xEA) | hb;
      uint8_t base_c = (row_c & 0xEC) | hc;
      uint8_t base_d = (row_d & 0x3C) | hd;
      // K-hoist: mix8(chunkBase|c, row) == K ^ c for c in 0..31 (c only touches the low
      // 5 bits, which are 0 in chunkBase) -> compute K once per chunk; per cell a single
      // eor replaces the whole mix8 + 16-bit OR. Table indices are IDENTICAL to mix8 ->
      // bit-identical data pattern, no recalibration.
      uint16_t vb = (uint16_t)(chunk << 5) ^ row_mix;
      uint8_t K = (uint8_t)(vb ^ (vb >> 8));

      // 5.0.10 (HW-measured, 3732H/41256/4816): same tRAS fix as checkRow_16Pin — the
      // per-chunk setup above used to sit inside the RAS-low window, making the row-open
      // window 170 cycles (10.6 us) once per row, past the NMOS tRAS max of 10 us.
      // No port restore needed: nothing wrote PORTB/C/D since the row address was placed.
      // WE stays low across this cycle exactly as it does across the burst recycle below.
      RAS_HIGH16;
      NOP;
      RAS_LOW16;

      // Burst loop: descending order (31..0), recycle after every 2 cells (skipped
      // after the last cell of the last chunk — the outer CAS/RAS_HIGH16 ends that).
      uint8_t c = 32;
      do {
        for (uint8_t k = 2; k; k--) {
          c--;
          // One address calc (ldd Z+0/+1/+2) BEFORE the randomTable access clobbers Z.
          // (A running `ll--` pointer was tried: -5 cyc/cell but Z gets pinned -> K
          // spills to the stack and the table access moves to X = +40 B flash for
          // ~0.16 s. Not worth it; the c*3 recompute stays.)
          const struct LutLow16 *ll = &lut_16_low[c];
          uint8_t lb = ll->pb, lc = ll->pc, ld = ll->pd;
          uint8_t val_c = base_c | lc;
          uint8_t data_check = randomTable[(uint8_t)(K ^ c)];
          if (data_check & 0x04) val_c |= 0x02;
          CAS_HIGH16;
          PORTB = base_b | lb;
          PORTD = base_d | ld;
          PORTC = val_c;
          CAS_LOW16;
        }
        if (c > 0 || chunk < num_chunks - 1) {
          CAS_HIGH16;        // end the write strobe (cell left CAS low)
          RAS_HIGH16;        // inline row-snapshot recycle (RAS-only, no CBR)
          PORTB = row_b_hi;  // restore with RAS kept HIGH (~375 ns precharge)
          PORTC = row_c;
          PORTD = row_d;
          RAS_LOW16;         // real falling edge: full row address on all ports
        }
      } while (c);
    }
    CAS_HIGH16;
    WE_HIGH16;
    RAS_HIGH16;  // close the row BEFORE sei(): a pending timer ISR (blocked for the
    sei();       // whole cli row, so almost always pending) fires immediately at sei
                 // and would stretch the still-open last RAS window by ~7 us
  } else {
    // ====== NIBBLE PATH (41257): Single access — one RAS cycle per cell ======
    // No page mode → no tRAS max problem. ~1.2µs/cell, ~315ms per pass.
    WE_LOW16;
    cli();  // keep ISR jitter out of the nibble CAS bursts / RAS-low windows
    for (uint16_t col = 0; col < cols / 2; col++) {
      setAddr16_Random(row);
      RAS_LOW16;
      uint8_t data0 = randomTable[mix8(col, row)];
      uint8_t data1 = data0 >> 1;
      uint8_t data2 = data0 << 1;
      uint8_t data3 = data0 << 2;
      setAddr16_Random(col);
      SET_DIN_16(data0);
      CAS_LOW16;
     // NOP;
      CAS_HIGH16;
      SET_DIN_16(data1);
      CAS_LOW16;
     // NOP;
      CAS_HIGH16;
      SET_DIN_16(data2);
      CAS_LOW16;
    //  NOP;
      CAS_HIGH16;
      SET_DIN_16(data3);
      CAS_LOW16;
    //  NOP;
      CAS_HIGH16;
      RAS_HIGH16;  // reset the nibble counter for the next base
    }
    sei();
    WE_HIGH16;
  }

  // ========== RETENTION TESTING (patterns 4-5; all types incl. 41257 nibble) ==========
  if (is_nibble) {
    // 41257 refresh-split retention. The nibble row cycle is ~4.5 ms (≈ tREF), so the
    // shared write→check pipeline ages each cell ~9 ms (~2.25× tREF) and risks false-
    // failing in-spec parts. A RAS-only refresh of the just-written row halves that:
    //   write(N) →[check(N-1) ~4.5ms]→ refresh(N) →[write(N+1) ~4.5ms]→ check(N)
    // ORDER IS CRITICAL — check BEFORE refresh (refreshing a still-fresh row collapses
    // it back to one ~9 ms window). Refresh inlined (rasHandling + RAS high; there is
    // no refreshRow_16Pin function). Aging is the implicit check()/
    // write() runtime (delays[1]=0); delayRows effectively 1.
    // CONFIRMED (owner, 5.0.10): the 41257 cycles A8 internally, row- AND column-wise,
    // so one RAS-only refresh on A0-A7 re-arms both A8 halves of the row. Same reason FPM
    // is unusable on this part and every path here is nibble-based (256x256 bases, the
    // 4 CAS toggles cover {rowA8, colA8} -> full 512x512 coverage).
    // MEASURED: the split holds each half at 4.11 ms = 103% of the 4 ms spec.
    if (row) {
      retCheck_16Pin(row - 1, patNr);            // verify previous row (~tREF since its refresh)
      if (row == last_row) {
        retCheck_16Pin(row, patNr);              // drain last row (aged ~tREF by the check above)
      } else {
        cli();                                   // protect the refresh RAS pulse (tRAS-max)
        rasHandling_16Pin(row); RAS_HIGH16;      // RAS-only refresh: re-arm the just-written row
        sei();
      }
    }
    // row 0: written fresh; aged only by write(1) before its check on the next call.
  } else {
    // All other 16-pin types: shared retentionTail (common.cpp) — delays[1] + delayRows
    // pipeline, last-row drain with simulated writeTime. retCheck_16Pin re-supplies cols.
    retentionTail(row, last_row, patNr, retCheck_16Pin);
  }
}


/**
 * Verify test pattern in row using optimized page mode read
 *
 * This function reads back and verifies previously written test patterns using the same
 * optimized split lookup table approach as writeRow_16Pin. It implements sophisticated
 * 4532 half-functional chip detection logic that allows testing to continue when errors
 * are confined to one half of the address space.
 *
 * Data Bit Mapping:
 * - Data is read from DOUT on PC2 (bit 2 of PINC)
 * - Expected data is XORed with PINC and masked with 0x04 to check bit 2
 * - This matches the data bit handling in writeRow_16Pin where DIN is on PC1
 *
 * Optimization Strategy:
 * - Uses split lookup tables to minimize inner loop overhead
 * - Outer loop handles A5-A8 in 32-column chunks (8 or 16 iterations for 4164/41256)
 * - Inner loop handles A0-A4 as fast sequential access (32 iterations)
 * - Pre-calculates base port values to eliminate redundant bit manipulation
 * - Disables interrupts during entire read sequence for consistent timing
 *
 * Quadrant Error Detection:
 * Errors are tracked by quadrant using row A7 and col A7:
 *   qbit = ((row>=128)?2:0) | ((col>=128)?1:0)
 * If not all 4 quadrants are bad, returns without error.
 * After all patterns, caller evaluates quadrantErrors via LUT.
 *
 * @param cols Number of columns to verify (256 for 4164/4816/4532, 512 for 41256/41257)
 * @param row Row address to verify (0-255 for 4164/4816, 0-511 for 41256)
 * @param patNr Pattern number being verified (4 = random, 5 = random inverted).
 *              Only the random patterns reach this function.
 * @param check Error code to report if verification fails (the only caller,
 *              retCheck_16Pin, passes 3 = retention error)
 *
 * @note The expected value is regenerated from randomTable using mix8(col, row).
 *
 * @note Function calls error() and never returns if a real failure is detected.
 *       For 4532 chips, errors in the expected bad half cause early return without error.
 */
void __attribute__((hot)) checkRow_16Pin(uint16_t cols, uint16_t row, uint8_t patNr, uint8_t check) {
  // Only ever called for the random patterns 4-5; the checkerboard passes 0-1
  // verify inline in fastPatternTest_16Pin. Expected data therefore always comes
  // from randomTable via mix8() — there is no constant-pattern path here.

  // Calculate number of 32-column chunks
  uint8_t num_chunks = cols >> 5;
  uint8_t row_errors = 0;  // Bit 0 = col<128 error, bit 1 = col>=128 error
  bool is_nibble = (ramTypes[type].flags & RAM_FLAG_NIBBLE_MODE);

  // Switch PC1 (Din) to INPUT for shared Din/Dout chips (e.g., 41256 in A501)
  PORTC &= ~0x02;
  DDRC &= ~0x02;

  if (!is_nibble) {
    // ====== Non-nibble read (4164/4164_2MS/4816/4532/3732/41256): page mode with an
    // INLINE ROW-SNAPSHOT tRAS recycle every 2 columns (see writeRow_16Pin — NMOS
    // tRAS max 10 us, no page-mode allowance; old 4/8-col cadence was 11.8-23.9 us).
    // 41257 uses the nibble path below. (Since the 5.0.3 revert the 41256 random
    // retention runs HERE, not through fastPatternTest_16Pin.)
    uint16_t row_mix = row + (row >> 4);  // mix8 row part, hoisted per row
    cli();  // BEFORE the row open (see writeRow_16Pin: ISR-stretched RAS windows)
    rasHandling_16Pin(row);
    // Snapshot AFTER row open (WE stays high for the whole read). Two PORTB variants
    // (see writeRow_16Pin): row_b (RAS LOW, as snapshotted) feeds base_b -> the cells
    // keep the row open (mask 0xEA carries the RAS bit into base_b!); row_b_hi (RAS
    // forced HIGH) is the recycle restore -> no premature re-latch on stale columns.
    uint8_t row_b = PORTB, row_c = PORTC, row_d = PORTD;
    uint8_t row_b_hi = row_b | 0x02;
    for (uint8_t chunk = 0; chunk < num_chunks; chunk++) {
      uint8_t hb = pgm_read_byte(&lut_16_high_b[chunk]);
      uint8_t hc = pgm_read_byte(&lut_16_high_c[chunk]);
      uint8_t hd = pgm_read_byte(&lut_16_high_d[chunk]);
      // Bases from the snapshot — loop-invariant (the recycle restores the ports).
      uint8_t base_b = (row_b & 0xEA) | hb;
      uint8_t base_c = (row_c & 0xEC) | hc;
      uint8_t base_d = (row_d & 0x3C) | hd;
      uint8_t half_bit = (chunk >= 4) ? 2 : 1;  // col half: chunks 0-3 < 128, 4+ >= 128
      // K-hoist (see writeRow_16Pin): mix8(chunkBase|c, row) == K ^ c, bit-identical.
      uint16_t vb = (uint16_t)(chunk << 5) ^ row_mix;
      uint8_t K = (uint8_t)(vb ^ (vb >> 8));

      // 5.0.10 (HW-measured, Saleae/4164): re-open the row AFTER the per-chunk
      // setup above. That setup (3x LPM + base/K math) used to sit INSIDE the
      // RAS-low window, stretching it to 150 cycles at a chunk boundary and 169
      // at the row open = 10.56 us — past the NMOS tRAS max of 10 us (1025 of
      // 263k windows violated, worst 12.87 us). Closing the row here moves the
      // setup into the precharge phase, where no tRAS max applies, leaving every
      // burst window at a uniform 106 cycles (6.6 us = 66% of spec). Semantically
      // free: the burst recycle already re-opens this row 128x per read. Costs one
      // RAS cycle per chunk (~0.5% of row time) -> retention calibration unchanged.
      // No port restore needed here: nothing has written PORTB/C/D since the row
      // address was placed (rasHandling_16Pin, or the previous burst recycle), so
      // the ports still hold it — only RAS has to be cycled. The NOP keeps tRP at
      // ~187 ns (spec min 100-120 ns; the burst recycle measures ~314 ns).
      RAS_HIGH16;
      NOP;
      RAS_LOW16;

      // Burst loop (see writeRow_16Pin): 2-cell bursts, snapshot recycle in between.
      uint8_t c = 32;
      do {
        for (uint8_t k = 2; k; k--) {
          c--;
          SET_ADDR_16_LOW(c);
          CAS_LOW16;
          NOP;         // tCAC margin: without it the sample lands 1 cycle (62.5 ns)
                       // early — 6 ns short of the -20 grade's CAS access time.
          CAS_HIGH16;  // IMPORTANT: sample PINC only AFTER CAS_HIGH16. Looks wrong but
                       // it gives DOUT + the ATmega input pin time to settle (tCAC).
                       // Reading right after CAS_LOW16 samples too early; the nibble
                       // path always read after CAS_HIGH16, which is why 41257 never
                       // showed this. Do NOT move the read before CAS_HIGH16.
          if (((PINC ^ randomTable[(uint8_t)(K ^ c)]) & 0x04) != 0) {
            row_errors |= half_bit;
          }
        }
        // Burst done -> inline row-snapshot recycle (RAS-only; CAS already high after
        // the read strobe). Skipped after the last burst of the last chunk.
        if (c > 0 || chunk < num_chunks - 1) {
          RAS_HIGH16;
          PORTB = row_b_hi;  // restore with RAS kept HIGH (~375 ns precharge)
          PORTC = row_c;
          PORTD = row_d;
          RAS_LOW16;         // real falling edge: full row address on all ports
        }
      } while (c);
    }
    CAS_HIGH16;
    RAS_HIGH16;  // close the row BEFORE sei() — see writeRow_16Pin (pending-ISR stretch)
    sei();

  } else {
    cli();  // keep ISR jitter out of the nibble CAS bursts / RAS-low windows
    for (uint16_t col = 0; col < cols / 2; col++) {
      uint8_t data0 = randomTable[mix8(col, row)];
      uint8_t data1 = data0 >> 1;
      uint8_t data2 = data0 << 1;
      uint8_t data3 = data0 << 2;
      setAddr16_Random(row);
      RAS_LOW16;
      setAddr16_Random(col);
      // KNOWN, deliberately NOT fixed: these four sample 31-94 ns after CAS↓, one cycle
      // earlier than the validated fastPatternNibble_16Pin (94-156 ns). Adding a NOP each
      // costs 4 cycles inside the RAS window, and the 41257 measures max 10.00 us against
      // its 10 us tRAS limit — zero headroom. A certain tRAS violation is worse than a
      // marginal tCAC on a part that measures clean. Revisit if the row loop gets faster.
      CAS_LOW16;
      CAS_HIGH16;
      data0 = PINC ^ data0;
      CAS_LOW16;
      CAS_HIGH16;
      data1 = PINC ^ data1;
      CAS_LOW16;
      CAS_HIGH16;
      data2 = PINC ^ data2;
      CAS_LOW16;
      CAS_HIGH16;
      data3 = PINC ^ data3;
      if ((data0 | data1 | data2 | data3) & 0x04) {
        sei();  // interrupt discipline: error()/return paths need interrupts back
        CAS_HIGH16;
        RAS_HIGH16;
        DDRC |= 0x02;
        if (retryActive) {
          retryActive = 2;
          return;
        }
        error(patNr + 1, check);
      }
      RAS_HIGH16;  // reset the nibble counter for the next base
    }
    sei();
  }

  // Switch PC1 (Din) back to OUTPUT for next write operation
  DDRC |= 0x02;

  // --- ERROR HANDLING (non-nibble path only) ---
  if (row_errors) {
    // Quadrant detection only for the full-geometry 4164 (half-good 4532/3732
    // are detected AS T_4164). For 4816/41256/41257 quadrantErrors can never
    // reach 0x0F, so we must NOT defer — fail immediately instead.
    if (CFG_32K_ACTIVE && (type == T_4164 || type == T_4164_2MS)) {
      // 5.0.8 MED-1: a retention fault in a quadrant that was structurally GOOD in the
      // checkerboard (bit set in newQuad but NOT in quadrantErrorsAfterChecker) takes the
      // 4ms->2ms retry instead of mislabelling a non-uniformly-decaying full 4164 as a
      // half-good 32K part; a real 4532/3732 fails only in its already-dead half (subset of
      // quadrantErrorsAfterChecker) -> deferred/classified at 4ms exactly as before.
      uint8_t newQuad = row_errors << ((row >= 128) ? 2 : 0);
      quadrantErrors |= newQuad;
      // 5.0.11: the guard used to be conditioned on retryActive, so it only ever ran
      // during iteration 1's 4 ms pass — during the 2 ms retry (retryActive=0) and in
      // every loop iteration after the first (pat45_done clears it) a retention fault in
      // a checker-GOOD quadrant was silently absorbed and the chip reported as a good
      // half-good 32K part. The condition never needed retryActive: defer only when the
      // failing quadrant was already dead in the checkerboard.
      if (!(newQuad & ~quadrantErrorsAfterChecker) && quadrantErrors != 0x0F)
        return;
    }
    if (retryActive) {
      retryActive = 2;
      return;
    }
    error(patNr + 1, check);
  }
}

//=======================================================================================
// REFRESH TIME TEST (41256/41257)
//=======================================================================================

/**
 * Perform a single CAS-before-RAS refresh cycle
 *
 * CAS-before-RAS refresh is a special DRAM refresh mode where asserting CAS before
 * RAS triggers the chip's internal refresh counter to auto-increment and refresh
 * the next row without needing to specify a row address externally.
 *
 * This is more efficient than RAS-only refresh as it doesn't require cycling through
 * all row addresses - the DRAM handles address sequencing internally.
 *
 * Timing: 12 cycles (0.75 μs) for the strobes themselves (six SBI/CBI at 2 cycles,
 *         two NOPs), plus call and return where it is not inlined.
 */
static void casBeforeRasRefresh_16Pin() {
  RAS_HIGH16;
  CAS_LOW16;  // Assert CAS first
  RAS_LOW16;  // Then assert RAS (triggers auto-refresh)
  NOP;
  NOP;         // Hold time for refresh
  RAS_HIGH16;  // Deassert RAS
  CAS_HIGH16;  // Deassert CAS
}

#if 0  // OBSOLETE (5.0.3): refresh-time test; the ~60 s CBR counter test is now folded
       // into fastPatternTest_16Pin via the runCBR flag (kept here for reference only).
/**
 * Test DRAM refresh timing for 41256/41257 chips
 *
 * This function verifies that the chip can retain data when refreshed at the maximum
 * specified interval. Both 41256 and 41257 specify 4ms refresh time (256 CBR cycles).
 *
 * Algorithm:
 * 1. Write 1 random bit per row using single-cycle access (col 0 only)
 *    - Sequential row traversal provides implicit RAS-only refresh
 *    - No explicit refresh needed during write phase
 * 2. Perform 10 full CAS-before-RAS refresh sequences (10 × 4ms = 40ms)
 *    - Tests internal CBR counter wraps correctly through all rows
 * 3. Read back and verify using single-cycle access
 *    - Sequential row traversal again provides implicit refresh
 *
 * CBR refresh note:
 * Both chips have 512 physical rows but only need 256 CBR cycles.
 * The internal 8-bit refresh counter refreshes TWO rows per cycle:
 *   Cycle 0 → rows 0 and 256, Cycle 1 → rows 1 and 257, etc.
 * 4ms / 256 = 15.625μs per refresh cycle.
 */
static void refreshTimeTest_16Pin() {
  uint16_t rows = ramTypes[type].rows;  // 512 for 41256/41257

  // ===== PHASE 1: WRITE 1 BIT OF RANDOM DATA TO EACH ROW =====
  // Single-cycle write to col 0. The sequential row traversal through all 512 rows
  // acts as implicit RAS-only refresh — each row is touched within the loop time
  // which is well under 4ms for 512 rows (~5µs/row = ~2.6ms total).
  for (uint16_t row = 0; row < rows; row++) {
    write16Pin(row, 0, randomTable[row & 0xFF] & 0x01);
    casBeforeRasRefresh_16Pin();
  }

  // ===== PHASE 2: CBR REFRESH FOR ~60 s =====
  // Run CBR-only at the spec rate (~15.625 µs/cycle) for a full minute, then read
  // back. A broken refresh COUNTER leaves some rows unrefreshed each sweep → after
  // 60 s the accumulated data loss is unmistakable (a ~1 s test was too short to
  // expose a marginal counter). millis() bounds the duration (32-bit).
  uint32_t cbr_t0 = millis();
  do {
    casBeforeRasRefresh_16Pin();
    delayMicroseconds(15);
    NOP;
    NOP;
    NOP;
    NOP;
    NOP;
  } while ((uint32_t)(millis() - cbr_t0) < 60000UL);

  // ===== PHASE 3: READ BACK AND VERIFY =====
  // Single-cycle read from col 0. Same implicit refresh argument as Phase 1.
  for (uint16_t row = 0; row < rows; row++) {
    uint8_t expected = randomTable[row & 0xFF] & 0x01;
    if (read16Pin(row, 0) != expected) {
      error(0, 5);  // Refresh timer test failed
      return;
    }
    casBeforeRasRefresh_16Pin();
  }
}
#endif  // OBSOLETE refreshTimeTest_16Pin