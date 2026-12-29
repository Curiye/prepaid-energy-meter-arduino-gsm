# Prepaid Energy Meter Using Arduino and GSM Module

An embedded hardware-software prototype designed to automate prepaid electricity metering, real-time consumption monitoring, SMS-based recharging, and automated load disconnection to help reduce utility revenue losses.

> **Academic Context:** Undergraduate Graduation Project (Score: **99/100**)  
> **Institution:** Jamhuriya University of Science & Technology (JUST), Mogadishu, Somalia (December 2019)  
> **Case Study:** *Boosting the Revenue Collection of Blue Sky Energy Co. with a Prepaid Energy Meter Using Arduino and GSM Module*

---

## Key Features
* **Real-Time Current & Power Measurement:** Samples AC load current using an **ACS712 (20A)** Hall-effect current sensor and computes active power estimation.
* **Automated Prepaid Billing & Cutoff:** Continuously deducts usage from the customer's prepaid balance and automatically disconnects power via a **Relay Module** when credit reaches zero.
* **Two-Way GSM/SMS Control (SIM900):**
  * Customers can recharge credit and query their remaining balance via SMS.
  * Utility operators can remotely connect or disconnect power via control codes.
  * Automatic SMS alerts are triggered on **Low Balance** and **Insufficient Balance**.
* **Local Status Display:** Shows remaining balance, active load, and recharge alerts on a **16x2 LCD screen**.

---

## Hardware Architecture & Pinout

| Component | Arduino Pin(s) | Purpose |
| :--- | :--- | :--- |
| **ACS712 Current Sensor (20A)** | `A0` | Analog current sensing (100 mV/A sensitivity) |
| **SIM900 GSM Shield / Module** | `D9 (RX)`, `D10 (TX)` | Two-way SMS communication (`SoftwareSerial`, 19200 baud) |
| **Relay Module (Active-LOW)** | `D8` | Switches AC load ON (`LOW`) or OFF (`HIGH`) |
| **16x2 LCD Display** | `D12, D11, D5, D4, D3, D2` | Displays remaining balance, load, and alert states |

---

## Supported SMS Commands

| SMS Message | Action |
| :--- | :--- |
| `<numeric value>` *(e.g., `20`)* | Adds prepaid credit (`value * tariff_factor`), resets alerts, and restores power |
| `*111#` *(or `ON`)* | Replies via SMS with the current remaining balance |
| `*112#` | Remotely switches power **ON** |
| `*113#` | Remotely switches power **OFF** |

---

## Setup & Usage
1. Open `src/prepaid_energy_meter.ino` in the **Arduino IDE**.
2. Update `RECIPIENT_NUMBER` at the top of the file with the target mobile number in international format (`+252...`).
3. Verify the wiring matches the pinout table above and ensure the SIM900 module has an active SIM card with SMS credit and adequate external power.
4. Select your Arduino board and COM port, then click **Upload**.
5. Open the **Serial Monitor** at `19200 baud` to view live current, power, and balance logs.

---

## Future Work: AI & Smart Grid Integration
While this prototype demonstrates rule-based embedded automation, extending the system with **Artificial Intelligence** opens high-impact utility capabilities:
* **Short-Term Load Forecasting:** Logging time-series power consumption data to predict peak demand and prevent grid overload.
* **Anomaly & Theft Detection:** Applying machine learning models to detect irregular consumption drops, meter tampering, or sensor faults automatically.