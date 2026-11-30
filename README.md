# 🏥 Hospital Emergency Command Center & 2D Acuity Telemetry System

An advanced, interactive **2D Medical Command Center Desktop Application** and patient acuity management system developed in **C++17** implementing core **Object-Oriented Programming (OOPS)** principles and native Windows 2D GDI graphics.

Developed as a Course Project by 2nd Year B.Tech students in the **Department of Computer Science Engineering (Artificial Intelligence)** at **Vishwakarma Institute of Technology, Pune**.

---

## 👥 Project Team Members
1. **Rishabh Joshi** (1251070307)
2. **Ujjwal Jain** (1251071062)
3. **Shubham Kale** (1251071039)

---

## 📌 Problem Statement & Clinical Motivation

In traditional public service systems (banks, railway ticket counters), queues follow **First-In, First-Out (FIFO)** scheduling. However, in a **Hospital Emergency Room (ER)**, FIFO is dangerous and fatal:
* A patient arriving at 10:00 AM with a minor ankle sprain cannot take precedence over a patient arriving at 10:05 AM suffering an acute myocardial infarction (heart attack).
* Medical outcomes decline drastically if critical resuscitation cases face triage delays beyond the clinical **"Golden Hour"**.
* Manual paper triage is subjective, prone to nursing cognitive fatigue, and fails when a patient's vital signs deteriorate silently while waiting in the hall.

**The Solution:**
Our system automates physiological vitals assessment, classifies patients into standard clinical acuity tiers (ESI v4 & National Early Warning Score NEWS2), visualizes an interactive **2D Hospital Floor Plan**, monitors live **30 FPS PQRST ECG waveforms**, and dynamically escalates deteriorating patients in real time with audio-visual Code Blue alerts.

---

## 🚦 Clinical Urgency Tiers & Scoring

The system evaluates patients using the global **Emergency Severity Index (ESI v4)** and the **National Early Warning Score (NEWS2)**:

| Priority Level | Clinical Tier | Color Tag | Physiological Triggers & NEWS2 | Target Response |
|:---:|:---:|:---:|---|:---:|
| **Level 1** | **CRITICAL** | 🔴 `[RED]` | $\text{NEWS2} \ge 7$, $\text{SpO}_2 < 88\%$, $\text{HR} > 135\text{ bpm}$, $\text{Systolic BP} < 80\text{ mmHg}$, STEMI elevation, or active hemorrhage. | **0 mins (Immediate Resuscitation)** |
| **Level 2** | **URGENT** | 🟡 `[YELLOW]` | $\text{NEWS2} \in [4, 6]$, $\text{SpO}_2 < 94\%$, $\text{HR} > 105\text{ bpm}$, acute abdominal pain, pediatric fever $\ge 39.4^\circ\text{C}$. | **$<$ 15 mins (Urgent Care)** |
| **Level 3** | **NORMAL** | 🟢 `[GREEN]` | $\text{NEWS2} \le 3$, stable baseline vitals, minor lacerations, localized sprains, ambulatory level. | **$<$ 60 mins (Clinic / Observation)** |

---

## 🧬 OOPS Concepts Demonstrated in C++17

| OOP Concept | Implementation in Code | Description |
|---|---|---|
| **Encapsulation & Defensive Design** | `class Vitals` | Private biological variables (`heartRate`, `systolicBP`, `diastolicBP`, `spo2`, `temperatureC`, `respRate`). Public setters enforce medical invariants and throw `std::invalid_argument` exceptions on out-of-range inputs. Includes authentic `calculateNEWS2()` algorithm. |
| **Abstraction & Base Inheritance** | `class Person` $\rightarrow$ `Patient`, `Doctor` | Abstract base class `Person` declares pure virtual methods (`getCategoryTag()`, `getClinicalSummary()`) and encapsulates identity (`id`, `name`, `age`, `phone`). Inherited publicly by both `Patient` and `Doctor`. |
| **Hierarchical Polymorphism** | `class Patient` $\rightarrow$ `CardiacPatient`, `TraumaPatient`, `PediatricPatient` | Specialized derived subclasses add domain parameters (`troponinLevel`, `stElevation`, `gcsScore`, `activeHemorrhage`, `weightKg`, `guardianName`) and override `recalculateAcuity()`. |
| **Runtime Polymorphism** | `virtual string getClinicalSummary()` | Resolved dynamically via `std::shared_ptr<Patient>` vtables to format specialized clinical cards and bio-telemetry reports. |
| **Compile-Time Polymorphism** | `bool operator<(const Patient& other) const` | Overloaded `<` operator rankings: ESI Acuity Tier $\rightarrow$ NEWS2 Score $\rightarrow$ FIFO Arrival Order sequence. |
| **Object Composition** | `class HospitalSystem` | System controller composes `std::vector<Bed2D>`, `std::vector<Doctor>`, `std::vector<std::shared_ptr<Patient>>`, `std::vector<std::string> auditLog`, and file streams. |
| **File I/O & Audit Serialization** | `std::ofstream` | Generates computerized clinical audit logs, bed status, lab orders, and itemized billing summaries (`triage_report.txt`). |

