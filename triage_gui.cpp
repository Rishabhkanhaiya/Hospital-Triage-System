#define _WIN32_WINNT 0x0600
#include <windows.h>
#include <commctrl.h>
#include <vector>
#include <string>
#include <algorithm>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <memory>
#include <stdexcept>
#include <cmath>
#include <ctime>

using namespace std;

// ============================================================================
// Part 1: Vitals Class (Encapsulation & Exception Handling)
// ============================================================================
class Vitals {
private:
    int heartRate;        // bpm: normal 60-100
    int systolicBP;       // mmHg: normal 90-120
    int diastolicBP;      // mmHg: normal 60-80
    int spo2;             // % saturation: normal 95-100
    double temperatureC;  // Celsius: normal 36.5 - 37.5
    int respRate;         // breaths/min: normal 12-20

public:
    Vitals() 
        : heartRate(75), systolicBP(120), diastolicBP(80), 
          spo2(98), temperatureC(37.0), respRate(16) {}

    Vitals(int hr, int sbp, int dbp, int o2, double temp, int rr) {
        setHeartRate(hr);
        setSystolicBP(sbp);
        setDiastolicBP(dbp);
        setSpo2(o2);
        setTemperature(temp);
        setRespRate(rr);
    }

    int getHeartRate() const { return heartRate; }
    int getSystolicBP() const { return systolicBP; }
    int getDiastolicBP() const { return diastolicBP; }
    int getSpo2() const { return spo2; }
    double getTemperature() const { return temperatureC; }
    int getRespRate() const { return respRate; }

    void setHeartRate(int hr) {
        if (hr < 0 || hr > 300) throw invalid_argument("Heart Rate must be between 0 and 300 bpm.");
        heartRate = hr;
    }

    void setSystolicBP(int bp) {
        if (bp < 0 || bp > 300) throw invalid_argument("Systolic BP must be between 0 and 300 mmHg.");
        systolicBP = bp;
    }

    void setDiastolicBP(int bp) {
        if (bp < 0 || bp > 200) throw invalid_argument("Diastolic BP must be between 0 and 200 mmHg.");
        diastolicBP = bp;
    }

    void setSpo2(int o2) {
        if (o2 < 0 || o2 > 100) throw invalid_argument("SpO2 must be between 0 and 100%.");
        spo2 = o2;
    }

    void setTemperature(double temp) {
        if (temp < 25.0 || temp > 45.0) throw invalid_argument("Body temperature must be between 25.0 and 45.0 C.");
        temperatureC = temp;
    }

    void setRespRate(int rr) {
        if (rr < 0 || rr > 80) throw invalid_argument("Respiratory rate must be between 0 and 80 breaths/min.");
        respRate = rr;
    }

    // Authentic NHS/AIIMS National Early Warning Score (NEWS2) 0-20
    int calculateNEWS2() const {
        int score = 0;

        // Respiratory Rate
        if (respRate <= 8) score += 3;
        else if (respRate <= 11) score += 1;
        else if (respRate <= 20) score += 0;
        else if (respRate <= 24) score += 2;
        else score += 3;

        // SpO2 Saturation
        if (spo2 <= 91) score += 3;
        else if (spo2 <= 93) score += 2;
        else if (spo2 <= 95) score += 1;
        else score += 0;

        // Systolic Blood Pressure
        if (systolicBP <= 90) score += 3;
        else if (systolicBP <= 100) score += 2;
        else if (systolicBP <= 110) score += 1;
        else if (systolicBP <= 219) score += 0;
        else score += 3;

        // Heart Rate
        if (heartRate <= 40) score += 3;
        else if (heartRate <= 50) score += 1;
        else if (heartRate <= 90) score += 0;
        else if (heartRate <= 110) score += 1;
        else if (heartRate <= 130) score += 2;
        else score += 3;

        // Temperature
        if (temperatureC <= 35.0) score += 3;
        else if (temperatureC <= 36.0) score += 1;
        else if (temperatureC <= 38.0) score += 0;
        else if (temperatureC <= 39.0) score += 1;
        else score += 2;

        return score;
    }

    string toString() const {
        ostringstream ss;
        ss << "HR: " << heartRate << " bpm | BP: " << systolicBP << "/" << diastolicBP 
           << " mmHg | SpO2: " << spo2 << "% | Temp: " << fixed << setprecision(1) << temperatureC 
           << " C | RR: " << respRate << "/min";
        return ss.str();
    }
};

// ============================================================================
// Part 2: Person Class (Abstraction & Base Class)
// ============================================================================
class Person {
protected:
    string id;
    string name;
    int age;
    string phone;

public:
    Person(string id, string name, int age, string phone)
        : id(id), name(name), age(age), phone(phone) {}

    virtual ~Person() {}

    string getId() const { return id; }
    string getName() const { return name; }
    int getAge() const { return age; }
    string getPhone() const { return phone; }

    virtual string getCategoryTag() const = 0;
    virtual string getClinicalSummary() const = 0;
};

// ============================================================================
// Part 3: Doctor Class (Inherits from Person)
// ============================================================================
class Doctor : public Person {
private:
    string specialty;
    string cabinRoom;
    bool isAvailable;
    string currentPatientId;
    string currentBedId;

public:
    Doctor(string id, string name, int age, string phone, string spec, string cabin)
        : Person(id, name, age, phone), specialty(spec), cabinRoom(cabin), 
          isAvailable(true), currentPatientId("None"), currentBedId("None") {}

    virtual ~Doctor() {}

    string getSpecialty() const { return specialty; }
    string getCabin() const { return cabinRoom; }
    bool checkAvailable() const { return isAvailable; }
    string getCurrentPatient() const { return currentPatientId; }
    string getCurrentBed() const { return currentBedId; }

    void assignPatient(const string& patientId, const string& bedId) {
        isAvailable = false;
        currentPatientId = patientId;
        currentBedId = bedId;
    }

    void releaseDoctor() {
        isAvailable = true;
        currentPatientId = "None";
        currentBedId = "None";
    }

    virtual string getCategoryTag() const override { return "Doctor"; }

    virtual string getClinicalSummary() const override {
        return "Dr. " + name + " | " + specialty + " | Room: " + cabinRoom + 
               " | Status: " + (isAvailable ? "READY (ONLINE)" : ("BUSY with " + currentPatientId + " in " + currentBedId));
    }
};

// ============================================================================
// Part 4: Patient Base Class (Inherits from Person, Overloads operator<)
// ============================================================================
class Patient : public Person {
protected:
    string chiefComplaint;
    Vitals vitals;
    int priorityLevel;       // 1 = Critical (Red), 2 = Urgent (Yellow), 3 = Normal (Green)
    int news2Score;          // Calculated NEWS2 score
    int arrivalOrder;        // FIFO sequence tie-breaker
    string assignedDoctor;
    string assignedBed;
    vector<string> orderedLabs;
    double runningBill;
    int waitMinutes;

public:
    Patient(string id, string name, int age, string phone, string complaint, Vitals v, int order = 0)
        : Person(id, name, age, phone), chiefComplaint(complaint), vitals(v),
          priorityLevel(3), news2Score(0), arrivalOrder(order),
          assignedDoctor("Pending"), assignedBed("Waiting Lounge"),
          runningBill(250.0), waitMinutes(0) {
        recalculateAcuity();
    }

    virtual ~Patient() {}

    Vitals getVitals() const { return vitals; }
    int getPriorityLevel() const { return priorityLevel; }
    int getNEWS2Score() const { return news2Score; }
    int getArrivalOrder() const { return arrivalOrder; }
    string getComplaint() const { return chiefComplaint; }
    string getAssignedDoctor() const { return assignedDoctor; }
    string getAssignedBed() const { return assignedBed; }
    const vector<string>& getOrderedLabs() const { return orderedLabs; }
    double getRunningBill() const { return runningBill; }
    int getWaitMinutes() const { return waitMinutes; }

    void setArrivalOrder(int order) { arrivalOrder = order; }
    void setAssignedDoctor(const string& doc) { assignedDoctor = doc; }
    void setAssignedBed(const string& bed) { assignedBed = bed; }
    void incrementWaitTime(int mins = 1) { waitMinutes += mins; }
    void addBill(double amount) { runningBill += amount; }
    void addDiagnosticLab(const string& testName, double cost) {
        orderedLabs.push_back(testName);
        runningBill += cost;
    }

    void updateVitals(const Vitals& v) {
        vitals = v;
        recalculateAcuity();
    }

    virtual void recalculateAcuity() {
        news2Score = vitals.calculateNEWS2();

        if (news2Score >= 7 || vitals.getSpo2() < 88 || vitals.getSystolicBP() < 80 || vitals.getHeartRate() > 135) {
            priorityLevel = 1; // Critical Red
        } else if (news2Score >= 4 || vitals.getSpo2() < 94 || vitals.getHeartRate() > 105) {
            priorityLevel = 2; // Urgent Yellow
        } else {
            priorityLevel = 3; // Normal Green
        }
    }

    virtual string getCategoryTag() const override { return "General"; }
    virtual string getPreferredWard() const { return "OBS"; }
    virtual string getPreferredSpecialty() const { return "Emergency Medicine"; }

    string getPriorityString() const {
        if (priorityLevel == 1) return "[LEVEL 1 - RED]";
        if (priorityLevel == 2) return "[LEVEL 2 - YELLOW]";
        return "[LEVEL 3 - GREEN]";
    }

    virtual string getClinicalSummary() const override {
        ostringstream ss;
        ss << "[" << getCategoryTag() << " Acuity " << priorityLevel << "] " 
           << name << " (ID: " << id << ", Age: " << age << ")\n"
           << "Chief Complaint: " << chiefComplaint << "\n"
           << "Vitals: " << vitals.toString() << "\n"
           << "NEWS2 Score: " << news2Score << " / 20 | Wait Time: " << waitMinutes << " mins\n"
           << "Assigned: " << assignedDoctor << " | Ward Bed: " << assignedBed;
        return ss.str();
    }

    // Compile-time operator overloading for prioritization:
    // Ranked by: ESI Priority Level (1 is highest) -> NEWS2 Score (higher is urgent) -> FIFO Arrival Order
    bool operator<(const Patient& other) const {
        if (this->priorityLevel != other.priorityLevel) {
            return this->priorityLevel < other.priorityLevel;
        }
        if (this->news2Score != other.news2Score) {
            return this->news2Score > other.news2Score;
        }
        return this->arrivalOrder < other.arrivalOrder;
    }
};

// ============================================================================
// Part 5: Specialized Derived Patient Subclasses (Hierarchical Polymorphism)
// ============================================================================
class CardiacPatient : public Patient {
private:
    double troponinLevel; // ng/mL (normal < 0.04)
    bool stElevation;     // STEMI marker

public:
    CardiacPatient(string id, string name, int age, string phone, string complaint, 
                   Vitals v, double trop, bool stElev, int order = 0)
        : Patient(id, name, age, phone, complaint, v, order), 
          troponinLevel(trop), stElevation(stElev) {
        recalculateAcuity();
    }

    double getTroponin() const { return troponinLevel; }
    bool hasSTElevation() const { return stElevation; }

    virtual string getCategoryTag() const override { return "Cardiac"; }
    virtual string getPreferredWard() const override { return "ICU"; }
    virtual string getPreferredSpecialty() const override { return "Cardiology"; }

    virtual void recalculateAcuity() override {
        Patient::recalculateAcuity();
        // Acute cardiac biomarkers escalate priority automatically
        if (stElevation || troponinLevel >= 0.40) {
            priorityLevel = 1; // Immediate resuscitation
            news2Score = max(news2Score, 8);
        }
    }

    virtual string getClinicalSummary() const override {
        ostringstream ss;
        ss << Patient::getClinicalSummary() << "\n"
           << "[Cardiac Biomarkers] Troponin I: " << fixed << setprecision(2) << troponinLevel 
           << " ng/mL | ST Elevation (STEMI): " << (stElevation ? "YES (HIGH ACUITY)" : "No");
        return ss.str();
    }
};

class TraumaPatient : public Patient {
private:
    int gcsScore;           // Glasgow Coma Scale (3-15)
    bool activeHemorrhage;  // Severe bleeding
    string injuryMechanism; // Mechanism of injury

public:
    TraumaPatient(string id, string name, int age, string phone, string complaint, 
                  Vitals v, int gcs, bool bleed, string mechanism, int order = 0)
        : Patient(id, name, age, phone, complaint, v, order), 
          gcsScore(gcs), activeHemorrhage(bleed), injuryMechanism(mechanism) {
        recalculateAcuity();
    }

    int getGCS() const { return gcsScore; }
    bool hasActiveHemorrhage() const { return activeHemorrhage; }
    string getMechanism() const { return injuryMechanism; }

    virtual string getCategoryTag() const override { return "Trauma"; }
    virtual string getPreferredWard() const override { return "TRAUMA"; }
    virtual string getPreferredSpecialty() const override { return "Trauma Surgery"; }

    virtual void recalculateAcuity() override {
        Patient::recalculateAcuity();
        // Massive hemorrhage or acute brain trauma escalates immediately
        if (activeHemorrhage || gcsScore <= 12) {
            priorityLevel = 1;
            news2Score = max(news2Score, 9);
        }
    }

