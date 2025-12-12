# 🎛️ Bluetooth-Based Digital VU Meter

*A practical audio-visualization system using A2DP + SPP profiles*



## 📌 Overview

I wanted to add a **digital VU meter** to my Bluetooth speaker, but traditional methods like tapping analog audio lines or using a microphone module were either impractical or inefficient.

After researching multiple Bluetooth capabilities, I discovered that many modern devices support **simultaneous Bluetooth connections**. So I used one profile for audio streaming (A2DP) and another profile for transmitting processed audio level data (SPP).

This approach turned out to be **cleaner, more efficient, and hardware-friendly**.

---

## 🎯 Objective

To **capture audio loudness levels** on a laptop, process them digitally, and transmit the values wirelessly to an ESP32 so the LEDs can visualize real-time audio levels.

---

## 🛠️ System Architecture

![1](https://github.com/user-attachments/assets/34ce732c-fa19-42fa-9feb-0bfc1280f2ad)

### **Laptop Side**

* Transmits audio to Bluetooth speaker via **A2DP**.
* Simultaneously captures audio using a **loopback audio device**.
* A Python script:

  * Records audio at **44.1 kHz**
  * Processes audio in **blocks of 2048 samples** (~46 ms)
  * Calculates **RMS** loudness
  * Applies smoothing to reduce jitter
  * Scales results to **0–255**
  * Sends processed levels to ESP32 via **Bluetooth SPP (Serial Port Profile)**

### **ESP32 Side**

Additional functionality included:

* **7 RGB lighting patterns** (selectable via push button)
* **Potentiometer** for gain/clipping control
* **Secondary PWM output** for testing
* **Visualizes loudness** using WS2812B LEDs (NRZ protocol)

---

## 🧪 Methodology

### **Audio Processing**

* Sampling rate: **44,100 Hz**
* Sample block size: **2048 samples**
* Loudness detection using **RMS**
* Smoothing using moving average / decay filters
* 8-bit scaling for efficient transfer

### **Bluetooth Handling**

* **A2DP** → Audio streaming
* **SPP** → Transmit processed loudness values
* Achieves a clean separation between audio output and visualization data

---

## 🛠️ Tools & Components

### **Software**

* Python

  * `SoundCard`
  * `NumPy`
  * `pySerial`
* Arduino IDE

  * `BluetoothSerial`
  * `FastLED`

### **Hardware**

* ESP32
* WS2812B RGB LEDs
* 10K Potentiometer
* Push button
* 5V 5A SMPS
  
<img width="2315" height="908" alt="5" src="https://github.com/user-attachments/assets/bd35904e-9f87-4fad-91b6-e903e6f414d7" />

---

## 🎥 Demo

https://github.com/user-attachments/assets/322c7c34-7058-41ef-b957-dd587ecc799f

---
