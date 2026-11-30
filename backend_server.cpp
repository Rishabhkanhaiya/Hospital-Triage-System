#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include <memory>
#include <algorithm>
#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <mutex>
#include <chrono>
#include <ctime>
#include <thread>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#endif

#define CROW_MAIN
#include "crow.h"

// ============================================================================
// PART 1: CORS MIDDLEWARE (Cross-Origin Support)
// ============================================================================
struct CorsMiddleware {
    struct context {};

    void before_handle(crow::request& req, crow::response& res, context&) {
        if (req.method == crow::HTTPMethod::Options) {
            res.code = 204;
            res.add_header("Access-Control-Allow-Origin", "*");
            res.add_header("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
            res.add_header("Access-Control-Allow-Headers", "Content-Type");
            res.end();
        }
    }

    void after_handle(crow::request&, crow::response& res, context&) {
        res.add_header("Access-Control-Allow-Origin", "*");
        res.add_header("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
        res.add_header("Access-Control-Allow-Headers", "Content-Type");
    }
};

// ============================================================================
// PART 2: VITAL SIGNS CLASS (Encapsulation & NEWS2 Scoring)
// ============================================================================
class Vitals {
private:
    int heartRate;        // Beats per minute (20-240)
    int systolicBP;       // mmHg (40-260)
    int diastolicBP;      // mmHg (20-160)
    int spo2;             // Percentage (40-100)
    double temperatureC;  // Celsius (30.0-44.0)
    int respRate;         // Breaths per minute (4-60)

public:
    Vitals(int hr = 75, int sbp = 120, int dbp = 80, int ox = 98, double temp = 37.0, int rr = 16) {
        setHeartRate(hr);
        setBloodPressure(sbp, dbp);
        setSpO2(ox);
        setTemperature(temp);
        setRespRate(rr);
    }

    void setHeartRate(int hr) {
        if (hr < 20 || hr > 240) throw std::invalid_argument("Heart rate out of range (20-240 bpm).");
        heartRate = hr;
    }

    void setBloodPressure(int sbp, int dbp) {
        if (sbp < 40 || sbp > 260) throw std::invalid_argument("Systolic BP out of range (40-260 mmHg).");
        if (dbp < 20 || dbp > 160) throw std::invalid_argument("Diastolic BP out of range (20-160 mmHg).");
        systolicBP = sbp;
        diastolicBP = dbp;
    }

    void setSpO2(int ox) {
        if (ox < 40 || ox > 100) throw std::invalid_argument("SpO2 out of range (40-100%).");
        spo2 = ox;
    }

    void setTemperature(double temp) {
        if (temp < 30.0 || temp > 44.0) throw std::invalid_argument("Temperature out of range (30-44 C).");
        temperatureC = temp;
    }

    void setRespRate(int rr) {
        if (rr < 4 || rr > 60) throw std::invalid_argument("Respiratory rate out of range (4-60 bpm).");
        respRate = rr;
    }

    int getHeartRate() const { return heartRate; }
    int getSystolicBP() const { return systolicBP; }
    int getDiastolicBP() const { return diastolicBP; }
    int getSpO2() const { return spo2; }
    double getTemperature() const { return temperatureC; }
    int getRespRate() const { return respRate; }

    // National Early Warning Score 2 (NEWS2) Standard Scoring
    int calculateNEWS2() const {
        int score = 0;

        // Respiratory rate
        if (respRate <= 8 || respRate >= 25) score += 3;
        else if (respRate >= 21) score += 2;
        else if (respRate >= 9 && respRate <= 11) score += 1;

        // Oxygen saturation
        if (spo2 <= 91) score += 3;
        else if (spo2 <= 93) score += 2;
        else if (spo2 <= 95) score += 1;

        // Systolic blood pressure
        if (systolicBP <= 90 || systolicBP >= 220) score += 3;
        else if (systolicBP <= 100) score += 2;
        else if (systolicBP <= 110) score += 1;

        // Pulse rate
        if (heartRate <= 40 || heartRate >= 131) score += 3;
        else if (heartRate >= 111) score += 2;
        else if (heartRate <= 50 || (heartRate >= 91 && heartRate <= 110)) score += 1;

        // Temperature
        if (temperatureC <= 35.0) score += 3;
        else if (temperatureC >= 39.1) score += 2;
        else if (temperatureC <= 36.0 || temperatureC >= 38.1) score += 1;

        return score;
    }

    crow::json::wvalue toJson() const {
        crow::json::wvalue j;
        j["heartRate"] = heartRate;
        j["systolicBP"] = systolicBP;
        j["diastolicBP"] = diastolicBP;
        j["spo2"] = spo2;
        j["temperatureC"] = temperatureC;
        j["respRate"] = respRate;
        j["news2"] = calculateNEWS2();
        return j;
    }
};

// ============================================================================
// PART 3: PERSON ABSTRACT BASE CLASS
// ============================================================================
class Person {
protected:
    int id;
    std::string name;
    int age;
    std::string gender;

public:
    Person(int i, std::string n, int a, std::string g)
        : id(i), name(n), age(a), gender(g) {}

    virtual ~Person() = default;

    int getId() const { return id; }
    std::string getName() const { return name; }
    int getAge() const { return age; }
    std::string getGender() const { return gender; }

    virtual std::string getCategoryTag() const = 0;
    virtual std::string getClinicalSummary() const = 0;
    virtual crow::json::wvalue toJson() const = 0;
};

// ============================================================================
// PART 4: DOCTOR CLASS (Derived from Person)
// ============================================================================
class Doctor : public Person {
private:
    std::string specialization;
    bool isAvailable;
    std::string assignedBay;

public:
    Doctor(int id, std::string name, int age, std::string gender, std::string spec)
        : Person(id, name, age, gender), specialization(spec), isAvailable(true), assignedBay("None") {}

    std::string getSpecialization() const { return specialization; }
    bool getAvailability() const { return isAvailable; }
    std::string getAssignedBay() const { return assignedBay; }

    void assignToBay(const std::string& bay) {
        assignedBay = bay;
        isAvailable = false;
    }

    void releaseFromBay() {
        assignedBay = "None";
        isAvailable = true;
    }

    std::string getCategoryTag() const override { return "Specialist Doctor"; }

    std::string getClinicalSummary() const override {
        return name + " (" + specialization + ") - Status: " + (isAvailable ? "Ready" : "Assigned to " + assignedBay);
    }

    crow::json::wvalue toJson() const override {
        crow::json::wvalue j;
        j["id"] = id;
        j["name"] = name;
        j["age"] = age;
        j["gender"] = gender;
        j["specialization"] = specialization;
        j["isAvailable"] = isAvailable;
        j["assignedBay"] = assignedBay;
        return j;
    }
};

// ============================================================================
// PART 5: PATIENT BASE CLASS & DERIVED SUBCLASSES
// ============================================================================
class Patient : public Person {
protected:
    std::string chiefComplaint;
    int esiTier;             // 1 (Resuscitation) to 5 (Non-Urgent)
    Vitals vitals;
    int news2Score;
    std::string assignedBay;
    std::string assignedDoctor;
    std::vector<std::pair<std::string, double>> orderedLabs;
    double billAmount;
    int arrivalSeq;
    int waitTimeMinutes;

public:
    Patient(int id, std::string name, int age, std::string gender,
            std::string complaint, const Vitals& v, int arrivalOrder)
        : Person(id, name, age, gender), chiefComplaint(complaint),
          esiTier(3), vitals(v), news2Score(0), assignedBay("Waiting Queue"),
          assignedDoctor("Unassigned"), billAmount(250.0), arrivalSeq(arrivalOrder), waitTimeMinutes(0) {
        recalculateAcuity();
    }

    virtual ~Patient() = default;

    // Strict clinical priority ordering: ESI Tier -> NEWS2 Score -> Arrival FIFO
    bool operator<(const Patient& other) const {
        if (esiTier != other.esiTier) return esiTier < other.esiTier;
        if (news2Score != other.news2Score) return news2Score > other.news2Score;
        return arrivalSeq < other.arrivalSeq;
    }

    virtual void recalculateAcuity() {
        news2Score = vitals.calculateNEWS2();

        if (news2Score >= 7 || vitals.getSpO2() <= 88 || vitals.getSystolicBP() <= 75 || vitals.getHeartRate() >= 140) {
            esiTier = 1; // Immediate Resuscitation
        } else if (news2Score >= 5 || vitals.getSpO2() <= 92 || vitals.getHeartRate() >= 120) {
            esiTier = 2; // Emergent
        } else if (news2Score >= 3) {
            esiTier = 3; // Urgent
        } else if (news2Score >= 1) {
            esiTier = 4; // Semi-Urgent
        } else {
            esiTier = 5; // Non-Urgent
        }
    }

    void setVitals(const Vitals& v) {
        vitals = v;
        recalculateAcuity();
    }

    void advanceWaitTime(int mins = 1) { waitTimeMinutes += mins; }
    int getWaitTime() const { return waitTimeMinutes; }

    const Vitals& getVitals() const { return vitals; }
    int getEsiTier() const { return esiTier; }
    int getNews2Score() const { return news2Score; }
    std::string getChiefComplaint() const { return chiefComplaint; }
    std::string getAssignedBay() const { return assignedBay; }
    std::string getAssignedDoctor() const { return assignedDoctor; }
    double getBillAmount() const { return billAmount; }
    int getArrivalSeq() const { return arrivalSeq; }

    void setAssignedBay(const std::string& bay) { assignedBay = bay; }
    void setAssignedDoctor(const std::string& doc) { assignedDoctor = doc; }

    void addLabOrder(const std::string& labName, double cost) {
        orderedLabs.push_back({labName, cost});
        billAmount += cost;
    }

    const std::vector<std::pair<std::string, double>>& getOrderedLabs() const { return orderedLabs; }

    virtual std::string getPreferredWard() const { return "OBSERVATION"; }

    std::string getCategoryTag() const override { return "General Medicine"; }

    std::string getClinicalSummary() const override {
        std::ostringstream oss;
        oss << name << " (" << age << "y/" << gender << ") - " << chiefComplaint
            << " | ESI-" << esiTier << " | NEWS2: " << news2Score
            << " | HR:" << vitals.getHeartRate() << " SpO2:" << vitals.getSpO2() << "%";
        return oss.str();
    }

    crow::json::wvalue toJson() const override {
        crow::json::wvalue j;
        j["id"] = id;
        j["name"] = name;
        j["age"] = age;
        j["gender"] = gender;
        j["category"] = getCategoryTag();
        j["preferredWard"] = getPreferredWard();
        j["chiefComplaint"] = chiefComplaint;
        j["esiTier"] = esiTier;
        j["news2"] = news2Score;
        j["assignedBay"] = assignedBay;
        j["assignedDoctor"] = assignedDoctor;
        j["billAmount"] = billAmount;
        j["arrivalSeq"] = arrivalSeq;
        j["waitTimeMinutes"] = waitTimeMinutes;
        j["vitals"] = vitals.toJson();

        std::vector<crow::json::wvalue> labsJson;
        for (const auto& lab : orderedLabs) {
            crow::json::wvalue l;
            l["test"] = lab.first;
            l["cost"] = lab.second;
            labsJson.push_back(std::move(l));
        }
        j["orderedLabs"] = std::move(labsJson);
        return j;
    }
};

// Derived: Cardiac Patient
class CardiacPatient : public Patient {
private:
    double troponinLevel;
    bool stElevation;

public:
    CardiacPatient(int id, std::string name, int age, std::string gender,
                   std::string complaint, const Vitals& v, int arrivalOrder,
                   double trop, bool stElev)
        : Patient(id, name, age, gender, complaint, v, arrivalOrder),
          troponinLevel(trop), stElevation(stElev) {
        recalculateAcuity();
    }

    double getTroponinLevel() const { return troponinLevel; }
    bool hasSTElevation() const { return stElevation; }

    void recalculateAcuity() override {
        Patient::recalculateAcuity();
        // STEMI or severe myocardial injury automatically escalates to Tier 1
        if (stElevation || troponinLevel >= 0.04) {
            esiTier = 1;
        } else if (troponinLevel > 0.01 && esiTier > 2) {
            esiTier = 2;
        }
    }

    std::string getPreferredWard() const override { return "ICU"; }
    std::string getCategoryTag() const override { return "Cardiology"; }

    std::string getClinicalSummary() const override {
        return Patient::getClinicalSummary() + " [Cardiac: Trop=" + std::to_string(troponinLevel) + (stElevation ? " STEMI" : "") + "]";
    }

    crow::json::wvalue toJson() const override {
        crow::json::wvalue j = Patient::toJson();
        j["troponinLevel"] = troponinLevel;
        j["stElevation"] = stElevation;
        return j;
    }
};

// Derived: Trauma Patient
class TraumaPatient : public Patient {
private:
    int gcsScore;           // Glasgow Coma Scale (3-15)
    bool activeHemorrhage;

public:
    TraumaPatient(int id, std::string name, int age, std::string gender,
                  std::string complaint, const Vitals& v, int arrivalOrder,
                  int gcs, bool hemorrhage)
        : Patient(id, name, age, gender, complaint, v, arrivalOrder),
          gcsScore(gcs), activeHemorrhage(hemorrhage) {
        recalculateAcuity();
    }

    int getGCS() const { return gcsScore; }
    bool hasActiveHemorrhage() const { return activeHemorrhage; }

    void recalculateAcuity() override {
        Patient::recalculateAcuity();
        // Severe TBI (GCS <= 8) or active hemorrhage escalates to Tier 1
        if (activeHemorrhage || gcsScore <= 8) {
            esiTier = 1;
        } else if (gcsScore <= 12 && esiTier > 2) {
            esiTier = 2;
        }
    }

    std::string getPreferredWard() const override { return "TRAUMA"; }
    std::string getCategoryTag() const override { return "Trauma Surgery"; }

    std::string getClinicalSummary() const override {
        return Patient::getClinicalSummary() + " [Trauma: GCS=" + std::to_string(gcsScore) + (activeHemorrhage ? " Active Bleed" : "") + "]";
    }

    crow::json::wvalue toJson() const override {
        crow::json::wvalue j = Patient::toJson();
        j["gcsScore"] = gcsScore;
        j["activeHemorrhage"] = activeHemorrhage;
        return j;
    }
};

// Derived: Pediatric Patient
class PediatricPatient : public Patient {
private:
    double weightKg;
    std::string guardianName;

public:
    PediatricPatient(int id, std::string name, int age, std::string gender,
                     std::string complaint, const Vitals& v, int arrivalOrder,
                     double weight, std::string guardian)
        : Patient(id, name, age, gender, complaint, v, arrivalOrder),
          weightKg(weight), guardianName(guardian) {
        recalculateAcuity();
    }

    double getWeightKg() const { return weightKg; }
    std::string getGuardianName() const { return guardianName; }

    void recalculateAcuity() override {
        Patient::recalculateAcuity();
        // Pediatric respiratory distress or infant hyperpyrexia
        if (age < 2 && vitals.getTemperature() >= 39.0 && esiTier > 2) {
            esiTier = 2;
        }
        if (vitals.getSpO2() <= 92 && esiTier > 1) {
            esiTier = 1;
        }
    }

    std::string getPreferredWard() const override { return "PEDIATRICS"; }
    std::string getCategoryTag() const override { return "Pediatrics"; }

    std::string getClinicalSummary() const override {
        return Patient::getClinicalSummary() + " [Pediatric: Wt=" + std::to_string(weightKg) + "kg, Guardian: " + guardianName + "]";
    }

    crow::json::wvalue toJson() const override {
        crow::json::wvalue j = Patient::toJson();
        j["weightKg"] = weightKg;
        j["guardianName"] = guardianName;
        return j;
    }
};

// ============================================================================
// PART 6: BED STRUCTURE
// ============================================================================
struct Bed {
    std::string bedId;
    std::string bayType;   // "TRAUMA", "ICU", "OBS"
    bool isOccupied;
    std::shared_ptr<Patient> patient;
    std::string assignedDoctor;

    crow::json::wvalue toJson() const {
        crow::json::wvalue j;
        j["bedId"] = bedId;
        j["bayType"] = bayType;
        j["isOccupied"] = isOccupied;
        j["assignedDoctor"] = assignedDoctor;
        if (isOccupied && patient) {
            j["patient"] = patient->toJson();
        } else {
            j["patient"] = nullptr;
        }
        return j;
    }
};

// ============================================================================
// PART 7: HOSPITAL SYSTEM CORE ENGINE
// ============================================================================
class HospitalSystem {
private:
    std::vector<std::shared_ptr<Patient>> waitingQueue;
    std::vector<Bed> beds;
    std::vector<Doctor> doctors;
    int nextPatientId = 101;
    int nextArrivalSeq = 1;
    std::mutex sysMutex;

public:
    HospitalSystem() {
        // Initialize 7 critical 2D ER Bays
        beds.push_back({"TRAUMA-1", "TRAUMA", false, nullptr, "None"});
        beds.push_back({"TRAUMA-2", "TRAUMA", false, nullptr, "None"});
        beds.push_back({"ICU-1", "ICU", false, nullptr, "None"});
        beds.push_back({"ICU-2", "ICU", false, nullptr, "None"});
        beds.push_back({"OBS-1", "OBS", false, nullptr, "None"});
        beds.push_back({"OBS-2", "OBS", false, nullptr, "None"});
        beds.push_back({"OBS-3", "OBS", false, nullptr, "None"});

        // Initialize On-Duty Medical Specialists
        doctors.push_back({501, "Dr. A. Kulkarni", 46, "Male", "Cardiology"});
        doctors.push_back({502, "Dr. P. Deshmukh", 42, "Male", "Trauma Surgery"});
        doctors.push_back({503, "Dr. S. Nair", 38, "Female", "Pediatrics"});
        doctors.push_back({504, "Dr. R. Mehta", 49, "Male", "Emergency Medicine"});
    }

    void sortQueue() {
        std::sort(waitingQueue.begin(), waitingQueue.end(),
            [](const std::shared_ptr<Patient>& a, const std::shared_ptr<Patient>& b) {
                return *a < *b;
            });
    }

    int getNextPatientId() { return nextPatientId++; }
    int getNextArrivalSeq() { return nextArrivalSeq++; }

    void registerPatient(std::shared_ptr<Patient> p) {
        std::lock_guard<std::mutex> lock(sysMutex);
        waitingQueue.push_back(p);
        sortQueue();
    }

    bool retriagePatient(int patientId, const Vitals& newVitals) {
        std::lock_guard<std::mutex> lock(sysMutex);
        for (auto& p : waitingQueue) {
            if (p->getId() == patientId) {
                p->setVitals(newVitals);
                sortQueue();
                return true;
            }
        }
        for (auto& b : beds) {
            if (b.isOccupied && b.patient && b.patient->getId() == patientId) {
                b.patient->setVitals(newVitals);
                return true;
            }
        }
        return false;
    }

    bool admitPatient(int patientId, const std::string& bedId, const std::string& doctorName) {
        std::lock_guard<std::mutex> lock(sysMutex);

        auto bedIt = std::find_if(beds.begin(), beds.end(),
            [&bedId](const Bed& b) { return b.bedId == bedId && !b.isOccupied; });
        if (bedIt == beds.end()) return false;

        auto patIt = std::find_if(waitingQueue.begin(), waitingQueue.end(),
            [patientId](const std::shared_ptr<Patient>& p) { return p->getId() == patientId; });
        if (patIt == waitingQueue.end()) return false;

        std::shared_ptr<Patient> pat = *patIt;
        waitingQueue.erase(patIt);

        bedIt->isOccupied = true;
        bedIt->patient = pat;
        bedIt->assignedDoctor = doctorName.empty() ? "Dr. R. Mehta" : doctorName;

        pat->setAssignedBay(bedId);
        pat->setAssignedDoctor(bedIt->assignedDoctor);

        for (auto& doc : doctors) {
            if (doc.getName() == bedIt->assignedDoctor) {
                doc.assignToBay(bedId);
                break;
            }
        }

        sortQueue();
        return true;
    }

    std::pair<bool, std::string> autoAdmitRank1() {
        std::lock_guard<std::mutex> lock(sysMutex);
        if (waitingQueue.empty()) return {false, "No patients in waiting queue."};

        auto p = waitingQueue.front();
        std::string preferred = p->getPreferredWard();

        // Find matching or available bay
        Bed* targetBed = nullptr;
        for (auto& b : beds) {
            if (!b.isOccupied && b.bayType == preferred) {
                targetBed = &b;
                break;
            }
        }
        if (!targetBed) {
            for (auto& b : beds) {
                if (!b.isOccupied) {
                    targetBed = &b;
                    break;
                }
            }
        }
        if (!targetBed) return {false, "All 7 critical bays are currently occupied!"};

        // Find appropriate doctor
        std::string chosenDoc = "Dr. R. Mehta";
        for (auto& d : doctors) {
            if (d.getAvailability()) {
                if ((preferred == "ICU" && d.getSpecialization() == "Cardiology") ||
                    (preferred == "TRAUMA" && d.getSpecialization() == "Trauma Surgery") ||
                    (preferred == "PEDIATRICS" && d.getSpecialization() == "Pediatrics")) {
                    chosenDoc = d.getName();
                    break;
                }
            }
        }

        waitingQueue.erase(waitingQueue.begin());
        targetBed->isOccupied = true;
        targetBed->patient = p;
        targetBed->assignedDoctor = chosenDoc;

        p->setAssignedBay(targetBed->bedId);
        p->setAssignedDoctor(chosenDoc);

        for (auto& doc : doctors) {
            if (doc.getName() == chosenDoc) {
                doc.assignToBay(targetBed->bedId);
                break;
            }
        }

        sortQueue();
        return {true, "Patient #" + std::to_string(p->getId()) + " (" + p->getName() + ") admitted into " + targetBed->bedId + " under " + chosenDoc};
    }

    bool orderLab(const std::string& bedId, const std::string& labName, double cost) {
        std::lock_guard<std::mutex> lock(sysMutex);
        for (auto& b : beds) {
            if (b.bedId == bedId && b.isOccupied && b.patient) {
                b.patient->addLabOrder(labName, cost);
                return true;
            }
        }
        return false;
    }

    crow::json::wvalue dischargePatient(const std::string& bedId) {
        std::lock_guard<std::mutex> lock(sysMutex);
        crow::json::wvalue res;
        res["success"] = false;

        for (auto& b : beds) {
            if (b.bedId == bedId && b.isOccupied && b.patient) {
                res["success"] = true;
                res["patientId"] = b.patient->getId();
                res["patientName"] = b.patient->getName();
                res["billAmount"] = b.patient->getBillAmount();
                res["assignedDoctor"] = b.assignedDoctor;

                for (auto& doc : doctors) {
                    if (doc.getName() == b.assignedDoctor) {
                        doc.releaseFromBay();
                        break;
                    }
                }

                b.isOccupied = false;
                b.patient = nullptr;
                b.assignedDoctor = "None";
                return res;
            }
        }
        res["message"] = "Bay not found or already vacant.";
        return res;
    }

    void loadDemoCases() {
        std::lock_guard<std::mutex> lock(sysMutex);
        waitingQueue.clear();

        for (auto& b : beds) {
            b.isOccupied = false;
            b.patient = nullptr;
            b.assignedDoctor = "None";
        }
        for (auto& doc : doctors) {
            doc.releaseFromBay();
        }

        // 1. Critical Cardiac Patient (STEMI - ESI 1)
        Vitals v1(138, 82, 54, 88, 37.4, 28);
        auto p1 = std::make_shared<CardiacPatient>(
            nextPatientId++, "Vikram Singhania", 58, "Male",
            "Crushing substernal chest pain radiating to left jaw & diaphoresis",
            v1, nextArrivalSeq++, 0.85, true);
        waitingQueue.push_back(p1);

        // 2. Severe Multi-Trauma Patient (ESI 1)
        Vitals v2(126, 88, 56, 91, 35.8, 24);
        auto p2 = std::make_shared<TraumaPatient>(
            nextPatientId++, "Aditya Patil", 29, "Male",
            "High-speed motorcycle collision, compound femur fracture with pulsatile arterial bleed",
            v2, nextArrivalSeq++, 7, true);
        waitingQueue.push_back(p2);

        // 3. Pediatric Respiratory Distress (ESI 2)
        Vitals v3(154, 102, 64, 89, 39.4, 38);
        auto p3 = std::make_shared<PediatricPatient>(
            nextPatientId++, "Aarav Sharma", 4, "Male",
            "Severe subglottic croup with audible inspiratory stridor and sternal retractions",
            v3, nextArrivalSeq++, 16.5, "Sunita Sharma (Mother)");
        waitingQueue.push_back(p3);

        // 4. Urgent Acute Abdomen (ESI 3)
        Vitals v4(96, 128, 82, 97, 38.3, 19);
        auto p4 = std::make_shared<Patient>(
            nextPatientId++, "Pooja Deshmukh", 34, "Female",
            "Right lower quadrant guarding with positive McBurney sign (Suspected Appendicitis)",
            v4, nextArrivalSeq++);
        waitingQueue.push_back(p4);

        // 5. Non-Urgent Minor Case (ESI 5)
        Vitals v5(72, 118, 76, 99, 36.8, 14);
        auto p5 = std::make_shared<Patient>(
            nextPatientId++, "Rohan Joshi", 22, "Male",
            "Erythematous contact dermatitis rash on right forearm without systemic signs",
            v5, nextArrivalSeq++);
        waitingQueue.push_back(p5);

        sortQueue();
    }

    crow::json::wvalue simulateDeterioration() {
        std::lock_guard<std::mutex> lock(sysMutex);
        crow::json::wvalue res;
        res["escalated"] = false;

        // Advance wait times
        for (auto& p : waitingQueue) {
            p->advanceWaitTime(5);
        }

        // Look for the lowest priority patient or urgent patient and crash their vitals
        for (auto it = waitingQueue.rbegin(); it != waitingQueue.rend(); ++it) {
            auto& p = *it;
            if (p->getEsiTier() >= 3) {
                // Decompensate vitals into septic shock / cardiac collapse
                try {
                    Vitals crashVitals(152, 70, 44, 82, 39.8, 34);
                    p->setVitals(crashVitals);
                    sortQueue();

                    res["escalated"] = true;
                    res["patientId"] = p->getId();
                    res["patientName"] = p->getName();
                    res["oldEsi"] = 3;
                    res["newEsi"] = p->getEsiTier();
                    res["newNews2"] = p->getNews2Score();
                    res["message"] = "ACUTE DETERIORATION: " + p->getName() + " collapsed into Septic Shock! Promoted to Rank #1!";
                    return res;
                } catch (...) {}
            }
        }

        res["message"] = "Wait times advanced. All waiting patients currently stable.";
        return res;
    }

    crow::json::wvalue getSystemStatus() {
        std::lock_guard<std::mutex> lock(sysMutex);
        crow::json::wvalue j;
        j["totalWaiting"] = (int)waitingQueue.size();

        int occBeds = 0;
        for (const auto& b : beds) if (b.isOccupied) occBeds++;
        j["occupiedBeds"] = occBeds;
        j["totalBeds"] = (int)beds.size();

        int readyDocs = 0;
        for (const auto& d : doctors) if (d.getAvailability()) readyDocs++;
        j["readyDoctors"] = readyDocs;
        j["totalDoctors"] = (int)doctors.size();

        auto now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
        std::stringstream ss;
        ss << std::put_time(std::localtime(&now), "%H:%M:%S");
        j["serverTime"] = ss.str();

        return j;
    }

    crow::json::wvalue getQueueJson() {
        std::lock_guard<std::mutex> lock(sysMutex);
        std::vector<crow::json::wvalue> list;
        int rank = 1;
        for (const auto& p : waitingQueue) {
            crow::json::wvalue pj = p->toJson();
            pj["rank"] = rank++;
            list.push_back(std::move(pj));
        }
        crow::json::wvalue res;
        res["queue"] = std::move(list);
        return res;
    }

    crow::json::wvalue getBedsJson() {
        std::lock_guard<std::mutex> lock(sysMutex);
        std::vector<crow::json::wvalue> list;
        for (const auto& b : beds) {
            list.push_back(b.toJson());
        }
        crow::json::wvalue res;
        res["beds"] = std::move(list);
        return res;
    }

    crow::json::wvalue getDoctorsJson() {
        std::lock_guard<std::mutex> lock(sysMutex);
        std::vector<crow::json::wvalue> list;
        for (const auto& d : doctors) {
            list.push_back(d.toJson());
        }
        crow::json::wvalue res;
        res["doctors"] = std::move(list);
        return res;
    }

    std::string generateAuditReport() {
        std::lock_guard<std::mutex> lock(sysMutex);
        std::ostringstream oss;
        auto now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());

        oss << "================================================================================\n";
        oss << "     HOSPITAL EMERGENCY TRIAGE & ACUITY SYSTEM - CLINICAL AUDIT REPORT          \n";
        oss << "================================================================================\n";
        oss << "Generated At: " << std::put_time(std::localtime(&now), "%Y-%m-%d %H:%M:%S") << "\n\n";

        oss << "[1] ACTIVE WAITING QUEUE (" << waitingQueue.size() << " Patients)\n";
        oss << "--------------------------------------------------------------------------------\n";
        int rank = 1;
        for (const auto& p : waitingQueue) {
            oss << "Rank #" << rank++ << " | ID: " << p->getId() << " | " << p->getName()
                << " (" << p->getAge() << "y/" << p->getGender() << ") | " << p->getCategoryTag() << "\n"
                << "   Complaint : " << p->getChiefComplaint() << "\n"
                << "   Acuity    : ESI Tier " << p->getEsiTier() << " | NEWS2 Score: " << p->getNews2Score() << "/20\n"
                << "   Vitals    : HR=" << p->getVitals().getHeartRate() << " bpm, BP="
                << p->getVitals().getSystolicBP() << "/" << p->getVitals().getDiastolicBP()
                << " mmHg, SpO2=" << p->getVitals().getSpO2() << "%, Temp=" << p->getVitals().getTemperature()
                << " C, RR=" << p->getVitals().getRespRate() << " bpm\n"
                << "   Wait Time : " << p->getWaitTime() << " mins | Preferred Bay: " << p->getPreferredWard() << "\n\n";
        }

        oss << "[2] 2D EMERGENCY ROOM BAY OCCUPANCY (7 Critical Bays)\n";
        oss << "--------------------------------------------------------------------------------\n";
        for (const auto& b : beds) {
            oss << "Bay [" << std::setw(8) << b.bedId << "] (" << b.bayType << ") : ";
            if (b.isOccupied && b.patient) {
                oss << "OCCUPIED by #" << b.patient->getId() << " " << b.patient->getName()
                    << " | Attending: " << b.assignedDoctor
                    << " | Current Bill: $" << std::fixed << std::setprecision(2) << b.patient->getBillAmount() << "\n";
                if (!b.patient->getOrderedLabs().empty()) {
                    oss << "   STAT Labs Ordered:\n";
                    for (const auto& lab : b.patient->getOrderedLabs()) {
                        oss << "     - " << lab.first << " ($" << lab.second << ")\n";
                    }
                }
            } else {
                oss << "VACANT (Ready for Admission)\n";
            }
        }
        oss << "\n";

        oss << "[3] ON-DUTY SPECIALIST ROSTER\n";
        oss << "--------------------------------------------------------------------------------\n";
        for (const auto& d : doctors) {
            oss << "ID: " << d.getId() << " | " << std::setw(18) << d.getName()
                << " | " << std::setw(18) << d.getSpecialization()
                << " | Status: " << (d.getAvailability() ? "READY" : "BUSY in " + d.getAssignedBay()) << "\n";
        }
        oss << "================================================================================\n";

        // Also write to triage_report.txt on disk
        std::ofstream out("triage_report.txt");
        if (out) {
            out << oss.str();
        }

        return oss.str();
    }
};

// Global Hospital System Instance
static HospitalSystem g_hospital;

// Helper function to serve static files
void serveFile(crow::response& res, const std::string& path, const std::string& contentType) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        res.code = 404;
        res.set_header("Content-Type", "text/plain");
        res.write("File not found: " + path);
        res.end();
        return;
    }
    std::ostringstream ss;
    ss << file.rdbuf();
    res.code = 200;
    res.set_header("Content-Type", contentType);
    res.write(ss.str());
    res.end();
}

