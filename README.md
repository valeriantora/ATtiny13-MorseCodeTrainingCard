# Overview

This **Morse Code Training Card** is built for learning Morse code with a single button, in the size of a credit card. It features a visual Morse tree with LED pads, USB-C charging, practice mode, and a magnet closed case.

![front.jpg](documentation/MorseCodeTrainingCard_front.jpg)

## Why I Made This?

I saw a similar card on [AliExpress](https://www.aliexpress.com/item/1005013771954436.html), but I couldn't buy it and/or have it shipped to my country. So I designed my own, using only parts I already had lying around.

## Key Features

* **One Button Input:** A short press, long press and a buzzer that beeps while pressing.
* **Visual Morse Tree:** Every letter has its own LED, and the route you took stays lit.
* **Two Operating Modes:** A free mode for exploring the tree and a practice mode that quizzes you on random letters.
* **Shift Register LED Control:** The ATtiny13A has very few I/O pins, so four **74HC595** shift registers are used to drive all the LEDs.
* **Protected LiPo Power:** A **TP4057** charges the battery over USB-C, while a **DW01 + 8205** combo protects the cell from over charge, over discharge and short circuit.
* **Auto Sleep:** After 60 seconds without a press, all LEDs turn off and the chip enters its deep sleep, which saves the battery.
* **Power and Buzzer Switches:** Two separate slide switches on the edge of the card, so you can mute the buzzer without turning the card off.
* **Magnet Closed Case:** A sandwich of top case, PCB and bottom case held together by 3x1 mm neodymium magnets.

![comparison.jpg](documentation/MorseCodeTrainingCard_comparison.jpg)

## Technical Specifications

| Parameter | Specification |
| :--- | :--- |
| **Microcontroller** | ATtiny13A |
| **LED Driver** | 4x 74HC595 shift registers |
| **Charger** | TP4057 (PROG resistor: 3.3 kΩ) |
| **Battery Protection** | DW01 + 8205 |
| **Buzzer Driver** | MMBT3904 (S8050 also works) |
| **Battery** | 402030 LiPo, about 550 mAh |

<p align="center">
  <img src="documentation/MorseCodeTrainingCard_pcbshiftregisterattinycloseup.jpg" width="32%" />
  <img src="documentation/MorseCodeTrainingCard_pcbfront.jpg" width="32%" />
  <img src="documentation/MorseCodeTrainingCard_pcbchargingcombocloseup.jpg" width="32%" />
</p>

## Operating Modes

**Free Mode (Default):** Free mode turns the card into a visual Morse tree. The LED of the pad you land on lights up and the **route stays lit**, so you can see the whole path you took to reach a letter. When you pause for **0.7 s**, the letter is confirmed with **two blinks**, and you can start the next one.

**Practice Mode:** Hold the button for about **2 seconds** and the "START" LED blinks **3 times** to show you are in practice mode. The card then picks a random letter and blinks its pad, and you tap the code for it. A **correct answer** gives 3 blinks and beeps, then a new letter. A **wrong answer** gives a long buzz and flashes every LED, and you try the same letter again until you get it right. To leave practice mode, hold the button for 2 seconds again. The "START" LED blinks **once** and the card goes back to free mode.

**Sleep Mode:** After **60 seconds** without a press, all the LEDs turn off and the ATtiny13A goes into deep sleep to save the battery. Press the button to wake it. That first press only wakes the card and **isn't counted** as Morse input, so it won't disturb the letter you are about to enter.

## Fuses & Programming

Flash the firmware over ICSP with a USBasp, using the ICSP pads next to the USB-C port, with this fuse setting.

| Fuse | Value |
| :--- | :--- |
| **Low fuse** | `0x2A` (1.2 MHz internal osc.) |
| **High fuse** | `0xFB` (BOD 2.7V, reset pin enabled) |

```
avrdude -c usbasp -p t13 -U lfuse:w:0x2a:m -U hfuse:w:0xfb:m -U flash:w:morsecodetrainingcard.hex
```

**Turn off the power switch or disconnect the battery before programming via ICSP.** This is also printed on the PCB.

![pcbback.jpg](documentation/MorseCodeTrainingCard_pcbback.jpg)

## Assembly & Hardware Requirements

To complete the full build beyond the main PCB assembly, you will need to source the following additional parts:

* **3D Printed Enclosure**
* **3x1 mm Neodymium Magnets**
* **LiPo Battery**

<p align="center">
  <img src="documentation/MorseCodeTrainingCard_3dprintedenclosure.jpg" width="49%" />
  <img src="documentation/MorseCodeTrainingCard_assembly.jpg" width="49%" />
</p>

The enclosure is made of three printed parts: a **top case**, **bottom case** and a small **button cap**. The top case only covers the bottom part of the front, around the button and the USB-C port, so the whole LED tree stays visible. The bottom case covers the back and has a pocket for the battery, an opening for the battery connector and cutouts for the two switches on the side. Instead of screws or snap fit tabs, pairs of small **3x1 mm neodymium magnets** in the corners snap everything together, so there is nothing to strip or break and it opens easily for battery changes. The back case is designed around the **402030** battery but i also design for the larger **403040**.

<p align="center">
  <img src="documentation/MorseCodeTrainingCard_frontbottom.jpg" width="32%" />
  <img src="documentation/MorseCodeTrainingCard_switchside.jpg" width="32%" />
  <img src="documentation/MorseCodeTrainingCard_back.jpg" width="32%" />
</p>

## Safety

LiPo cells can catch fire if overcharged, punctured or shorted. Never leave a charging battery unattended, and stop using any swollen or damaged cell.

## References
- [ATtiny13A Datasheet](https://ww1.microchip.com/downloads/en/DeviceDoc/doc2535.pdf)
- [74HC595 Datasheet](https://www.ti.com/lit/ds/symlink/sn74hc595.pdf)
- [TP4057 Datasheet](https://www.lcsc.com/datasheet/C963399.pdf)
- [DW01 Datasheet](https://www.lcsc.com/datasheet/C181096.pdf)
- [SK8205 Datasheet](https://www.lcsc.com/datasheet/C5160053.pdf)