    virtual string getClinicalSummary() const override {
        ostringstream ss;
        ss << Patient::getClinicalSummary() << "\n"
           << "[Trauma Profile] GCS Score: " << gcsScore << " / 15 | Active Hemorrhage: " 
           << (activeHemorrhage ? "YES (CRITICAL SHOCK)" : "No") << " | Mechanism: " << injuryMechanism;
        return ss.str();
    }
};

class PediatricPatient : public Patient {
private:
    double weightKg;
    string guardianName;

public:
    PediatricPatient(string id, string name, int age, string phone, string complaint, 
                     Vitals v, double weight, string guardian, int order = 0)
        : Patient(id, name, age, phone, complaint, v, order), 
          weightKg(weight), guardianName(guardian) {
        recalculateAcuity();
    }

    double getWeight() const { return weightKg; }
    string getGuardian() const { return guardianName; }

    virtual string getCategoryTag() const override { return "Pediatric"; }
    virtual string getPreferredWard() const override { return "OBS"; }
    virtual string getPreferredSpecialty() const override { return "Pediatrics"; }

    virtual void recalculateAcuity() override {
        Patient::recalculateAcuity();
        // Age-adjusted pediatric thresholds
        if (vitals.getTemperature() >= 39.4 || vitals.getSpo2() <= 92 || vitals.getHeartRate() >= 150) {
            priorityLevel = min(priorityLevel, 2);
            if (vitals.getSpo2() <= 89) priorityLevel = 1;
        }
    }

    virtual string getClinicalSummary() const override {
        ostringstream ss;
        ss << Patient::getClinicalSummary() << "\n"
           << "[Pediatric Profile] Weight: " << fixed << setprecision(1) << weightKg 
           << " kg | Guardian: " << guardianName;
        return ss.str();
    }
};

// ============================================================================
// Part 6: 2D Bed & Floor Map Structure
// ============================================================================
struct Bed2D {
    string bedId;               // e.g. "TRAUMA-1", "ICU-1", "OBS-1"
    string wardType;            // "TRAUMA", "ICU", "OBS"
    string label;               // "Trauma Resuscitation Bay 1"
    RECT rect;                  // 2D spatial screen coordinates for hit testing
    bool isOccupied;
    shared_ptr<Patient> currentPatient;
    string attendingDoctor;

    Bed2D(string id, string ward, string lbl, int left, int top, int right, int bottom)
        : bedId(id), wardType(ward), label(lbl), isOccupied(false), attendingDoctor("None") {
        rect.left = left;
        rect.top = top;
        rect.right = right;
        rect.bottom = bottom;
    }
};

// ============================================================================
// Part 7: Hospital System Controller (Composition Engine)
// ============================================================================
class HospitalSystem {
private:
    vector<shared_ptr<Patient>> waitingQueue;
    vector<Doctor> doctors;
    vector<Bed2D> beds;
    vector<string> auditLog;
    int patientCounter;
    int simSecondsElapsed;

public:
    HospitalSystem() : patientCounter(0), simSecondsElapsed(0) {
        initializeInfrastructure();
    }

    void initializeInfrastructure() {
        doctors.clear();
        doctors.push_back(Doctor("DOC01", "A. Kulkarni", 46, "+91-9822001122", "Cardiology", "Bay C-1"));
        doctors.push_back(Doctor("DOC02", "P. Deshmukh", 42, "+91-9822003344", "Trauma Surgery", "Bay T-1"));
        doctors.push_back(Doctor("DOC03", "S. Nair", 39, "+91-9822005566", "Pediatrics", "Bay P-1"));
        doctors.push_back(Doctor("DOC04", "R. Mehta", 36, "+91-9822007788", "Emergency Medicine", "Bay G-1"));

        beds.clear();
        // 2D Spatial Bed Coordinates (Left, Top, Right, Bottom)
        // Trauma Wards
        beds.push_back(Bed2D("TRAUMA-1", "TRAUMA", "Trauma Bay #1", 380, 205, 630, 290));
        beds.push_back(Bed2D("TRAUMA-2", "TRAUMA", "Trauma Bay #2", 645, 205, 895, 290));
        // ICU Resuscitation
        beds.push_back(Bed2D("ICU-1", "ICU", "ICU Resuscitation #1", 380, 315, 630, 400));
        beds.push_back(Bed2D("ICU-2", "ICU", "ICU Resuscitation #2", 645, 315, 895, 400));
        // Observation / Pediatrics
        beds.push_back(Bed2D("OBS-1", "OBS", "Pediatric Obs Bay", 380, 425, 540, 510));
        beds.push_back(Bed2D("OBS-2", "OBS", "General Obs Bay #2", 555, 425, 715, 510));
        beds.push_back(Bed2D("OBS-3", "OBS", "General Obs Bay #3", 730, 425, 895, 510));

        auditLog.clear();
        auditLog.push_back("System initialized. 7 2D treatment beds and 4 on-duty specialist doctors online.");
    }

    void clearAll() {
        waitingQueue.clear();
        patientCounter = 0;
        initializeInfrastructure();
    }

    void registerPatient(shared_ptr<Patient> p) {
        patientCounter++;
        p->setArrivalOrder(patientCounter);
        p->recalculateAcuity();
        waitingQueue.push_back(p);
        sortQueue();
        auditLog.push_back("Patient Registered: " + p->getName() + " (" + p->getId() + ") as " + p->getPriorityString());
    }

    void sortQueue() {
        sort(waitingQueue.begin(), waitingQueue.end(), [](const shared_ptr<Patient>& a, const shared_ptr<Patient>& b) {
            return (*a) < (*b); // Overloaded operator<
        });
    }

    Doctor* findBestDoctor(const string& preferredSpec) {
        for (Doctor& doc : doctors) {
            if (doc.getSpecialty() == preferredSpec && doc.checkAvailable()) {
                return &doc;
            }
        }
        for (Doctor& doc : doctors) {
            if (doc.checkAvailable()) {
                return &doc;
            }
        }
        return nullptr;
    }

    Bed2D* findBestBed(const string& preferredWard) {
        for (Bed2D& b : beds) {
            if (b.wardType == preferredWard && !b.isOccupied) {
                return &b;
            }
        }
        for (Bed2D& b : beds) {
            if (!b.isOccupied) {
                return &b;
            }
        }
        return nullptr;
    }

    bool admitPatientToBed(shared_ptr<Patient> p, Bed2D* targetBed, Doctor* targetDoc) {
        if (!p || !targetBed || targetBed->isOccupied) return false;

        if (!targetDoc) {
            targetDoc = findBestDoctor(p->getPreferredSpecialty());
        }

        string docName = targetDoc ? ("Dr. " + targetDoc->getName() + " (" + targetDoc->getSpecialty() + ")") 
                                   : "Emergency Medical Officer (Rotational)";

        if (targetDoc) {
            targetDoc->assignPatient(p->getId(), targetBed->bedId);
        }

        p->setAssignedBed(targetBed->label);
        p->setAssignedDoctor(docName);
        p->addBill(targetBed->wardType == "ICU" ? 750.0 : (targetBed->wardType == "TRAUMA" ? 650.0 : 350.0));

        targetBed->isOccupied = true;
        targetBed->currentPatient = p;
        targetBed->attendingDoctor = docName;

        // Remove from waiting queue
        for (auto it = waitingQueue.begin(); it != waitingQueue.end(); ++it) {
            if ((*it)->getId() == p->getId()) {
                waitingQueue.erase(it);
                break;
            }
        }

        auditLog.push_back("Patient Admitted: " + p->getName() + " -> " + targetBed->label + " under " + docName);
        return true;
    }

    bool autoAdmitRank1(string& outReport) {
        if (waitingQueue.empty()) return false;
        shared_ptr<Patient> p = waitingQueue.front();
        Bed2D* bed = findBestBed(p->getPreferredWard());
        if (!bed) {
            outReport = "All 2D Treatment Beds are currently OCCUPIED! Please discharge a patient first.";
            return false;
        }

        Doctor* doc = findBestDoctor(p->getPreferredSpecialty());
        admitPatientToBed(p, bed, doc);

        ostringstream ss;
        ss << ">>> [AUTO-TRIAGE PATIENT ADMISSION] <<<\n\n"
           << "Patient: " << p->getName() << " (ID: " << p->getId() << ")\n"
           << "Category: " << p->getCategoryTag() << " | Acuity: " << p->getPriorityString() << "\n"
           << "Matched Bay: " << bed->label << " (" << bed->wardType << ")\n"
           << "Assigned MD: " << (doc ? ("Dr. " + doc->getName() + " [" + doc->getSpecialty() + "]") : "Emergency Officer") << "\n"
           << "Initial Admission Fee Billed: $" << fixed << setprecision(2) << p->getRunningBill();
        outReport = ss.str();
        return true;
    }

    bool dischargeBed(const string& bedId, string& billSummary) {
        for (Bed2D& b : beds) {
            if (b.bedId == bedId && b.isOccupied && b.currentPatient) {
                shared_ptr<Patient> p = b.currentPatient;

                // Release attending doctor
                for (Doctor& doc : doctors) {
                    if (doc.getCurrentPatient() == p->getId()) {
                        doc.releaseDoctor();
                        break;
                    }
                }

                ostringstream ss;
                ss << "=====================================================\n"
                   << "       HOSPITAL DISCHARGE & ITEMIZED INVOICE         \n"
                   << "=====================================================\n\n"
                   << "Patient Name : " << p->getName() << " (Age: " << p->getAge() << ")\n"
                   << "Patient ID   : " << p->getId() << " | Phone: " << p->getPhone() << "\n"
                   << "Discharge Bay: " << b.label << "\n"
                   << "Attending MD : " << b.attendingDoctor << "\n\n"
                   << "DIAGNOSTIC ORDERS & CLINICAL PROCEDURES:\n";
                if (p->getOrderedLabs().empty()) {
                    ss << "  - Standard Emergency Intake & Acuity Evaluation\n";
                } else {
                    for (const string& lab : p->getOrderedLabs()) {
                        ss << "  - STAT Test: " << lab << "\n";
                    }
                }
                ss << "\nTOTAL CLINICAL INVOICE: $" << fixed << setprecision(2) << p->getRunningBill() << "\n"
                   << "Status: PAID & DISCHARGED. Bed is now VACANT and sanitized.";
                billSummary = ss.str();

                auditLog.push_back("Patient Discharged: " + p->getName() + " from " + b.label + " | Bill: $" + to_string((int)p->getRunningBill()));

                b.isOccupied = false;
                b.currentPatient = nullptr;
                b.attendingDoctor = "None";
                return true;
            }
        }
        return false;
    }

    bool orderDiagnostic(const string& bedId, const string& testName, double cost) {
        for (Bed2D& b : beds) {
            if (b.bedId == bedId && b.isOccupied && b.currentPatient) {
                b.currentPatient->addDiagnosticLab(testName, cost);
                auditLog.push_back("STAT Diagnostic Ordered: " + testName + " for " + b.currentPatient->getName() + " ($" + to_string((int)cost) + ")");
                return true;
            }
        }
        return false;
    }

    bool reTriagePatient(const string& id, const Vitals& newV, int& oldPri, int& newPri, int& oldRank, int& newRank) {
        for (size_t i = 0; i < waitingQueue.size(); i++) {
            if (waitingQueue[i]->getId() == id) {
                oldRank = (int)i + 1;
                oldPri = waitingQueue[i]->getPriorityLevel();

                waitingQueue[i]->updateVitals(newV);
                newPri = waitingQueue[i]->getPriorityLevel();

                sortQueue();

                for (size_t j = 0; j < waitingQueue.size(); j++) {
                    if (waitingQueue[j]->getId() == id) {
                        newRank = (int)j + 1;
                        break;
                    }
                }

                auditLog.push_back("Dynamic Re-Triage: " + waitingQueue[newRank - 1]->getName() + " Acuity " + 
                                   to_string(oldPri) + " -> " + to_string(newPri) + " (Rank #" + to_string(oldRank) + " -> #" + to_string(newRank) + ")");
                return true;
            }
        }
        return false;
    }

    void advanceSimulationClock(int seconds) {
        simSecondsElapsed += seconds;
        for (auto& p : waitingQueue) {
            p->incrementWaitTime(seconds / 60 > 0 ? seconds / 60 : 1);
        }
    }

    bool simulateRandomDeterioration(string& alertMsg) {
        if (waitingQueue.empty()) return false;

        // Find a waiting patient with priority > 1 to simulate condition worsening
        for (auto& p : waitingQueue) {
            if (p->getPriorityLevel() > 1) {
                Vitals v = p->getVitals();
                // Crash vitals
                v.setHeartRate(146);
                v.setSystolicBP(74);
                v.setDiastolicBP(48);
                v.setSpo2(81);
                v.setRespRate(32);

                int oldP = p->getPriorityLevel();
                int oldR = 0, newR = 0, newP = 0;
                reTriagePatient(p->getId(), v, oldP, newP, oldR, newR);

                ostringstream ss;
                ss << "CODE BLUE ESCALATION: Patient " << p->getName() << " (" << p->getId() 
                   << ") suffered acute physiological shock! SpO2 dropped to 81%, HR 146 bpm. "
                   << "Automatically elevated from Rank #" << oldR << " to RANK #1 [CRITICAL RED].";
                alertMsg = ss.str();
                return true;
            }
        }
        return false;
    }

