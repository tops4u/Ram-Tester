# RAM Tester Compatibility Reference

This document lists which manufacturer part numbers correspond to each DRAM and SRAM type supported by the [RAM Tester](README.md), and which vintage systems use them.

No warranty that this listing is 100% correct or complete. Always check individual datasheets before substituting parts.

---

## Standard DRAM Compatibility Matrix

| Organisation | AMD | Angstrem/Mikron | Fairchild | Fujitsu | GoldStar/LG | Hitachi | Hyundai/Hynix/Nanya | Inmos | Intel | Intersil | ITT | Micron | Mitsubishi | MME (DDR) | MOS Tech | Motorola | Mostek | NEC | National Semi | OKI | Panasonic | Samsung | Sharp | Siemens | Tesla | Texas Instruments | Toshiba | Vitelic |
|--------------|-----|-----------------|-----------|---------|-------------|---------|---------------------|--------|-------|----------|-----|--------|------------|-----------|----------|----------|--------|-----|---------------|-----|-----------|---------|-------|---------|-------|-------------------|---------|---------|
| **16K×1 (4816, 5V)** | – | – | F4116-CMOS | MB8116-CMOS | GM4116-CMOS | HM4816 | HY4116-CMOS | – | – | – | – | – | M5M4116P | – | – | – | – | µPD416C-CMOS | – | MSM4116RS/HS | MN4116-CMOS | KM4116-CMOS | LH4116-CMOS | – | – | – | – | – |
| **32K×1 (3732)** | – | – | – | – | – | – | – | – | – | – | – | – | – | – | – | – | – | – | – | MSM3732 | – | – | – | – | – | – | – | – |
| **32K×1 (4532)** | – | – | – | – | – | – | – | – | – | – | – | – | – | – | – | – | – | – | – | – | – | – | – | – | – | TMS4532 | – | – |
| **64K×1 (4164)** | AM9064 | K565RU5 K565PY5 | F4164 | MB8264 MB8264A | GM4164 | HM4864 HM4164A | HY51C64 HY5164 | IMS2600 | 2164A/B C2164 | – | – | MT4264 MT4C164 | M5M4164 M5K4164 | U2164D | – | MCM4164 MCM6664 MCM6665 | MK4164 MK4564 | µPD4164 | NMC4164 NMC3764 | MSM4164 MSM3764 | MN4164 | KM4164 | LH2164 | HYB4164 | MHB4164 | TMS4164 SMJ4164 | TMM4164 | V51C64 |
| **256K×1 (41256)** | – | – | – | MB81256/81257 | GS41256 | HM51256 | HY53C256 | – | – | – | – | MT42C256 | M5M41256 | – | – | MCM6256/B | – | µPD41256/41257 | NMC41256 | MSM41256A | MN41256 | KM41256 | LH51256 | HYB41256 | – | TMS4256 TMS41256 | TC51256 | – |
| **256K×1 NM (41257)** | – | KR565RU7 | – | MB81257 | – | HM50257 | – | – | – | – | – | MT1257 | M5M41257 | – | – | MCM6257/B | – | µPD41257 | – | – | – | – | – | – | – | TMS4257 | TC51257 | – |
| **256K×1 SC (41258)** | – | – | – | MB81C258 | – | HM51258 | – | – | – | – | – | – | – | – | – | – | – | – | – | – | – | – | – | – | – | – | – | – |
| **16K×4 (4416)** | – | – | – | MB81416 | – | HM41416 | – | – | – | – | – | – | M5M4416 | – | – | MCM4416 | – | µPD41416 | – | MSM41416 | – | – | LH4416 | – | – | TMS4416 | – | – |
| **64K×4 (4464)** | – | – | – | MB81464/81466 | GS41464 | HM50464 | HY51C4464 | – | – | – | – | MT4C4464 | M5M4464 | – | – | – | – | µPD41464 | – | MSM41464 | – | KM41464 | LH4464 | – | – | TMS4464 | TC51464 | – |
| **256K×4 (514256)** | – | – | – | MB81C4256 | GS4256 | HM514256 | HY514256 | – | – | – | – | MT4C4256 | M5M4256 | – | – | MCM514256 | – | µPD424256 | – | MSM514256A | – | KM44C256 | – | HYB514256 | – | – | TC514256 | – |
| **256K×4 SC (514258)** | – | – | – | – | – | HM514258A | – | – | – | – | – | – | – | – | – | MCM51428AZ80 | – | µPD42458V | – | MSM514258 | – | KM44C258 | – | – | – | – | – | – |
| **1M×4 (514400)** | – | – | – | MB814400 | GS4400 | HM514400 | HY514400 | – | – | – | – | MT4C4100 | M5M4400 | – | – | – | – | µPD424400V | – | MSM514400 | – | KM44C1000 | – | HYB514400 | – | – | TC514400 | – |
| **1M×4 SC (514402)** | – | – | – | – | – | HM514402A | – | – | – | – | – | – | – | – | – | – | – | µPD424402V | – | M514402-80Z | – | – | – | HYB514402 | – | – | TC514402 | – |
| **1M×4 WPB (514410)** | – | – | – | – | – | HM514410 | – | – | – | – | – | MT4C4005 | – | – | – | – | – | µPD424410 | – | – | – | – | – | – | – | – | TC514410 | – |
| **1M×1 (511000)** | – | – | – | MB81C1000 | GS511000 | HM511000 | HY511000 HY51C1000 | – | – | – | – | MT4C1024 | M5M41000 | – | – | – | – | µPD421000 | – | MSM511000 | – | KM41C1000 | LH511000 | HYB511000 | – | TMS511000 | TC511000 | – |
| **4M×1 (514100)** | – | – | – | MB814100 | GM71C4100 | HM514100 | HY514100 | – | – | – | – | MT4C1004 | M5M44100 | – | – | – | – | µPD424100 | – | MSM514100 | – | KM41C4000 | – | HYB514100 | – | – | TC514100 | – |