---

## 🏗️ System Architecture & Class Hierarchy

```
                       ┌─────────────────────────┐
                       │       class Vitals      │  (Encapsulation & NEWS2)
                       └────────────┬────────────┘
                                    │ has-a (Composition)
        ┌───────────────────────────┴───────────────────────────┐
        │                 abstract class Person                 │  (Base Entity)
        └─────────────┬───────────────────────────┬─────────────┘
                      │ is-a                      │ is-a
        ┌─────────────▼─────────────┐   ┌─────────▼─────────────┐
        │       class Patient       │   │      class Doctor     │  (Staff Management)
        └─────────────┬─────────────┘   └───────────────────────┘
                      │ is-a
        ┌─────────────┼───────────────────────────┐
        │             │                           │
  ┌─────▼──────────┐ ┌▼──────────────────┐ ┌──────▼─────────────────┐
  │ CardiacPatient │ │   TraumaPatient   │ │    PediatricPatient    │  (Subclasses)
  └────────────────┘ └───────────────────┘ └────────────────────────┘
         │                    │                           │
         └────────────────────┼───────────────────────────┘
                              │ has-a (shared_ptr)
               ┌──────────────▼───────────────────────────┐
               │           class HospitalSystem           │  (Controller)
               └──────────────┬───────────────────────────┘
                              │
               ┌──────────────▼───────────────────────────┐
               │    2D Medical Command Center (Win32)     │  (Zero-Flicker GUI)
               └──────────────────────────────────────────┘
```

---

## 🖥️ 2D Command Center Features (`triage_gui.cpp`)

1. **Interactive 2D Hospital ER Floor Plan (`FloorMap2D`):**
   * **Zone A (Triage Waiting Lounge):** Real-time interactive patient pods color-coded by ESI tier. Clicking any pod focuses on that patient and highlights their clinically recommended treatment bay.
   * **Zone B (Treatment Wards & Beds):** 7 clickable 2D beds across Trauma Resuscitation, ICU, and Pediatric/Observation bays.
     * **Click-to-Admit:** Select a waiting patient and click any vacant bed to admit them directly.
     * **Occupied Bed Actions:** Click an occupied bed to order **STAT Diagnostics** (12-Lead ECG, Trauma CT, Troponin Panel, ABG) or **Discharge & Bill**.
   * **Zone C (Physicians' Command Station):** 4 specialist cards showing live status (`READY` vs `BUSY with Patient ID in Bed ID`).

2. **Live 30 FPS PQRST ECG Waveform (Pure GDI):**
   * Real-time scrolling cardiac trace generated at ~30 FPS on an oscilloscope grid.
   * Beat frequency and waveform morphology dynamically reflect the selected patient's live Heart Rate, SpO2, and pathological STEMI ST-Elevation.

3. **Live ER Simulation Clock & Deterioration Engine:**
   * Toggleable `[Live Sim: ON/OFF]` advances wait times and periodically simulates sudden physiological collapse.
   * Promotes deteriorating patients straight to **Rank #1**, flashes a **🚨 CODE BLUE ESCALATION** header, and emits a Win32 audio alert.

4. **Zero-Flicker Double-Buffered Rendering:**
   * All custom 2D drawings are composited onto an off-screen memory `HDC` backbuffer before blitting via `BitBlt` to the window, completely eliminating screen tearing and flicker.

---

## 🚀 How to Compile & Run

### Option 1: 1-Click Desktop Runner (GUI or Console)
Double-click `run.bat` in the project root (or `run_emergency_triage.bat` on your Desktop):
* **Option 1**: Launches the **2D Medical Command Center Desktop GUI** (`HospitalTriageGUI.exe`).
* **Option 2**: Launches the **Interactive Terminal Console** (`simple_triage.exe`).
* **Option 3**: Recompiles both applications.

### Option 2: Manual Terminal Compilation
```bash
# Compile 2D Medical Command Center GUI (C++17 Win32 / GDI)
g++ -std=c++17 -O2 -Wall -Wextra triage_gui.cpp -o HospitalTriageGUI.exe -mwindows -lcomctl32 -lgdi32

# Compile Interactive Terminal Console
g++ -Wall -Wextra simple_emergency_triage.cpp -o simple_triage.exe
```

---

## 📜 License
This project is open-source and available under the [MIT License](LICENSE).
