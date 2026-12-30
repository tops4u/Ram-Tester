# SOJ Adapter

This Adapter adds 2 SOJ 26 Sockets which allow for testing of 514256/514400 Style RAM and 511000 RAM in SOJ Packages.

It also adds 2 ZIP Sockets, one for 511000 RAM in ZIP Package and the other for 41256, 41257 and 41258 RAM in ZIP Package.

## 4M × 1 (514100) — V2, revision from December 2026

V2, the revision from December 2026, also takes 4M × 1 DRAM (Samsung KM41C4000, Toshiba TC514100, Hitachi HM514100 and equivalents) in the 18-pin SOJ socket and in the 1M × 1 ZIP socket, with firmware 5.3.0 or newer. The 4M × 1 has one more address line, A10:

- **SOJ:** A10 (SOJ pin 5, unconnected on the older adapter) goes to header pin 4.
- **ZIP:** A10 sits on ZIP pin 8, the pin that is TF on the 1M × 1. The solder jumper **JP1** on the back connects it to header pin 4 (`A10`, default, bridged) or to VCC (`TF`, as on the older adapter).

Leave JP1 on `A10` for both chip types: firmware 5.3.0 drives this line high on a 1M × 1, so its TF pin stays high. With JP1 on `TF`, or on an older adapter, a 4M × 1 is reported as `511000 1Mx1` or as faulty.

![SOJ Adapter](https://github.com/tops4u/Ram-Tester/blob/main/Schematic/SOJ_Adapter/soj.jpg)

## Errata V1

### Print at the 18-pin SOJ socket

The V1 board print says `441000/1Mx1` at the 18-pin SOJ socket. It should read 411000, the 1M × 1 that this documentation calls 511000. Chips organised as 1M × 4 belong in the 20-pin SOJ socket. V2 reads `411000/414000 1M/4Mx1`.

### 4M × 1 in the ZIP socket

On the V1 adapter, ZIP pin 8 of the 511000 ZIP socket is tied to VCC (TF of the 511000), and A10 does not reach it. The ZIP socket can be made fit for the 514100:

1. Cut the short trace on the back from ZIP pin 15 (VCC) to ZIP pin 8. ZIP pin 8 has no other connection.
2. Solder a short wire from ZIP pin 8 to the pin of the 41256 ZIP socket that carries ZIF pin 4 (J7 pad 4 in the KiCad files).

Do not skip step 1: without it the wire shorts A10 to VCC. The modified ZIP socket then works like V2 with JP1 on `A10` and needs firmware 5.3.0 or newer; a 514100 passes in it (checked December 2026). The SOJ socket of a V1 adapter stays without A10.

Step-by-step guide: [V1_ZIP_Mod.pdf](V1_ZIP_Mod.pdf).