Note: The "16K×1 (4816, 5V)" row contains CMOS 4116-class devices and 5V-only replacements. Not all devices are guaranteed true single-supply 5V. Always verify with datasheets.

Note: The 41258, 514410 and 514100 rows (supported since firmware 5.3.0) list only parts that the manufacturers' data books describe as 256K×1 static column, 1M×4 write-per-bit and 4M×1 DRAM. A 1M×4 part with static column **and** write-per-bit (such as the µPD424412) is tested as a 514402, without its mask. 4M×1 chips come in SOJ and ZIP packages and need ZIP/SOJ adapter V2, the revision from December 2026 (jumper JP1 on A10).

---

## With 4116 Adapter

| Organisation | AMD | Angstrem/Mikron | Fairchild | Fujitsu | GoldStar/LG | Hitachi | Hyundai/Hynix/Nanya | Inmos | Intel | Intersil | ITT | Micron | Mitsubishi | MME (DDR) | MOS Tech | Motorola | Mostek | NEC | National Semi | OKI | Panasonic | Samsung | Sharp | Siemens | Tesla | Texas Instruments | Toshiba | Vitelic |
|--------------|-----|-----------------|-----------|---------|-------------|---------|---------------------|--------|-------|----------|-----|--------|------------|-----------|----------|----------|--------|-----|---------------|-----|-----------|---------|-------|---------|-------|-------------------|---------|---------|
| **4K×1 (4027)** | AM9027 | – | F4027 | MB8104 | – | HM4027 | – | – | 2104 | 7027 | ITT4027 | – | M5M4027 | – | – | MCM4027 | MK4027 | µPD404 | MM5280 | MSM4027 | – | KM4027 | – | – | – | TMS4027 | TMM4027 | – |
| **16K×1 (4116)** | AM9016C | – | F4116 F16K | MB8116 | GM4116 | HM4116 HM4716 | HY4116 | – | 2116 2117 | 4116 | ITT4116 | – | M5M4116 | – | 2690 | MCM4116/B/BP | MK4116 | µPD416 | MM5290 | MSM4116 | MN4116 | KM4116 | LH4116 | HYB4116 | – | TMS4116 | TMM4116 | – |

---

## Static RAM (SRAM)

Unlike every other chip in this reference the **2114**, the **2147** and the **82S16/82S17** are **static RAM** (no refresh). On the tester all of them must be inserted **rotated 180°** — their Vcc/GND are swapped versus DRAM (see the manual). All are verified with a March C- algorithm. The 2114 is also graded into an indicative speed class shown as **-20 / -30 / -45** (≈ 200 / 300 / 450 ns; a room-temperature indication, not a guaranteed bin); the 2147 and the 82S16/82S17 get no speed class.

The 2114 (1024 × 4, 18-pin, common I/O) was one of the most heavily second-sourced SRAMs ever made — essentially any device carrying a "2114" number in the standard 18-pin pinout works.

### Manufacturer cross-reference (2114, 1K×4 NMOS)

