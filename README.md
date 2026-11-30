# 🏥 Hospital Emergency Command Center & Clinical Architecture

An advanced, enterprise-grade **Full-Stack Hospital Command Center & Patient Acuity Management System** developed in **100% Pure C++17** implementing core **Object-Oriented Programming (OOPS)** principles, a high-throughput **Crow C++ REST API**, multi-floor facility cabin architecture, role-based access control (RBAC), and a **clean two-color clinical design** with minimalist red dot acuity indicators.

Developed as an OOPS Course Project by 2nd Year B.Tech students in the **Department of Computer Science Engineering (Artificial Intelligence)** at **Vishwakarma Institute of Technology, Pune**.

---

## 👥 Project Team Members
1. **Rishabh Joshi** (1251070307)
2. **Ujjwal Jain** (1251071062)
3. **Shubham Kale** (1251071039)

---

## 📌 Problem Statement & Clinical Motivation

In traditional public service systems, queues follow **First-In, First-Out (FIFO)** scheduling. However, in a **Hospital Emergency Department**, FIFO scheduling is dangerous and fatal:
* A patient arriving at 10:00 AM with a minor sprain cannot take precedence over a patient arriving at 10:05 AM suffering acute myocardial infarction or massive polytrauma hemorrhage.
* Medical outcomes decline drastically if critical resuscitation cases face triage delays beyond the clinical **"Golden Hour"**.
* Modern multi-floor hospital facilities require coordinated bay allocation, on-duty specialist scheduling, dynamic disease taxonomy classification, and real-time cabin maintenance tracking.

**The Solution:**
Our system automates physiological vitals assessment, classifies patients into standard clinical acuity tiers (ESI v4 & National Early Warning Score NEWS2), visualizes an interactive **5-Floor Hospital Facility Blueprint**, tracks **7 On-Duty Medical Specialists with Shift Schedules**, provides **8 Specialized Disease Taxonomy Bundles**, and dynamically re-triages deteriorating patients using a strict **two-color minimalist theme** where critical acuity is indicated solely by a small pulsing red dot (`●`).

---

## 🎨 Clean Two-Color Theme & Acuity Dot System

In accordance with clinical ergonomics standards:
* **Palette:** Pure Deep Slate (`#0F172A` / `#1E293B`) and Crisp White / Slate Light (`#FFFFFF`, `#F8FAFC`, `#E2E8F0`). Rainbow card backgrounds are strictly eliminated to prevent cognitive visual fatigue.
* **Acuity Indicators:** High weightage / critical urgency (ESI Tier 1, NEWS2 $\ge 7$, acute decompensation) is indicated solely by a **small pulsing red dot (`●`)**. Medium/urgent acuity is indicated by a small amber dot, and standard baseline items by a small slate/green dot.

---

## 🏢 Multi-Floor & Cabin Facility Architecture

The hospital facility is modeled across **5 distinct floors** (Ground Floor 0 to Floor 4) containing **16 specialized cabins**:

| Floor | Name | Department | Sections & Registered Cabins |
|:---:|---|---|---|
| **Floor 0** | **Acute Resuscitation & Trauma Center** | Trauma & Resuscitation | Trauma Resuscitation Suite (`TRAUMA-1`, `TRAUMA-2`), Acute Resuscitation Pavilion (`RESUS-1`, `RESUS-2`) |
| **Floor 1** | **Critical Care & Cardiac ICU** | Cardiology & Intensive Care | Cardiac Intensive Care (`ICU-1`, `ICU-2`), Coronary Care Pavilion (`CCU-1`) |
| **Floor 2** | **Pediatric & Neonatal Emergency Suite** | Pediatrics & Neonatology | Pediatric Intensive Care (`PICU-1`), Child Emergency Ward (`PEDS-1`, `PEDS-2`) |
| **Floor 3** | **Comprehensive Stroke & Neuro Wing** | Neurology & Neurosurgery | Acute Stroke Telemetry (`STROKE-1`), Neuro-Critical Care (`NEURO-1`, `NEURO-2`) |
| **Floor 4** | **Step-Down & Observation Wards** | Internal Medicine & Step-Down | Observation Ward A (`OBS-1`, `OBS-2`), Observation Ward B (`OBS-3`, `OBS-4`) |

* **Admin Cabin Configurator:** Administrators can add new cabins, remove vacant cabins, or toggle maintenance hold status across any floor via `/api/floors/config`.

---

## 👨‍⚕️ Specialist Doctors Directory & Duty Shifts

7 on-duty medical specialists manage clinical wings with exact working shifts, floor assignments, and extensions:

| Specialist | Department | Specialty | Shift & Working Hours | Floor | Contact |
|---|---|---|---|:---:|:---:|
| **Dr. A. Kulkarni** | Cardiology & Vascular | Cardiology | Morning Shift (08:00 - 16:00) | Floor 1 | Ext. 4011 |
| **Dr. P. Deshmukh** | Trauma & Acute Surgery | Trauma Surgery | Day / Emergency Shift (10:00 - 18:00) | Floor 0 | Ext. 4012 |
| **Dr. S. Nair** | Pediatrics & Neonatal | Pediatrics | Morning Shift (07:00 - 15:00) | Floor 2 | Ext. 4013 |
| **Dr. R. Mehta** | Emergency & Critical Care | Emergency Medicine | Rotational Shift (08:00 - 20:00) | Floor 0 | Ext. 4014 |
| **Dr. V. Ramanathan** | Comprehensive Stroke Center | Neurology | Evening Shift (16:00 - 00:00) | Floor 3 | Ext. 4015 |
| **Dr. Ananya Sen** | Pulmonology & Intensive Care | Pulmonology | Night Shift (00:00 - 08:00) | Floor 1 | Ext. 4016 |
| **Dr. M. Chawla** | Nephrology & Internal Med | Nephrology | Evening Shift (14:00 - 22:00) | Floor 4 | Ext. 4017 |

