# 🏥 Hospital Emergency Command Center & Acuity Telemetry System

An advanced, interactive **Full-Stack 2D Medical Command Center Desktop Application** and patient acuity management system developed in **100% Pure C++17** implementing core **Object-Oriented Programming (OOPS)** principles, a high-throughput **Crow C++ REST API**, and interactive **2D Hospital Floor Plan Telemetry**.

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
Our system automates physiological vitals assessment, classifies patients into standard clinical acuity tiers (ESI v4 & National Early Warning Score NEWS2), visualizes an interactive **2D Hospital ER Blueprint**, monitors live **60 FPS PQRST ECG waveforms**, and dynamically escalates deteriorating patients in real time with audio-visual Code Blue alerts across both a **Full-Stack Web Interface** and a **Native Win32 GDI Desktop Application**.

---

## 🚀 Three Deployment Modes

| Mode | Technology Stack | Executable | Description |
|:---:|:---:|:---:|---|
| **Mode 1: Web Command Center** | **C++17 Crow + Asio REST API + Web UI** | `HospitalTriageServer.exe` | High-throughput C++ REST API serving an interactive HTML5/CSS3/Canvas dashboard on `http://localhost:8080`. |
| **Mode 2: 2D Desktop Application** | **C++17 Win32 API + GDI (`gdi32`)** | `HospitalTriageGUI.exe` | Zero-dependency, native Windows desktop executable with double-buffered 2D graphics. |
| **Mode 3: Interactive CLI Engine** | **Standard C++17 Terminal (`iostream`)** | `simple_triage.exe` | Clean console-based application structured for viva evaluation. |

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
| **Abstraction & Base Inheritance** | `class Person` $\rightarrow$ `Patient`, `Doctor` | Abstract base class `Person` declares pure virtual methods (`getCategoryTag()`, `getClinicalSummary()`, `toJson()`) and encapsulates identity (`id`, `name`, `age`, `gender`). Inherited publicly by both `Patient` and `Doctor`. |
| **Hierarchical Polymorphism** | `class Patient` $\rightarrow$ `CardiacPatient`, `TraumaPatient`, `PediatricPatient` | Specialized derived subclasses add domain parameters (`troponinLevel`, `stElevation`, `gcsScore`, `activeHemorrhage`, `weightKg`, `guardianName`) and override `recalculateAcuity()`. |
| **Runtime Polymorphism** | `virtual string getClinicalSummary()` | Resolved dynamically via `std::shared_ptr<Patient>` vtables to format specialized clinical cards and bio-telemetry reports. |
| **Compile-Time Polymorphism** | `bool operator<(const Patient& other) const` | Overloaded `<` operator rankings: ESI Acuity Tier $\rightarrow$ NEWS2 Score $\rightarrow$ FIFO Arrival Order sequence. |
| **Object Composition** | `class HospitalSystem` | System controller composes `std::vector<Bed>`, `std::vector<Doctor>`, `std::vector<std::shared_ptr<Patient>>`, `std::mutex`, and file streams. |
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
               │           class HospitalSystem           │  (Controller Engine)
               └──────────────┬───────────────────────────┘
                              │
               ┌──────────────┴───────────────────────────┐
               │                                          │
    ┌──────────▼───────────────┐              ┌───────────▼──────────────┐
    │  C++17 Crow REST Backend │              │ 2D Win32 GDI Desktop App │
    │ (HospitalTriageServer)   │              │ (HospitalTriageGUI)      │
    └──────────┬───────────────┘              └──────────────────────────┘
               │ JSON / HTTP
    ┌──────────▼───────────────┐
    │ Web Command Center (GUI) │
    │ (HTML5 / CSS3 / Canvas)  │
    └──────────────────────────┘