| Manufacturer | 2114 part number(s) | 2147 part number(s) | Notes |
|--------------|---------------------|---------------------|-------|
| Intel | 2114, 2114A, P2114, D2114 | 2147, 2147H, D2147H, M2147H/MD2147H | Originator of both; "A"/"H" = faster grade; M/MD = military |
| AMD | AM9114 | AM2147, AM21L47, AM9147 | "21L47" = low-power |
| Motorola | MCM2114, MCM21L14 | MCM2147, MCM2147H | "L" = low-power |
| National Semiconductor | MM2114 | MM2147, MM2147L, NMC2147H | "L" = low-power; NMC2147H = later fast version |
| NEC | µPD2114 | µPD2147 (-2/-3/-5) | |
| Hitachi | HM472114 | HM6147 (P/LP/H) | 2147 slot is CMOS, but uses the same pinout |
| Toshiba | TMM2114, TMM314 | TMM315D (-1) | Own type numbers (TMM314 / TMM315) |
| OKI | MSM2114 | – | No NMOS 2147 found; only a CMOS 4K×1 (MSM5104), pin compatibility not confirmed |
| Synertek | SY2114 | SY2147, SY2147H | |
| Texas Instruments | TMS2114, TMS2114L | TMS2147, TMS21L47 | "L" = low-power |
| Fujitsu | MB8114 | MBM2147 | MB8114 = "high speed" 1K×4; Fujitsu cross-reference lists MBM2147 against the Intel 2147 |
| Mostek | MK4114 | MK2147 | MK4114: 1K×4, 200 ns+; 2114 pinout not confirmed |
| Thomson | – | ET2147H, ETL2147H | No 1K×4 type found; "L" = low-power |
| UMC | UM6114 | UM2147 | UM6114 = CMOS 1K×4, sold as a 2148 equivalent (2148 shares the 2114 pinout); no NMOS UM2114 found |
| Cypress | CY7C148, CY7C149 | CY7C147 | Later CMOS successors (2148/2149 class); CY7C148 = auto power-down |
| Performance Semiconductor | P4C148, P4C149 | P4C147 | Later CMOS successors, up to 10 ns; P4C148 = low-power standby, P4C149 = fast chip select |

…and many further second-sources (Signetics, Fairchild, Mostek, EMM, Eastern-Bloc analogs, etc.) — any standard-pinout 2114 is fine.

### Speed & power flavors

- **Speed grades** (access time): 2114 (450 ns), 2114-3 (≈ 300 ns), 2114-2 (≈ 200 ns) and faster "-1" parts. The tester reports the measured class as **-20 / -30 / -45**.
- **Low-power "L" types** (2114L, 2114L-2/-3, MCM21L14, µPD2114L): identical pinout, lower standby current — fully supported.

### Pin-compatible 1K×4 statics (2148, 2149 and CMOS types)

The faster 2148 and 2149 and the 18-pin CMOS 1K×4 SRAMs share the 2114 pinout and are tested exactly like a 2114. The display shows `2114 1Kx4`; fast parts get the fastest class **-20**, which only means "faster than about 200 ns".

| Part | Manufacturer | Technology | Notes |
|------|--------------|------------|-------|
| 2148, 2148H | Intel and second sources | NMOS (HMOS) | Much faster 2114 successor; powers down automatically while /CS is high. Not yet tested on the tester |
| 2149, 2149H | Intel | NMOS (HMOS) | Like the 2148, but with a fast chip select instead of the power-down. Not yet tested on the tester |
| TC5514 | Toshiba | CMOS | |
| HM6514 | Hitachi | CMOS | |
| IM6514 | Intersil / Harris | CMOS | |

The CMOS successors in the cross-reference above (Cypress CY7C148/CY7C149, UMC UM6114, Performance P4C148/P4C149) belong to the same family.

> **One pinout, one type.** Some testers list the 2114, 2148 and 2149 as three supported chips. They share one pinout and one test, so this list counts them as one type, the 2114. The same holds for the 2147 and its CMOS versions, and for the 82S16 and its second sources.

> ⚠ **Different pinout — do NOT test as a 2114:** TI **TMS4045 / TMS4047** and similar 1K×4 statics with *separate* data-in / data-out pins are not 2114-compatible.

### Systems using the 2114

| System / Board | Use | Notes |
|----------------|-----|-------|
| Sinclair ZX80 / ZX81 | 1 KB system RAM | 2 × 2114 |
| Acorn Atom | system RAM | |
| Commodore 64 | colour RAM | 1000-nibble colour RAM |
| Commodore VIC-20 | system & colour RAM | static-RAM machine |
| Namco arcade (Pac-Man, Ms. Pac-Man, Galaga, Galaxian, Dig Dug, Rally-X) | video / tile / sprite / work RAM | extremely common |
| Nintendo arcade (Donkey Kong, DK Jr., Popeye) | video / work RAM | |
| S-100 / Z80 / 6502 trainers & SRAM boards | main or scratch RAM | widespread |
| Disk-drive controllers, printer buffers, drum machines | buffer / scratch RAM | many early-1980s designs |

### Systems using the 2147

| System / Board | Notes |
|----------------|-------|
| Namco arcade (Galaga, Bosconian) | |
| Nichibutsu arcade (Crazy Climber) | |
| S-100 memory cards | |
| Cache memories of early-1980s computers and controllers | fast static RAM |

### 82S16 / 82S17 (256×1 bipolar TTL, separate data in / data out) — supported since firmware 5.2.0

