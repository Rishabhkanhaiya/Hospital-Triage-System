# 🏥 Hospital Emergency Triage System

An automated Emergency Room (ER) patient prioritization and acuity management system developed in **C++** implementing core **Object-Oriented Programming (OOPS)** principles.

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
Our system automates physiological vitals assessment, classifies patients into standard clinical acuity tiers, maintains a priority queue using operator overloading, and dynamically escalates deteriorating patients in real time.

---

## 🚦 Clinical Urgency Tiers

The system scores patients based on the global **Emergency Severity Index (ESI v4)** criteria:

| Priority Level | Clinical Tier | Color Tag | Criteria & Physiological Triggers | Target Response |
|:---:|:---:|:---:|---|:---:|
| **Level 1** | **CRITICAL** | 🔴 `[RED]` | $\text{SpO}_2 < 88\%$, $\text{Heart Rate} > 130$ or $< 45\text{ bpm}$, $\text{Systolic BP} < 80\text{ mmHg}$, or severe trauma hemorrhage. | **0 mins (Immediate)** |
| **Level 2** | **URGENT** | 🟡 `[YELLOW]` | $\text{SpO}_2 < 94\%$, $\text{Heart Rate} > 100\text{ bpm}$, $\text{Systolic BP} > 160\text{ mmHg}$ or $< 90\text{ mmHg}$, high fever with respiratory distress. | **$<$ 15 mins** |
| **Level 3** | **NORMAL** | 🟢 `[GREEN]` | Stable baseline vitals, minor lacerations, localized sprains, clinic level. | **$<$ 60 mins** |

---

## 🧬 OOPS Concepts Demonstrated in C++

| OOP Concept | Implementation in Code | Description |
|---|---|---|
| **Encapsulation & Data Hiding** | `class Vitals` | Biological variables (`heartRate`, `systolicBP`, `spo2`) are private. Public setters enforce medical invariants (e.g. $\text{SpO}_2 \in [0, 100]\%$) and throw `invalid_argument` exceptions on violation. |
| **Inheritance** | `class Person` $\rightarrow$ `class Patient`, `class Doctor` | Base class `Person` encapsulates identity (`id`, `name`, `age`, `phone`). Both `Patient` and `Doctor` inherit publicly from `Person`, sharing core attributes without redundancy. |
| **Hierarchical Inheritance** | `class Patient` $\rightarrow$ `CardiacPatient`, `TraumaPatient` | Specialized patient classes add sub-domain parameters (`severeChestPain`, `ecgStatus`, `injuryType`, `activeBleeding`). |
| **Object Composition** | `class BedManager` in `HospitalSystem` | System controller composes a real-time hospital resource manager to dynamically track ICU beds, trauma resuscitation bays, and observation units. |
| **Runtime Polymorphism** | `virtual void displayDetails() const override` | Virtual functions and destructors (`virtual ~Person()`) resolved at runtime through vtables for specialized clinical cards. |
| **Compile-Time Polymorphism** | `bool operator<(const Patient& other) const` | Overloaded `<` operator to rank patients in the waiting queue by urgency priority first, with FIFO arrival tie-breaking. |
| **Exception Handling** | `try`, `throw`, `catch` | Defensive boundary checking catches invalid input parameters without crashing the program. |
| **File Handling / Streams** | `std::ofstream` | Serializes patient intake and queue snapshots to persistent audit files (`triage_report.txt`). |

---

## 🏗️ System Architecture & Class Hierarchy

```
                       ┌─────────────────────────┐
                       │       class Vitals      │  (Encapsulation)
                       └────────────┬────────────┘
                                    │ has-a (Composition)
        ┌───────────────────────────┴───────────────────────────┐
        │                      class Person                     │  (Base Entity)
        └─────────────┬───────────────────────────┬─────────────┘
                      │ is-a                      │ is-a
        ┌─────────────▼─────────────┐   ┌─────────▼─────────────┐
        │       class Patient       │   │      class Doctor     │  (Staff Management)
        └─────────────┬─────────────┘   └───────────────────────┘
                      │ is-a
        ┌─────────────┴─────────────┐
        │                           │
  ┌─────▼────────────────┐    ┌─────▼──────────────┐   ┌───────────────────────┐
  │ class CardiacPatient │    │ class TraumaPatient│   │    class BedManager   │ (ICU / Bays)
  └──────────────────────┘    └────────────────────┘   └───────────┬───────────┘
                 │                      │                          │
                 └──────────────┬───────┴──────────────────────────┘
                                │ has-a (Controller)
                 ┌──────────────▼────────────────────────┐
                 │          class HospitalSystem         │
                 └──────────────────────┬────────────────┘
                                        │
                 ┌──────────────────────▼────────────────┐
                 │                  int main()           │  (Interactive CLI)
                 └───────────────────────────────────────┘
```