    void loadDemoCases() {
        clearAll();

        // 1. Critical STEMI Cardiac Patient (Level 1)
        Vitals v1(138, 82, 54, 87, 37.1, 26);
        registerPatient(make_shared<CardiacPatient>("P101", "Rajesh Sharma", 58, "+91-9822100001",
            "Crushing substernal chest pain radiating to jaw", v1, 2.15, true));

        // 2. High Impact Motor Accident Trauma Patient (Level 1)
        Vitals v2(134, 78, 50, 86, 36.4, 28);
        registerPatient(make_shared<TraumaPatient>("P102", "Vikram Malhotra", 32, "+91-9822100002",
            "Severe multi-trauma with active arterial bleeding", v2, 10, true, "Motorcycle Collision"));

        // 3. Pediatric Respiratory Distress (Level 2)
        Vitals v3(142, 95, 60, 91, 39.2, 34);
        registerPatient(make_shared<PediatricPatient>("P103", "Aarav Joshi", 6, "+91-9822100003",
            "Acute stridor, high fever and respiratory retraction", v3, 19.5, "Sunita Joshi (Mother)"));

        // 4. Acute Abdominal Pain (Level 2)
        Vitals v4(108, 130, 85, 94, 38.4, 20);
        registerPatient(make_shared<Patient>("P104", "Ananya Sen", 24, "+91-9822100004",
            "Right lower quadrant severe pain (Appendicitis query)", v4));

        // 5. Minor Soft Tissue Sprain (Level 3)
        Vitals v5(74, 118, 76, 99, 36.8, 15);
        registerPatient(make_shared<Patient>("P105", "Siddharth Verma", 29, "+91-9822100005",
            "Right ankle inversion sprain while jogging", v5));

        auditLog.push_back("Loaded 5 benchmark demonstration cases spanning Cardiac, Trauma, Pediatric, and General acuity.");
    }

    bool exportAuditReport(const string& filename = "triage_report.txt") const {
        ofstream out(filename);
        if (!out) return false;

        out << "======================================================================\n";
        out << "        HOSPITAL COMMAND CENTER EMERGENCY TRIAGE AUDIT REPORT        \n";
        out << "======================================================================\n\n";

        out << "1. 2D TREATMENT BEDS STATUS:\n";
        int occBeds = 0;
        for (const Bed2D& b : beds) {
            out << "   [" << b.bedId << "] " << b.label << " (" << b.wardType << ") : ";
            if (b.isOccupied && b.currentPatient) {
                occBeds++;
                out << "OCCUPIED by " << b.currentPatient->getName() << " (" << b.currentPatient->getId() 
                    << ") | Doctor: " << b.attendingDoctor << " | Bill: $" << b.currentPatient->getRunningBill() << "\n";
            } else {
                out << "VACANT (Sanitized & Ready)\n";
            }
        }
        out << "   Total Beds: " << beds.size() << " | Occupied: " << occBeds << " | Available: " << (beds.size() - occBeds) << "\n\n";

        out << "2. ON-DUTY SPECIALIST PHYSICIAN ROSTER:\n";
        for (const Doctor& d : doctors) {
            out << "   - " << d.getClinicalSummary() << "\n";
        }
        out << "\n";

        out << "3. LIVE WAITING LOUNGE PATIENT QUEUE (RANKED BY ACUITY & NEWS2):\n";
        if (waitingQueue.empty()) {
            out << "   No patients currently waiting. Waiting lounge clear.\n";
        } else {
            int rank = 1;
            for (const auto& p : waitingQueue) {
                out << "   Rank #" << rank++ << " | ID: " << p->getId() << " | " << p->getName() 
                    << " (" << p->getCategoryTag() << ", Age: " << p->getAge() << ")\n"
                    << "   Acuity   : " << p->getPriorityString() << " | NEWS2 Score: " << p->getNEWS2Score() << "/20\n"
                    << "   Complaint: " << p->getComplaint() << "\n"
                    << "   Vitals   : " << p->getVitals().toString() << "\n"
                    << "   -------------------------------------------------------------------\n";
            }
        }
        out << "\n4. RECENT COMMAND CENTER EVENT AUDIT LOGS:\n";
        for (const string& log : auditLog) {
            out << "   * " << log << "\n";
        }

        out.close();
        return true;
    }

    const vector<shared_ptr<Patient>>& getWaitingQueue() const { return waitingQueue; }
    const vector<Doctor>& getDoctors() const { return doctors; }
    vector<Bed2D>& getBeds() { return beds; }
    const vector<Bed2D>& getBeds() const { return beds; }
    const vector<string>& getAuditLog() const { return auditLog; }
    int getSecondsElapsed() const { return simSecondsElapsed; }

    int getCountByPriority(int p) const {
        int c = 0;
        for (const auto& pt : waitingQueue) {
            if (pt->getPriorityLevel() == p) c++;
        }
        return c;
    }

    int getOccupiedBedCount() const {
        int c = 0;
        for (const auto& b : beds) if (b.isOccupied) c++;
        return c;
    }

    shared_ptr<Patient> findPatientById(const string& id) const {
        for (const auto& p : waitingQueue) {
            if (p->getId() == id) return p;
        }
        for (const auto& b : beds) {
            if (b.isOccupied && b.currentPatient && b.currentPatient->getId() == id) {
                return b.currentPatient;
            }
        }
        return nullptr;
    }
};

// Global Hospital Command System Instance
static HospitalSystem g_sys;

// Selected Entities & Simulation State
static string g_selectedPatientId = "";
static string g_hoverBedId = "";
static bool g_liveSimEnabled = false;
static string g_alertBannerText = "";
static int g_alertBannerTicks = 0;

// Win32 Controls & UI Constants
#define ID_TIMER_PQRST       101
#define ID_TIMER_SIM         102
#define ID_BTN_DEMO          201
#define ID_BTN_REGISTER      202
#define ID_BTN_RETRIAGE      203
#define ID_BTN_AUTOADMIT     204
#define ID_BTN_EXPORT        205
#define ID_BTN_CLEAR         206
#define ID_BTN_TOGGLESIM     207

// Colors (Clinical Dark Palette)
#define CLR_CANVAS_BG        RGB(11, 17, 32)      // #0B1120 Deep navy canvas
#define CLR_PANEL_BG         RGB(17, 24, 39)      // #111827 Elevated card surface
#define CLR_PANEL_BORDER     RGB(55, 65, 81)      // #374151 Subtle dark border
#define CLR_TEXT_WHITE       RGB(249, 250, 251)   // #F9FAFB Crisp white text
#define CLR_TEXT_MUTED       RGB(156, 163, 175)   // #9CA3AF Light gray text
#define CLR_TEXT_CYAN        RGB(56, 189, 248)    // #38BDF8 Sky cyan
#define CLR_ACUITY_RED       RGB(239, 68, 68)     // Level 1 Red
#define CLR_ACUITY_AMBER     RGB(245, 158, 11)    // Level 2 Amber
#define CLR_ACUITY_EMERALD   RGB(16, 185, 129)    // Level 3 Emerald
#define CLR_ECG_TRACE        RGB(34, 197, 94)     // Neon green phosphor
#define CLR_ECG_GRID         RGB(16, 42, 28)      // Dark oscilloscope grid

// Global GDI Objects
static HFONT g_hFontTitle = NULL;
static HFONT g_hFontSub = NULL;
static HFONT g_hFontCardTitle = NULL;
static HFONT g_hFontNormal = NULL;
static HFONT g_hFontBold = NULL;
static HFONT g_hFontSmall = NULL;
static HFONT g_hFontMono = NULL;

// ECG Rolling Waveform Buffer
static const int ECG_BUFFER_SIZE = 360;
static float g_ecgHistory[ECG_BUFFER_SIZE];
static float g_ecgPhase = 0.0f;

// Forward Declarations
LRESULT CALLBACK CommandWndProc(HWND, UINT, WPARAM, LPARAM);
void RenderCommandCenter(HDC hdc, int width, int height);
void OpenRegisterModal(HWND hwndParent);
void OpenReTriageModal(HWND hwndParent);
void OpenBedActionModal(HWND hwndParent, const string& bedId);

// Calculate single PQRST voltage sample at normalized beat phase [0.0, 1.0]
float GeneratePQRSSample(float phase, int heartRate, bool hasSTEMI) {
    (void)heartRate;
    float y = 0.0f;

    if (phase >= 0.05f && phase < 0.15f) {
        // P Wave
        float pPhase = (phase - 0.05f) / 0.10f;
        y = sinf(pPhase * 3.14159f) * 6.0f;
    } else if (phase >= 0.18f && phase < 0.22f) {
        // Q Dip
        float qPhase = (phase - 0.18f) / 0.04f;
        y = -sinf(qPhase * 3.14159f) * 10.0f;
    } else if (phase >= 0.22f && phase < 0.28f) {
        // R Spike
        float rPhase = (phase - 0.22f) / 0.06f;
        y = sinf(rPhase * 3.14159f) * 62.0f;
    } else if (phase >= 0.28f && phase < 0.33f) {
        // S Dip
        float sPhase = (phase - 0.28f) / 0.05f;
        y = -sinf(sPhase * 3.14159f) * 16.0f;
    } else if (phase >= 0.33f && phase < 0.42f) {
        // ST Segment
        y = hasSTEMI ? 18.0f : 0.0f; // Pathological ST-Elevation
    } else if (phase >= 0.42f && phase < 0.60f) {
        // T Wave
        float tPhase = (phase - 0.42f) / 0.18f;
        y = sinf(tPhase * 3.14159f) * 18.0f + (hasSTEMI ? 10.0f : 0.0f);
    } else {
        // Iso-electric Baseline with subtle physiological noise
        y = sinf(phase * 40.0f) * 0.8f;
    }

    return y;
}

// ============================================================================
// Part 8: WinMain & Application Entry Point
// ============================================================================
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrev, LPSTR lpCmdLine, int nCmdShow) {
    (void)hPrev; (void)lpCmdLine;

    INITCOMMONCONTROLSEX icex;
    memset(&icex, 0, sizeof(icex));
    icex.dwSize = sizeof(INITCOMMONCONTROLSEX);
    icex.dwICC = ICC_STANDARD_CLASSES | ICC_WIN95_CLASSES;
    InitCommonControlsEx(&icex);

    for (int i = 0; i < ECG_BUFFER_SIZE; i++) g_ecgHistory[i] = 0.0f;

    // Load benchmark cases initially
    g_sys.loadDemoCases();
    g_selectedPatientId = "P101"; // Default focus on critical patient

    WNDCLASSEX wc;
    memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(WNDCLASSEX);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = CommandWndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = NULL; // Zero-flicker background
    wc.lpszClassName = "MedicalCommandCenterClass";

    if (!RegisterClassEx(&wc)) {
        MessageBox(NULL, "Window Registration Failed!", "Error", MB_ICONERROR);
        return 0;
    }

    // Modern Segoe UI Fonts
    g_hFontTitle = CreateFont(22, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "Segoe UI");
    g_hFontSub = CreateFont(13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "Segoe UI");
    g_hFontCardTitle = CreateFont(16, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "Segoe UI");
    g_hFontNormal = CreateFont(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "Segoe UI");
    g_hFontBold = CreateFont(14, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "Segoe UI");
    g_hFontSmall = CreateFont(11, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "Segoe UI");
    g_hFontMono = CreateFont(14, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, FIXED_PITCH | FF_MODERN, "Consolas");

    int winW = 1380;
    int winH = 870;
    int scrW = GetSystemMetrics(SM_CXSCREEN);
    int scrH = GetSystemMetrics(SM_CYSCREEN);
    int startX = max(0, (scrW - winW) / 2);
    int startY = max(0, (scrH - winH) / 2);

    HWND hwndMain = CreateWindowEx(
        WS_EX_APPWINDOW,
        "MedicalCommandCenterClass",
        "Hospital Emergency Command Center & 2D Acuity Telemetry System (C++17 OOPS Project)",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        startX, startY, winW, winH,
        NULL, NULL, hInstance, NULL
    );

    if (!hwndMain) return 0;

    ShowWindow(hwndMain, nCmdShow);
    UpdateWindow(hwndMain);

    // 33ms timer for ~30 FPS scrolling PQRST ECG trace
    SetTimer(hwndMain, ID_TIMER_PQRST, 33, NULL);
    // 1-second timer for simulation clock & physiological deterioration events
    SetTimer(hwndMain, ID_TIMER_SIM, 1000, NULL);

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    DeleteObject(g_hFontTitle);
    DeleteObject(g_hFontSub);
    DeleteObject(g_hFontCardTitle);
    DeleteObject(g_hFontNormal);
    DeleteObject(g_hFontBold);
    DeleteObject(g_hFontSmall);
    DeleteObject(g_hFontMono);

    return (int)msg.wParam;
}