The 82S16 and 82S17 (256 × 1, 16-pin) are bipolar static RAMs with TTL inputs, a separate data input, an inverted data output (/DOUT) and three active-low chip enables. The 82S16 has a three-state output, the 82S17 an open-collector output. The tester tells them apart and shows `82S16 256x1` (LED 1 green + 7 orange) or `82S17 256x1-OC` (LED 1 green + 8 orange). Set the DIP switches to **16-pin** and insert the chip **rotated 180°**: pin 9 on the ZIF pin 1 marking, the chip all the way at the top. Pinout: Vcc pin 16, GND pin 8, /DOUT pin 6, /WE pin 12, DIN pin 13, /CE1–/CE3 pins 3–5, A0–A7 pins 2, 1, 15, 14, 7, 9, 10, 11.

The tester first checks each chip enable on its own (it must switch the output off and block a write), then runs March C- with both data backgrounds. It measures the output polarity itself, so a pin-compatible part with a non-inverted output tests as well. There is no speed class: access times of about 50 ns are shorter than the tester can resolve. An 82S16 whose output can no longer drive high is identified as an 82S17 and passes — a part printed 82S16 that shows up as 82S17 has a faulty output stage.

| Manufacturer | Three-state (82S16 type) | Open collector (82S17 type) | Notes |
|--------------|--------------------------|-----------------------------|-------|
| Signetics | 82S16 | 82S17 | Originator. **N82S16F verified on the tester**; 82S17 not yet tested |
| Texas Instruments, National | 74S200 | – | not yet tested on the tester |
| Intel | 3106 | 3107 | not yet tested on the tester |
| AMD | 2700, 27LS00 | 2701, 27LS01 | 27LS = low-power, somewhat slower; not yet tested on the tester |
| MMI | 6531 | 6530 | not yet tested on the tester |
| Intersil | 5523A | 5533A | not yet tested on the tester |
| Motorola | – | – | 4256 listed, output type not stated; not yet tested on the tester |

Equivalents as listed in the Signetics cross-reference (May 1982), not checked against each maker's own datasheet. Repair forums also name the Fairchild 93421 (three-state) and 93411 (open collector) as substitutes found on original boards; their pinout has not been checked here. Other 256×1 bipolar RAMs such as the 74S201 or 74S301 are not in the cross-reference either — compare with the datasheet before testing one.

### Systems using the 82S16 / 82S17

| System / Board | Use | Notes |
|----------------|-----|-------|
| Atari Breakout (1976) | brick memory (position L3) | Schematic calls for an 82S16; boards also seen with an MMI 6531, or with an 82S17 plus pull-up resistor |
| Atari Night Driver (1976) | RAM on the game board | Next to 82S25 bipolar RAMs; both are a common failure on this board |
| Namco Galaxian | RAM on the game board | Calls for an AMD 27LS00 (82S16 type); Fairchild 93421 also found fitted |
| Valadon Bagman | RAM on the game board | A 93411 (open collector) fitted instead reportedly gave wrong colours |

On boards that call for the three-state 82S16, an open-collector 82S17 only works with a pull-up resistor on the output. The tester tells the two apart (`82S16 256x1` / `82S17 256x1-OC`), so check the display before fitting a part.

No warranty that this listing is complete or 100% correct — always verify with the individual datasheet (pinout and supply especially).

---

## Home Computers

Sorted alphabetically by manufacturer, then by technology (8-bit first), then by product name.

Scope: system DRAM in standard DIP and ZIP packages. VRAM is excluded unless explicitly noted.

### Apple

#### 8-bit systems (Apple II family)
| System | DRAM Type | Configuration | Notes |
|--------|-----------|---------------|-------|
| Apple II (Rev 0–3) | 4027 / 4116 | 8× or 16× or 24× | 4 KB (using 4027) or 16–48 KB |
| Apple II / II+ | 4116 | 8× or 16× | 16 KB or 32 KB |
| Apple II Europlus | 4116 | 8× or 16× | 16 KB or 32 KB |
| Apple IIc (1984) | 4164 | 8× | 64 KB |
| Apple IIc (1986) | 4464 | 2× | 64 KB |
| Apple IIe | 4164 | 8× or 16× | 64–128 KB |

#### 16-bit / 32-bit systems
| System | DRAM Type | Configuration | Notes |
|--------|-----------|---------------|-------|
| Apple IIGS | 41256 | Expansion cards (base RAM in custom ICs) |
| Macintosh 128K | 4164 | 16× | |
| Macintosh 512K | 41256 | 16× | |
| Macintosh Plus | 41256 | 16× or 32× | |

### Atari