```

---

## 🖥️ Interactive Web Command Center Features

1. **Interactive 2D Hospital ER Blueprint & Bay Hit-Testing:**
   * **Zone A (Resuscitation & Trauma Suite):** Clickable bays (`TRAUMA-1`, `TRAUMA-2`) with live occupancy indicators.
   * **Zone B (Critical Cardiac ICU):** Clickable bays (`ICU-1`, `ICU-2`) with attending physician tracking.
   * **Zone C (Observation & Step-Down):** Clickable bays (`OBS-1`, `OBS-2`, `OBS-3`).
   * **Zone D (On-Duty Specialist Roster):** Live readiness tracking for Dr. Kulkarni (Cardiology), Dr. Deshmukh (Trauma Surgery), Dr. Nair (Pediatrics), and Dr. Mehta (ER).
   * **Click-to-Admit Workflow:** Select any patient from the queue, then click a vacant bay to admit them instantly.
   * **Occupied Bay Actions:** Click an occupied bay to order **STAT Diagnostics** (12-Lead ECG, Trauma CT, Troponin Panel, ABG) or **Discharge & Generate Itemized Bill**.

2. **Clinical Decision Support System (CDSS) & Evidence-Based Care Pathways:**
   * Automated guideline bundles dynamically selected based on polymorphic subclass:
     * **AHA / ACC STEMI Reperfusion Bundle:** STAT 12-lead ECG, Dual Antiplatelet Therapy, Heparin bolus, Serial Troponins, and emergent Cath Lab Door-to-Balloon activation ($<90$ min).
     * **ATLS Level-1 Trauma Resuscitation Bundle:** Rigid C-spine stabilization, tension pneumothorax decompression, Stop-The-Bleed combat tourniquet, Massive Transfusion Protocol (MTP 1:1:1), and Whole-Body Trauma CT pan-scan.
     * **PALS / Broselow Pediatric Bundle:** Pediatric Assessment Triangle, humidified high-flow O2, Broselow tape weight/equipment sizing, and racemic epinephrine nebulization.
     * **Surviving Sepsis Campaign (SSC) 1-Hour Bundle:** STAT serum lactate, blood cultures $\times 2$, broad-spectrum IV antibiotics, and $30\text{ mL/kg}$ rapid crystalloid fluid resuscitation.
   * Interactive checkable milestones with persistent state synchronization back to the C++ engine.

3. **Weight-Based Emergency Pharmacology & Broselow Calculator:**
   * Dynamic calculation of precise milligrams, milliliters, routes of administration, and clinical instructions for life-saving therapeutics:
     * **Cardiac:** Aspirin ($325\text{ mg}$ chewable), Clopidogrel ($300\text{ mg}$ loading dose), Unfractionated Heparin ($60\text{ U/kg}$ bolus), Nitroglycerin sublingual.
     * **Trauma:** Tranexamic Acid (TXA $1.0\text{ g}$ in $100\text{ mL}$ NS), Fentanyl analgesia ($1.0\ \mu\text{g/kg}$), Cefazolin ($2.0\text{ g}$ open fracture prophylaxis).
     * **Pediatrics:** Weight-adjusted Epinephrine ($0.01\text{ mg/kg}$ of 1:10,000), Ceftriaxone ($50\text{ mg/kg}$ IV), Paracetamol ($15\text{ mg/kg}$ oral suspension).

4. **Multi-Parameter Physiological Trend Simulator (-20m to 0m):**
   * Multi-point retrospective bio-telemetry checkpoints capturing Heart Rate, Systolic BP, $\text{SpO}_2$, and Respiratory Rate evolution.
   * Dynamic **Clinical Decompensation Index** calculating acute mortality risk percentage and clinical trajectory classification (e.g. *Critical Decompensation*, *Unstable*, *Guarded*, or *Stable*).

5. **Heuristic Multi-Criteria Smart Allocation Optimizer:**
   * 1-Click algorithmic matching engine evaluating:
     1. Acuity urgency (ESI Tier 1 vs Tier 2 vs Tier 3)
     2. Physiological severity (NEWS2 $\ge 7$)
     3. Ward capability (Trauma Suite vs Cardiac ICU vs Observation)
     4. Specialized physician credential matching (Cardiology, Trauma Surgery, Pediatrics, Emergency Medicine)
   * Displays an interactive visual decision-matrix rationale breakdown.

6. **Mass Casualty Incident (MCI) START Protocol Simulator:**
   * Simulates catastrophic community disasters (**Highway-48 Tanker Fire**, **Rail Derailment**, **Industrial Plant Blast**).
   * Automatically classifies casualties using the **Simple Triage and Rapid Treatment (START)** system:
     * 🔴 **Immediate (Red):** Severe respiratory failure, tension hemothorax, traumatic amputation.
     * 🟡 **Delayed (Yellow):** Closed femur fracture, severe burns with stable hemodynamics.
     * 🟢 **Minor (Green):** Ambulatory walking wounded with shrapnel lacerations.

7. **Structured Formatted Clinical Audit Report Engine:**
   * Dedicated executive reporting tab with:
     * 5 high-level KPI executive cards (Total Volume, Critical Resuscitations, Bay Utilization %, Staff Availability, Department Billing).
     * 3 rich, responsive tables: Active Waiting Queue, Critical Bay Occupancy & Diagnostics, and Specialist Attending Coverage.
     * 1-Click Print / Save PDF styling, formatted text copy, and download audit file capability.

---

## 🚀 How to Compile & Run

### Option 1: 1-Click Desktop Runner (Recommended)
Double-click `run.bat` in the project root (or `run_emergency_triage.bat` on your Desktop):
* **Option 1**: Launches the **Full-Stack Web Command Center** (`HospitalTriageServer.exe` $\rightarrow$ `http://localhost:8080`).
* **Option 2**: Launches the **Native 2D Desktop Application** (`HospitalTriageGUI.exe`).
* **Option 3**: Launches the **Interactive Terminal Console** (`simple_triage.exe`).
* **Option 4**: Recompiles all 3 C++ targets.