// Window Procedure
LRESULT CALLBACK CommandWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            HINSTANCE hInst = ((LPCREATESTRUCT)lParam)->hInstance;

            // Interactive Buttons on Top Action Bar
            int by = 112;
            int bh = 32;

            HWND b1 = CreateWindow("BUTTON", "⚡ Load 5 Demo Cases", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 20, by, 160, bh, hwnd, (HMENU)ID_BTN_DEMO, hInst, NULL);
            HWND b2 = CreateWindow("BUTTON", "➕ Register Patient", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 188, by, 155, bh, hwnd, (HMENU)ID_BTN_REGISTER, hInst, NULL);
            HWND b3 = CreateWindow("BUTTON", "🚨 Dynamic Re-Triage", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 351, by, 165, bh, hwnd, (HMENU)ID_BTN_RETRIAGE, hInst, NULL);
            HWND b4 = CreateWindow("BUTTON", "🩺 Auto-Admit Rank #1", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 524, by, 175, bh, hwnd, (HMENU)ID_BTN_AUTOADMIT, hInst, NULL);
            HWND b5 = CreateWindow("BUTTON", "📄 Export Audit Report", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 707, by, 165, bh, hwnd, (HMENU)ID_BTN_EXPORT, hInst, NULL);
            HWND b6 = CreateWindow("BUTTON", "🧹 Clear / Reset", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 880, by, 125, bh, hwnd, (HMENU)ID_BTN_CLEAR, hInst, NULL);
            HWND b7 = CreateWindow("BUTTON", "🔴 Live Sim: OFF", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 1013, by, 140, bh, hwnd, (HMENU)ID_BTN_TOGGLESIM, hInst, NULL);

            SendMessage(b1, WM_SETFONT, (WPARAM)g_hFontBold, TRUE);
            SendMessage(b2, WM_SETFONT, (WPARAM)g_hFontBold, TRUE);
            SendMessage(b3, WM_SETFONT, (WPARAM)g_hFontBold, TRUE);
            SendMessage(b4, WM_SETFONT, (WPARAM)g_hFontBold, TRUE);
            SendMessage(b5, WM_SETFONT, (WPARAM)g_hFontBold, TRUE);
            SendMessage(b6, WM_SETFONT, (WPARAM)g_hFontBold, TRUE);
            SendMessage(b7, WM_SETFONT, (WPARAM)g_hFontBold, TRUE);
            break;
        }

        case WM_ERASEBKGND:
            return 1; // Zero-flicker double-buffered rendering

        case WM_TIMER: {
            if (wParam == ID_TIMER_PQRST) {
                // Determine HR and STEMI of focused patient
                int hr = 75;
                bool stemi = false;
                shared_ptr<Patient> focusPt = g_sys.findPatientById(g_selectedPatientId);
                if (focusPt) {
                    hr = focusPt->getVitals().getHeartRate();
                    auto cp = dynamic_pointer_cast<CardiacPatient>(focusPt);
                    if (cp && cp->hasSTElevation()) stemi = true;
                }

                // Advance beat phase
                float beatsPerSec = (float)hr / 60.0f;
                g_ecgPhase += beatsPerSec * 0.033f;
                if (g_ecgPhase >= 1.0f) g_ecgPhase -= 1.0f;

                float sample = GeneratePQRSSample(g_ecgPhase, hr, stemi);

                // Shift history buffer
                for (int i = 0; i < ECG_BUFFER_SIZE - 1; i++) {
                    g_ecgHistory[i] = g_ecgHistory[i + 1];
                }
                g_ecgHistory[ECG_BUFFER_SIZE - 1] = sample;

                // Redraw telemetry inspector region
                RECT rcECG = { 940, 155, 1360, 835 };
                InvalidateRect(hwnd, &rcECG, FALSE);
            } else if (wParam == ID_TIMER_SIM) {
                g_sys.advanceSimulationClock(1);

                if (g_alertBannerTicks > 0) {
                    g_alertBannerTicks--;
                    if (g_alertBannerTicks == 0) g_alertBannerText = "";
                }

                if (g_liveSimEnabled) {
                    // Periodic condition crash simulation
                    if (g_sys.getSecondsElapsed() % 12 == 0) {
                        string alertMsg;
                        if (g_sys.simulateRandomDeterioration(alertMsg)) {
                            g_alertBannerText = alertMsg;
                            g_alertBannerTicks = 6;
                            // Audible medical alert
                            Beep(850, 250);
                        }
                    }
                }

                // Invalidate full dashboard for clock & KPIs
                RECT rcHead = { 0, 0, 1380, 150 };
                InvalidateRect(hwnd, &rcHead, FALSE);
                RECT rcFloor = { 20, 155, 930, 835 };
                InvalidateRect(hwnd, &rcFloor, FALSE);
            }
            break;
        }

        case WM_MOUSEMOVE: {
            int mx = LOWORD(lParam);
            int my = HIWORD(lParam);
            POINT pt = { mx, my };

            string prevHover = g_hoverBedId;
            g_hoverBedId = "";

            for (const auto& b : g_sys.getBeds()) {
                if (PtInRect(&b.rect, pt)) {
                    g_hoverBedId = b.bedId;
                    break;
                }
            }

            if (prevHover != g_hoverBedId) {
                RECT rcBeds = { 375, 160, 920, 530 };
                InvalidateRect(hwnd, &rcBeds, FALSE);
            }
            break;
        }

        case WM_LBUTTONDOWN: {
            int mx = LOWORD(lParam);
            int my = HIWORD(lParam);
            POINT pt = { mx, my };

            // 1. Hit-Test Zone A: Triage Waiting Lounge Pods
            const auto& q = g_sys.getWaitingQueue();
            int podY = 210;
            for (size_t i = 0; i < q.size(); i++) {
                RECT rcPod = { 25, podY, 360, podY + 68 };
                if (PtInRect(&rcPod, pt)) {
                    g_selectedPatientId = q[i]->getId();
                    InvalidateRect(hwnd, NULL, FALSE);
                    return 0;
                }
                podY += 74;
            }

            // 2. Hit-Test Zone B: 2D Treatment Beds
            for (auto& bed : g_sys.getBeds()) {
                if (PtInRect(&bed.rect, pt)) {
                    if (bed.isOccupied) {
                        // Clicked occupied bed: Open Clinical Actions Modal
                        OpenBedActionModal(hwnd, bed.bedId);
                    } else {
                        // Clicked vacant bed: Admit selected patient if one is focused
                        shared_ptr<Patient> selPt = g_sys.findPatientById(g_selectedPatientId);
                        if (selPt && selPt->getAssignedBed() == "Waiting Lounge") {
                            Doctor* doc = g_sys.findBestDoctor(selPt->getPreferredSpecialty());
                            g_sys.admitPatientToBed(selPt, &bed, doc);

                            string admitSlip = ">>> PATIENT ADMITTED TO 2D TREATMENT BAY <<<\n\n";
                            admitSlip += "Patient: " + selPt->getName() + " (" + selPt->getId() + ")\n";
                            admitSlip += "Acuity: " + selPt->getPriorityString() + "\n";
                            admitSlip += "Assigned Bay: " + bed.label + " (" + bed.wardType + ")\n";
                            admitSlip += "Attending MD: " + bed.attendingDoctor;
                            MessageBox(hwnd, admitSlip.c_str(), "Admission Confirmed", MB_OK | MB_ICONINFORMATION);
                        } else {
                            MessageBox(hwnd, "This 2D bed is VACANT.\n\nClick a waiting patient in Zone A first to select them, then click this bed to admit them here!", "Vacant Bed Selected", MB_OK | MB_ICONINFORMATION);
                        }
                    }
                    InvalidateRect(hwnd, NULL, FALSE);
                    return 0;
                }
            }
            break;
        }

        case WM_COMMAND: {
            int id = LOWORD(wParam);
            switch (id) {
                case ID_BTN_DEMO: {
                    g_sys.loadDemoCases();
                    g_selectedPatientId = "P101";
                    InvalidateRect(hwnd, NULL, FALSE);
                    MessageBox(hwnd, "5 Comprehensive Clinical Demonstration Cases Loaded!\n\nCovers STEMI Cardiac, Multi-trauma Hemorrhage, Pediatric Distress, Appendicitis, and Normal Soft Tissue Sprain.", "Demo Loaded", MB_OK | MB_ICONINFORMATION);
                    break;
                }
                case ID_BTN_REGISTER: {
                    OpenRegisterModal(hwnd);
                    break;
                }
                case ID_BTN_RETRIAGE: {
                    OpenReTriageModal(hwnd);
                    break;
                }
                case ID_BTN_AUTOADMIT: {
                    string report;
                    if (g_sys.autoAdmitRank1(report)) {
                        InvalidateRect(hwnd, NULL, FALSE);
                        MessageBox(hwnd, report.c_str(), "Rank #1 Auto-Triage Admitted", MB_OK | MB_ICONINFORMATION);
                    } else {
                        MessageBox(hwnd, report.c_str(), "Admit Alert", MB_OK | MB_ICONWARNING);
                    }
                    break;
                }
                case ID_BTN_EXPORT: {
                    if (g_sys.exportAuditReport("triage_report.txt")) {
                        MessageBox(hwnd, "Comprehensive Hospital Audit, 2D Bed Map, and Clinical Billing report exported to 'triage_report.txt'!", "Report Exported", MB_OK | MB_ICONINFORMATION);
                    } else {
                        MessageBox(hwnd, "Failed to export report.", "Error", MB_OK | MB_ICONERROR);
                    }
                    break;
                }
                case ID_BTN_CLEAR: {
                    if (MessageBox(hwnd, "Reset all hospital beds, queues, and physician rosters?", "Confirm Reset", MB_YESNO | MB_ICONQUESTION) == IDYES) {
                        g_sys.clearAll();
                        g_selectedPatientId = "";
                        InvalidateRect(hwnd, NULL, FALSE);
                    }
                    break;
                }
                case ID_BTN_TOGGLESIM: {
                    g_liveSimEnabled = !g_liveSimEnabled;
                    HWND hBtn = GetDlgItem(hwnd, ID_BTN_TOGGLESIM);
                    SetWindowText(hBtn, g_liveSimEnabled ? "🟢 Live Sim: ON" : "🔴 Live Sim: OFF");
                    InvalidateRect(hwnd, NULL, FALSE);
                    break;
                }
            }
            break;
        }

        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdcWin = BeginPaint(hwnd, &ps);

            RECT rcClient;
            GetClientRect(hwnd, &rcClient);
            int w = rcClient.right - rcClient.left;
            int h = rcClient.bottom - rcClient.top;

            // Double Buffering: Off-screen DC & Bitmap
            HDC hdcMem = CreateCompatibleDC(hdcWin);
            HBITMAP hbmMem = CreateCompatibleBitmap(hdcWin, w, h);
            HBITMAP hbmOld = (HBITMAP)SelectObject(hdcMem, hbmMem);

            // Render Full Command Center into Memory DC
            RenderCommandCenter(hdcMem, w, h);

            // Blit cleanly to Screen
            BitBlt(hdcWin, 0, 0, w, h, hdcMem, 0, 0, SRCCOPY);

            SelectObject(hdcMem, hbmOld);
            DeleteObject(hbmMem);
            DeleteDC(hdcMem);

            EndPaint(hwnd, &ps);
            break;
        }

        case WM_DESTROY:
            KillTimer(hwnd, ID_TIMER_PQRST);
            KillTimer(hwnd, ID_TIMER_SIM);
            PostQuitMessage(0);
            break;

        default:
            return DefWindowProc(hwnd, msg, wParam, lParam);
    }
    return 0;
}