#### 8-bit systems
| System | DRAM Type | Configuration | Notes |
|--------|-----------|---------------|-------|
| Atari 130XE (early) | 4164 | 16× | |
| Atari 130XE (late) | 4464 | 4× | |
| Atari 400 | 4116 | 8× | |
| Atari 65XE (early) | 4164 | 8× | |
| Atari 65XE (late) | 4464 | 2× | |
| Atari 800 (early) | 4116 | 8× or 16× | |
| Atari 800XL | 4164 | 8× | |

#### 16/32-bit systems
| System | DRAM Type | Configuration | Notes |
|--------|-----------|---------------|-------|
| Atari 520 ST | 41256 | 16× | |
| Atari 1040 ST | 41256 | 32× | |
| Atari Falcon 030 | 514256 | 4× | ST-RAM |

### BBC / Oric / Sinclair
| System | DRAM Type | Configuration | Notes |
|--------|-----------|---------------|-------|
| BBC Micro Model B | HM4816 | 8× | 5V-only 4116 replacement |
| Oric-1 | 4164 | 8× | |
| Sinclair ZX Spectrum 48K | 4164 | 8× | |

### Commodore

#### 8-bit systems
| System | DRAM Type | Configuration | Notes |
|--------|-----------|---------------|-------|
| Commodore 128 / 128D | 4164 | 16× | 128 KB system RAM |
| Commodore 128DCR | 41256 (System) | 4× | 2 × 4464 for video |
| Commodore 16 / 116 | 4416 | 2× | 32 KB system RAM |
| Commodore 64 (breadbin) | 4164 | 8× | 64 KB |
| Commodore 64C (shortboard) | 4464 | 2× | 64 KB |
| Commodore Plus/4 | 4464 | 2× | 64 KB |
| Commodore PET 2001/3000/4000 | 4116 | 8×/16× | System RAM (some early expansions used 4027) |

#### Amiga systems
| System | DRAM Type | Configuration | Notes |
|--------|-----------|---------------|-------|
| Amiga 1000 | 41256 | 8–16× | 256–512 KB |
| Amiga 2000 Rev 4.x | 41256 | 16–32× | Chip RAM |
| Amiga 2000 Rev 6.x | 514256 | 8× | Chip RAM |
| Amiga 3000 (DIP Chip RAM) | 514256 | 8× | DIP packages |
| Amiga 3000 ZIP Fast-RAM | 514400/-02 | ZIP-20 | Static column |
| Amiga 500 Rev 3 | 41256 | 16× | 512 KB |
| Amiga 500 Rev 4.x | 41256 | 16× | 512 KB |
| Amiga 500 Rev 5 | 41256 | 16× | 512 KB |
| Amiga 500 Rev 6/6A | 514256 | 4× | 512 KB (256K×4) |
| Amiga 500+ Rev 8.x | 514256 | 8× | 1 MB chip RAM |

### DEC (Digital Equipment Corporation)

| System | DRAM Type | Configuration | Notes |
|--------|-----------|---------------|-------|
| DEC Professional 325/350 | 41256 | varies | Workstation RAM |
| DEC Rainbow 100 | 4164 | 8× | |
| DEC VT220 | 4164 | varies | Terminal |
| DEC VT320 | 41256 | varies | Terminal |

### HP / Tektronix / Xerox

| System | DRAM Type | Configuration | Notes |
|--------|-----------|---------------|-------|
| HP 85 / 86 / 87 | 4116 | varies | Calculator-class computers |
| HP 9915 | 4116 | varies | Industrial computer |
| Tektronix 4107 / 4109 | 41256 | varies | Terminals |
| Tektronix 4907 / 4909 | 4164 | varies | Controllers |
| Xerox 820-II | 4164 | 8× | |

### IBM PC Family

| System | DRAM Type | Configuration | Notes |
|--------|-----------|---------------|-------|
| IBM PC 5150 (early) | 4116 | varies | Early motherboard |
| IBM PC 5150 (late) | 4164 | 8× or more | Later models |
| IBM PC/AT 5170 | 41256 | 8× or more | Parity SIMMs also exist |
| IBM PC/XT 5160 | 4164 | 8× or more | |

### Sharp

| System | DRAM Type | Configuration | Notes |
|--------|-----------|---------------|-------|
| Sharp X68000 | 41256 | varies | System DRAM (VRAM separate) |

### Tandy / Radio Shack (TRS-80)

| System | DRAM Type | Configuration | Notes |
|--------|-----------|---------------|-------|
| TRS-80 Model I (Level I) | 4027 | 8× | 4 KB system RAM |
| TRS-80 Model I (Level II) | 4116 | 8× | 16 KB system RAM |

### Other / Eastern Europe / USSR

| System | DRAM Type | Configuration | Notes |
|--------|-----------|---------------|-------|
| Elektronika BK-0010 | 4164 | 8× | |
| KC 85/3 | 4164 | 8× | MME U2164D |
| Pravetz 8M | 4164 | 8× | Apple-II compatible |
| Robotron A7150 | 41256 | 8× | |

