# 4116 Adapter

This is the adapter board for testing **4116** and **4027** RAM chips. These chips require −5 V and +12 V supply voltages that the main tester board does not provide.

> **Note:** You need firmware version **3.x.x or higher** to use this adapter!

![4116 Adapter Board](https://github.com/tops4u/Ram-Tester/blob/main/Media/4116.jpg?raw=true)

---

## Why is it so complicated and expensive?

The RAM Tester was never originally designed to support 4116 RAM — this feature was added later due to popular demand.
When designing the adapter, I wanted to make sure it would be both easy to use and safe. That's why I included LEDs to indicate when all necessary voltages are present, as 4116 RAM can be very sensitive to missing or incorrect voltages.
I also added latch-up protection for the ICL7660 chip, which could otherwise lock up and overheat. Instead of simply using an off-the-shelf boost converter — which would have been far cheaper — I decided to design my own. This custom design limits current to 80 mA in case of a short circuit, whereas many off-the-shelf units can deliver up to 2 A, posing a risk of damage.
So yes, there are cheaper solutions out there, but they often come with trade-offs. It's entirely up to you whether you want to reuse this design or not.

---

## Important Notice

This circuit uses a **voltage inverter (ICL7660)**. As the name suggests, it inverts the supplied voltage.

- Example: if your USB power supply provides **+6 V**, the inverter will output **−6 V**.
- This exceeds the safe operating range of the **4116 RAM**:
  - Most RAM chips tolerate up to **+6.5 V**.
  - The 4116, however, only tolerates up to **−5.5 V**.

### Measuring the voltage

To ensure your power supply is behaving correctly, measure the voltage at the **16-pin ZIF socket** while it is unpopulated:

- Measure between **Pin 16 (GND)** and **Pin 1 (−5 V)**.
- The voltage must be between **−4.5 V** and **−5.5 V**.

---

## LED Indicators

The onboard LEDs will go off to indicate whether there is a short circuit on the **−5 V** or **+12 V** lines.

- If a short is detected, **remove the RAM immediately**.
- The adapter board can tolerate a permanent short:
  - Max current: **≈30 mA** on the −5 V line
  - Max current: **≈80 mA** on the +12 V line (version 3.4 introduced an additional 30 mA resettable fuse)

However, this still results in more than **1 W of power dissipation**, which will heat up the components significantly.

---

## -5V LED 

The desigend circuit to indicate if the voltages are correct has little margin. So it may depend on the brand of the BSS84 (Q2) and the voltage divider R11/R11 if the LED is lit or not. If your -5V LED does not lite up similar to the +12V LED try to adapt R12 (82k). In older files this was 88k which worked better for a different brand of Q2. 