// ============================================================================
// Zero-Flicker Double-Buffered Rendering Engine
// ============================================================================
void RenderCommandCenter(HDC hdc, int width, int height) {
    // 1. Fill Canvas Background
    RECT rcCanvas = { 0, 0, width, height };
    HBRUSH hBrCanvas = CreateSolidBrush(CLR_CANVAS_BG);
    FillRect(hdc, &rcCanvas, hBrCanvas);
    DeleteObject(hBrCanvas);

    SetBkMode(hdc, TRANSPARENT);

    // 2. Top Navigation & Command Header
    RECT rcHeader = { 0, 0, width, 50 };
    HBRUSH hBrHead = CreateSolidBrush(RGB(15, 23, 42)); // Slate-900
    FillRect(hdc, &rcHeader, hBrHead);
    DeleteObject(hBrHead);

    SetTextColor(hdc, CLR_TEXT_WHITE);
    SelectObject(hdc, g_hFontTitle);
    TextOut(hdc, 20, 10, "🏥 MEDICAL COMMAND CENTER | EMERGENCY TRIAGE & ACUITY SYSTEM", 62);

    SetTextColor(hdc, CLR_TEXT_CYAN);
    SelectObject(hdc, g_hFontSub);
    TextOut(hdc, 770, 16, "2D Spatial Floor Plan & Live PQRST Bio-Telemetry Engine | C++17 Win32 Architecture", 82);

    // Code Blue Flash Banner
    if (!g_alertBannerText.empty()) {
        RECT rcBanner = { 0, 48, width, 72 };
        HBRUSH hBrAlert = CreateSolidBrush(RGB(185, 28, 28)); // Bright red alert
        FillRect(hdc, &rcBanner, hBrAlert);
        DeleteObject(hBrAlert);

        SetTextColor(hdc, RGB(255, 255, 255));
        SelectObject(hdc, g_hFontBold);
        TextOut(hdc, 30, 52, g_alertBannerText.c_str(), (int)g_alertBannerText.length());
    }

    // 3. Live Telemetry KPI Cards (Y: 52 to 105)
    int kpiY = 52;
    int kpiH = 50;

    struct KPICard {
        int x, w; COLORREF bg, border, clrText; string label, val;
    };

    int cCrit = g_sys.getCountByPriority(1);
    int cUrg = g_sys.getCountByPriority(2);
    int cNorm = g_sys.getCountByPriority(3);
    int occBeds = g_sys.getOccupiedBedCount();
    int readyDocs = 0;
    for (const auto& d : g_sys.getDoctors()) if (d.checkAvailable()) readyDocs++;

    int sec = g_sys.getSecondsElapsed();
    char timeStr[64];
    sprintf(timeStr, "14:%02d:%02d", (sec / 60) % 60, sec % 60);

    KPICard cards[] = {
        { 20,  170, RGB(45, 15, 20), CLR_ACUITY_RED, CLR_ACUITY_RED, "CRITICAL (ESI-1)", to_string(cCrit) + " Patients" },
        { 198, 170, RGB(40, 28, 10), CLR_ACUITY_AMBER, CLR_ACUITY_AMBER, "URGENT (ESI-2)", to_string(cUrg) + " Patients" },
        { 376, 170, RGB(10, 35, 25), CLR_ACUITY_EMERALD, CLR_ACUITY_EMERALD, "NORMAL (ESI-3)", to_string(cNorm) + " Patients" },
        { 554, 180, RGB(18, 32, 50), CLR_TEXT_CYAN, CLR_TEXT_CYAN, "2D BED OCCUPANCY", to_string(occBeds) + " / " + to_string(g_sys.getBeds().size()) + " Occupied" },
        { 742, 175, RGB(30, 20, 50), RGB(192, 132, 252), RGB(192, 132, 252), "DOCTORS ON-DUTY", to_string(readyDocs) + " / 4 Available" },
        { 925, 220, RGB(25, 30, 42), RGB(148, 163, 184), RGB(226, 232, 240), "ER SIMULATION CLOCK", string(timeStr) + (g_liveSimEnabled ? " (AUTO-TICK)" : " (PAUSED)") }
    };

    for (int i = 0; i < 6; i++) {
        RECT rc = { cards[i].x, kpiY, cards[i].x + cards[i].w, kpiY + kpiH };
        HBRUSH hBr = CreateSolidBrush(cards[i].bg);
        HPEN hPen = CreatePen(PS_SOLID, 1, cards[i].border);
        SelectObject(hdc, hBr);
        SelectObject(hdc, hPen);
        RoundRect(hdc, rc.left, rc.top, rc.right, rc.bottom, 6, 6);
        DeleteObject(hBr);
        DeleteObject(hPen);

        SetTextColor(hdc, CLR_TEXT_MUTED);
        SelectObject(hdc, g_hFontSmall);
        TextOut(hdc, cards[i].x + 10, kpiY + 6, cards[i].label.c_str(), (int)cards[i].label.length());

        SetTextColor(hdc, cards[i].clrText);
        SelectObject(hdc, g_hFontCardTitle);
        TextOut(hdc, cards[i].x + 10, kpiY + 22, cards[i].val.c_str(), (int)cards[i].val.length());
    }

    // ========================================================================
    // ZONE A: 2D Triage Waiting Lounge & Priority Queue Pods
    // ========================================================================
    RECT rcZoneA = { 18, 155, 365, 835 };
    HBRUSH hBrZA = CreateSolidBrush(CLR_PANEL_BG);
    HPEN hPenZA = CreatePen(PS_SOLID, 1, CLR_PANEL_BORDER);
    SelectObject(hdc, hBrZA);
    SelectObject(hdc, hPenZA);
    RoundRect(hdc, rcZoneA.left, rcZoneA.top, rcZoneA.right, rcZoneA.bottom, 8, 8);
    DeleteObject(hBrZA);
    DeleteObject(hPenZA);

    SetTextColor(hdc, CLR_TEXT_WHITE);
    SelectObject(hdc, g_hFontCardTitle);
    TextOut(hdc, 30, 168, "ZONE A: 2D TRIAGE LOUNGE", 24);

    SetTextColor(hdc, CLR_TEXT_MUTED);
    SelectObject(hdc, g_hFontSmall);
    TextOut(hdc, 30, 188, "Click any patient pod to inspect bio-telemetry & target ward", 60);

    const auto& queue = g_sys.getWaitingQueue();
    int podY = 210;

    if (queue.empty()) {
        SetTextColor(hdc, CLR_TEXT_MUTED);
        SelectObject(hdc, g_hFontNormal);
        TextOut(hdc, 40, 260, "Waiting Lounge Clear. No patients in queue.", 43);
    } else {
        for (size_t i = 0; i < queue.size(); i++) {
            const auto& pt = queue[i];
            bool isSelected = (pt->getId() == g_selectedPatientId);

            COLORREF cardBorder = pt->getPriorityLevel() == 1 ? CLR_ACUITY_RED :
                                 (pt->getPriorityLevel() == 2 ? CLR_ACUITY_AMBER : CLR_ACUITY_EMERALD);
            COLORREF cardFill = isSelected ? RGB(30, 45, 70) : RGB(23, 32, 51);

            RECT rcPod = { 25, podY, 355, podY + 68 };
            HBRUSH hBrPod = CreateSolidBrush(cardFill);
            HPEN hPenPod = CreatePen(PS_SOLID, isSelected ? 2 : 1, isSelected ? CLR_TEXT_CYAN : cardBorder);
            SelectObject(hdc, hBrPod);
            SelectObject(hdc, hPenPod);
            RoundRect(hdc, rcPod.left, rcPod.top, rcPod.right, rcPod.bottom, 6, 6);
            DeleteObject(hBrPod);
            DeleteObject(hPenPod);

            // Rank Pill
            string rankStr = "#" + to_string(i + 1);
            SetTextColor(hdc, cardBorder);
            SelectObject(hdc, g_hFontCardTitle);
            TextOut(hdc, 35, podY + 8, rankStr.c_str(), (int)rankStr.length());

            // Patient Name & ID
            string nameStr = pt->getName() + " (" + pt->getId() + ")";
            SetTextColor(hdc, CLR_TEXT_WHITE);
            SelectObject(hdc, g_hFontBold);
            TextOut(hdc, 75, podY + 8, nameStr.c_str(), (int)nameStr.length());

            // Category & NEWS2
            string catStr = pt->getCategoryTag() + " | NEWS2: " + to_string(pt->getNEWS2Score()) + " / 20";
            SetTextColor(hdc, CLR_TEXT_MUTED);
            SelectObject(hdc, g_hFontSmall);
            TextOut(hdc, 75, podY + 28, catStr.c_str(), (int)catStr.length());

            // Vital Signs mini line
            string vitStr = "HR: " + to_string(pt->getVitals().getHeartRate()) + " bpm | SpO2: " + to_string(pt->getVitals().getSpo2()) + "%";
            SetTextColor(hdc, CLR_TEXT_CYAN);
            TextOut(hdc, 75, podY + 46, vitStr.c_str(), (int)vitStr.length());

            podY += 74;
            if (podY > 750) break; // Avoid vertical overflow
        }
    }

    // ========================================================================
    // ZONE B: 2D Treatment Wards & Beds Floor Plan
    // ========================================================================
    RECT rcZoneB = { 372, 155, 920, 528 };
    HBRUSH hBrZB = CreateSolidBrush(CLR_PANEL_BG);
    HPEN hPenZB = CreatePen(PS_SOLID, 1, CLR_PANEL_BORDER);
    SelectObject(hdc, hBrZB);
    SelectObject(hdc, hPenZB);
    RoundRect(hdc, rcZoneB.left, rcZoneB.top, rcZoneB.right, rcZoneB.bottom, 8, 8);
    DeleteObject(hBrZB);
    DeleteObject(hPenZB);

    SetTextColor(hdc, CLR_TEXT_WHITE);
    SelectObject(hdc, g_hFontCardTitle);
    TextOut(hdc, 385, 168, "ZONE B: 2D EMERGENCY WARDS & TREATMENT BAYS", 43);

    SetTextColor(hdc, CLR_TEXT_MUTED);
    SelectObject(hdc, g_hFontSmall);
    TextOut(hdc, 385, 188, "Click VACANT bed to admit selected patient | Click OCCUPIED bed for STAT Labs & Discharge", 89);

    // Identify preferred ward for target highlight
    string targetWard = "";
    shared_ptr<Patient> selPt = g_sys.findPatientById(g_selectedPatientId);
    if (selPt && selPt->getAssignedBed() == "Waiting Lounge") {
        targetWard = selPt->getPreferredWard();
    }

    // Render 7 2D Beds
    for (const auto& bed : g_sys.getBeds()) {
        bool isHovered = (bed.bedId == g_hoverBedId);
        bool isTargetWard = (targetWard == bed.wardType && !bed.isOccupied);

        COLORREF bedFill = bed.isOccupied ? RGB(45, 18, 22) : (isTargetWard ? RGB(16, 48, 36) : RGB(16, 24, 38));
        COLORREF bedBorder = bed.isOccupied ? CLR_ACUITY_RED : 
                             (isTargetWard ? CLR_TEXT_CYAN : (isHovered ? RGB(96, 165, 250) : CLR_PANEL_BORDER));

        HBRUSH hBrBed = CreateSolidBrush(bedFill);
        HPEN hPenBed = CreatePen(PS_SOLID, (isTargetWard || isHovered) ? 2 : 1, bedBorder);
        SelectObject(hdc, hBrBed);
        SelectObject(hdc, hPenBed);
        RoundRect(hdc, bed.rect.left, bed.rect.top, bed.rect.right, bed.rect.bottom, 6, 6);
        DeleteObject(hBrBed);
        DeleteObject(hPenBed);

        // Bed Outline Graphic (Pillow on Left)
        RECT rcPillow = { bed.rect.left + 8, bed.rect.top + 10, bed.rect.left + 28, bed.rect.bottom - 10 };
        HBRUSH hBrPillow = CreateSolidBrush(RGB(30, 41, 59));
        FillRect(hdc, &rcPillow, hBrPillow);
        DeleteObject(hBrPillow);

        // Bed Label & Status
        SetTextColor(hdc, CLR_TEXT_WHITE);
        SelectObject(hdc, g_hFontBold);
        TextOut(hdc, bed.rect.left + 35, bed.rect.top + 8, bed.label.c_str(), (int)bed.label.length());

        if (bed.isOccupied && bed.currentPatient) {
            // Patient details in occupied bed
            string occStr = bed.currentPatient->getName() + " (" + bed.currentPatient->getCategoryTag() + ")";
            SetTextColor(hdc, CLR_ACUITY_AMBER);
            SelectObject(hdc, g_hFontSmall);
            TextOut(hdc, bed.rect.left + 35, bed.rect.top + 28, occStr.c_str(), (int)occStr.length());

            string docStr = "Attending: " + bed.attendingDoctor;
            SetTextColor(hdc, CLR_TEXT_MUTED);
            TextOut(hdc, bed.rect.left + 35, bed.rect.top + 45, docStr.c_str(), (int)docStr.length());

            string billStr = "Bill: $" + to_string((int)bed.currentPatient->getRunningBill()) + " (Click: Labs/Discharge)";
            SetTextColor(hdc, CLR_TEXT_CYAN);
            TextOut(hdc, bed.rect.left + 35, bed.rect.top + 62, billStr.c_str(), (int)billStr.length());
        } else {
            // Vacant Bed
            SetTextColor(hdc, CLR_ACUITY_EMERALD);
            SelectObject(hdc, g_hFontBold);
            TextOut(hdc, bed.rect.left + 35, bed.rect.top + 32, "STATUS: VACANT (SANITIZED)", 26);

            if (isTargetWard) {
                SetTextColor(hdc, CLR_TEXT_CYAN);
                SelectObject(hdc, g_hFontSmall);
                TextOut(hdc, bed.rect.left + 35, bed.rect.top + 55, "RECOMMENDED TARGET BAY -> CLICK TO ADMIT", 40);
            } else {
                SetTextColor(hdc, CLR_TEXT_MUTED);
                SelectObject(hdc, g_hFontSmall);
                TextOut(hdc, bed.rect.left + 35, bed.rect.top + 55, "Ready for immediate clinical intake", 35);
            }
        }
    }

    // ========================================================================
    // ZONE C: 2D Physicians' Command Station
    // ========================================================================
    RECT rcZoneC = { 372, 538, 920, 835 };
    HBRUSH hBrZC = CreateSolidBrush(CLR_PANEL_BG);
    HPEN hPenZC = CreatePen(PS_SOLID, 1, CLR_PANEL_BORDER);
    SelectObject(hdc, hBrZC);
    SelectObject(hdc, hPenZC);
    RoundRect(hdc, rcZoneC.left, rcZoneC.top, rcZoneC.right, rcZoneC.bottom, 8, 8);
    DeleteObject(hBrZC);
    DeleteObject(hPenZC);

    SetTextColor(hdc, CLR_TEXT_WHITE);
    SelectObject(hdc, g_hFontCardTitle);
    TextOut(hdc, 385, 550, "ZONE C: 2D PHYSICIANS' COMMAND STATION & ROSTER", 47);

    SetTextColor(hdc, CLR_TEXT_MUTED);
    SelectObject(hdc, g_hFontSmall);
    TextOut(hdc, 385, 570, "Live on-duty medical officers matched automatically by subclass specialization", 78);

    int docX = 385;
    int docY = 595;
    const auto& docs = g_sys.getDoctors();

    for (size_t i = 0; i < docs.size(); i++) {
        const auto& d = docs[i];
        RECT rcDoc = { docX, docY, docX + 255, docY + 95 };

        HBRUSH hBrDoc = CreateSolidBrush(d.checkAvailable() ? RGB(16, 26, 38) : RGB(35, 20, 25));
        HPEN hPenDoc = CreatePen(PS_SOLID, 1, d.checkAvailable() ? RGB(56, 189, 248) : CLR_ACUITY_RED);
        SelectObject(hdc, hBrDoc);
        SelectObject(hdc, hPenDoc);
        RoundRect(hdc, rcDoc.left, rcDoc.top, rcDoc.right, rcDoc.bottom, 6, 6);
        DeleteObject(hBrDoc);
        DeleteObject(hPenDoc);

        string dName = "Dr. " + d.getName();
        SetTextColor(hdc, CLR_TEXT_WHITE);
        SelectObject(hdc, g_hFontBold);
        TextOut(hdc, docX + 12, docY + 8, dName.c_str(), (int)dName.length());

        string dSpec = d.getSpecialty() + " | " + d.getCabin();
        SetTextColor(hdc, CLR_TEXT_CYAN);
        SelectObject(hdc, g_hFontSmall);
        TextOut(hdc, docX + 12, docY + 28, dSpec.c_str(), (int)dSpec.length());

        if (d.checkAvailable()) {
            SetTextColor(hdc, CLR_ACUITY_EMERALD);
            SelectObject(hdc, g_hFontBold);
            TextOut(hdc, docX + 12, docY + 52, "STATUS: READY (AVAILABLE)", 25);
        } else {
            string bStr = "BUSY with " + d.getCurrentPatient() + " in " + d.getCurrentBed();
            SetTextColor(hdc, CLR_ACUITY_RED);
            SelectObject(hdc, g_hFontBold);
            TextOut(hdc, docX + 12, docY + 52, bStr.c_str(), (int)bStr.length());
        }

        docX += 265;
        if (docX > 750) {
            docX = 385;
            docY += 105;
        }
    }

    // ========================================================================
    // RIGHT PANEL: Live PQRST ECG Waveform & Bio-Telemetry Inspector
    // ========================================================================
    RECT rcRight = { 930, 155, 1360, 835 };
    HBRUSH hBrR = CreateSolidBrush(CLR_PANEL_BG);
    HPEN hPenR = CreatePen(PS_SOLID, 1, CLR_PANEL_BORDER);
    SelectObject(hdc, hBrR);
    SelectObject(hdc, hPenR);
    RoundRect(hdc, rcRight.left, rcRight.top, rcRight.right, rcRight.bottom, 8, 8);
    DeleteObject(hBrR);
    DeleteObject(hPenR);

    SetTextColor(hdc, CLR_TEXT_WHITE);
    SelectObject(hdc, g_hFontCardTitle);
    TextOut(hdc, 945, 168, "LIVE BIO-TELEMETRY & CARDIAC MONITOR", 36);

    // Oscilloscope Screen Box
    int ecgLeft = 945;
    int ecgTop = 195;
    int ecgWidth = 400;
    int ecgHeight = 175;
    RECT rcECGBox = { ecgLeft, ecgTop, ecgLeft + ecgWidth, ecgTop + ecgHeight };

    HBRUSH hBrECGBk = CreateSolidBrush(RGB(4, 15, 10)); // Deep oscilloscope background
    FillRect(hdc, &rcECGBox, hBrECGBk);
    DeleteObject(hBrECGBk);

    // Draw Oscilloscope Grid Lines
    HPEN hPenGrid = CreatePen(PS_SOLID, 1, CLR_ECG_GRID);
    SelectObject(hdc, hPenGrid);
    for (int gx = ecgLeft; gx <= ecgLeft + ecgWidth; gx += 20) {
        MoveToEx(hdc, gx, ecgTop, NULL);
        LineTo(hdc, gx, ecgTop + ecgHeight);
    }
    for (int gy = ecgTop; gy <= ecgTop + ecgHeight; gy += 20) {
        MoveToEx(hdc, ecgLeft, gy, NULL);
        LineTo(hdc, ecgLeft + ecgWidth, gy);
    }
    DeleteObject(hPenGrid);

    // Draw Live Scrolling PQRST Trace
    int ecgCenterY = ecgTop + (ecgHeight / 2) + 10;
    HPEN hPenTrace = CreatePen(PS_SOLID, 2, CLR_ECG_TRACE);
    SelectObject(hdc, hPenTrace);

    float stepX = (float)ecgWidth / (float)ECG_BUFFER_SIZE;
    for (int i = 0; i < ECG_BUFFER_SIZE - 1; i++) {
        int x1 = ecgLeft + (int)(i * stepX);
        int y1 = ecgCenterY - (int)g_ecgHistory[i];
        int x2 = ecgLeft + (int)((i + 1) * stepX);
        int y2 = ecgCenterY - (int)g_ecgHistory[i + 1];

        // Clamp to scope frame
        y1 = max(ecgTop + 2, min(ecgTop + ecgHeight - 2, y1));
        y2 = max(ecgTop + 2, min(ecgTop + ecgHeight - 2, y2));

        MoveToEx(hdc, x1, y1, NULL);
        LineTo(hdc, x2, y2);
    }
    DeleteObject(hPenTrace);

    // Oscilloscope Channel Header
    SetTextColor(hdc, CLR_ECG_TRACE);
    SelectObject(hdc, g_hFontSmall);
    TextOut(hdc, ecgLeft + 8, ecgTop + 6, "LEAD II | 25mm/s | 10mm/mV | LIVE 30 FPS", 40);

    // Telemetry Breakdown of Selected Patient
    int telY = 380;
    shared_ptr<Patient> selPtFocus = g_sys.findPatientById(g_selectedPatientId);

    if (!selPtFocus) {
        SetTextColor(hdc, CLR_TEXT_MUTED);
        SelectObject(hdc, g_hFontNormal);
        TextOut(hdc, 960, telY + 40, "No Patient Selected. Click any pod in Zone A to inspect.", 57);
    } else {
        // Patient Header
        string title = selPtFocus->getName() + " (" + selPtFocus->getId() + ", Age: " + to_string(selPtFocus->getAge()) + ")";
        SetTextColor(hdc, CLR_TEXT_WHITE);
        SelectObject(hdc, g_hFontCardTitle);
        TextOut(hdc, 945, telY, title.c_str(), (int)title.length());

        // Category Tag & Acuity
        COLORREF priClr = selPtFocus->getPriorityLevel() == 1 ? CLR_ACUITY_RED :
                         (selPtFocus->getPriorityLevel() == 2 ? CLR_ACUITY_AMBER : CLR_ACUITY_EMERALD);
        string priLine = selPtFocus->getPriorityString() + " | Category: " + selPtFocus->getCategoryTag();
        SetTextColor(hdc, priClr);
        SelectObject(hdc, g_hFontBold);
        TextOut(hdc, 945, telY + 25, priLine.c_str(), (int)priLine.length());

        // NEWS2 Score Badge Box
        RECT rcNews = { 945, telY + 52, 1345, telY + 84 };
        HBRUSH hBrNews = CreateSolidBrush(RGB(24, 34, 52));
        HPEN hPenNews = CreatePen(PS_SOLID, 1, priClr);
        SelectObject(hdc, hBrNews);
        SelectObject(hdc, hPenNews);
        RoundRect(hdc, rcNews.left, rcNews.top, rcNews.right, rcNews.bottom, 4, 4);
        DeleteObject(hBrNews);
        DeleteObject(hPenNews);

        string newsText = "NHS/AIIMS NEWS2 Clinical Acuity Score: " + to_string(selPtFocus->getNEWS2Score()) + " / 20";
        SetTextColor(hdc, priClr);
        SelectObject(hdc, g_hFontBold);
        TextOut(hdc, 960, telY + 58, newsText.c_str(), (int)newsText.length());

        // Physiological Vitals Grid
        int vy = telY + 95;
        const auto& vit = selPtFocus->getVitals();

        auto drawVitalBox = [&](int x, int y, string lbl, string val, COLORREF c) {
            RECT rcV = { x, y, x + 125, y + 48 };
            HBRUSH hBr = CreateSolidBrush(RGB(20, 28, 44));
            HPEN hPen = CreatePen(PS_SOLID, 1, CLR_PANEL_BORDER);
            SelectObject(hdc, hBr);
            SelectObject(hdc, hPen);
            RoundRect(hdc, rcV.left, rcV.top, rcV.right, rcV.bottom, 4, 4);
            DeleteObject(hBr);
            DeleteObject(hPen);

            SetTextColor(hdc, CLR_TEXT_MUTED);
            SelectObject(hdc, g_hFontSmall);
            TextOut(hdc, x + 8, y + 5, lbl.c_str(), (int)lbl.length());

            SetTextColor(hdc, c);
            SelectObject(hdc, g_hFontCardTitle);
            TextOut(hdc, x + 8, y + 20, val.c_str(), (int)val.length());
        };

        drawVitalBox(945, vy, "HEART RATE", to_string(vit.getHeartRate()) + " bpm", vit.getHeartRate() > 120 ? CLR_ACUITY_RED : CLR_TEXT_CYAN);
        drawVitalBox(1080, vy, "BLOOD PRESSURE", to_string(vit.getSystolicBP()) + "/" + to_string(vit.getDiastolicBP()), vit.getSystolicBP() < 90 ? CLR_ACUITY_RED : CLR_TEXT_WHITE);
        drawVitalBox(1215, vy, "OXYGEN (SpO2)", to_string(vit.getSpo2()) + "%", vit.getSpo2() < 92 ? CLR_ACUITY_RED : CLR_ACUITY_EMERALD);

        drawVitalBox(945, vy + 55, "TEMPERATURE", to_string((int)vit.getTemperature()) + "." + to_string((int)(vit.getTemperature()*10)%10) + " C", CLR_TEXT_WHITE);
        drawVitalBox(1080, vy + 55, "RESPIRATORY", to_string(vit.getRespRate()) + " /min", vit.getRespRate() > 24 ? CLR_ACUITY_RED : CLR_TEXT_CYAN);
        drawVitalBox(1215, vy + 55, "RUNNING BILL", "$" + to_string((int)selPtFocus->getRunningBill()), CLR_ACUITY_AMBER);

        // Subclass Special Biomarkers
        int subY = vy + 115;
        SetTextColor(hdc, CLR_TEXT_WHITE);
        SelectObject(hdc, g_hFontBold);
        TextOut(hdc, 945, subY, "SUBCLASS SPECIAL BIOMARKERS:", 28);

        auto cp = dynamic_pointer_cast<CardiacPatient>(selPtFocus);
        auto tp = dynamic_pointer_cast<TraumaPatient>(selPtFocus);
        auto pp = dynamic_pointer_cast<PediatricPatient>(selPtFocus);

        SetTextColor(hdc, CLR_TEXT_CYAN);
        SelectObject(hdc, g_hFontNormal);

        if (cp) {
            string s1 = "Troponin-I Level: " + to_string(cp->getTroponin()).substr(0, 4) + " ng/mL (Normal < 0.04)";
            TextOut(hdc, 955, subY + 22, s1.c_str(), (int)s1.length());
            string s2 = "Pathological ST-Elevation: " + string(cp->hasSTElevation() ? "PRESENT (STEMI CRISIS)" : "ABSENT");
            SetTextColor(hdc, cp->hasSTElevation() ? CLR_ACUITY_RED : CLR_ACUITY_EMERALD);
            TextOut(hdc, 955, subY + 40, s2.c_str(), (int)s2.length());
        } else if (tp) {
            string s1 = "Glasgow Coma Scale (GCS): " + to_string(tp->getGCS()) + " / 15";
            TextOut(hdc, 955, subY + 22, s1.c_str(), (int)s1.length());
            string s2 = "Active Arterial Bleeding: " + string(tp->hasActiveHemorrhage() ? "YES (HEMORRHAGIC SHOCK)" : "CONTROLLED");
            SetTextColor(hdc, tp->hasActiveHemorrhage() ? CLR_ACUITY_RED : CLR_ACUITY_EMERALD);
            TextOut(hdc, 955, subY + 40, s2.c_str(), (int)s2.length());
        } else if (pp) {
            string s1 = "Pediatric Weight: " + to_string(pp->getWeight()).substr(0, 4) + " kg";
            TextOut(hdc, 955, subY + 22, s1.c_str(), (int)s1.length());
            string s2 = "Guardian Contact: " + pp->getGuardian();
            TextOut(hdc, 955, subY + 40, s2.c_str(), (int)s2.length());
        } else {
            string s = "General Clinical Protocol: Standard Emergency Intake";
            TextOut(hdc, 955, subY + 22, s.c_str(), (int)s.length());
        }

        // Complaint & Allocation
        int allY = subY + 68;
        SetTextColor(hdc, CLR_TEXT_MUTED);
        SelectObject(hdc, g_hFontSmall);
        string compLine = "Complaint: " + selPtFocus->getComplaint();
        TextOut(hdc, 945, allY, compLine.c_str(), (int)compLine.length());

        string locLine = "Assigned Location: " + selPtFocus->getAssignedBed() + " | Doctor: " + selPtFocus->getAssignedDoctor();
        SetTextColor(hdc, CLR_TEXT_WHITE);
        SelectObject(hdc, g_hFontBold);
        TextOut(hdc, 945, allY + 20, locLine.c_str(), (int)locLine.length());
    }
}