---

## Game Consoles (System DRAM Only)

| Console | DRAM Type | Configuration | Notes |
|---------|-----------|---------------|-------|
| Atari 7800 | 4164 | 8× | System RAM |
| ColecoVision | 4116 | 8× | 16 KB system RAM |
| Intellivision | 4116 | 8× | System RAM |
| NES/Famicom RAM cartridges | 4164 / 41256 | varies | RAM expansion cartridges only |
| Sega SC-3000 RAM cards | 4164 / 41256 | varies | RAM cartridges |
| Vectrex | 4116 | 8× | System RAM |

---

## Arcade Systems (System DRAM Only)

| Board / System | DRAM Type | Configuration | Notes |
|----------------|-----------|---------------|-------|
| Atari Sprint 2 / 4 | 4027 | varies | Early video RAM |
| Atari Super Breakout | 4027 | varies | |
| BurgerTime | 4164 | varies | Data East |
| Data East DECO boards | 4164 / 41256 | varies | Board-specific |
| Defender | 4116 | varies | Williams |
| Donkey Kong / DK Jr. | 4116 | varies | Nintendo |
| Exidy Circus | 4027 | varies | |
| Final Lap | 41256 | varies | Namco |
| Frogger | 4116 | varies | Sega/Konami |
| Galaga / Gaplus | 4164 | varies | Namco |
| Galaxian | 4116 | varies | Namco |
| Gyruss | 4164 | varies | Konami |
| Mappy | 4164 | varies | Namco |
| Missile Command | 4116 | varies | Atari |
| Pac-Man / Ms. Pac-Man | 4116 | varies | Namco/Midway |
| Popeye | 4164 | varies | Nintendo |
| Sega System 1 | 4164 | varies | |
| Sega System 2 | 514256 | varies | System RAM (not VRAM) |

---

## Pinball Systems (System DRAM Only)

| System | DRAM Type | Configuration | Notes |
|--------|-----------|---------------|-------|
| Bally/Midway (late) | 41256 | varies | MPU RAM |
| Data East Pinball | 514256 | varies | System RAM |
| Williams WPC-89 | 4464 | varies | MPU RAM |
| Williams WPC-95 | 4464 | varies | MPU RAM |

---

## Industrial / Automation / Workstation Systems

| Manufacturer / System | DRAM Type | Notes |
|------------------------|-----------|-------|
| Bosch automated systems | 4164 | 1980s control logic boards |
| Fanuc NC Series 0/5/6 | 4164 / 41256 | CNC controller RAM |
| GE Fanuc Series 5 | 41256 | Industrial controller |
| IBM 7531 Industrial | 41256 | Industrial PC |
| Mitsubishi MELDEC | 4164 | PLC controller |
| Motorola VME MVME-120 | 41256 | VME CPU card |
| Motorola VME MVME-130 | 514256 | VMEbus cards |
| NCR POS 2150 | 41256 | POS terminal |
| S-100 Memory Boards | 4027 | Early 4 KB / 8 KB / 16 KB cards (Altair/IMSAI) |
| Siemens SIMATIC S5 | 4164 | Early CPU modules |
| Sun-1 Workstations | 4116 / 4164 | RAM boards |
| Sun-2 Systems | 41256 | Workstation RAM |

---

## Expansion Cards & Peripherals

### Commodore 64 / 128 RAM Expansions

| Board | DRAM Type | Configuration | Notes |
|-------|-----------|---------------|-------|
| BBG-RAM (PPI) | 514256 | ZIP-20 | |
| CMD 1750 XL | 514400 | varies | |
| CMD RAMLink | 514400 | varies | Up to 16 MB |
| Commodore REU 1700 | 4164 | 64 KB | |
| Commodore REU 1750 | 41256 | 512 KB | |
| Commodore REU 1764 | 41256 | 256 KB | |
| Final Cartridge III | 41256 | varies | Small internal RAM |
| GeoRAM 512K / 1MB | 41256 / 514256 | varies | |
| PPI RAMDrive | 514256 / 514400 | ZIP | |
| Rex 960 | 41256 | varies | |
| Snaper 512K | 41256 | varies | |
| Super 1750 Clone | 514256 | ZIP-20 | 512 KB / 1 MB |

### Commodore Amiga – RAM Expansion Cards