// ============================================================================
// MAIN FUNCTION & CROW HTTP ROUTES
// ============================================================================
int run_server_app() {
#ifdef _WIN32
    // Ensure working directory is set to the folder where the executable is located
    char exePath[MAX_PATH];
    if (GetModuleFileNameA(NULL, exePath, MAX_PATH) > 0) {
        char* lastSlash = strrchr(exePath, '\\');
        if (lastSlash) {
            *lastSlash = '\0';
            SetCurrentDirectoryA(exePath);
        }
    }
#endif

    std::cout << "================================================================" << std::endl;
    std::cout << "  Hospital Emergency Triage & Acuity System - C++17 Backend Server" << std::endl;
    std::cout << "  Engine: Pure C++17 REST API (Crow + Asio)" << std::endl;
    std::cout << "================================================================" << std::endl;

    // Preload demo cases on startup
    g_hospital.loadDemoCases();

    crow::App<CorsMiddleware> app;

    // --- Static Frontend Routes ---
    CROW_ROUTE(app, "/")([](const crow::request&, crow::response& res) {
        serveFile(res, "web/index.html", "text/html");
    });

    CROW_ROUTE(app, "/style.css")([](const crow::request&, crow::response& res) {
        serveFile(res, "web/style.css", "text/css");
    });

    CROW_ROUTE(app, "/app.js")([](const crow::request&, crow::response& res) {
        serveFile(res, "web/app.js", "application/javascript");
    });

    // --- REST API Endpoints ---
    CROW_ROUTE(app, "/api/status")([]() {
        return g_hospital.getSystemStatus();
    });

    CROW_ROUTE(app, "/api/queue")([]() {
        return g_hospital.getQueueJson();
    });

    CROW_ROUTE(app, "/api/beds")([]() {
        return g_hospital.getBedsJson();
    });

    CROW_ROUTE(app, "/api/doctors")([]() {
        return g_hospital.getDoctorsJson();
    });

    // POST: Register New Patient with Dynamic Subclass Polymorphism
    CROW_ROUTE(app, "/api/register").methods(crow::HTTPMethod::Post)([](const crow::request& req, crow::response& res) {
        auto body = crow::json::load(req.body);
        if (!body) {
            res.code = 400;
            res.write("{\"error\": \"Invalid JSON\"}");
            res.end();
            return;
        }

        try {
            std::string category = body["category"].s();
            std::string name = body["name"].s();
            int age = body["age"].i();
            std::string gender = body["gender"].s();
            std::string complaint = body["complaint"].s();

            int hr = body["hr"].i();
            int sbp = body["sbp"].i();
            int dbp = body["dbp"].i();
            int spo2 = body["spo2"].i();
            double temp = body["temp"].d();
            int rr = body["rr"].i();

            Vitals vitals(hr, sbp, dbp, spo2, temp, rr);
            int id = g_hospital.getNextPatientId();
            int seq = g_hospital.getNextArrivalSeq();

            std::shared_ptr<Patient> p = nullptr;
            if (category == "Cardiac") {
                double troponin = body.has("troponin") ? double(body["troponin"].d()) : 0.0;
                bool stElev = body.has("stElevation") ? bool(body["stElevation"].b()) : false;
                p = std::make_shared<CardiacPatient>(id, name, age, gender, complaint, vitals, seq, troponin, stElev);
            } else if (category == "Trauma") {
                int gcs = body.has("gcs") ? int(body["gcs"].i()) : 15;
                bool hemorrhage = body.has("hemorrhage") ? bool(body["hemorrhage"].b()) : false;
                p = std::make_shared<TraumaPatient>(id, name, age, gender, complaint, vitals, seq, gcs, hemorrhage);
            } else if (category == "Pediatric") {
                double weight = body.has("weight") ? double(body["weight"].d()) : 15.0;
                std::string guardian = body.has("guardian") ? std::string(body["guardian"].s()) : std::string("Parent");
                p = std::make_shared<PediatricPatient>(id, name, age, gender, complaint, vitals, seq, weight, guardian);
            } else {
                p = std::make_shared<Patient>(id, name, age, gender, complaint, vitals, seq);
            }

            g_hospital.registerPatient(p);

            crow::json::wvalue reply;
            reply["success"] = true;
            reply["patient"] = p->toJson();
            res.code = 200;
            res.set_header("Content-Type", "application/json");
            res.write(reply.dump());
            res.end();
        } catch (const std::exception& e) {
            crow::json::wvalue err;
            err["success"] = false;
            err["error"] = e.what();
            res.code = 400;
            res.set_header("Content-Type", "application/json");
            res.write(err.dump());
            res.end();
        }
    });

    // POST: Dynamic Re-Triage (Inject Crash Vitals)
    CROW_ROUTE(app, "/api/retriage").methods(crow::HTTPMethod::Post)([](const crow::request& req, crow::response& res) {
        auto body = crow::json::load(req.body);
        if (!body) {
            res.code = 400;
            res.write("{\"error\": \"Invalid JSON\"}");
            res.end();
            return;
        }

        try {
            int patientId = body["patientId"].i();
            int hr = body["hr"].i();
            int sbp = body["sbp"].i();
            int dbp = body["dbp"].i();
            int spo2 = body["spo2"].i();
            double temp = body["temp"].d();
            int rr = body["rr"].i();

            Vitals newVitals(hr, sbp, dbp, spo2, temp, rr);
            bool ok = g_hospital.retriagePatient(patientId, newVitals);

            crow::json::wvalue reply;
            reply["success"] = ok;
            if (ok) reply["message"] = "Patient re-triaged successfully. Queue updated.";
            else reply["error"] = "Patient ID not found.";
            res.code = ok ? 200 : 404;
            res.set_header("Content-Type", "application/json");
            res.write(reply.dump());
            res.end();
        } catch (const std::exception& e) {
            crow::json::wvalue err;
            err["success"] = false;
            err["error"] = e.what();
            res.code = 400;
            res.set_header("Content-Type", "application/json");
            res.write(err.dump());
            res.end();
        }
    });

    // POST: Admit Patient to 2D Bay
    CROW_ROUTE(app, "/api/admit").methods(crow::HTTPMethod::Post)([](const crow::request& req, crow::response& res) {
        auto body = crow::json::load(req.body);
        if (!body) {
            res.code = 400;
            res.write("{\"error\": \"Invalid JSON\"}");
            res.end();
            return;
        }

        if (body.has("autoRank1") && body["autoRank1"].b()) {
            auto result = g_hospital.autoAdmitRank1();
            crow::json::wvalue reply;
            reply["success"] = result.first;
            reply["message"] = result.second;
            res.code = result.first ? 200 : 400;
            res.set_header("Content-Type", "application/json");
            res.write(reply.dump());
            res.end();
            return;
        }

        int patientId = body["patientId"].i();
        std::string bedId = body["bedId"].s();
        std::string docName = body.has("doctor") ? std::string(body["doctor"].s()) : std::string("");

        bool ok = g_hospital.admitPatient(patientId, bedId, docName);
        crow::json::wvalue reply;
        reply["success"] = ok;
        if (ok) reply["message"] = "Patient admitted into " + bedId;
        else reply["error"] = "Bed occupied or patient not in queue.";
        res.code = ok ? 200 : 400;
        res.set_header("Content-Type", "application/json");
        res.write(reply.dump());
        res.end();
    });

    // POST: Order STAT Lab Test
    CROW_ROUTE(app, "/api/order-lab").methods(crow::HTTPMethod::Post)([](const crow::request& req, crow::response& res) {
        auto body = crow::json::load(req.body);
        if (!body) {
            res.code = 400;
            res.write("{\"error\": \"Invalid JSON\"}");
            res.end();
            return;
        }

        std::string bedId = body["bedId"].s();
        std::string test = body["test"].s();
        double cost = body["cost"].d();

        bool ok = g_hospital.orderLab(bedId, test, cost);
        crow::json::wvalue reply;
        reply["success"] = ok;
        if (ok) reply["message"] = "STAT Lab (" + test + ") added to " + bedId;
        else reply["error"] = "Bay is not currently occupied.";
        res.code = ok ? 200 : 400;
        res.set_header("Content-Type", "application/json");
        res.write(reply.dump());
        res.end();
    });

    // POST: Discharge Patient from 2D Bay
    CROW_ROUTE(app, "/api/discharge").methods(crow::HTTPMethod::Post)([](const crow::request& req, crow::response& res) {
        auto body = crow::json::load(req.body);
        if (!body) {
            res.code = 400;
            res.write("{\"error\": \"Invalid JSON\"}");
            res.end();
            return;
        }

        std::string bedId = body["bedId"].s();
        auto result = g_hospital.dischargePatient(bedId);
        res.code = 200;
        res.set_header("Content-Type", "application/json");
        res.write(result.dump());
        res.end();
    });

    // POST: Load Demo Cases
    CROW_ROUTE(app, "/api/demo").methods(crow::HTTPMethod::Post)([]() {
        g_hospital.loadDemoCases();
        crow::json::wvalue res;
        res["success"] = true;
        res["message"] = "Loaded 5 benchmark clinical demo cases.";
        return res;
    });

    // POST: Simulate Patient Deterioration (Live Decompensation)
    CROW_ROUTE(app, "/api/simulate-deterioration").methods(crow::HTTPMethod::Post)([]() {
        return g_hospital.simulateDeterioration();
    });

    // GET: Export Full Clinical Audit Report
    CROW_ROUTE(app, "/api/audit-report")([]() {
        std::string report = g_hospital.generateAuditReport();
        crow::json::wvalue res;
        res["success"] = true;
        res["report"] = report;
        return res;
    });

    std::cout << "[INFO] Hospital Emergency Triage Web Command Center ready!" << std::endl;
    std::cout << "[INFO] Listening on http://localhost:8080" << std::endl;

#ifdef _WIN32
    // Launch browser in a background thread once server starts listening
    std::thread([]() {
        std::this_thread::sleep_for(std::chrono::milliseconds(300));
        ShellExecuteA(NULL, "open", "http://localhost:8080", NULL, NULL, SW_SHOWNORMAL);
    }).detach();
#endif

    try {
        // Start Crow Web Server on port 8080
        app.port(8080).multithreaded().run();
    } catch (...) {
        // If already running on port 8080, the browser already opened to it
    }

    return 0;
}

int main() {
    return run_server_app();
}

#ifdef _WIN32
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {
    return run_server_app();
}
#endif