### Option 2: Manual Terminal Compilation
```bash
# 1. Compile C++17 REST API Backend Server (Silent Background GUI Process)
g++ -std=c++17 -O2 -I. -I./include backend_server.cpp -o HospitalTriageServer.exe -mwindows -lws2_32 -lmswsock

# 2. Compile 2D Medical Command Center Desktop GUI (Win32 GDI)
g++ -std=c++17 -O2 -Wall -Wextra triage_gui.cpp -o HospitalTriageGUI.exe -mwindows -lcomctl32 -lgdi32

# 3. Compile Interactive Terminal Console
g++ -Wall -Wextra simple_emergency_triage.cpp -o simple_triage.exe
```

---

## 📡 REST API Documentation

| Method | Endpoint | Description |
|:---:|---|---|
| `GET` | `/api/status` | Returns system overview (total waiting, occupied bays, ready doctors, server time). |
| `GET` | `/api/queue` | Returns full waiting queue ranked by ESI $\rightarrow$ NEWS2 $\rightarrow$ FIFO. |
| `GET` | `/api/beds` | Returns 2D floor bay occupancy, assigned patients, and current invoices. |
| `GET` | `/api/doctors` | Returns on-duty specialist status and assigned bays. |
| `POST` | `/api/register` | Registers a patient into the appropriate subclass (`Cardiac`, `Trauma`, `Pediatric`, `General`). |
| `POST` | `/api/retriage` | Injects updated vitals and triggers dynamic acuity recalculation and queue re-sorting. |
| `POST` | `/api/admit` | Admits a patient into a specific bay or auto-allocates the Rank #1 patient. |
| `POST` | `/api/optimizer` | Executes heuristic multi-criteria bed & specialist allocation algorithm. |
| `POST` | `/api/mci` | Simulates a Mass Casualty Incident (START protocol disaster surge). |
| `POST` | `/api/milestone` | Toggles completion status of patient care pathway clinical milestones. |
| `POST` | `/api/order-lab` | Orders STAT diagnostics (`ECG`, `CT`, `Troponin`, `ABG`) and appends to patient bill. |
| `POST` | `/api/discharge` | Discharges patient from bay, releases attending physician, and generates invoice. |
| `POST` | `/api/demo` | Resets and loads 5 benchmark clinical cases across all subclasses. |
| `POST` | `/api/simulate-deterioration` | Simulates acute decompensation on waiting patients and emits Code Blue alert. |
| `GET` | `/api/audit-report` | Generates computerized clinical audit log (`triage_report.txt`). |

---

## 📜 License
This project is open-source and available under the [MIT License](LICENSE).