// ============================================================================
// Modal Dialog 1: Register New Patient
// ============================================================================
static HWND hEdRegId, hEdRegName, hEdRegAge, hEdRegPhone, hEdRegComplaint, hCbRegCat;
static HWND hEdRegHR, hEdRegSBP, hEdRegDBP, hEdRegSpO2, hEdRegTemp, hEdRegRR;
static HWND hEdRegSpec1, hEdRegSpec2; // Special subclass parameters

LRESULT CALLBACK RegModalProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            HINSTANCE hInst = ((LPCREATESTRUCT)lParam)->hInstance;

            auto createLbl = [&](const char* txt, int x, int y, int w) {
                HWND h = CreateWindow("STATIC", txt, WS_CHILD | WS_VISIBLE, x, y, w, 20, hwnd, NULL, hInst, NULL);
                SendMessage(h, WM_SETFONT, (WPARAM)g_hFontBold, TRUE);
                return h;
            };

            createLbl("Patient ID:", 20, 20, 90);
            hEdRegId = CreateWindowEx(WS_EX_CLIENTEDGE, "EDIT", "P106", WS_CHILD | WS_VISIBLE | WS_BORDER, 120, 18, 100, 24, hwnd, NULL, hInst, NULL);

            createLbl("Category:", 235, 20, 80);
            hCbRegCat = CreateWindow("COMBOBOX", "", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL, 315, 18, 170, 120, hwnd, NULL, hInst, NULL);
            SendMessage(hCbRegCat, CB_ADDSTRING, 0, (LPARAM)"1. General Emergency");
            SendMessage(hCbRegCat, CB_ADDSTRING, 0, (LPARAM)"2. Cardiac (STEMI/Trop)");
            SendMessage(hCbRegCat, CB_ADDSTRING, 0, (LPARAM)"3. Trauma (GCS/Bleed)");
            SendMessage(hCbRegCat, CB_ADDSTRING, 0, (LPARAM)"4. Pediatric (Wt/Guardian)");
            SendMessage(hCbRegCat, CB_SETCURSEL, 0, 0);

            createLbl("Full Name:", 20, 55, 90);
            hEdRegName = CreateWindowEx(WS_EX_CLIENTEDGE, "EDIT", "Suresh Patil", WS_CHILD | WS_VISIBLE | WS_BORDER, 120, 53, 200, 24, hwnd, NULL, hInst, NULL);

            createLbl("Age:", 330, 55, 40);
            hEdRegAge = CreateWindowEx(WS_EX_CLIENTEDGE, "EDIT", "45", WS_CHILD | WS_VISIBLE | WS_BORDER, 375, 53, 50, 24, hwnd, NULL, hInst, NULL);

            createLbl("Phone:", 20, 90, 90);
            hEdRegPhone = CreateWindowEx(WS_EX_CLIENTEDGE, "EDIT", "+91-9822998877", WS_CHILD | WS_VISIBLE | WS_BORDER, 120, 88, 160, 24, hwnd, NULL, hInst, NULL);

            createLbl("Chief Complaint:", 20, 125, 120);
            hEdRegComplaint = CreateWindowEx(WS_EX_CLIENTEDGE, "EDIT", "Sudden chest pressure & sweating", WS_CHILD | WS_VISIBLE | WS_BORDER, 145, 123, 340, 24, hwnd, NULL, hInst, NULL);

            // Physiological Vitals
            HWND lSec1 = createLbl("--- Physiological Vitals & Biomarkers ---", 20, 160, 350);
            SendMessage(lSec1, WM_SETFONT, (WPARAM)g_hFontCardTitle, TRUE);

            createLbl("HR (bpm):", 20, 190, 80);
            hEdRegHR = CreateWindowEx(WS_EX_CLIENTEDGE, "EDIT", "125", WS_CHILD | WS_VISIBLE | WS_BORDER, 105, 188, 55, 24, hwnd, NULL, hInst, NULL);

            createLbl("BP Systolic:", 170, 190, 85);
            hEdRegSBP = CreateWindowEx(WS_EX_CLIENTEDGE, "EDIT", "88", WS_CHILD | WS_VISIBLE | WS_BORDER, 255, 188, 55, 24, hwnd, NULL, hInst, NULL);

            createLbl("BP Diastolic:", 320, 190, 90);
            hEdRegDBP = CreateWindowEx(WS_EX_CLIENTEDGE, "EDIT", "58", WS_CHILD | WS_VISIBLE | WS_BORDER, 415, 188, 55, 24, hwnd, NULL, hInst, NULL);

            createLbl("SpO2 (%):", 20, 225, 80);
            hEdRegSpO2 = CreateWindowEx(WS_EX_CLIENTEDGE, "EDIT", "89", WS_CHILD | WS_VISIBLE | WS_BORDER, 105, 223, 55, 24, hwnd, NULL, hInst, NULL);

            createLbl("Temp (C):", 170, 225, 85);
            hEdRegTemp = CreateWindowEx(WS_EX_CLIENTEDGE, "EDIT", "37.5", WS_CHILD | WS_VISIBLE | WS_BORDER, 255, 223, 55, 24, hwnd, NULL, hInst, NULL);

            createLbl("Resp Rate:", 320, 225, 90);
            hEdRegRR = CreateWindowEx(WS_EX_CLIENTEDGE, "EDIT", "26", WS_CHILD | WS_VISIBLE | WS_BORDER, 415, 223, 55, 24, hwnd, NULL, hInst, NULL);

            // Subclass Biomarkers
            createLbl("Subclass Param 1 (Trop / GCS / Wt):", 20, 265, 260);
            hEdRegSpec1 = CreateWindowEx(WS_EX_CLIENTEDGE, "EDIT", "1.2", WS_CHILD | WS_VISIBLE | WS_BORDER, 280, 263, 70, 24, hwnd, NULL, hInst, NULL);

            createLbl("Subclass Param 2 (STEMI / Bleed / Guardian):", 20, 300, 300);
            hEdRegSpec2 = CreateWindowEx(WS_EX_CLIENTEDGE, "EDIT", "YES", WS_CHILD | WS_VISIBLE | WS_BORDER, 325, 298, 140, 24, hwnd, NULL, hInst, NULL);

            HWND bSubmit = CreateWindow("BUTTON", "Submit & Triage Patient", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON, 110, 350, 190, 34, hwnd, (HMENU)IDOK, hInst, NULL);
            HWND bCancel = CreateWindow("BUTTON", "Cancel", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 315, 350, 100, 34, hwnd, (HMENU)IDCANCEL, hInst, NULL);

            SendMessage(bSubmit, WM_SETFONT, (WPARAM)g_hFontBold, TRUE);
            SendMessage(bCancel, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);
            break;
        }

        case WM_COMMAND: {
            if (LOWORD(wParam) == IDOK) {
                char id[32], name[128], ageStr[16], phone[64], comp[256];
                char hrS[16], sbpS[16], dbpS[16], o2S[16], tempS[16], rrS[16];
                char sp1[64], sp2[64];

                GetWindowText(hEdRegId, id, 32);
                GetWindowText(hEdRegName, name, 128);
                GetWindowText(hEdRegAge, ageStr, 16);
                GetWindowText(hEdRegPhone, phone, 64);
                GetWindowText(hEdRegComplaint, comp, 256);
                GetWindowText(hEdRegHR, hrS, 16);
                GetWindowText(hEdRegSBP, sbpS, 16);
                GetWindowText(hEdRegDBP, dbpS, 16);
                GetWindowText(hEdRegSpO2, o2S, 16);
                GetWindowText(hEdRegTemp, tempS, 16);
                GetWindowText(hEdRegRR, rrS, 16);
                GetWindowText(hEdRegSpec1, sp1, 64);
                GetWindowText(hEdRegSpec2, sp2, 64);

                int cat = (int)SendMessage(hCbRegCat, CB_GETCURSEL, 0, 0);

                try {
                    int hr = atoi(hrS);
                    int sbp = atoi(sbpS);
                    int dbp = atoi(dbpS);
                    int o2 = atoi(o2S);
                    double temp = atof(tempS);
                    int rr = atoi(rrS);
                    int age = atoi(ageStr);

                    Vitals v(hr, sbp, dbp, o2, temp, rr);
                    shared_ptr<Patient> newPt = nullptr;

                    if (cat == 1) { // Cardiac
                        double trop = atof(sp1);
                        bool stemi = (string(sp2).find("Y") != string::npos || string(sp2).find("1") != string::npos);
                        newPt = make_shared<CardiacPatient>(id, name, age, phone, comp, v, trop, stemi);
                    } else if (cat == 2) { // Trauma
                        int gcs = atoi(sp1);
                        bool bleed = (string(sp2).find("Y") != string::npos || string(sp2).find("1") != string::npos);
                        newPt = make_shared<TraumaPatient>(id, name, age, phone, comp, v, gcs, bleed, "Blunt/Penetrating Trauma");
                    } else if (cat == 3) { // Pediatric
                        double wt = atof(sp1);
                        newPt = make_shared<PediatricPatient>(id, name, age, phone, comp, v, wt, sp2);
                    } else { // General
                        newPt = make_shared<Patient>(id, name, age, phone, comp, v);
                    }

                    g_sys.registerPatient(newPt);
                    g_selectedPatientId = newPt->getId();
                    DestroyWindow(hwnd);
                    MessageBox(GetParent(hwnd), "Patient registered into 2D Command Center and sorted by NEWS2 Acuity!", "Registered", MB_OK | MB_ICONINFORMATION);
                } catch (const exception& ex) {
                    MessageBox(hwnd, ex.what(), "Vital Validation Error", MB_OK | MB_ICONERROR);
                }
            } else if (LOWORD(wParam) == IDCANCEL) {
                DestroyWindow(hwnd);
            }
            break;
        }

        case WM_CLOSE:
            DestroyWindow(hwnd);
            break;

        default:
            return DefWindowProc(hwnd, msg, wParam, lParam);
    }
    return 0;
}