| Expansion Board | DRAM Type | Notes |
|-----------------|-----------|-------|
| 3-State A502 | 514256 | A500 trapdoor RAM |
| 3-State A502 Plus | 514256 | Updated revision |
| 3-State MegaMix III | 514256 | ZIP-20 |
| 3-State MegaMix IV | 514256 | A2000 |
| Alfa Data AlfaRAM RA2-8M | 514400 | 2–8 MB |
| Alfa Data AlfaRAM RA5 | 514256 | 512 KB–1 MB |
| Alcomp 512K | 41256 | A500 RAM |
| BSC Memory Master | 514400 | High-end RAM |
| Cabletronic ESE-285 | 514256 | DIP |
| Commodore A2052 | 41256 | 512 KB A2000 RAM |
| Commodore A2058 | 511000 | 2–8 MB |
| Commodore A2091 (RAM section) | 514256 | SCSI+RAM |
| Commodore A501 (early) | 41256 | 512 KB |
| Commodore A501 (late) | 514256 | 512 KB |
| Commodore A501+ | 514256 | A500+ |
| DKB 2 MB A500 | 514256 | 2 MB |
| DKB 2632 | 514256 / 514400 | A2000 |
| DKB 3128 | 514400 | A3000 |
| Gigatron A1000 | 41256 | Sidecar RAM |
| GVP A500-HD+ (RAM section) | 514256 / 514400 | SCSI+RAM |
| GVP Impact A2000-RAM8 | 41256 | 2 MB |
| HK-Computer Vector A500i | 514256 | |
| Kupke Golem RAM-Box | 41256 / 511000 | Socketed |
| Kupke Golem RAM-Card | 41256 / 511000 | |
| Magnum (GVP/A3000) | 514400 | |
| MicroBotics RAM-Stack | 514256 | |
| MicroBotics StarBoard 2 | 514256 | |
| MicroBotics StarBoard 4 | 514256 | |
| Omega Datentechnik RE9 | 514400 | |
| PPS MegaBoard 2 | 514400 | |
| ProvTech AmiFAST 3000 | 514400 / 514402 | ZIP fast RAM |
| Roßmöller A8 MB-1000 | 511000 | A1000 RAM |
| Spirit INSPECTOR | 41256 | A500 |
| SupraRAM 2000 | 514256 | 2 MB |
| SupraRAM 500 | 514256 | 512 KB–1 MB |
| W.T.S. A500 Pro-RAM | 41256 | 512 KB |

### Commodore Amiga – Accelerator and Turbo Cards

| Accelerator Board | DRAM Type | Notes |
|-------------------|-----------|-------|
| Apollo Turbo 520 | 514256 / 514400 | 68020/030 accelerator with RAM |
| Apollo Turbo 530 | 514400 | 68030 accelerator with RAM |
| CSA 12-Gauge | 514256 | Accelerator with RAM |
| Commodore A2620 | 256K×4 ZIP (514256-class) | 68020 @14 MHz, 2–4 MB |
| Commodore A2630 | 256K×4 ZIP (514256-class) | 68030 @25 MHz, 2–4 MB |
| DKB 530/550 | 514400 | Accelerator RAM |
| GVP A500-HD+ (CPU+RAM) | 514256 / 514400 | Accelerator/SCSI combo |
| GVP A530 Turbo | 514400 | 68030/040 accelerator |
| MicroBotics VXL-30 | 514256 | 68030 accelerator |
| PP&S 030 boards | 514256 | 68030 accelerators |
| PP&S Mercury 040 | 514400 | 68040 accelerator |
| Vortex Golden Gate 386/486 | 514256 / 514400 | PC-on-Amiga accelerator |

### ISA Memory Expansion Cards

| Board / Manufacturer | DRAM Type | Notes |
|----------------------|-----------|-------|
| AST Rampage 128/256 | 41256 | EMS/XMS memory |
| AST SixPackPlus | 4164 / 41256 | Multi-function ISA RAM |
| Compaq Portable Upgrade | 4164 | Proprietary ISA RAM |
| Everex EV-135 | 4164 | 64–256 KB |
| Everex EV-159 | 41256 | 256 KB+ |
| Intel AboveBoard / AT | 41256 | ISA RAM board |
| Intel Expanded Memory | 41256 | LIM-EMS memory |
| Microsoft InBoard 386 | 41256 | Accelerator + RAM |
| MultiLabo RAM Card | 514256 / 511000 | European memory board |
| Orchid PC Turbo RAM | 41256 | ISA RAM |
| Quadram Quadboard | 4164 / 41256 | Multi-function RAM board |
| Tecmar Captain RAM | 4164 / 41256 | ISA RAM |
| Wang PC prototype boards | 4164 / 41256 | Rare engineering samples |

### Apple II / IIGS Expansions

| Board | DRAM Type | Notes |
|-------|-----------|-------|
| AE GS-RAM | 41256 | RAM expansion for IIGS |
| AE RAMWorks | 41256 | Apple IIe RAM expansion |
| AE RAMWorks III | 41256 | Enhanced RAMWorks |
| AE TransWarp GS Cache | 4164 | Cache RAM |
| Saturn 128K/256K | 4164 | Apple II expansion |
| Titan 128K | 4164 | Apple II RAM card |

### Atari 8-bit / ST / TT Expansions