* **Shift Scheduler:** Real-time updates to specialist shifts and hours via `/api/doctors/schedule`.

---

## 🧬 Master Clinical Disease Taxonomy (8 Specialized Categories)

The system supports **8 medical categories** modeled with specialized polymorphic C++ patient subclasses:

1. **Cardiovascular & Thoracic Emergencies:** STEMI, NSTEMI, cardiogenic shock, malignant arrhythmias, acute aortic dissection.
2. **Polytrauma & Acute Surgical Care:** Exsanguinating arterial hemorrhage, severe TBI, tension pneumothorax, compound fractures.
3. **Pediatric & Neonatal Emergencies:** Subglottic croup with stridor, prolonged febrile convulsions, dehydration shock.
4. **Neurology & Acute Stroke Care:** Ischemic stroke ($<4.5$h tPA window), subarachnoid hemorrhage, status epilepticus.
5. **Pulmonology & Respiratory Failure:** Status asthmaticus, ARDS, hypercapnic COPD exacerbation, massive pulmonary embolism.
6. **Nephrology & Metabolic Crises:** Diabetic ketoacidosis (DKA), hyperkalemia ($K^+ > 7.0$), acute kidney injury (AKI).
7. **Gastroenterology & Acute Abdomen:** Acute necrotizing pancreatitis, massive upper GI variceal bleed, perforated peptic ulcer.
8. **Infectious Diseases & Septic Shock:** Septic shock with lactate $> 4.0$, severe dengue hemorrhagic fever, necrotizing fasciitis.

---

## 🗂️ 6 Organized Navigation Panels

1. **Command Center (`view-command`):** 3-column triage layout with Live Triage Queue, 2D Interactive Hospital Blueprint with floor tabs, and Patient Clinical Dossier.
2. **Floors & Cabins (`view-floors`):** Facility-wide floor plan, occupancy percentages, cabin hit-testing, and maintenance tracking.
3. **Doctors & Roster (`view-doctors`):** Specialist directory with on-duty status, working hours, phone extensions, and shift scheduler.
4. **Disease Taxonomy (`view-diseases`):** 8 clinical categories with evidence-based CDSS protocols and first-line pharmacopeia.
5. **Clinical Audit Report (`view-report`):** Computerized executive audit with real-time KPI tiles, active queue table, cabin occupancy table, and doctor coverage table with 1-click Print/PDF and TXT export.
6. **Facility Settings (`view-admin`):** Admin floor and cabin configurator with live C++ telemetry log stream.

---

## 🔐 Role-Based Access Control (RBAC)

* **Administrator:** Facility infrastructure settings, cabin configuration, shift management, and system audits.
* **Triage Staff / Nurse:** Patient registration, physiological vitals entry, re-triage, and bed allocation.
* **Attending Doctor:** Patient clinical dossier, CDSS guideline milestones, STAT lab ordering, emergency pharmacology, and discharge billing.

---

## 🚀 How to Run

### 1-Click Desktop Launch (No Console Window)
Double-click `Open_Hospital_System.bat` or `Launch_Hospital_System.vbs`:
* The C++17 server runs silently in the background.
* Automatically launches the web interface at `http://localhost:8080`.
* Zero visible terminal windows.

### Terminal Run
```bash
# Compile and run
g++ -std=c++17 -O2 -Iinclude backend_server.cpp -lws2_32 -lmswsock -o HospitalTriageServer.exe
./HospitalTriageServer.exe
```

---

## 📡 REST API Documentation

| Method | Endpoint | Description |
|:---:|---|---|
| `GET` | `/api/status` | Real-time overview (waiting count, occupied cabins, ready doctors, server time). |
| `GET` | `/api/queue` | Priority queue ranked by Acuity $\rightarrow$ NEWS2 $\rightarrow$ FIFO. |
| `GET` | `/api/floors` | Full 5-floor facility architecture, sections, cabins, and occupancy. |
| `POST` | `/api/floors/config` | Admin cabin management (add, remove, toggle maintenance). |
| `GET` | `/api/doctors/roster` | Specialist directory with departments, shifts, hours, and extensions. |
| `POST` | `/api/doctors/schedule` | Update specialist duty shifts and working hours. |
| `GET` | `/api/diseases` | Master clinical disease taxonomy across all 8 categories. |
| `POST` | `/api/login` | Role-based authentication (Admin, Nurse, Doctor). |
| `POST` | `/api/register` | Patient registration with polymorphic subclass intake. |
| `POST` | `/api/admit` | Cabin admission (direct or auto-admit Rank #1). |
| `POST` | `/api/order-lab` | STAT diagnostic orders (ECG, CT, Troponin, ABG). |
| `POST` | `/api/discharge` | Patient discharge and itemized billing generation. |
| `POST` | `/api/retriage` | Dynamic vitals injection and queue re-sorting. |
| `POST` | `/api/optimizer` | Heuristic multi-criteria cabin allocation algorithm. |
| `POST` | `/api/mci` | Mass Casualty Incident (START disaster surge simulation). |
| `GET` | `/api/audit-report` | Formatted clinical audit report serialization. |

---

## 📜 License
This project is open-source and available under the [MIT License](LICENSE).