void OpenRegisterModal(HWND hwndParent) {
    WNDCLASSEX wc;
    memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(WNDCLASSEX);
    wc.lpfnWndProc = RegModalProc;
    wc.hInstance = GetModuleHandle(NULL);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = "RegModalClass";
    RegisterClassEx(&wc);

    HWND hDlg = CreateWindowEx(
        WS_EX_DLGMODALFRAME, "RegModalClass", "Register New Patient (2D Command Intake)",
        WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
        420, 180, 520, 440,
        hwndParent, NULL, GetModuleHandle(NULL), NULL
    );

    EnableWindow(hwndParent, FALSE);
    MSG msg;
    while (IsWindow(hDlg) && GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    EnableWindow(hwndParent, TRUE);
    SetForegroundWindow(hwndParent);
    InvalidateRect(hwndParent, NULL, FALSE);
}

// ============================================================================
// Modal Dialog 2: Dynamic Re-Triage Simulator
// ============================================================================
static HWND hCbRetPt, hEdRetHR, hEdRetSBP, hEdRetDBP, hEdRetSpO2, hEdRetTemp, hEdRetRR;

LRESULT CALLBACK ReTriageModalProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            HINSTANCE hInst = ((LPCREATESTRUCT)lParam)->hInstance;

            auto createLbl = [&](const char* txt, int x, int y, int w) {
                HWND h = CreateWindow("STATIC", txt, WS_CHILD | WS_VISIBLE, x, y, w, 20, hwnd, NULL, hInst, NULL);
                SendMessage(h, WM_SETFONT, (WPARAM)g_hFontBold, TRUE);
                return h;
            };

            createLbl("Select Patient to Simulate Deterioration:", 20, 15, 350);
            hCbRetPt = CreateWindow("COMBOBOX", "", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL, 20, 38, 420, 160, hwnd, NULL, hInst, NULL);

            const auto& q = g_sys.getWaitingQueue();
            for (size_t i = 0; i < q.size(); i++) {
                string entry = "Rank #" + to_string(i + 1) + ": " + q[i]->getName() + " (" + q[i]->getId() + ") - " + q[i]->getPriorityString();
                SendMessage(hCbRetPt, CB_ADDSTRING, 0, (LPARAM)entry.c_str());
            }
            if (!q.empty()) SendMessage(hCbRetPt, CB_SETCURSEL, (WPARAM)(q.size() - 1), 0);

            createLbl("--- Simulate Physiological Shock Crash Vitals ---", 20, 80, 380);

            createLbl("New Heart Rate (bpm):", 20, 110, 170);
            hEdRetHR = CreateWindowEx(WS_EX_CLIENTEDGE, "EDIT", "148", WS_CHILD | WS_VISIBLE | WS_BORDER, 200, 108, 65, 24, hwnd, NULL, hInst, NULL);

            createLbl("New Systolic BP (mmHg):", 20, 145, 170);
            hEdRetSBP = CreateWindowEx(WS_EX_CLIENTEDGE, "EDIT", "72", WS_CHILD | WS_VISIBLE | WS_BORDER, 200, 143, 65, 24, hwnd, NULL, hInst, NULL);

            createLbl("New Diastolic BP (mmHg):", 20, 180, 170);
            hEdRetDBP = CreateWindowEx(WS_EX_CLIENTEDGE, "EDIT", "45", WS_CHILD | WS_VISIBLE | WS_BORDER, 200, 178, 65, 24, hwnd, NULL, hInst, NULL);

            createLbl("New SpO2 (% Saturation):", 20, 215, 170);
            hEdRetSpO2 = CreateWindowEx(WS_EX_CLIENTEDGE, "EDIT", "81", WS_CHILD | WS_VISIBLE | WS_BORDER, 200, 213, 65, 24, hwnd, NULL, hInst, NULL);

            createLbl("New Body Temp (C):", 20, 250, 170);
            hEdRetTemp = CreateWindowEx(WS_EX_CLIENTEDGE, "EDIT", "38.9", WS_CHILD | WS_VISIBLE | WS_BORDER, 200, 248, 65, 24, hwnd, NULL, hInst, NULL);

            createLbl("New Respiratory Rate:", 20, 285, 170);
            hEdRetRR = CreateWindowEx(WS_EX_CLIENTEDGE, "EDIT", "32", WS_CHILD | WS_VISIBLE | WS_BORDER, 200, 283, 65, 24, hwnd, NULL, hInst, NULL);

            HWND bApply = CreateWindow("BUTTON", "⚡ Execute Dynamic Re-Triage", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON, 60, 335, 220, 34, hwnd, (HMENU)IDOK, hInst, NULL);
            HWND bCancel = CreateWindow("BUTTON", "Cancel", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 295, 335, 100, 34, hwnd, (HMENU)IDCANCEL, hInst, NULL);

            SendMessage(bApply, WM_SETFONT, (WPARAM)g_hFontBold, TRUE);
            SendMessage(bCancel, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);
            break;
        }

        case WM_COMMAND: {
            if (LOWORD(wParam) == IDOK) {
                int curSel = (int)SendMessage(hCbRetPt, CB_GETCURSEL, 0, 0);
                const auto& q = g_sys.getWaitingQueue();
                if (curSel < 0 || curSel >= (int)q.size()) {
                    MessageBox(hwnd, "Please select a patient from the queue.", "Selection Error", MB_OK);
                    break;
                }

                string pid = q[curSel]->getId();
                char hrS[16], sbpS[16], dbpS[16], o2S[16], tempS[16], rrS[16];
                GetWindowText(hEdRetHR, hrS, 16);
                GetWindowText(hEdRetSBP, sbpS, 16);
                GetWindowText(hEdRetDBP, dbpS, 16);
                GetWindowText(hEdRetSpO2, o2S, 16);
                GetWindowText(hEdRetTemp, tempS, 16);
                GetWindowText(hEdRetRR, rrS, 16);

                try {
                    int hr = atoi(hrS);
                    int sbp = atoi(sbpS);
                    int dbp = atoi(dbpS);
                    int o2 = atoi(o2S);
                    double temp = atof(tempS);
                    int rr = atoi(rrS);

                    Vitals newV(hr, sbp, dbp, o2, temp, rr);
                    int oldP, newP, oldR, newR;

                    if (g_sys.reTriagePatient(pid, newV, oldP, newP, oldR, newR)) {
                        g_selectedPatientId = pid;
                        DestroyWindow(hwnd);

                        string res = "🚨 DYNAMIC RE-TRIAGE ALERT!\n\n";
                        res += "Patient ID    : " + pid + "\n";
                        res += "Acuity Shift  : ESI Level " + to_string(oldP) + " ---> LEVEL " + to_string(newP) + " [CRITICAL RED]\n";
                        res += "Queue Jumping : Rank #" + to_string(oldR) + " ---> ELEVATED TO RANK #" + to_string(newR) + "!\n\n";
                        res += "The patient has jumped to highest priority in the 2D Command Center.";
                        Beep(900, 300);
                        MessageBox(GetParent(hwnd), res.c_str(), "Patient Promoted to Rank #1", MB_OK | MB_ICONWARNING);
                    }
                } catch (const exception& ex) {
                    MessageBox(hwnd, ex.what(), "Error", MB_OK | MB_ICONERROR);
                }
            } else if (LOWORD(wParam) == IDCANCEL) {
                DestroyWindow(hwnd);
            }
            break;
        }

        case WM_CLOSE:
            DestroyWindow(hwnd);
            break;

        default:
            return DefWindowProc(hwnd, msg, wParam, lParam);
    }
    return 0;
}