| Expansion | DRAM Type | Notes |
|-----------|-----------|-------|
| Atari 600XL 64K upgrade | 4164 | 64 KB upgrade |
| Atari 130XE 320K mod | 4164 / 41256 | Mixed RAM scheme |
| Axlon 128 KB | 4164 | XL/XE RAM |
| Compy-Shop 256K/320K | 41256 / 514256 | XL/XE boards |
| Exxos LaST ST 4MB | 514256 | ST RAM |
| FRAK board (for PAK68/3) | 514400 | TT-RAM type |
| GE-Soft 4 MB ST | 514256 | 4 MB ST RAM |
| Marpet Xtra-RAM Deluxe | 514256 | 2–4 MB ST RAM |
| Newell 1MB | 514256 | XL/XE expansion |
| RAMBO-256 DIY | 41256 | DIY upgrade |
| Rambo XL/XE | 41256 | 256 KB memory |
| ST 1MB piggy-back mod | 41256 | Early ST RAM mod |
| Ultimate 1MB (old version) | 514256 | XL/XE multifunction RAM |

---

## Summary by RAM Type

### 4027 (4K×1)
Predecessor to the 4116. Used in very early home computers (TRS-80 Model I Level I, early Apple II) and late 70s arcade games (Atari, Exidy).

### 4116 (16K×1)
Used in early 1980s systems including Apple II, Commodore PET, VIC-20 expansion, TRS-80 Model I/III, many early arcade boards (Pac-Man, Donkey Kong).

### 4164 (64K×1)
Widespread mid-1980s DRAM. Used in Commodore 64, Apple IIe, Atari 800XL, ZX Spectrum 48K, IBM PC/XT, many arcade boards.

### 4416 (16K×4)
Primarily Commodore 16/116.

### 4464 (64K×4)
Used in C64C, Plus/4, 128DCR (VDC VRAM), late Atari XE models, Williams pinball systems.

### 41256 (256K×1)
Used in Amiga 500 (early), Atari ST family, Macintosh Plus, IBM AT, many expansion cards.

### 41258 (256K×1 Static Column)
Static column version of the 41256 with the same pinout (pin 15 is /CS instead of /CAS). Much rarer than the 41256 and the 41257. Supported since firmware 5.3.0; the random-data and retention passes run in static column mode.

### 514256 (256K×4)
Used in later Amiga revisions, A500+/A2000, Atari Falcon, Neo-Geo boards (graphics RAM), and many RAM expansions.

### 514400 (1M×4)
Dense DRAM used in CMD RAMLink, Amiga fast-RAM expansions, 68030/040 accelerators.

### 514402 (1M×4 Static Column)
Used primarily in Amiga 3000 ZIP fast-RAM.

### 514410 (1M×4 Write per Bit)
Same pinout as the 514400, plus a write mask: with /WE low at the start of a cycle, only the selected bits of the four are written. Meant for applications such as graphics frame buffers that change single bit planes. Supported since firmware 5.3.0: tested like the 514400, and the mask is checked when the chip is identified.

### 511000 (1M×1)
Used in certain Amiga expansions (A2058), some ISA RAM boards, and industrial system RAM.

### 514100 (4M×1)
4M×1 DRAM of the early 1990s in SOJ and ZIP packages. Pinout of the 511000 plus address line A10, which takes the place of the 511000's TF pin (in SOJ the pin next to it). Mostly found on 4 MB 30-pin SIMMs (8 or 9 chips, SOJ), which have to be desoldered for testing. Supported since firmware 5.3.0, on ZIP/SOJ adapter V2 (revision from December 2026).

### 2114 (1K×4 SRAM)
One of the tester's **static**-RAM types, with the 2147 and the 82S16/82S17 (no refresh; insert rotated 180°). Ubiquitous late-1970s/1980s 1K×4 SRAM — most famously the **Commodore 64/128 colour RAM** (the classic C64 U6), plus Sinclair ZX80/ZX81, Acorn Atom, Commodore VIC-20, and a huge range of arcade boards (Pac-Man and most Namco/Nintendo hardware) for video and work RAM.

### 2147 (4K×1 SRAM)
Fast static RAM with separate data in / data out (no refresh; insert rotated 180°; supported since firmware 5.2.0). Used on arcade boards such as Namco Galaga and Bosconian or Nichibutsu Crazy Climber, on S-100 memory cards and in cache memories.

### 82S16 / 82S17 (256×1 bipolar SRAM)
Bipolar TTL static RAM with separate data in / inverted data out; three-state (82S16) or open collector (82S17), told apart by the tester (no refresh; insert rotated 180°; supported since firmware 5.2.0). Found on 1970s arcade boards such as Atari Breakout and Night Driver and on Namco Galaxian hardware, see [above](#systems-using-the-82s16--82s17).