---

## ⚡ The Key Innovation: Dynamic Clinical Re-Triage

In standard queue systems, priority is static once assigned. In our system:
1. Patient **P101 (Siddharth Verma)** arrives with a mild ankle sprain $\rightarrow$ Assigned **Priority 3 (Normal Green)** at the bottom of the queue (**Rank #4**).
2. While waiting, the patient suffers acute shock and hypoxia $\rightarrow$ Vitals crash: $\text{HR} = 150\text{ bpm}$, $\text{BP} = 70/45\text{ mmHg}$, $\text{SpO}_2 = 82\%$.
3. The nurse enters new vitals via Option 5 (`reTriagePatient()`).
4. The system updates the vitals, recalculates the priority to **Priority 1 (Critical Red)**, re-sorts the queue, and **instantly promotes the patient from Rank #4 straight to Rank #1**!

---

## 🚀 How to Run (Desktop GUI & Console)

### Option 1: 1-Click Desktop Runner (GUI or Console)
Double-click `run.bat` in the project root (or `run_emergency_triage.bat` on your Desktop):
* **Option 1**: Launches the **Full Windows Native GUI Application** (`HospitalTriageGUI.exe`).
* **Option 2**: Launches the **Interactive Terminal Console** (`simple_triage.exe`).

### Option 2: Manual Terminal Compilation
```bash
# Compile Full Native Desktop GUI (Pure C++ Win32 / Common Controls)
g++ -O2 -Wall -Wextra triage_gui.cpp -o HospitalTriageGUI.exe -mwindows -lcomctl32 -lgdi32

# Compile Interactive Terminal Console
g++ -Wall -Wextra simple_emergency_triage.cpp -o simple_triage.exe
```

---

## 🖥️ Desktop GUI Features & Architecture
The C++ GUI application provides an emergency department control dashboard:
* **Real-time Live Triage Table**: Displays patients sorted by clinical urgency with color-coded row status (🔴 Critical Red, 🟡 Urgent Amber, 🟢 Normal Mint).
* **Live KPI Telemetry Cards**: Instant visual counters for Level 1, 2, and 3 patient counts, available ICU beds, and on-duty doctors.
* **1-Click Clinical Demo**: Instant load of benchmark patient cases for viva demonstration.
* **Patient Registration Modal**: Full intake form with automatic NEWS2 acuity calculation and vital validation.
* **Dynamic Re-Triage Simulator**: Select any waiting patient, inject shock vitals, and watch them jump live to Rank #1 on the board!
* **Automated Doctor & Bed Match**: On admission, automatically matches specialized doctors and reserves trauma/ICU beds.
* **Audit File Export**: Exports full ER audit snapshots to `triage_report.txt`.

---

## 🎮 Interactive Menu Options
```
---------------------------- MENU OPTIONS ----------------------------
 1. [DEMO] Load 4 Sample Patients (Fast Viva Demo)
 2. Register New Patient (Manual Entry)
 3. Show Live Waiting Queue (Sorted by Priority)
 4. Admit Next Patient (Auto-Match Doctor & Bed)
 5. Dynamic Re-Triage (Simulate Patient Condition Getting Worse)
 6. Hospital Resource Dashboard (Beds & On-Duty Doctors)
 7. Save Triage & Resource Audit Report to File
 8. Future Scope & Architecture Summary
 0. Exit System
----------------------------------------------------------------------
```

---

## 🔮 Future Scope
1. **Automated Doctor & Specialist Allocation**: Matching specialized patient classes (`CardiacPatient`, `TraumaPatient`) directly to on-duty specialists (Cardiologists, Trauma Surgeons) via an `EmergencyDoctor` class.
2. **Hospital Ward & ICU Bed Management**: Tracking real-time occupancy of Resuscitation Bays, ICU beds, and Observation units with automated bed reservations upon admission.
3. **Emergency Diagnostic Lab & Radiology Orders**: Automated ordering of emergency STAT tests (ECG, CT scans, X-rays, Blood Gas tests) directly from triage.
4. **Electronic Health Record (EHR) Discharge & Billing**: Generating computerized discharge summaries and itemized bills based on clinical resources consumed.
5. **IoT Wireless Patient Telemetry**: Connecting wireless pulse oximeter bands to stream live vitals and trigger automatic re-triage alerts without manual nurse data entry.

---

## 📜 License
This project is open-source and available under the [MIT License](LICENSE).