void OpenReTriageModal(HWND hwndParent) {
    if (g_sys.getWaitingQueue().empty()) {
        MessageBox(hwndParent, "No patients waiting in queue to re-triage!", "Queue Empty", MB_OK | MB_ICONINFORMATION);
        return;
    }

    WNDCLASSEX wc;
    memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(WNDCLASSEX);
    wc.lpfnWndProc = ReTriageModalProc;
    wc.hInstance = GetModuleHandle(NULL);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = "ReTriageModalClass";
    RegisterClassEx(&wc);

    HWND hDlg = CreateWindowEx(
        WS_EX_DLGMODALFRAME, "ReTriageModalClass", "Simulate Dynamic Clinical Re-Triage",
        WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
        440, 200, 480, 430,
        hwndParent, NULL, GetModuleHandle(NULL), NULL
    );

    EnableWindow(hwndParent, FALSE);
    MSG msg;
    while (IsWindow(hDlg) && GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    EnableWindow(hwndParent, TRUE);
    SetForegroundWindow(hwndParent);
    InvalidateRect(hwndParent, NULL, FALSE);
}

// ============================================================================
// Modal Dialog 3: Bed Actions (STAT Diagnostics & Discharge)
// ============================================================================
static string g_modalBedId = "";

#define ID_BTN_LAB_ECG      501
#define ID_BTN_LAB_CT       502
#define ID_BTN_LAB_TROP     503
#define ID_BTN_LAB_ABG      504
#define ID_BTN_DISCHARGE    505

LRESULT CALLBACK BedActionModalProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            HINSTANCE hInst = ((LPCREATESTRUCT)lParam)->hInstance;

            Bed2D* targetBed = nullptr;
            for (auto& b : g_sys.getBeds()) {
                if (b.bedId == g_modalBedId) { targetBed = &b; break; }
            }

            if (!targetBed || !targetBed->isOccupied || !targetBed->currentPatient) {
                DestroyWindow(hwnd);
                return 0;
            }

            shared_ptr<Patient> p = targetBed->currentPatient;

            HWND lTitle = CreateWindow("STATIC", ("BED: " + targetBed->label + " (" + targetBed->wardType + ")").c_str(), WS_CHILD | WS_VISIBLE, 20, 15, 450, 22, hwnd, NULL, hInst, NULL);
            SendMessage(lTitle, WM_SETFONT, (WPARAM)g_hFontCardTitle, TRUE);

            string ptInfo = "Patient: " + p->getName() + " (" + p->getId() + ") | Acuity: " + p->getPriorityString() + " | Doctor: " + targetBed->attendingDoctor;
            HWND lInfo = CreateWindow("STATIC", ptInfo.c_str(), WS_CHILD | WS_VISIBLE, 20, 42, 450, 20, hwnd, NULL, hInst, NULL);
            SendMessage(lInfo, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);

            string billInfo = "Current Running Hospital Bill: $" + to_string((int)p->getRunningBill());
            HWND lBill = CreateWindow("STATIC", billInfo.c_str(), WS_CHILD | WS_VISIBLE, 20, 68, 450, 20, hwnd, NULL, hInst, NULL);
            SendMessage(lBill, WM_SETFONT, (WPARAM)g_hFontBold, TRUE);

            HWND lSec = CreateWindow("STATIC", "--- Order STAT Emergency Diagnostics ---", WS_CHILD | WS_VISIBLE, 20, 100, 450, 20, hwnd, NULL, hInst, NULL);
            SendMessage(lSec, WM_SETFONT, (WPARAM)g_hFontBold, TRUE);

            HWND b1 = CreateWindow("BUTTON", "Order 12-Lead ECG ($150)", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 25, 130, 215, 32, hwnd, (HMENU)ID_BTN_LAB_ECG, hInst, NULL);
            HWND b2 = CreateWindow("BUTTON", "Order Trauma Full-Body CT ($850)", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 250, 130, 215, 32, hwnd, (HMENU)ID_BTN_LAB_CT, hInst, NULL);
            HWND b3 = CreateWindow("BUTTON", "Order Troponin-I Panel ($220)", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 25, 172, 215, 32, hwnd, (HMENU)ID_BTN_LAB_TROP, hInst, NULL);
            HWND b4 = CreateWindow("BUTTON", "Order Arterial Blood Gas ($180)", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 250, 172, 215, 32, hwnd, (HMENU)ID_BTN_LAB_ABG, hInst, NULL);

            SendMessage(b1, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);
            SendMessage(b2, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);
            SendMessage(b3, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);
            SendMessage(b4, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);

            HWND bDischarge = CreateWindow("BUTTON", "🩺 Discharge Patient & Generate Itemized Bill", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON, 25, 230, 440, 38, hwnd, (HMENU)ID_BTN_DISCHARGE, hInst, NULL);
            SendMessage(bDischarge, WM_SETFONT, (WPARAM)g_hFontBold, TRUE);
            break;
        }

        case WM_COMMAND: {
            int id = LOWORD(wParam);
            if (id == ID_BTN_LAB_ECG) {
                g_sys.orderDiagnostic(g_modalBedId, "12-Lead Electrocardiogram (ECG)", 150.0);
                MessageBox(hwnd, "12-Lead ECG ordered. Bill updated (+$150).", "Test Ordered", MB_OK | MB_ICONINFORMATION);
                DestroyWindow(hwnd);
            } else if (id == ID_BTN_LAB_CT) {
                g_sys.orderDiagnostic(g_modalBedId, "Trauma Full-Body CT Scan", 850.0);
                MessageBox(hwnd, "Trauma CT Scan ordered. Bill updated (+$850).", "Test Ordered", MB_OK | MB_ICONINFORMATION);
                DestroyWindow(hwnd);
            } else if (id == ID_BTN_LAB_TROP) {
                g_sys.orderDiagnostic(g_modalBedId, "Cardiac Troponin-I Panel", 220.0);
                MessageBox(hwnd, "Troponin-I Panel ordered. Bill updated (+$220).", "Test Ordered", MB_OK | MB_ICONINFORMATION);
                DestroyWindow(hwnd);
            } else if (id == ID_BTN_LAB_ABG) {
                g_sys.orderDiagnostic(g_modalBedId, "Arterial Blood Gas (ABG)", 180.0);
                MessageBox(hwnd, "Arterial Blood Gas ordered. Bill updated (+$180).", "Test Ordered", MB_OK | MB_ICONINFORMATION);
                DestroyWindow(hwnd);
            } else if (id == ID_BTN_DISCHARGE) {
                string bill;
                if (g_sys.dischargeBed(g_modalBedId, bill)) {
                    DestroyWindow(hwnd);
                    MessageBox(GetParent(hwnd), bill.c_str(), "Discharge & Invoice Summary", MB_OK | MB_ICONINFORMATION);
                }
            }
            break;
        }

        case WM_CLOSE:
            DestroyWindow(hwnd);
            break;

        default:
            return DefWindowProc(hwnd, msg, wParam, lParam);
    }
    return 0;
}

void OpenBedActionModal(HWND hwndParent, const string& bedId) {
    g_modalBedId = bedId;

    WNDCLASSEX wc;
    memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(WNDCLASSEX);
    wc.lpfnWndProc = BedActionModalProc;
    wc.hInstance = GetModuleHandle(NULL);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = "BedActionModalClass";
    RegisterClassEx(&wc);

    HWND hDlg = CreateWindowEx(
        WS_EX_DLGMODALFRAME, "BedActionModalClass", "Clinical Bed Treatment & Diagnostics Center",
        WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
        450, 240, 505, 330,
        hwndParent, NULL, GetModuleHandle(NULL), NULL
    );

    EnableWindow(hwndParent, FALSE);
    MSG msg;
    while (IsWindow(hDlg) && GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    EnableWindow(hwndParent, TRUE);
    SetForegroundWindow(hwndParent);
    InvalidateRect(hwndParent, NULL, FALSE);
}
