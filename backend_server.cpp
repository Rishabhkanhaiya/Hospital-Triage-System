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
#include <cmath>
#include <set>
#include <map>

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
// PART 2: CLINICAL STRUCTURES (Protocols, Pharmacology & Trends)
// ============================================================================
struct ClinicalMilestone {
    int id;
    std::string title;
    std::string guideline;
    bool completed;
    std::string timeCompleted;

    crow::json::wvalue toJson() const {
        crow::json::wvalue j;
        j["id"] = id;
        j["title"] = title;
        j["guideline"] = guideline;
        j["completed"] = completed;
        j["timeCompleted"] = timeCompleted;
        return j;
    }
};

struct EmergencyDrug {
    std::string name;
    std::string indication;
    double calculatedDose;
    std::string unit;
    std::string route;
    std::string instructions;

    crow::json::wvalue toJson() const {
        crow::json::wvalue j;
        j["name"] = name;
        j["indication"] = indication;
        j["calculatedDose"] = calculatedDose;
        j["unit"] = unit;
        j["route"] = route;
        j["instructions"] = instructions;
        return j;
    }
};

struct VitalsTrend {
    int offsetMinutes;
    int hr;
    int sbp;
    int spo2;
    int rr;

    crow::json::wvalue toJson() const {
        crow::json::wvalue j;
        j["offsetMinutes"] = offsetMinutes;
        j["hr"] = hr;
        j["sbp"] = sbp;
        j["spo2"] = spo2;
        j["rr"] = rr;
        return j;
    }
};

// ============================================================================
// PART 3: VITAL SIGNS CLASS (Encapsulation & NEWS2 Scoring)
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
// PART 4: PERSON ABSTRACT BASE CLASS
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
// PART 5: DOCTOR CLASS (Derived from Person - Shifts & Work Hours)
// ============================================================================
class Doctor : public Person {
private:
    std::string specialization;
    std::string department;
    std::string shift;          // e.g. "Morning (08:00 - 16:00)"
    std::string workingHours;   // e.g. "08:00 - 16:00"
    std::string phoneExtension; // e.g. "Ext. 4011"
    int floorAssignment;        // e.g. 1
    bool isAvailable;
    std::string assignedBay;

public:
    Doctor(int id, std::string name, int age, std::string gender, std::string spec,
           std::string dept = "Emergency Medicine", std::string s = "Morning Shift (08:00 - 16:00)",
           std::string hours = "08:00 - 16:00", std::string ext = "Ext. 4010", int flr = 0)
        : Person(id, name, age, gender), specialization(spec), department(dept),
          shift(s), workingHours(hours), phoneExtension(ext), floorAssignment(flr),
          isAvailable(true), assignedBay("None") {}

    std::string getSpecialization() const { return specialization; }
    std::string getDepartment() const { return department; }
    std::string getShift() const { return shift; }
    std::string getWorkingHours() const { return workingHours; }
    std::string getPhoneExtension() const { return phoneExtension; }
    int getFloorAssignment() const { return floorAssignment; }
    bool getAvailability() const { return isAvailable; }
    std::string getAssignedBay() const { return assignedBay; }

    void setShift(const std::string& newShift, const std::string& newHours) {
        shift = newShift;
        workingHours = newHours;
    }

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
        return name + " (" + specialization + " | " + department + ") Shift: " + shift + " - Status: " + (isAvailable ? "Ready" : "Assigned to " + assignedBay);
    }

    crow::json::wvalue toJson() const override {
        crow::json::wvalue j;
        j["id"] = id;
        j["name"] = name;
        j["age"] = age;
        j["gender"] = gender;
        j["specialization"] = specialization;
        j["department"] = department;
        j["shift"] = shift;
        j["workingHours"] = workingHours;
        j["phoneExtension"] = phoneExtension;
        j["floor"] = floorAssignment;
        j["isAvailable"] = isAvailable;
        j["assignedBay"] = assignedBay;
        return j;
    }
};

// ============================================================================
// PART 6: PATIENT BASE CLASS & DERIVED SUBCLASSES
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
    std::string triageTag;   // START Triage Tag (RED, YELLOW, GREEN, BLACK)
    std::vector<ClinicalMilestone> careProtocols;
    std::vector<VitalsTrend> vitalsTrends;

public:
    Patient(int id, std::string name, int age, std::string gender,
            std::string complaint, const Vitals& v, int arrivalOrder, std::string tag = "STANDARD")
        : Person(id, name, age, gender), chiefComplaint(complaint),
          esiTier(3), vitals(v), news2Score(0), assignedBay("Waiting Queue"),
          assignedDoctor("Unassigned"), billAmount(250.0), arrivalSeq(arrivalOrder),
          waitTimeMinutes(0), triageTag(tag) {
        recalculateAcuity();
        initClinicalProtocols();
        generateVitalsTrendHistory();
    }

    virtual ~Patient() = default;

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
        generateVitalsTrendHistory();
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
    std::string getTriageTag() const { return triageTag; }

    void setAssignedBay(const std::string& bay) { assignedBay = bay; }
    void setAssignedDoctor(const std::string& doc) { assignedDoctor = doc; }
    void setTriageTag(const std::string& tag) { triageTag = tag; }

    void addLabOrder(const std::string& labName, double cost) {
        orderedLabs.push_back({labName, cost});
        billAmount += cost;
    }

    const std::vector<std::pair<std::string, double>>& getOrderedLabs() const { return orderedLabs; }

    virtual std::string getPreferredWard() const { return "OBSERVATION"; }
    std::string getCategoryTag() const override { return "General Medicine"; }

    virtual double calculateMortalityRisk() const {
        double risk = (news2Score * 3.8) + (age > 65 ? 8.5 : 2.0);
        if (vitals.getSpO2() < 90) risk += 12.0;
        if (vitals.getSystolicBP() < 85) risk += 15.0;
        return std::min(94.5, std::max(1.2, risk));
    }

    virtual std::string getClinicalTrajectory() const {
        if (news2Score >= 7 || vitals.getSpO2() <= 88) return "CRITICAL DECOMPENSATION (High Crash Risk)";
        if (news2Score >= 5) return "UNSTABLE (Guarded Prognosis)";
        if (news2Score >= 3) return "MONITORING (Subacute Trend)";
        return "STABLE PHYSIOLOGY (Low Risk)";
    }

    virtual void initClinicalProtocols() {
        careProtocols.clear();
        careProtocols.push_back({1, "Surviving Sepsis: STAT Serum Lactate & Venous Blood Gas", "SSC 1-Hour Bundle", true, "10m ago"});
        careProtocols.push_back({2, "Obtain Blood Cultures x2 Prior to Antimicrobial Therapy", "SSC Guideline", true, "8m ago"});
        careProtocols.push_back({3, "Administer Broad-Spectrum IV Antibiotics (Piperacillin-Tazobactam)", "SSC Class I", false, ""});
        careProtocols.push_back({4, "Rapid Crystalloid Infusion (30 mL/kg for MAP >= 65 mmHg)", "Fluid Protocol", false, ""});
        careProtocols.push_back({5, "Repeat Serum Lactate within 2-4 Hours to Assess Clearance", "SSC Guideline", false, ""});
    }

    virtual std::vector<EmergencyDrug> getEmergencyDrugPlan() const {
        std::vector<EmergencyDrug> drugs;
        drugs.push_back({"Piperacillin-Tazobactam", "Broad-Spectrum Sepsis Coverage", 4.5, "g", "IV Infusion", "Infuse in 100 mL Normal Saline over 30 min"});
        drugs.push_back({"Normal Saline 0.9%", "Volume Resuscitation Fluid", 2000, "mL", "IV Rapid Bolus", "Administer via 18G large-bore peripheral line"});
        drugs.push_back({"Ondansetron", "Anti-Emetic Prophylaxis", 4.0, "mg", "IV Slow Push", "Push over 2-3 minutes"});
        drugs.push_back({"Morphine Sulfate", "Acute Analgesia", 4.0, "mg", "IV Titration", "Slow IV push with continuous respiratory monitoring"});
        return drugs;
    }

    void generateVitalsTrendHistory() {
        vitalsTrends.clear();
        int baseHr = vitals.getHeartRate();
        int baseSbp = vitals.getSystolicBP();
        int baseSpo2 = vitals.getSpO2();
        int baseRr = vitals.getRespRate();

        // 5 past history checkpoints (-20m, -15m, -10m, -5m, Current)
        vitalsTrends.push_back({-20, std::max(40, baseHr - 14), std::min(180, baseSbp + 12), std::min(100, baseSpo2 + 4), std::max(12, baseRr - 4)});
        vitalsTrends.push_back({-15, std::max(40, baseHr - 9), std::min(180, baseSbp + 8), std::min(100, baseSpo2 + 3), std::max(12, baseRr - 3)});
        vitalsTrends.push_back({-10, std::max(40, baseHr - 4), std::min(180, baseSbp + 4), std::min(100, baseSpo2 + 1), std::max(12, baseRr - 1)});
        vitalsTrends.push_back({-5, std::max(40, baseHr - 2), std::min(180, baseSbp + 1), std::min(100, baseSpo2), baseRr});
        vitalsTrends.push_back({0, baseHr, baseSbp, baseSpo2, baseRr});
    }

    bool toggleProtocolMilestone(int milestoneId) {
        for (auto& m : careProtocols) {
            if (m.id == milestoneId) {
                m.completed = !m.completed;
                if (m.completed) m.timeCompleted = "Just now";
                else m.timeCompleted = "";
                return true;
            }
        }
        return false;
    }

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
        j["triageTag"] = triageTag;
        j["mortalityRisk"] = calculateMortalityRisk();
        j["trajectory"] = getClinicalTrajectory();
        j["vitals"] = vitals.toJson();

        // Labs
        std::vector<crow::json::wvalue> labsJson;
        for (const auto& lab : orderedLabs) {
            crow::json::wvalue l;
            l["test"] = lab.first;
            l["cost"] = lab.second;
            labsJson.push_back(std::move(l));
        }
        j["orderedLabs"] = std::move(labsJson);

        // Protocols
        std::vector<crow::json::wvalue> protoJson;
        for (const auto& proto : careProtocols) {
            protoJson.push_back(proto.toJson());
        }
        j["protocols"] = std::move(protoJson);

        // Emergency Drugs
        std::vector<crow::json::wvalue> drugJson;
        for (const auto& drug : getEmergencyDrugPlan()) {
            drugJson.push_back(drug.toJson());
        }
        j["drugs"] = std::move(drugJson);

        // Vitals Trends
        std::vector<crow::json::wvalue> trendJson;
        for (const auto& t : vitalsTrends) {
            trendJson.push_back(t.toJson());
        }
        j["trends"] = std::move(trendJson);

        return j;
    }
};

// ============================================================================
// Derived: Cardiac Patient (AHA STEMI Protocols & Anticoagulant Dosing)
// ============================================================================
class CardiacPatient : public Patient {
private:
    double troponinLevel;
    bool stElevation;

public:
    CardiacPatient(int id, std::string name, int age, std::string gender,
                   std::string complaint, const Vitals& v, int arrivalOrder,
                   double trop, bool stElev, std::string tag = "STANDARD")
        : Patient(id, name, age, gender, complaint, v, arrivalOrder, tag),
          troponinLevel(trop), stElevation(stElev) {
        recalculateAcuity();
        initClinicalProtocols();
    }

    double getTroponinLevel() const { return troponinLevel; }
    bool hasSTElevation() const { return stElevation; }

    void recalculateAcuity() override {
        Patient::recalculateAcuity();
        if (stElevation || troponinLevel >= 0.04) {
            esiTier = 1;
        } else if (troponinLevel > 0.01 && esiTier > 2) {
            esiTier = 2;
        }
    }

    std::string getPreferredWard() const override { return "ICU"; }
    std::string getCategoryTag() const override { return "Cardiology"; }

    double calculateMortalityRisk() const override {
        double r = Patient::calculateMortalityRisk();
        if (stElevation) r += 28.5; // STEMI significantly elevates acute 30-day mortality
        if (troponinLevel > 0.10) r += 14.0;
        return std::min(96.0, r);
    }

    std::string getClinicalTrajectory() const override {
        if (stElevation) return "ACUTE TRANSMURAL ISCHEMIA (Cath Lab Emergent)";
        if (troponinLevel > 0.04) return "NON-STEMI MYOCARDIAL INJURY (High Risk)";
        return "ACUTE CORONARY SYNDROME RULE-OUT";
    }

    void initClinicalProtocols() override {
        careProtocols.clear();
        careProtocols.push_back({101, "STAT 12-Lead Electrocardiogram (<10 min from arrival)", "AHA / ACC Class I", true, "4m ago"});
        careProtocols.push_back({102, "Dual Antiplatelet Therapy (Aspirin 325 mg + Clopidogrel 300 mg)", "AHA Guideline", true, "2m ago"});
        careProtocols.push_back({103, "Unfractionated Heparin Anticoagulation Bolus (60 U/kg IV)", "Antithrombotic Protocol", false, ""});
        careProtocols.push_back({104, "High-Sensitivity Cardiac Troponin-I Serial Biomarker Run", "Biomarker Guideline", false, ""});
        careProtocols.push_back({105, "Cardiac Catheterization Laboratory Emergent Activation (Door-to-Balloon < 90m)", "AHA STEMI Mandate", stElevation, stElevation ? "Triggered" : ""});
    }

    std::vector<EmergencyDrug> getEmergencyDrugPlan() const override {
        std::vector<EmergencyDrug> drugs;
        drugs.push_back({"Aspirin (Chewable)", "Platelet Cyclooxygenase-1 Inhibition", 325, "mg", "Oral (Chewed)", "Give immediately non-enteric coated"});
        drugs.push_back({"Clopidogrel (Plavix)", "P2Y12 Platelet Receptor Inhibitor", 300, "mg", "Oral Loading", "Administer with Aspirin for DAPT"});
        drugs.push_back({"Heparin Bolus", "Thrombin & Factor Xa Inhibition", 4000, "Units", "IV Bolus", "Give 60 Units/kg (Max 4000 Units) followed by 12 U/kg/hr infusion"});
        drugs.push_back({"Nitroglycerin Sublingual", "Coronary Vasodilation / Preload Reduction", 0.4, "mg", "Sublingual Tab", "1 tab q5min max 3 doses if SBP > 100 mmHg"});
        drugs.push_back({"Metoprolol Tartrate", "Cardioprotective Beta-Blockade", 5.0, "mg", "IV Slow Push", "Give 5 mg IV over 2 min if hemodynamically stable"});
        return drugs;
    }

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

// ============================================================================
// Derived: Trauma Patient (ATLS Primary Survey & Massive Transfusion MTP)
// ============================================================================
class TraumaPatient : public Patient {
private:
    int gcsScore;           // Glasgow Coma Scale (3-15)
    bool activeHemorrhage;

public:
    TraumaPatient(int id, std::string name, int age, std::string gender,
                  std::string complaint, const Vitals& v, int arrivalOrder,
                  int gcs, bool hemorrhage, std::string tag = "STANDARD")
        : Patient(id, name, age, gender, complaint, v, arrivalOrder, tag),
          gcsScore(gcs), activeHemorrhage(hemorrhage) {
        recalculateAcuity();
        initClinicalProtocols();
    }

    int getGCS() const { return gcsScore; }
    bool hasActiveHemorrhage() const { return activeHemorrhage; }

    void recalculateAcuity() override {
        Patient::recalculateAcuity();
        if (activeHemorrhage || gcsScore <= 8) {
            esiTier = 1;
        } else if (gcsScore <= 12 && esiTier > 2) {
            esiTier = 2;
        }
    }

    std::string getPreferredWard() const override { return "TRAUMA"; }
    std::string getCategoryTag() const override { return "Trauma Surgery"; }

    double calculateMortalityRisk() const override {
        double r = Patient::calculateMortalityRisk();
        if (gcsScore <= 8) r += 32.0; // Severe Traumatic Brain Injury
        if (activeHemorrhage) r += 26.0;
        return std::min(98.0, r);
    }

    std::string getClinicalTrajectory() const override {
        if (activeHemorrhage && vitals.getSystolicBP() < 90) return "HEMORRHAGIC CLASS IV SHOCK (Exsanguination Risk)";
        if (gcsScore <= 8) return "SEVERE TRAUMATIC BRAIN INJURY (Immediate Intubation)";
        return "POLYTRAUMA STABILIZATION PHASE";
    }

    void initClinicalProtocols() override {
        careProtocols.clear();
        careProtocols.push_back({201, "ATLS Primary Survey: Airway with Rigid C-Spine In-Line Stabilization", "ATLS Protocol", true, "5m ago"});
        careProtocols.push_back({202, "Assess Bilateral Breath Sounds / Needle Thoracostomy for Tension Pneumothorax", "ATLS Level 1", true, "3m ago"});
        careProtocols.push_back({203, "Direct Pressure / Combat Tourniquet Application for Exsanguinating Bleed", "Stop The Bleed", activeHemorrhage, activeHemorrhage ? "Applied" : "N/A"});
        careProtocols.push_back({204, "Activate Massive Transfusion Protocol (MTP 1:1:1 PRBC:FFP:Platelets)", "Trauma Resuscitation", activeHemorrhage, ""});
        careProtocols.push_back({205, "Emergent Whole-Body Trauma CT Pan-Scan (Head, Cervical, Chest, Pelvis)", "ACR Appropriateness", false, ""});
    }

    std::vector<EmergencyDrug> getEmergencyDrugPlan() const override {
        std::vector<EmergencyDrug> drugs;
        drugs.push_back({"Tranexamic Acid (TXA)", "Anti-Fibrinolytic Hemorrhage Control", 1000, "mg", "IV Infusion", "Give 1 g IV over 10 min within 3 hrs of injury (CRASH-2)"});
        drugs.push_back({"Fentanyl Citrate", "Rapid Synthetic Opioid Analgesia", 75, "mcg", "IV Push", "1-1.5 mcg/kg slow push over 2 min"});
        drugs.push_back({"Cefazolin", "Open Fracture Surgical Prophylaxis", 2000, "mg", "IV Piggyback", "Infuse in 100 mL D5W over 20 min"});
        drugs.push_back({"Tetanus Toxoid Adsorbed", "Tetanus Wound Prophylaxis", 0.5, "mL", "Intramuscular", "Inject in deltoid muscle"});
        drugs.push_back({"Uncrossmatched O-Neg PRBC", "Emergency Hemorrhagic Resuscitation", 2, "Units", "Rapid Blood Infuser", "Warm blood through Belmont rapid infuser"});
        return drugs;
    }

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

// ============================================================================
// Derived: Pediatric Patient (PALS & Broselow Weight-Adjusted Pharmacology)
// ============================================================================
class PediatricPatient : public Patient {
private:
    double weightKg;
    std::string guardianName;

public:
    PediatricPatient(int id, std::string name, int age, std::string gender,
                     std::string complaint, const Vitals& v, int arrivalOrder,
                     double weight, std::string guardian, std::string tag = "STANDARD")
        : Patient(id, name, age, gender, complaint, v, arrivalOrder, tag),
          weightKg(weight), guardianName(guardian) {
        recalculateAcuity();
        initClinicalProtocols();
    }

    double getWeightKg() const { return weightKg; }
    std::string getGuardianName() const { return guardianName; }

    void recalculateAcuity() override {
        Patient::recalculateAcuity();
        if (age < 2 && vitals.getTemperature() >= 39.0 && esiTier > 2) {
            esiTier = 2;
        }
        if (vitals.getSpO2() <= 92 && esiTier > 1) {
            esiTier = 1;
        }
    }

    std::string getPreferredWard() const override { return "PEDIATRICS"; }
    std::string getCategoryTag() const override { return "Pediatrics"; }

    double calculateMortalityRisk() const override {
        double r = (news2Score * 3.2);
        if (vitals.getSpO2() <= 89) r += 18.0;
        if (vitals.getTemperature() >= 39.5) r += 8.0;
        return std::min(88.0, std::max(0.8, r));
    }

    std::string getClinicalTrajectory() const override {
        if (vitals.getSpO2() <= 90) return "ACUTE PEDIATRIC RESPIRATORY DISTRESS (Impending Failure)";
        if (vitals.getTemperature() >= 39.5) return "FEBRILE STATUS (Risk of Convulsion / Sepsis)";
        return "PEDIATRIC OBSERVATION TREND";
    }

    void initClinicalProtocols() override {
        careProtocols.clear();
        careProtocols.push_back({301, "Pediatric Assessment Triangle (Appearance, Breathing, Circulation)", "PALS Standard", true, "6m ago"});
        careProtocols.push_back({302, "Humidified High-Flow Oxygen via Pediatric Non-Rebreather Mask", "PALS Respiratory", true, "4m ago"});
        careProtocols.push_back({303, "Broselow Pediatric Tape Weight & Equipment Sizing Calibration", "Broselow Protocol", true, "2m ago"});
        careProtocols.push_back({304, "Weight-Adjusted Racemic Epinephrine Nebulization for Subglottic Edema", "Pediatric Croup Bundle", false, ""});
        careProtocols.push_back({305, "Pediatric Intensive Care Unit (PICU) Rapid Specialist Evaluation", "PICU Consult", false, ""});
    }

    std::vector<EmergencyDrug> getEmergencyDrugPlan() const override {
        std::vector<EmergencyDrug> drugs;
        // Broselow weight calculations
        double epiDose = std::round((weightKg * 0.01) * 100.0) / 100.0;
        double fluidBolus = std::round(weightKg * 20.0);
        double paracetamolDose = std::round(weightKg * 15.0);
        double ceftriaxoneDose = std::round(weightKg * 50.0);

        drugs.push_back({"Epinephrine (1:10,000)", "Anaphylaxis / Pediatric Arrest (0.01 mg/kg)", epiDose, "mg", "IV / IO Rapid", "Concentration 0.1 mg/mL. Flush with 5 mL NS"});
        drugs.push_back({"Normal Saline 0.9% Bolus", "Pediatric Resuscitation Fluid (20 mL/kg)", fluidBolus, "mL", "IV Rapid Infusion", "Push over 10-15 min using push-pull syringe technique"});
        drugs.push_back({"Acetaminophen / Paracetamol", "Pediatric Antipyretic (15 mg/kg)", paracetamolDose, "mg", "Oral Suspension", "120 mg/5 mL suspension"});
        drugs.push_back({"Ceftriaxone", "Pediatric Meningitis / Sepsis (50 mg/kg)", ceftriaxoneDose, "mg", "IV Infusion", "Infuse in 50 mL D5W over 30 min"});
        drugs.push_back({"Racemic Epinephrine 2.25%", "Subglottic Stridor Nebulization", 0.5, "mL", "Aerosolized Nebulizer", "Dilute in 3 mL NS, deliver with 6-8 L/min O2"});
        return drugs;
    }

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
// Derived: Neurology Patient (Acute Stroke & NIHSS Protocol)
// ============================================================================
class NeurologyPatient : public Patient {
private:
    int nihssScore;         // NIH Stroke Scale (0-42)
    int symptomOnsetMinutes;// Golden window < 270 mins (4.5 hours) for tPA
    bool tpaEligible;

public:
    NeurologyPatient(int id, std::string name, int age, std::string gender,
                     std::string complaint, const Vitals& v, int arrivalOrder,
                     int nihss, int onsetMins, std::string tag = "STANDARD")
        : Patient(id, name, age, gender, complaint, v, arrivalOrder, tag),
          nihssScore(nihss), symptomOnsetMinutes(onsetMins) {
        tpaEligible = (symptomOnsetMinutes <= 270 && vitals.getSystolicBP() < 185);
        recalculateAcuity();
        initClinicalProtocols();
    }

    int getNIHSS() const { return nihssScore; }
    int getSymptomOnset() const { return symptomOnsetMinutes; }
    bool isTpaEligible() const { return tpaEligible; }

    void recalculateAcuity() override {
        Patient::recalculateAcuity();
        if (nihssScore >= 16 || (tpaEligible && symptomOnsetMinutes <= 180)) {
            esiTier = 1; // Immediate Code Stroke
        } else if (nihssScore >= 6) {
            esiTier = 2; // Emergent
        }
    }

    std::string getPreferredWard() const override { return "NEURO"; }
    std::string getCategoryTag() const override { return "Neurology & Stroke"; }

    double calculateMortalityRisk() const override {
        double r = (nihssScore * 2.2) + (age > 65 ? 12.0 : 4.0);
        if (vitals.getSystolicBP() >= 200) r += 16.0;
        return std::min(95.0, r);
    }

    std::string getClinicalTrajectory() const override {
        if (tpaEligible) return "ACUTE ISCHEMIC STROKE (tPA Reperfusion Candidate)";
        if (nihssScore >= 20) return "MASSIVE CEREBRAL INFARCT (Impending Herniation)";
        return "SUBACUTE NEUROLOGICAL DEFICIT";
    }

    void initClinicalProtocols() override {
        careProtocols.clear();
        careProtocols.push_back({401, "STAT Non-Contrast Brain CT / CT Angiogram (Door-to-Image < 20 min)", "AHA/ASA Stroke Mandate", true, "12m ago"});
        careProtocols.push_back({402, "Point-of-Care Blood Glucose & International Normalized Ratio (INR)", "Exclusion Protocol", true, "9m ago"});
        careProtocols.push_back({403, "IV Alteplase (rtPA 0.9 mg/kg) Thrombolytic Infusion (Door-to-Needle < 60 min)", "tPA Protocol", tpaEligible, tpaEligible ? "Screened Eligible" : "Ineligible"});
        careProtocols.push_back({404, "Target SBP < 180 mmHg with IV Labetalol or Nicardipine Titration", "Hemodynamic Guard", true, "5m ago"});
        careProtocols.push_back({405, "Neuro-Interventional Mechanical Thrombectomy Alert (LVO Candidate)", "Endovascular Bundle", nihssScore >= 10, ""});
    }

    std::vector<EmergencyDrug> getEmergencyDrugPlan() const override {
        std::vector<EmergencyDrug> drugs;
        drugs.push_back({"Alteplase (rtPA)", "Fibrinolytic Thrombolysis (0.9 mg/kg)", 65.0, "mg", "IV Infusion", "10% given as initial IV bolus over 1 min; remaining 90% infused over 60 min"});
        drugs.push_back({"Labetalol Hydrochloride", "Alpha/Beta Adrenergic Antagonist", 20, "mg", "IV Slow Push", "Slow IV push over 2 min to maintain SBP < 185 mmHg before tPA"});
        drugs.push_back({"Mannitol 20%", "Osmotic Diuretic for Cerebral Edema", 100, "g", "IV Piggyback", "0.5-1.0 g/kg infused over 20-30 min for increased ICP"});
        drugs.push_back({"Levetiracetam (Keppra)", "Broad-Spectrum Anticonvulsant", 1500, "mg", "IV Piggyback", "Infuse in 100 mL NS over 15 min for post-stroke seizure prophylaxis"});
        return drugs;
    }

    std::string getClinicalSummary() const override {
        return Patient::getClinicalSummary() + " [Stroke: NIHSS=" + std::to_string(nihssScore) + " Onset=" + std::to_string(symptomOnsetMinutes) + "m " + (tpaEligible ? "tPA-Eligible" : "") + "]";
    }

    crow::json::wvalue toJson() const override {
        crow::json::wvalue j = Patient::toJson();
        j["nihssScore"] = nihssScore;
        j["symptomOnsetMinutes"] = symptomOnsetMinutes;
        j["tpaEligible"] = tpaEligible;
        return j;
    }
};

// ============================================================================
// Derived: Respiratory Patient (Pulmonology, ARDS & Status Asthmaticus)
// ============================================================================
class RespiratoryPatient : public Patient {
private:
    int peakFlowPercent;    // % of predicted peak expiratory flow
    bool severeStridorWheeze;

public:
    RespiratoryPatient(int id, std::string name, int age, std::string gender,
                        std::string complaint, const Vitals& v, int arrivalOrder,
                        int peakFlow, bool wheeze, std::string tag = "STANDARD")
        : Patient(id, name, age, gender, complaint, v, arrivalOrder, tag),
          peakFlowPercent(peakFlow), severeStridorWheeze(wheeze) {
        recalculateAcuity();
        initClinicalProtocols();
    }

    int getPeakFlow() const { return peakFlowPercent; }
    bool hasSevereWheeze() const { return severeStridorWheeze; }

    void recalculateAcuity() override {
        Patient::recalculateAcuity();
        if (vitals.getSpO2() <= 85 || peakFlowPercent <= 30 || vitals.getRespRate() >= 36) {
            esiTier = 1; // Impending Respiratory Arrest
        } else if (vitals.getSpO2() <= 91 || peakFlowPercent <= 50) {
            esiTier = 2; // Severe Acute Asthma / COPD
        }
    }

    std::string getPreferredWard() const override { return "ICU"; }
    std::string getCategoryTag() const override { return "Pulmonology & Respiratory"; }

    double calculateMortalityRisk() const override {
        double r = (news2Score * 3.5);
        if (vitals.getSpO2() <= 85) r += 28.0;
        if (peakFlowPercent <= 30) r += 20.0;
        return std::min(96.0, r);
    }

    std::string getClinicalTrajectory() const override {
        if (vitals.getSpO2() <= 86) return "IMPENDING RESPIRATORY FAILURE (BiPAP / RSI Alert)";
        if (peakFlowPercent <= 40) return "STATUS ASTHMATICUS (Intensive Bronchodilator Nebulization)";
        return "BRONCHOSPASM CRISIS (Stabilizing)";
    }

    void initClinicalProtocols() override {
        careProtocols.clear();
        careProtocols.push_back({501, "Continuous High-Flow Humidified Oxygen (Target SpO2 93-95%)", "BTS Guideline", true, "10m ago"});
        careProtocols.push_back({502, "Continuous Back-to-Back Nebulized Albuterol + Ipratropium Bromide", "GINA Protocol", true, "6m ago"});
        careProtocols.push_back({503, "Systemic Corticosteroid Therapy (Methylprednisolone 125 mg IV)", "Anti-Inflammatory", true, "3m ago"});
        careProtocols.push_back({504, "STAT Arterial Blood Gas (ABG) for Hypercapnic Acidosis Evaluation", "Acid-Base Protocol", false, ""});
        careProtocols.push_back({505, "Magnesium Sulfate 2.0 g IV Infusion over 20 min for Refractory Bronchospasm", "Severe Asthma Bundle", false, ""});
    }

    std::vector<EmergencyDrug> getEmergencyDrugPlan() const override {
        std::vector<EmergencyDrug> drugs;
        drugs.push_back({"Albuterol + Ipratropium (DuoNeb)", "Beta-2 Agonist + Anticholinergic Bronchodilator", 3.0, "mL", "Aerosol Nebulizer", "Deliver with 6-8 L/min oxygen flow continuously"});
        drugs.push_back({"Methylprednisolone", "Glucocorticoid Anti-Inflammatory", 125, "mg", "IV Slow Push", "Infuse slow push over 3-5 min to prevent bronchoconstriction rebound"});
        drugs.push_back({"Magnesium Sulfate", "Bronchial Smooth Muscle Relaxant", 2.0, "g", "IV Piggyback", "Infuse in 100 mL D5W over 20 min"});
        drugs.push_back({"Terbutaline Sulfate", "Subcutaneous Beta-2 Agonist", 0.25, "mg", "Subcutaneous", "Inject into deltoid muscle if nebulization compromised"});
        return drugs;
    }

    std::string getClinicalSummary() const override {
        return Patient::getClinicalSummary() + " [Pulmo: PeakFlow=" + std::to_string(peakFlowPercent) + "% " + (severeStridorWheeze ? "Severe Wheeze" : "") + "]";
    }

    crow::json::wvalue toJson() const override {
        crow::json::wvalue j = Patient::toJson();
        j["peakFlowPercent"] = peakFlowPercent;
        j["severeStridorWheeze"] = severeStridorWheeze;
        return j;
    }
};

// ============================================================================
// PART 7: BED & HOSPITAL FLOOR INFRASTRUCTURE
// ============================================================================
struct Bed {
    std::string bedId;      // e.g. "TRAUMA-1", "ICU-1", "PICU-1", "STROKE-1", "OBS-1"
    std::string bayType;    // "TRAUMA", "ICU", "PEDIATRICS", "NEURO", "OBS"
    int floorNumber;        // 0, 1, 2, 3, 4
    std::string sectionName;// "Trauma Resuscitation Suite", "Cardiac Intensive Care", etc.
    std::string cabinType;  // "Critical Resus Bay", "Invasive Hemodynamic ICU", etc.
    bool isOccupied;
    std::shared_ptr<Patient> patient;
    std::string assignedDoctor;
    bool underMaintenance;

    crow::json::wvalue toJson() const {
        crow::json::wvalue j;
        j["bedId"] = bedId;
        j["bayType"] = bayType;
        j["floor"] = floorNumber;
        j["section"] = sectionName;
        j["cabinType"] = cabinType;
        j["isOccupied"] = isOccupied;
        j["underMaintenance"] = underMaintenance;
        j["assignedDoctor"] = assignedDoctor;
        if (isOccupied && patient) {
            j["patient"] = patient->toJson();
        } else {
            j["patient"] = nullptr;
        }
        return j;
    }
};

struct HospitalFloor {
    int floorNumber;
    std::string floorName;
    std::string department;
    std::string headNurse;
    int targetCabins;
    std::string description;

    crow::json::wvalue toJson(const std::vector<Bed>& allBeds) const {
        crow::json::wvalue j;
        j["floorNumber"] = floorNumber;
        j["floorName"] = floorName;
        j["department"] = department;
        j["headNurse"] = headNurse;
        j["targetCabins"] = targetCabins;
        j["description"] = description;

        std::vector<crow::json::wvalue> cabinList;
        std::map<std::string, std::vector<crow::json::wvalue>> sectionMap;
        std::map<std::string, int> sectionOccupied;
        int occupied = 0;
        int total = 0;
        for (const auto& b : allBeds) {
            if (b.floorNumber == floorNumber) {
                total++;
                if (b.isOccupied) occupied++;
                cabinList.push_back(b.toJson());
                sectionMap[b.sectionName].push_back(b.toJson());
                if (b.isOccupied) sectionOccupied[b.sectionName]++;
            }
        }
        std::vector<crow::json::wvalue> secList;
        for (auto& pair : sectionMap) {
            crow::json::wvalue s;
            s["sectionName"] = pair.first;
            s["totalCabins"] = (int)pair.second.size();
            s["occupiedCount"] = sectionOccupied[pair.first];
            s["cabins"] = std::move(pair.second);
            secList.push_back(std::move(s));
        }

        j["totalCabins"] = total;
        j["occupiedCabins"] = occupied;
        j["vacantCabins"] = total - occupied;
        j["cabins"] = std::move(cabinList);
        j["sections"] = std::move(secList);
        return j;
    }
};

// ============================================================================
// PART 8: HOSPITAL SYSTEM CORE ENGINE
// ============================================================================
class HospitalSystem {
private:
    std::vector<std::shared_ptr<Patient>> waitingQueue;
    std::vector<Bed> beds;
    std::vector<Doctor> doctors;
    std::vector<HospitalFloor> floors;
    int nextPatientId = 101;
    int nextArrivalSeq = 1;
    std::mutex sysMutex;

public:
    HospitalSystem() {
        // Multi-Floor Infrastructure Setup
        floors.push_back({0, "Ground Floor: Acute Resuscitation & Trauma Center", "Trauma & Resuscitation", "Sister M. D'Souza", 4, "High-throughput rapid triage, whole-body CT access, STAT hemorrhage resuscitation"});
        floors.push_back({1, "Floor 1: Critical Care & Cardiac Intensive Care (ICU)", "Cardiology & Intensive Care", "Nurse Supervisor R. Iyer", 3, "24/7 continuous hemodynamics, intra-aortic balloon pump, post-PCI critical monitoring"});
        floors.push_back({2, "Floor 2: Pediatric & Neonatal Emergency Care Suite", "Pediatrics & Neonatology", "Nurse Anjali Sharma", 3, "Broselow pediatric resus bays, isolation cubicles, neonatal warming stations"});
        floors.push_back({3, "Floor 3: Comprehensive Stroke & Neuro-Trauma Wing", "Neurology & Neurosurgery", "Nurse K. V. Joseph", 2, "Continuous EEG telemetry, acute stroke tPA infusion suites, intracranial pressure tracking"});
        floors.push_back({4, "Floor 4: Step-Down & Observation Wards", "Internal Medicine & Step-Down", "Nurse P. Kulkarni", 4, "Subacute monitored telemetry, post-triage stabilization, serial lab evaluation"});

        // Multi-Floor Cabins & Beds Configuration
        beds.push_back({"TRAUMA-1", "TRAUMA", 0, "Trauma Resuscitation Suite", "Critical Resus Bay", false, nullptr, "None", false});
        beds.push_back({"TRAUMA-2", "TRAUMA", 0, "Trauma Resuscitation Suite", "Critical Resus Bay", false, nullptr, "None", false});
        beds.push_back({"RESUS-1", "TRAUMA", 0, "Acute Resuscitation Pavilion", "STAT Shock Resus Bay", false, nullptr, "None", false});
        beds.push_back({"RESUS-2", "TRAUMA", 0, "Acute Resuscitation Pavilion", "STAT Shock Resus Bay", false, nullptr, "None", false});

        beds.push_back({"ICU-1", "ICU", 1, "Cardiac Intensive Care", "Invasive Hemodynamic ICU", false, nullptr, "None", false});
        beds.push_back({"ICU-2", "ICU", 1, "Cardiac Intensive Care", "Invasive Hemodynamic ICU", false, nullptr, "None", false});
        beds.push_back({"CCU-1", "ICU", 1, "Coronary Care Pavilion", "Cath-Lab Recovery Bay", false, nullptr, "None", false});

        beds.push_back({"PICU-1", "PEDIATRICS", 2, "Pediatric Intensive Care", "Pediatric Isolation Bay", false, nullptr, "None", false});
        beds.push_back({"PEDS-1", "PEDIATRICS", 2, "Child Emergency Ward", "Pediatric Acute Cubicle", false, nullptr, "None", false});
        beds.push_back({"PEDS-2", "PEDIATRICS", 2, "Child Emergency Ward", "Pediatric Acute Cubicle", false, nullptr, "None", false});

        beds.push_back({"STROKE-1", "NEURO", 3, "Acute Stroke Telemetry", "Continuous Neuro Monitor", false, nullptr, "None", false});
        beds.push_back({"NEURO-1", "NEURO", 3, "Neuro-Critical Care", "Intracranial ICP Monitored", false, nullptr, "None", false});

        beds.push_back({"OBS-1", "OBS", 4, "Observation Ward A", "Subacute Monitored Cubicle", false, nullptr, "None", false});
        beds.push_back({"OBS-2", "OBS", 4, "Observation Ward A", "Subacute Monitored Cubicle", false, nullptr, "None", false});
        beds.push_back({"OBS-3", "OBS", 4, "Observation Ward B", "Clinical Hold Cubicle", false, nullptr, "None", false});
        beds.push_back({"OBS-4", "OBS", 4, "Observation Ward B", "Clinical Hold Cubicle", false, nullptr, "None", false});

        // Expanded Doctors Roster with Shifts, Working Hours & Departments
        doctors.push_back({501, "Dr. A. Kulkarni", 46, "Male", "Cardiology", "Cardiology & Vascular", "Morning Shift (08:00 - 16:00)", "08:00 - 16:00", "Ext. 4011", 1});
        doctors.push_back({502, "Dr. P. Deshmukh", 42, "Male", "Trauma Surgery", "Trauma & Acute Surgery", "Day / Emergency Shift (10:00 - 18:00)", "10:00 - 18:00", "Ext. 4012", 0});
        doctors.push_back({503, "Dr. S. Nair", 38, "Female", "Pediatrics", "Pediatrics & Neonatal", "Morning Shift (07:00 - 15:00)", "07:00 - 15:00", "Ext. 4013", 2});
        doctors.push_back({504, "Dr. R. Mehta", 49, "Male", "Emergency Medicine", "Emergency & Critical Care", "Rotational Shift (08:00 - 20:00)", "08:00 - 20:00", "Ext. 4014", 0});
        doctors.push_back({505, "Dr. V. Ramanathan", 51, "Male", "Neurology", "Comprehensive Stroke Center", "Evening Shift (16:00 - 00:00)", "16:00 - 00:00", "Ext. 4015", 3});
        doctors.push_back({506, "Dr. Ananya Sen", 39, "Female", "Pulmonology", "Pulmonology & Intensive Care", "Night Shift (00:00 - 08:00)", "00:00 - 08:00", "Ext. 4016", 1});
        doctors.push_back({507, "Dr. M. Chawla", 44, "Male", "Nephrology", "Nephrology & Internal Med", "Evening Shift (14:00 - 22:00)", "14:00 - 22:00", "Ext. 4017", 4});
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

    // Multi-Floor Ward & Bay Type Normalization Matcher
    static bool matchWardType(const std::string& preferred, const std::string& bayType) {
        if (preferred == bayType) return true;
        if ((preferred == "OBSERVATION" || preferred == "OBS" || preferred == "General" || preferred == "General Medicine") && bayType == "OBS") return true;
        if ((preferred == "Cardiac" || preferred == "Cardiology" || preferred == "Pulmonology" || preferred == "Pulmonology & Respiratory" || preferred == "Respiratory") && bayType == "ICU") return true;
        if ((preferred == "Trauma" || preferred == "Trauma Surgery") && bayType == "TRAUMA") return true;
        if ((preferred == "Pediatric" || preferred == "Pediatrics") && bayType == "PEDIATRICS") return true;
        if ((preferred == "Neurology" || preferred == "Neurology & Stroke" || preferred == "Stroke") && bayType == "NEURO") return true;
        return false;
    }

    // Specialist Doctor Selector based on Bay and Specialization
    std::string getDoctorForBay(const std::string& bayType, const std::string& pref) {
        for (auto& d : doctors) {
            if (d.getAvailability()) {
                if (bayType == "ICU") {
                    if (pref.find("Pulmon") != std::string::npos || pref == "Respiratory") {
                        if (d.getSpecialization() == "Pulmonology") return d.getName();
                    } else {
                        if (d.getSpecialization() == "Cardiology") return d.getName();
                    }
                } else if (bayType == "TRAUMA") {
                    if (d.getSpecialization() == "Trauma Surgery") return d.getName();
                } else if (bayType == "PEDIATRICS") {
                    if (d.getSpecialization() == "Pediatrics") return d.getName();
                } else if (bayType == "NEURO") {
                    if (d.getSpecialization() == "Neurology") return d.getName();
                } else if (bayType == "OBS") {
                    if (d.getSpecialization() == "Nephrology" || d.getSpecialization() == "Emergency Medicine") return d.getName();
                }
            }
        }
        for (auto& d : doctors) {
            if (d.getAvailability()) return d.getName();
        }
        return "Dr. R. Mehta";
    }

    // Internal Clinical Decision Engine: Calculate Optimal Cabin, Floor, Specialist & Rationale
    crow::json::wvalue internalGetRecommendation(const std::string& category, int esiTier, int news2, int age, const std::string& complaint, const std::string& preferredWard) {
        crow::json::wvalue res;
        std::string targetBayType = "OBS";
        std::string preferredBedId = "";
        std::string specialistDoc = "Dr. M. Chawla";
        std::string specialistDept = "Internal Medicine & Step-Down";
        int targetFloor = 4;
        std::string floorName = "Floor 4: Step-Down & Observation Wards";
        std::string sectionName = "Observation Ward A";
        std::string rationale = "";

        if (category == "Pediatric" || category == "Pediatrics" || age < 16) {
            targetBayType = "PEDIATRICS";
            targetFloor = 2;
            floorName = "Floor 2: Pediatric & Neonatal Emergency Care Suite";
            specialistDoc = "Dr. S. Nair";
            specialistDept = "Pediatrics & Neonatal";
            if (esiTier == 1 || news2 >= 7) {
                preferredBedId = "PICU-1";
                sectionName = "Pediatric Intensive Care";
                rationale = "Critical pediatric distress (Age " + std::to_string(age) + "y, ESI Tier " + std::to_string(esiTier) + ", NEWS2: " + std::to_string(news2) + ") indicates PICU isolation bay with Broselow protocol.";
            } else {
                preferredBedId = "PEDS-1";
                sectionName = "Child Emergency Ward";
                rationale = "Pediatric emergency triage (Age " + std::to_string(age) + "y, ESI Tier " + std::to_string(esiTier) + ") allocated to dedicated child emergency cubicle.";
            }
        } else if (category == "Cardiac" || category == "Cardiology") {
            targetBayType = "ICU";
            targetFloor = 1;
            floorName = "Floor 1: Critical Care & Cardiac Intensive Care (ICU)";
            specialistDoc = "Dr. A. Kulkarni";
            specialistDept = "Cardiology & Vascular";
            if (esiTier == 1 || news2 >= 7) {
                preferredBedId = "ICU-1";
                sectionName = "Cardiac Intensive Care";
                rationale = "Acute coronary syndrome / severe hemodynamic instability (ESI Tier 1, NEWS2: " + std::to_string(news2) + ") warrants immediate Invasive Hemodynamic ICU-1 admission.";
            } else {
                preferredBedId = "CCU-1";
                sectionName = "Coronary Care Pavilion";
                rationale = "Cardiovascular presentation (ESI Tier " + std::to_string(esiTier) + ") allocated to Coronary Care Pavilion for continuous ECG telemetry.";
            }
        } else if (category == "Trauma" || category == "Trauma Surgery") {
            targetBayType = "TRAUMA";
            targetFloor = 0;
            floorName = "Ground Floor: Acute Resuscitation & Trauma Center";
            specialistDoc = "Dr. P. Deshmukh";
            specialistDept = "Trauma & Acute Surgery";
            if (esiTier == 1 || news2 >= 7) {
                preferredBedId = "RESUS-1";
                sectionName = "Acute Resuscitation Pavilion";
                rationale = "Critical polytrauma / hemorrhagic shock risk (ESI Tier 1, NEWS2: " + std::to_string(news2) + ") requires Ground Floor STAT Shock Resuscitation Bay.";
            } else {
                preferredBedId = "TRAUMA-1";
                sectionName = "Trauma Resuscitation Suite";
                rationale = "Traumatic injury requiring rapid CT evaluation and surgical triage in Trauma Bay.";
            }
        } else if (category == "Neurology" || category == "Neurology & Stroke") {
            targetBayType = "NEURO";
            targetFloor = 3;
            floorName = "Floor 3: Comprehensive Stroke & Neuro-Trauma Wing";
            specialistDoc = "Dr. V. Ramanathan";
            specialistDept = "Comprehensive Stroke Center";
            preferredBedId = (esiTier == 1) ? "STROKE-1" : "NEURO-1";
            sectionName = (esiTier == 1) ? "Acute Stroke Telemetry" : "Neuro-Critical Care";
            rationale = "Acute focal neurological deficit / potential stroke protocol (ESI Tier " + std::to_string(esiTier) + ") mapped to Floor 3 Neuro Wing for STAT imaging & continuous telemetry.";
        } else if (category == "Respiratory" || category == "Pulmonology" || category == "Pulmonology & Respiratory") {
            if (esiTier <= 2 || news2 >= 5) {
                targetBayType = "ICU";
                targetFloor = 1;
                floorName = "Floor 1: Critical Care & Cardiac Intensive Care (ICU)";
                specialistDoc = "Dr. Ananya Sen";
                specialistDept = "Pulmonology & Intensive Care";
                preferredBedId = "ICU-2";
                sectionName = "Cardiac Intensive Care";
                rationale = "High-risk respiratory failure / hypoxemia (ESI Tier " + std::to_string(esiTier) + ", NEWS2: " + std::to_string(news2) + ") allocated to Monitored Critical Bay under Pulmonology.";
            } else {
                targetBayType = "OBS";
                targetFloor = 4;
                floorName = "Floor 4: Step-Down & Observation Wards";
                specialistDoc = "Dr. Ananya Sen";
                specialistDept = "Pulmonology & Intensive Care";
                preferredBedId = "OBS-1";
                sectionName = "Observation Ward A";
                rationale = "Bronchospasm / reactive airway under control (ESI Tier " + std::to_string(esiTier) + ") assigned to Step-Down Observation Ward for bronchodilator therapy.";
            }
        } else {
            if (esiTier == 1) {
                targetBayType = "TRAUMA";
                targetFloor = 0;
                floorName = "Ground Floor: Acute Resuscitation & Trauma Center";
                specialistDoc = "Dr. R. Mehta";
                specialistDept = "Emergency & Critical Care";
                preferredBedId = "RESUS-2";
                sectionName = "Acute Resuscitation Pavilion";
                rationale = "Immediate physiological collapse (ESI Tier 1, NEWS2: " + std::to_string(news2) + ") prioritized to Acute Resuscitation Pavilion under ER Chief.";
            } else {
                targetBayType = "OBS";
                targetFloor = 4;
                floorName = "Floor 4: Step-Down & Observation Wards";
                specialistDoc = "Dr. M. Chawla";
                specialistDept = "Internal Medicine & Step-Down";
                preferredBedId = "OBS-2";
                sectionName = "Observation Ward A";
                rationale = "Stable clinical presentation (ESI Tier " + std::to_string(esiTier) + ", NEWS2: " + std::to_string(news2) + ") allocated to Floor 4 Step-Down & Observation Ward.";
            }
        }

        Bed* chosenBed = nullptr;
        if (!preferredBedId.empty()) {
            for (auto& b : beds) {
                if (b.bedId == preferredBedId && !b.isOccupied && !b.underMaintenance) {
                    chosenBed = &b;
                    break;
                }
            }
        }
        if (!chosenBed) {
            for (auto& b : beds) {
                if (b.bayType == targetBayType && !b.isOccupied && !b.underMaintenance) {
                    chosenBed = &b;
                    break;
                }
            }
        }
        if (!chosenBed && esiTier <= 2) {
            for (auto& b : beds) {
                if (!b.isOccupied && !b.underMaintenance && (b.bayType == "ICU" || b.bayType == "TRAUMA" || b.bayType == "NEURO" || b.bayType == "PEDIATRICS")) {
                    chosenBed = &b;
                    break;
                }
            }
        }
        if (!chosenBed) {
            for (auto& b : beds) {
                if (!b.isOccupied && !b.underMaintenance) {
                    chosenBed = &b;
                    break;
                }
            }
        }

        if (chosenBed) {
            res["isBedVacant"] = true;
            res["bedId"] = chosenBed->bedId;
            res["bayType"] = chosenBed->bayType;
            res["floor"] = chosenBed->floorNumber;
            res["section"] = chosenBed->sectionName;
            res["doctor"] = specialistDoc;
            res["department"] = specialistDept;
            res["floorName"] = (chosenBed->floorNumber >= 0 && chosenBed->floorNumber < (int)floors.size()) ? floors[chosenBed->floorNumber].floorName : floorName;
            res["acuityTier"] = esiTier;
            res["acuityLabel"] = (esiTier == 1 ? "RESUSCITATION (IMMEDIATE)" : (esiTier == 2 ? "EMERGENT (<15M)" : (esiTier == 3 ? "URGENT (<30M)" : "SEMI-URGENT")));
            res["news2"] = news2;
            res["rationale"] = rationale + " Cabin " + chosenBed->bedId + " is currently vacant and prepared.";
        } else {
            res["isBedVacant"] = false;
            res["bedId"] = "WAITING QUEUE";
            res["bayType"] = targetBayType;
            res["floor"] = targetFloor;
            res["floorName"] = floorName;
            res["section"] = sectionName;
            res["doctor"] = specialistDoc;
            res["department"] = specialistDept;
            res["acuityTier"] = esiTier;
            res["acuityLabel"] = (esiTier == 1 ? "RESUSCITATION (IMMEDIATE)" : (esiTier == 2 ? "EMERGENT (<15M)" : (esiTier == 3 ? "URGENT (<30M)" : "SEMI-URGENT")));
            res["news2"] = news2;
            res["rationale"] = rationale + " All " + targetBayType + " and hospital cabins are currently occupied. Patient will be placed at highest priority in the Waiting Queue.";
        }
        return res;
    }

    crow::json::wvalue getAdmissionRecommendation(std::shared_ptr<Patient> p) {
        std::lock_guard<std::mutex> lock(sysMutex);
        return internalGetRecommendation(p->getCategoryTag(), p->getEsiTier(), p->getNews2Score(), p->getAge(), p->getChiefComplaint(), p->getPreferredWard());
    }

    crow::json::wvalue getAdmissionRecommendation(const std::string& category, int esiTier, int news2, int age, const std::string& complaint, const std::string& preferredWard = "") {
        std::lock_guard<std::mutex> lock(sysMutex);
        return internalGetRecommendation(category, esiTier, news2, age, complaint, preferredWard);
    }

    crow::json::wvalue getPatientRecommendation(int patientId) {
        std::lock_guard<std::mutex> lock(sysMutex);
        for (auto& p : waitingQueue) {
            if (p->getId() == patientId) {
                return internalGetRecommendation(p->getCategoryTag(), p->getEsiTier(), p->getNews2Score(), p->getAge(), p->getChiefComplaint(), p->getPreferredWard());
            }
        }
        for (auto& b : beds) {
            if (b.isOccupied && b.patient && b.patient->getId() == patientId) {
                crow::json::wvalue res;
                res["isBedVacant"] = false;
                res["alreadyAdmitted"] = true;
                res["bedId"] = b.bedId;
                res["bayType"] = b.bayType;
                res["floor"] = b.floorNumber;
                res["section"] = b.sectionName;
                res["doctor"] = b.assignedDoctor;
                res["acuityTier"] = b.patient->getEsiTier();
                res["news2"] = b.patient->getNews2Score();
                res["rationale"] = "Patient is actively admitted in " + b.bedId + " (" + b.sectionName + ") under " + b.assignedDoctor;
                return res;
            }
        }
        crow::json::wvalue err;
        err["error"] = "Patient ID not found";
        return err;
    }

    // Direct Admission for Registered Patient upon Staff Approval
    bool directAdmitRegisteredPatient(std::shared_ptr<Patient> p, const std::string& reqBedId, const std::string& reqDoctor) {
        std::lock_guard<std::mutex> lock(sysMutex);
        Bed* targetBed = nullptr;

        if (!reqBedId.empty()) {
            for (auto& b : beds) {
                if (b.bedId == reqBedId && !b.isOccupied && !b.underMaintenance) {
                    targetBed = &b;
                    break;
                }
            }
        }
        if (!targetBed) {
            std::string pref = p->getPreferredWard();
            for (auto& b : beds) {
                if (!b.isOccupied && !b.underMaintenance && matchWardType(pref, b.bayType)) {
                    targetBed = &b;
                    break;
                }
            }
        }
        if (!targetBed && p->getEsiTier() <= 2) {
            for (auto& b : beds) {
                if (!b.isOccupied && !b.underMaintenance &&
                    (b.bayType == "ICU" || b.bayType == "TRAUMA" || b.bayType == "NEURO" || b.bayType == "PEDIATRICS")) {
                    targetBed = &b;
                    break;
                }
            }
        }
        if (!targetBed) {
            for (auto& b : beds) {
                if (!b.isOccupied && !b.underMaintenance) {
                    targetBed = &b;
                    break;
                }
            }
        }

        if (!targetBed) {
            waitingQueue.push_back(p);
            sortQueue();
            return false;
        }

        std::string chosenDoc = reqDoctor;
        if (chosenDoc.empty()) {
            chosenDoc = getDoctorForBay(targetBed->bayType, p->getPreferredWard());
        }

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

        return true;
    }

    std::pair<bool, std::string> autoAdmitRank1() {
        std::lock_guard<std::mutex> lock(sysMutex);
        if (waitingQueue.empty()) return {false, "No patients in waiting queue."};

        auto p = waitingQueue.front();
        std::string preferred = p->getPreferredWard();

        Bed* targetBed = nullptr;
        for (auto& b : beds) {
            if (!b.isOccupied && !b.underMaintenance && matchWardType(preferred, b.bayType)) {
                targetBed = &b;
                break;
            }
        }
        if (!targetBed && p->getEsiTier() <= 2) {
            for (auto& b : beds) {
                if (!b.isOccupied && !b.underMaintenance &&
                    (b.bayType == "ICU" || b.bayType == "TRAUMA" || b.bayType == "NEURO" || b.bayType == "PEDIATRICS")) {
                    targetBed = &b;
                    break;
                }
            }
        }
        if (!targetBed) {
            for (auto& b : beds) {
                if (!b.isOccupied && !b.underMaintenance) {
                    targetBed = &b;
                    break;
                }
            }
        }
        if (!targetBed) return {false, "All 16 hospital cabins across all 5 floors are currently occupied!"};

        std::string chosenDoc = getDoctorForBay(targetBed->bayType, preferred);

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
        return {true, "Patient #" + std::to_string(p->getId()) + " (" + p->getName() + ") admitted into " + targetBed->bedId + " (" + targetBed->sectionName + ", Floor " + std::to_string(targetBed->floorNumber) + ") under " + chosenDoc};
    }

    // Preview Heuristic Priority Auto-Fill (Before Staff Approval)
    crow::json::wvalue previewSmartOptimizer() {
        std::lock_guard<std::mutex> lock(sysMutex);
        crow::json::wvalue res;

        std::vector<crow::json::wvalue> assignments;
        std::set<std::string> allocatedBeds;
        int matched = 0;

        for (auto& p : waitingQueue) {
            std::string pref = p->getPreferredWard();

            Bed* target = nullptr;
            for (auto& b : beds) {
                if (!b.isOccupied && !b.underMaintenance && allocatedBeds.find(b.bedId) == allocatedBeds.end() && matchWardType(pref, b.bayType)) {
                    target = &b;
                    break;
                }
            }
            if (!target && p->getEsiTier() <= 2) {
                for (auto& b : beds) {
                    if (!b.isOccupied && !b.underMaintenance && allocatedBeds.find(b.bedId) == allocatedBeds.end() &&
                        (b.bayType == "ICU" || b.bayType == "TRAUMA" || b.bayType == "NEURO" || b.bayType == "PEDIATRICS")) {
                        target = &b;
                        break;
                    }
                }
            }
            if (!target) {
                for (auto& b : beds) {
                    if (!b.isOccupied && !b.underMaintenance && allocatedBeds.find(b.bedId) == allocatedBeds.end()) {
                        target = &b;
                        break;
                    }
                }
            }

            if (!target) continue;

            allocatedBeds.insert(target->bedId);
            std::string matchedDoc = getDoctorForBay(target->bayType, pref);

            crow::json::wvalue item;
            item["patientId"] = p->getId();
            item["patientName"] = p->getName();
            item["age"] = p->getAge();
            item["gender"] = p->getGender();
            item["category"] = p->getCategoryTag();
            item["bedId"] = target->bedId;
            item["floor"] = target->floorNumber;
            item["floorName"] = (target->floorNumber >= 0 && target->floorNumber < (int)floors.size()) ? floors[target->floorNumber].floorName : "Floor " + std::to_string(target->floorNumber);
            item["section"] = target->sectionName;
            item["bayType"] = target->bayType;
            item["doctor"] = matchedDoc;
            item["acuity"] = p->getEsiTier();
            item["news2"] = p->getNews2Score();
            item["rationale"] = "Priority Match: ESI Tier " + std::to_string(p->getEsiTier()) + " (NEWS2: " + std::to_string(p->getNews2Score()) + ") assigned to " + target->bedId + " under " + matchedDoc;

            assignments.push_back(std::move(item));
            matched++;
        }

        res["success"] = true;
        res["proposedCount"] = matched;
        res["pendingQueueCount"] = (int)waitingQueue.size();
        res["assignments"] = std::move(assignments);
        res["message"] = std::to_string(matched) + " priority cabin allocations ready for staff review & approval.";
        return res;
    }

    // Heuristic Clinical Decision Support: Multi-Criteria Bed Optimization & Priority Auto-Fill
    crow::json::wvalue runSmartOptimizer() {
        std::lock_guard<std::mutex> lock(sysMutex);
        crow::json::wvalue res;

        std::vector<crow::json::wvalue> assignments;
        int matched = 0;

        for (auto it = waitingQueue.begin(); it != waitingQueue.end();) {
            auto p = *it;
            std::string pref = p->getPreferredWard();

            Bed* target = nullptr;
            for (auto& b : beds) {
                if (!b.isOccupied && !b.underMaintenance && matchWardType(pref, b.bayType)) {
                    target = &b;
                    break;
                }
            }
            if (!target && p->getEsiTier() <= 2) {
                for (auto& b : beds) {
                    if (!b.isOccupied && !b.underMaintenance &&
                        (b.bayType == "ICU" || b.bayType == "TRAUMA" || b.bayType == "NEURO" || b.bayType == "PEDIATRICS")) {
                        target = &b;
                        break;
                    }
                }
            }
            if (!target) {
                for (auto& b : beds) {
                    if (!b.isOccupied && !b.underMaintenance) {
                        target = &b;
                        break;
                    }
                }
            }

            if (!target) {
                ++it;
                continue;
            }

            std::string matchedDoc = getDoctorForBay(target->bayType, pref);

            crow::json::wvalue item;
            item["patientId"] = p->getId();
            item["patientName"] = p->getName();
            item["age"] = p->getAge();
            item["gender"] = p->getGender();
            item["category"] = p->getCategoryTag();
            item["bedId"] = target->bedId;
            item["floor"] = target->floorNumber;
            item["floorName"] = (target->floorNumber >= 0 && target->floorNumber < (int)floors.size()) ? floors[target->floorNumber].floorName : "Floor " + std::to_string(target->floorNumber);
            item["section"] = target->sectionName;
            item["bayType"] = target->bayType;
            item["doctor"] = matchedDoc;
            item["acuity"] = p->getEsiTier();
            item["news2"] = p->getNews2Score();
            item["rationale"] = "Priority Allocation Approved: ESI Tier " + std::to_string(p->getEsiTier()) + " (NEWS2: " + std::to_string(p->getNews2Score()) + ") admitted into " + target->bedId + " under " + matchedDoc;

            target->isOccupied = true;
            target->patient = p;
            target->assignedDoctor = matchedDoc;
            p->setAssignedBay(target->bedId);
            p->setAssignedDoctor(matchedDoc);

            for (auto& d : doctors) {
                if (d.getName() == matchedDoc) {
                    d.assignToBay(target->bedId);
                    break;
                }
            }

            assignments.push_back(std::move(item));
            it = waitingQueue.erase(it);
            matched++;
        }

        sortQueue();

        res["success"] = true;
        res["matchedCount"] = matched;
        res["pendingQueueCount"] = (int)waitingQueue.size();
        res["assignments"] = std::move(assignments);
        res["message"] = "Staff approval confirmed: " + std::to_string(matched) + " patients allocated to optimal cabins by clinical priority.";
        return res;
    }

    // Mass Casualty Incident (MCI) Simulation Engine (START Protocol)
    crow::json::wvalue triggerMassCasualtyIncident(const std::string& scenario) {
        std::lock_guard<std::mutex> lock(sysMutex);

        std::string title = scenario.empty() ? "Highway-48 Multi-Vehicle Collision" : scenario;

        // Victim 1: START RED (Immediate) - Severe Blast Hemothorax
        Vitals v1(142, 74, 46, 82, 36.2, 34);
        auto p1 = std::make_shared<TraumaPatient>(
            nextPatientId++, "Surge Victim Alpha (MCI-1)", 38, "Male",
            "Crush thoracic injury, tension hemothorax, tracheal deviation [START RED]",
            v1, nextArrivalSeq++, 6, true, "START RED (Immediate)");
        waitingQueue.push_back(p1);

        // Victim 2: START RED (Immediate) - Traumatic Amputation
        Vitals v2(138, 80, 50, 88, 35.6, 28);
        auto p2 = std::make_shared<TraumaPatient>(
            nextPatientId++, "Surge Victim Beta (MCI-2)", 26, "Female",
            "Traumatic left transfemoral amputation, arterial bleeding with tourniquet [START RED]",
            v2, nextArrivalSeq++, 9, true, "START RED (Immediate)");
        waitingQueue.push_back(p2);

        // Victim 3: START YELLOW (Delayed) - Closed Compound Femur Fracture
        Vitals v3(104, 118, 76, 95, 37.1, 20);
        auto p3 = std::make_shared<TraumaPatient>(
            nextPatientId++, "Surge Victim Gamma (MCI-3)", 44, "Male",
            "Closed right femur fracture, stable hemodynamics, severe pain [START YELLOW]",
            v3, nextArrivalSeq++, 15, false, "START YELLOW (Delayed)");
        waitingQueue.push_back(p3);

        // Victim 4: START YELLOW (Delayed) - Inhalation Smoke & Second-Degree Burns
        Vitals v4(112, 126, 82, 93, 38.0, 22);
        auto p4 = std::make_shared<Patient>(
            nextPatientId++, "Surge Victim Delta (MCI-4)", 31, "Female",
            "20% TBSA partial thickness burns, soot in oropharynx, stable vitals [START YELLOW]",
            v4, nextArrivalSeq++, "START YELLOW (Delayed)");
        waitingQueue.push_back(p4);

        // Victim 5: START GREEN (Minor) - Lacerations (Walking Wounded)
        Vitals v5(82, 122, 78, 98, 36.9, 16);
        auto p5 = std::make_shared<Patient>(
            nextPatientId++, "Surge Victim Epsilon (MCI-5)", 21, "Male",
            "Multiple facial glass shrapnel lacerations, walking wounded [START GREEN]",
            v5, nextArrivalSeq++, "START GREEN (Minor)");
        waitingQueue.push_back(p5);

        // Victim 6: START GREEN (Minor) - Blunt Contusion
        Vitals v6(76, 120, 74, 99, 36.8, 14);
        auto p6 = std::make_shared<Patient>(
            nextPatientId++, "Surge Victim Zeta (MCI-6)", 50, "Male",
            "Blunt shoulder contusion, ambulatory, no respiratory distress [START GREEN]",
            v6, nextArrivalSeq++, "START GREEN (Minor)");
        waitingQueue.push_back(p6);

        sortQueue();

        crow::json::wvalue res;
        res["success"] = true;
        res["scenario"] = title;
        res["surgeCount"] = 6;
        res["message"] = "MASS CASUALTY DISASTER MODE ACTIVATED: " + title + " (6 START Surge Victims Enqueued).";
        return res;
    }

    bool togglePatientMilestone(int patientId, int milestoneId) {
        std::lock_guard<std::mutex> lock(sysMutex);
        for (auto& p : waitingQueue) {
            if (p->getId() == patientId) return p->toggleProtocolMilestone(milestoneId);
        }
        for (auto& b : beds) {
            if (b.isOccupied && b.patient && b.patient->getId() == patientId) {
                return b.patient->toggleProtocolMilestone(milestoneId);
            }
        }
        return false;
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

        // 4. Acute Ischemic Stroke (ESI 1 - Neurology)
        Vitals v4(114, 188, 104, 95, 37.1, 20);
        auto p4 = std::make_shared<NeurologyPatient>(
            nextPatientId++, "Savitri Rao", 64, "Female",
            "Acute right hemiplegia, facial droop, expressive aphasia (Onset 95m ago - tPA candidate)",
            v4, nextArrivalSeq++, 18, 95);
        waitingQueue.push_back(p4);

        // 5. Severe Status Asthmaticus (ESI 1 - Pulmonology)
        Vitals v5(136, 144, 90, 86, 37.0, 34);
        auto p5 = std::make_shared<RespiratoryPatient>(
            nextPatientId++, "Rajesh Varma", 52, "Male",
            "Refractory bronchospasm crisis with silent chest and accessory muscle use",
            v5, nextArrivalSeq++, 28, true);
        waitingQueue.push_back(p5);

        // 6. Urgent Acute Abdomen (ESI 3 - GI / Surgery)
        Vitals v6(96, 128, 82, 97, 38.3, 19);
        auto p6 = std::make_shared<Patient>(
            nextPatientId++, "Pooja Deshmukh", 34, "Female",
            "Right lower quadrant guarding with positive McBurney sign (Suspected Appendicitis)",
            v6, nextArrivalSeq++);
        waitingQueue.push_back(p6);

        // 7. Non-Urgent Minor Case (ESI 5 - Outpatient)
        Vitals v7(72, 118, 76, 99, 36.8, 14);
        auto p7 = std::make_shared<Patient>(
            nextPatientId++, "Rohan Joshi", 22, "Male",
            "Erythematous contact dermatitis rash on right forearm without systemic signs",
            v7, nextArrivalSeq++);
        waitingQueue.push_back(p7);

        sortQueue();
    }

    crow::json::wvalue simulateDeterioration() {
        std::lock_guard<std::mutex> lock(sysMutex);
        crow::json::wvalue res;
        res["escalated"] = false;

        for (auto& p : waitingQueue) {
            p->advanceWaitTime(5);
        }

        for (auto it = waitingQueue.rbegin(); it != waitingQueue.rend(); ++it) {
            auto& p = *it;
            if (p->getEsiTier() >= 3) {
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

    crow::json::wvalue getFloorsJson() {
        std::lock_guard<std::mutex> lock(sysMutex);
        crow::json::wvalue res;
        std::vector<crow::json::wvalue> floorList;
        for (const auto& flr : floors) {
            floorList.push_back(flr.toJson(beds));
        }
        res["floors"] = std::move(floorList);
        res["totalFloors"] = (int)floors.size();
        res["totalHospitalCabins"] = (int)beds.size();
        int occupied = 0;
        for (const auto& b : beds) if (b.isOccupied) occupied++;
        res["totalOccupiedCabins"] = occupied;
        res["hospitalOccupancyPct"] = beds.empty() ? 0 : (int)std::round((double)occupied / beds.size() * 100.0);
        return res;
    }

    crow::json::wvalue getDashboardAnalyticsJson() {
        std::lock_guard<std::mutex> lock(sysMutex);
        crow::json::wvalue res;

        int occupiedCount = 0;
        int vacantCount = 0;
        int maintenanceCount = 0;
        for (const auto& b : beds) {
            if (b.underMaintenance) maintenanceCount++;
            else if (b.isOccupied) occupiedCount++;
            else vacantCount++;
        }
        int waitingCount = (int)waitingQueue.size();
        int totalActivePatients = occupiedCount + waitingCount;

        // Acuity distribution
        int esi1Count = 0, esi2Count = 0, esi3Count = 0, esi4Count = 0, esi5Count = 0;
        int criticalNews2Count = 0;

        auto countPatientAcuity = [&](const std::shared_ptr<Patient>& p) {
            if (!p) return;
            int tier = p->getEsiTier();
            if (tier == 1) esi1Count++;
            else if (tier == 2) esi2Count++;
            else if (tier == 3) esi3Count++;
            else if (tier == 4) esi4Count++;
            else esi5Count++;

            if (p->getNews2Score() >= 7) criticalNews2Count++;
        };

        for (const auto& p : waitingQueue) countPatientAcuity(p);
        for (const auto& b : beds) {
            if (b.isOccupied && b.patient) countPatientAcuity(b.patient);
        }

        // Department breakdown
        int cardiacCount = 0, traumaCount = 0, pedsCount = 0, neuroCount = 0, respCount = 0, generalCount = 0;
        int cardiacAdmitted = 0, traumaAdmitted = 0, pedsAdmitted = 0, neuroAdmitted = 0, respAdmitted = 0, generalAdmitted = 0;
        int cardiacQueue = 0, traumaQueue = 0, pedsQueue = 0, neuroQueue = 0, respQueue = 0, generalQueue = 0;

        auto classifyCategory = [](const std::shared_ptr<Patient>& p) -> std::string {
            if (!p) return "general";
            std::string cat = p->getCategoryTag();
            if (cat.find("Cardio") != std::string::npos || cat == "Cardiac") return "cardiac";
            if (cat.find("Trauma") != std::string::npos) return "trauma";
            if (cat.find("Pediatric") != std::string::npos) return "pediatrics";
            if (cat.find("Neuro") != std::string::npos) return "neurology";
            if (cat.find("Pulmon") != std::string::npos || cat == "Respiratory") return "respiratory";
            return "general";
        };

        for (const auto& p : waitingQueue) {
            std::string c = classifyCategory(p);
            if (c == "cardiac") { cardiacCount++; cardiacQueue++; }
            else if (c == "trauma") { traumaCount++; traumaQueue++; }
            else if (c == "pediatrics") { pedsCount++; pedsQueue++; }
            else if (c == "neurology") { neuroCount++; neuroQueue++; }
            else if (c == "respiratory") { respCount++; respQueue++; }
            else { generalCount++; generalQueue++; }
        }

        for (const auto& b : beds) {
            if (b.isOccupied && b.patient) {
                std::string c = classifyCategory(b.patient);
                if (c == "cardiac") { cardiacCount++; cardiacAdmitted++; }
                else if (c == "trauma") { traumaCount++; traumaAdmitted++; }
                else if (c == "pediatrics") { pedsCount++; pedsAdmitted++; }
                else if (c == "neurology") { neuroCount++; neuroAdmitted++; }
                else if (c == "respiratory") { respCount++; respAdmitted++; }
                else { generalCount++; generalAdmitted++; }
            }
        }

        // Floor breakdown: occupied vs total beds
        std::vector<crow::json::wvalue> floorStats;
        for (const auto& f : floors) {
            crow::json::wvalue fs;
            fs["floorNumber"] = f.floorNumber;
            fs["floorName"] = f.floorName;
            fs["department"] = f.department;
            int fTotal = 0, fOcc = 0, fResus = 0;
            for (const auto& b : beds) {
                if (b.floorNumber == f.floorNumber) {
                    fTotal++;
                    if (b.isOccupied) {
                        fOcc++;
                        if (b.patient && (b.patient->getEsiTier() == 1 || b.patient->getNews2Score() >= 7)) fResus++;
                    }
                }
            }
            fs["totalBeds"] = fTotal;
            fs["occupiedBeds"] = fOcc;
            fs["vacantBeds"] = fTotal - fOcc;
            fs["criticalBeds"] = fResus;
            floorStats.push_back(std::move(fs));
        }

        // Specialist availability
        int readyDocs = 0, busyDocs = 0;
        for (const auto& d : doctors) {
            if (d.getAvailability()) readyDocs++;
            else busyDocs++;
        }

        res["totalActivePatients"] = totalActivePatients;
        res["waitingQueueCount"] = waitingCount;
        res["occupiedCabins"] = occupiedCount;
        res["vacantCabins"] = vacantCount;
        res["maintenanceCabins"] = maintenanceCount;
        res["totalCabins"] = (int)beds.size();
        res["occupancyRatePct"] = beds.empty() ? 0 : (int)std::round(((double)occupiedCount / beds.size()) * 100.0);
        res["totalSpecialists"] = (int)doctors.size();
        res["readySpecialists"] = readyDocs;
        res["busySpecialists"] = busyDocs;
        res["criticalEsi1Count"] = esi1Count;
        res["emergentEsi2Count"] = esi2Count;
        res["urgentEsi3Count"] = esi3Count;
        res["semiUrgentEsi4Count"] = esi4Count;
        res["nonUrgentEsi5Count"] = esi5Count;
        res["highNews2Alerts"] = criticalNews2Count;

        crow::json::wvalue depts;
        depts["cardiac"] = cardiacCount;
        depts["cardiacAdmitted"] = cardiacAdmitted;
        depts["cardiacQueue"] = cardiacQueue;

        depts["trauma"] = traumaCount;
        depts["traumaAdmitted"] = traumaAdmitted;
        depts["traumaQueue"] = traumaQueue;

        depts["pediatrics"] = pedsCount;
        depts["pediatricsAdmitted"] = pedsAdmitted;
        depts["pediatricsQueue"] = pedsQueue;

        depts["neurology"] = neuroCount;
        depts["neurologyAdmitted"] = neuroAdmitted;
        depts["neurologyQueue"] = neuroQueue;

        depts["respiratory"] = respCount;
        depts["respiratoryAdmitted"] = respAdmitted;
        depts["respiratoryQueue"] = respQueue;

        depts["general"] = generalCount;
        depts["generalAdmitted"] = generalAdmitted;
        depts["generalQueue"] = generalQueue;
        res["departments"] = std::move(depts);

        res["floorStats"] = std::move(floorStats);
        return res;
    }

    bool configureCabin(int floorNum, const std::string& section, const std::string& cabinId, const std::string& action) {
        std::lock_guard<std::mutex> lock(sysMutex);
        if (action == "add") {
            for (const auto& b : beds) {
                if (b.bedId == cabinId) return false;
            }
            std::string type = "OBS";
            if (section.find("Trauma") != std::string::npos || section.find("Resus") != std::string::npos) type = "TRAUMA";
            else if (section.find("ICU") != std::string::npos || section.find("Cardiac") != std::string::npos) type = "ICU";
            else if (section.find("Peds") != std::string::npos || section.find("Pediatric") != std::string::npos) type = "PEDIATRICS";
            else if (section.find("Neuro") != std::string::npos || section.find("Stroke") != std::string::npos) type = "NEURO";
            beds.push_back({cabinId, type, floorNum, section, "Configured Clinical Cabin", false, nullptr, "None", false});
            return true;
        } else if (action == "remove") {
            auto it = std::find_if(beds.begin(), beds.end(), [&cabinId](const Bed& b) {
                return b.bedId == cabinId && !b.isOccupied;
            });
            if (it != beds.end()) {
                beds.erase(it);
                return true;
            }
            return false;
        } else if (action == "maintenance") {
            for (auto& b : beds) {
                if (b.bedId == cabinId) {
                    b.underMaintenance = !b.underMaintenance;
                    return true;
                }
            }
        }
        return false;
    }

    crow::json::wvalue getDoctorsRosterJson() {
        std::lock_guard<std::mutex> lock(sysMutex);
        crow::json::wvalue res;
        std::vector<crow::json::wvalue> list1;
        std::vector<crow::json::wvalue> list2;
        for (const auto& d : doctors) {
            list1.push_back(d.toJson());
            list2.push_back(d.toJson());
        }
        res["doctors"] = std::move(list1);
        res["roster"] = std::move(list2);
        res["totalSpecialists"] = (int)doctors.size();
        return res;
    }

    bool updateDoctorSchedule(int docId, const std::string& newShift, const std::string& newHours) {
        std::lock_guard<std::mutex> lock(sysMutex);
        for (auto& d : doctors) {
            if (d.getId() == docId) {
                d.setShift(newShift, newHours);
                return true;
            }
        }
        return false;
    }

    crow::json::wvalue getDiseasesTaxonomyJson() {
        crow::json::wvalue res;
        std::vector<crow::json::wvalue> categories;

        // 1. Cardiovascular
        {
            crow::json::wvalue cat;
            cat["id"] = "cardio";
            cat["title"] = "Cardiovascular & Thoracic Emergencies";
            cat["department"] = "Cardiology & Vascular";
            cat["preferredFloor"] = 1;
            std::vector<crow::json::wvalue> conds;
            conds.push_back("Acute ST-Elevation Myocardial Infarction (STEMI)");
            conds.push_back("Non-ST-Elevation Myocardial Infarction (NSTEMI)");
            conds.push_back("Acute Decompensated Heart Failure / Pulmonary Edema");
            conds.push_back("Malignant Ventricular Arrhythmias / VF / Pulseless VT");
            conds.push_back("Type-A Acute Aortic Dissection");
            cat["conditions"] = std::move(conds);
            categories.push_back(std::move(cat));
        }
        // 2. Trauma & Acute Surgery
        {
            crow::json::wvalue cat;
            cat["id"] = "trauma";
            cat["title"] = "Polytrauma & Acute Surgical Critical Care";
            cat["department"] = "Trauma Surgery";
            cat["preferredFloor"] = 0;
            std::vector<crow::json::wvalue> conds;
            conds.push_back("Exsanguinating Arterial Hemorrhage & Class IV Shock");
            conds.push_back("Severe Traumatic Brain Injury (TBI) & Epidural Hematoma");
            conds.push_back("Tension Pneumothorax & Massive Hemothorax");
            conds.push_back("Compound Unstable Pelvic & Femur Fractures");
            conds.push_back("Penetrating Torso Trauma with Peritoneal Breach");
            cat["conditions"] = std::move(conds);
            categories.push_back(std::move(cat));
        }
        // 3. Pediatric & Neonatal
        {
            crow::json::wvalue cat;
            cat["id"] = "peds";
            cat["title"] = "Pediatric & Neonatal Emergencies";
            cat["department"] = "Pediatrics & Neonatal";
            cat["preferredFloor"] = 2;
            std::vector<crow::json::wvalue> conds;
            conds.push_back("Severe Subglottic Laryngotracheitis (Croup) with Stridor");
            conds.push_back("Prolonged Febrile Convulsions / Status Epilepticus in Child");
            conds.push_back("Severe Hypovolemic Dehydration Shock in Infant");
            conds.push_back("Pediatric Septicemia with Purpura Fulminans");
            conds.push_back("Foreign Body Tracheobronchial Aspiration");
            cat["conditions"] = std::move(conds);
            categories.push_back(std::move(cat));
        }
        // 4. Neurology & Stroke
        {
            crow::json::wvalue cat;
            cat["id"] = "neuro";
            cat["title"] = "Neurology & Acute Stroke Care";
            cat["department"] = "Neurology";
            cat["preferredFloor"] = 3;
            std::vector<crow::json::wvalue> conds;
            conds.push_back("Acute Ischemic Stroke within 4.5-Hour tPA Window");
            conds.push_back("Spontaneous Subarachnoid / Intracerebral Hemorrhage");
            conds.push_back("Refractory Status Epilepticus");
            conds.push_back("Acute Bacterial Meningitis with Encephalopathy");
            conds.push_back("Guillain-Barré Syndrome with Impending Respiratory Failure");
            cat["conditions"] = std::move(conds);
            categories.push_back(std::move(cat));
        }
        // 5. Pulmonology & Respiratory
        {
            crow::json::wvalue cat;
            cat["id"] = "pulmo";
            cat["title"] = "Pulmonology & Acute Respiratory Failure";
            cat["department"] = "Pulmonology";
            cat["preferredFloor"] = 1;
            std::vector<crow::json::wvalue> conds;
            conds.push_back("Status Asthmaticus Refractory to Nebulization");
            conds.push_back("Acute Respiratory Distress Syndrome (ARDS)");
            conds.push_back("Acute Hypercapnic Exacerbation of Severe COPD");
            conds.push_back("Massive Saddle Pulmonary Embolism with Right Heart Strain");
            conds.push_back("Severe Aspiration Pneumonitis with Severe Hypoxemia");
            cat["conditions"] = std::move(conds);
            categories.push_back(std::move(cat));
        }
        // 6. Nephrology & Metabolic
        {
            crow::json::wvalue cat;
            cat["id"] = "nephro";
            cat["title"] = "Nephrology & Metabolic / Endocrine Crises";
            cat["department"] = "Nephrology";
            cat["preferredFloor"] = 4;
            std::vector<crow::json::wvalue> conds;
            conds.push_back("Diabetic Ketoacidosis (DKA) with Severe Acidosis (pH < 7.1)");
            conds.push_back("Life-Threatening Hyperkalemia (K+ > 7.0 mEq/L) with Peaked T Waves");
            conds.push_back("Acute Kidney Injury (AKI) with Anuria and Volume Overload");
            conds.push_back("Severe Hyponatremic Encephalopathy (< 115 mEq/L)");
            conds.push_back("Thyroid Storm / Myxedema Coma");
            cat["conditions"] = std::move(conds);
            categories.push_back(std::move(cat));
        }
        // 7. Gastroenterology & Surgical Abdomen
        {
            crow::json::wvalue cat;
            cat["id"] = "gi";
            cat["title"] = "Gastroenterology & Acute Surgical Abdomen";
            cat["department"] = "General Medicine";
            cat["preferredFloor"] = 4;
            std::vector<crow::json::wvalue> conds;
            conds.push_back("Severe Acute Necrotizing Pancreatitis");
            conds.push_back("Massive Upper GI Bleeding from Esophageal Varices");
            conds.push_back("Perforated Peptic Ulcer with Generalized Peritonitis");
            conds.push_back("Acute Mesenteric Ischemia with Bowel Gangrene");
            conds.push_back("Acute Fulminant Hepatic Failure");
            cat["conditions"] = std::move(conds);
            categories.push_back(std::move(cat));
        }
        // 8. Infectious Diseases & Sepsis
        {
            crow::json::wvalue cat;
            cat["id"] = "sepsis";
            cat["title"] = "Infectious Diseases & Septic Shock";
            cat["department"] = "Emergency Medicine";
            cat["preferredFloor"] = 0;
            std::vector<crow::json::wvalue> conds;
            conds.push_back("Septic Shock with Serum Lactate > 4.0 mmol/L");
            conds.push_back("Severe Dengue Hemorrhagic Fever with Plasma Leakage");
            conds.push_back("Necrotizing Fasciitis (Fournier's Gangrene)");
            conds.push_back("Severe Malaria with Cerebral Complications");
            conds.push_back("Neutropenic Sepsis in Oncological Patient");
            cat["conditions"] = std::move(conds);
            categories.push_back(std::move(cat));
        }

        res["categories"] = std::move(categories);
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
                << "   Mortality : " << std::fixed << std::setprecision(1) << p->calculateMortalityRisk() << "% | Trajectory: " << p->getClinicalTrajectory() << "\n"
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

        std::ofstream out("triage_report.txt");
        if (out) {
            out << oss.str();
        }

        return oss.str();
    }
};

static HospitalSystem g_hospital;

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
    res.set_header("Cache-Control", "no-cache, no-store, must-revalidate, max-age=0");
    res.set_header("Pragma", "no-cache");
    res.set_header("Expires", "0");
    res.write(ss.str());
    res.end();
}

// ============================================================================
// MAIN FUNCTION & CROW HTTP ROUTES
// ============================================================================
int run_server_app() {
#ifdef _WIN32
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

    // POST: Register New Patient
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
            } else if (category == "Neurology") {
                int nihss = body.has("nihss") ? int(body["nihss"].i()) : 10;
                int onset = body.has("onset") ? int(body["onset"].i()) : 60;
                p = std::make_shared<NeurologyPatient>(id, name, age, gender, complaint, vitals, seq, nihss, onset);
            } else if (category == "Respiratory") {
                int peakFlow = body.has("peakFlow") ? int(body["peakFlow"].i()) : 45;
                bool wheeze = body.has("wheeze") ? bool(body["wheeze"].b()) : true;
                p = std::make_shared<RespiratoryPatient>(id, name, age, gender, complaint, vitals, seq, peakFlow, wheeze);
            } else {
                p = std::make_shared<Patient>(id, name, age, gender, complaint, vitals, seq);
            }

            std::string reqBed = body.has("bedId") ? std::string(body["bedId"].s()) : "";
            std::string reqDoc = body.has("doctor") ? std::string(body["doctor"].s()) : "";
            bool approveAdmission = body.has("approveAdmission") && body["approveAdmission"].b();

            crow::json::wvalue reply;
            if (approveAdmission || !reqBed.empty()) {
                bool admitted = g_hospital.directAdmitRegisteredPatient(p, reqBed, reqDoc);
                reply["success"] = true;
                reply["admitted"] = admitted;
                reply["patient"] = p->toJson();
                if (admitted) {
                    reply["bedId"] = p->getAssignedBay();
                    reply["doctor"] = p->getAssignedDoctor();
                    reply["message"] = "Patient #" + std::to_string(p->getId()) + " (" + p->getName() + ") registered and admitted directly into " + p->getAssignedBay() + " under " + p->getAssignedDoctor() + " upon staff approval.";
                } else {
                    reply["message"] = "Patient registered into Priority Waiting Queue (all matching cabins currently occupied).";
                }
            } else {
                g_hospital.registerPatient(p);
                reply["success"] = true;
                reply["admitted"] = false;
                reply["patient"] = p->toJson();
                reply["recommendation"] = g_hospital.getAdmissionRecommendation(p);
                reply["message"] = "Patient #" + std::to_string(p->getId()) + " registered into Priority Triage Queue.";
            }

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

    // POST: Dynamic Re-Triage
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

    // POST: Admit Patient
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

    // POST: Get Live Clinical Cabin Admission Recommendation
    CROW_ROUTE(app, "/api/recommend-cabin").methods(crow::HTTPMethod::Post)([](const crow::request& req, crow::response& res) {
        auto body = crow::json::load(req.body);
        if (!body) {
            res.code = 400;
            res.write("{\"error\": \"Invalid JSON\"}");
            res.end();
            return;
        }

        try {
            if (body.has("patientId")) {
                int pid = body["patientId"].i();
                auto rec = g_hospital.getPatientRecommendation(pid);
                res.code = 200;
                res.set_header("Content-Type", "application/json");
                res.write(rec.dump());
                res.end();
                return;
            }

            std::string category = body.has("category") ? std::string(body["category"].s()) : "General";
            int age = body.has("age") ? body["age"].i() : 45;
            std::string complaint = body.has("complaint") ? std::string(body["complaint"].s()) : "";
            int hr = body.has("hr") ? body["hr"].i() : 80;
            int sbp = body.has("sbp") ? body["sbp"].i() : 120;
            int dbp = body.has("dbp") ? body["dbp"].i() : 80;
            int spo2 = body.has("spo2") ? body["spo2"].i() : 98;
            double temp = body.has("temp") ? body["temp"].d() : 37.0;
            int rr = body.has("rr") ? body["rr"].i() : 16;

            Vitals v(hr, sbp, dbp, spo2, temp, rr);
            int news2 = v.calculateNEWS2();
            int esi = 3;
            if (news2 >= 7 || (category == "Cardiac" && body.has("stElevation") && body["stElevation"].b()) || (category == "Trauma" && body.has("hemorrhage") && body["hemorrhage"].b())) {
                esi = 1;
            } else if (news2 >= 5 || spo2 <= 92 || sbp <= 90) {
                esi = 2;
            } else if (news2 >= 1) {
                esi = 3;
            } else {
                esi = 4;
            }

            auto rec = g_hospital.getAdmissionRecommendation(category, esi, news2, age, complaint);
            res.code = 200;
            res.set_header("Content-Type", "application/json");
            res.write(rec.dump());
            res.end();
        } catch (const std::exception& e) {
            crow::json::wvalue err;
            err["error"] = e.what();
            res.code = 400;
            res.set_header("Content-Type", "application/json");
            res.write(err.dump());
            res.end();
        }
    });

    // POST: Preview Priority Auto-Fill (Before Staff Approval)
    CROW_ROUTE(app, "/api/cabins/preview-autofill").methods(crow::HTTPMethod::Post)([]() {
        return g_hospital.previewSmartOptimizer();
    });

    // POST: Execute Priority Auto-Fill (Upon Staff Approval)
    CROW_ROUTE(app, "/api/cabins/execute-autofill").methods(crow::HTTPMethod::Post)([]() {
        return g_hospital.runSmartOptimizer();
    });

    // POST: Run Smart Clinical Allocation Optimizer (Legacy / Direct Alias)
    CROW_ROUTE(app, "/api/optimizer").methods(crow::HTTPMethod::Post)([]() {
        return g_hospital.runSmartOptimizer();
    });

    // POST: Trigger Mass Casualty Incident (MCI) Surge
    CROW_ROUTE(app, "/api/mci").methods(crow::HTTPMethod::Post)([](const crow::request& req) {
        std::string scenario = "Highway-48 Multi-Vehicle Collision";
        auto body = crow::json::load(req.body);
        if (body && body.has("scenario")) {
            scenario = std::string(body["scenario"].s());
        }
        return g_hospital.triggerMassCasualtyIncident(scenario);
    });

    // POST: Toggle Clinical Protocol Milestone
    CROW_ROUTE(app, "/api/milestone").methods(crow::HTTPMethod::Post)([](const crow::request& req, crow::response& res) {
        auto body = crow::json::load(req.body);
        if (!body) {
            res.code = 400;
            res.write("{\"error\": \"Invalid JSON\"}");
            res.end();
            return;
        }

        int patientId = body["patientId"].i();
        int milestoneId = body["milestoneId"].i();

        bool ok = g_hospital.togglePatientMilestone(patientId, milestoneId);
        crow::json::wvalue reply;
        reply["success"] = ok;
        res.code = ok ? 200 : 404;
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

    // POST: Simulate Patient Deterioration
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

    // GET: Hospital Floors & Multi-Floor Cabins Architecture
    CROW_ROUTE(app, "/api/floors")([]() {
        return g_hospital.getFloorsJson();
    });

    // POST: Configure Floor Cabins & Infrastructure Settings
    CROW_ROUTE(app, "/api/floors/config").methods(crow::HTTPMethod::Post)([](const crow::request& req, crow::response& res) {
        auto body = crow::json::load(req.body);
        if (!body) {
            res.code = 400;
            res.write("{\"success\":false,\"error\":\"Invalid JSON\"}");
            res.end();
            return;
        }

        int floorNum = body.has("floorNumber") ? int(body["floorNumber"].i()) : (body.has("floor") ? int(body["floor"].i()) : 0);
        std::string section = body.has("sectionName") ? std::string(body["sectionName"].s()) : (body.has("section") ? std::string(body["section"].s()) : "General Ward");
        std::string cabinId = body.has("cabinId") ? std::string(body["cabinId"].s()) : "";
        std::string action = body.has("action") ? std::string(body["action"].s()) : "add";

        bool ok = g_hospital.configureCabin(floorNum, section, cabinId, action);
        crow::json::wvalue reply;
        reply["success"] = ok;
        if (ok) reply["message"] = "Cabin " + cabinId + " successfully updated (" + action + ") on Floor " + std::to_string(floorNum);
        else reply["error"] = "Cabin configuration failed or cabin is currently occupied.";
        res.code = ok ? 200 : 400;
        res.set_header("Content-Type", "application/json");
        res.write(reply.dump());
        res.end();
    });

    // GET: Full Doctors Directory with Working Hours & Shifts
    CROW_ROUTE(app, "/api/doctors/roster")([]() {
        return g_hospital.getDoctorsRosterJson();
    });

    // POST: Update Doctor Schedule & Shifts
    CROW_ROUTE(app, "/api/doctors/schedule").methods(crow::HTTPMethod::Post)([](const crow::request& req, crow::response& res) {
        auto body = crow::json::load(req.body);
        if (!body) {
            res.code = 400;
            res.write("{\"success\":false,\"error\":\"Invalid JSON\"}");
            res.end();
            return;
        }

        int docId = body.has("doctorId") ? int(body["doctorId"].i()) : (body.has("docId") ? int(body["docId"].i()) : 0);
        std::string shift = body.has("shift") ? std::string(body["shift"].s()) : "Morning Shift (08:00 - 16:00)";
        std::string hours = body.has("workingHours") ? std::string(body["workingHours"].s()) : (body.has("hours") ? std::string(body["hours"].s()) : "08:00 - 16:00");

        bool ok = g_hospital.updateDoctorSchedule(docId, shift, hours);
        crow::json::wvalue reply;
        reply["success"] = ok;
        if (ok) reply["message"] = "Doctor #" + std::to_string(docId) + " shift schedule updated.";
        else reply["error"] = "Doctor ID not found.";
        res.code = ok ? 200 : 404;
        res.set_header("Content-Type", "application/json");
        res.write(reply.dump());
        res.end();
    });

    // GET: Master Clinical Disease Taxonomy (8 Medical Categories)
    CROW_ROUTE(app, "/api/diseases")([]() {
        return g_hospital.getDiseasesTaxonomyJson();
    });

    // GET: Dashboard Real-Time Analytics
    CROW_ROUTE(app, "/api/analytics")([]() {
        return g_hospital.getDashboardAnalyticsJson();
    });

    // POST: Role-Based Authentication (Admin, Staff Nurse, Attending Doctor)
    CROW_ROUTE(app, "/api/login").methods(crow::HTTPMethod::Post)([](const crow::request& req, crow::response& res) {
        auto body = crow::json::load(req.body);
        if (!body) {
            res.code = 400;
            res.write("{\"success\":false,\"error\":\"Invalid JSON\"}");
            res.end();
            return;
        }

        std::string role = body.has("role") ? std::string(body["role"].s()) : "staff";
        std::string username = body.has("username") ? std::string(body["username"].s()) : "admin";

        crow::json::wvalue reply;
        reply["success"] = true;
        reply["role"] = role;
        reply["username"] = username;
        if (role == "admin") {
            reply["displayName"] = "Dr. S. K. Joshi (Chief Hospital Administrator)";
            std::vector<crow::json::wvalue> perms;
            perms.push_back("CONFIG_FLOORS");
            perms.push_back("CONFIG_CABINS");
            perms.push_back("SCHEDULE_ROSTER");
            perms.push_back("AUDIT_RECORDS");
            perms.push_back("DISASTER_MGMT");
            reply["permissions"] = std::move(perms);
        } else if (role == "doctor") {
            reply["displayName"] = "Dr. A. Kulkarni (Attending Cardiologist)";
            std::vector<crow::json::wvalue> perms;
            perms.push_back("VIEW_DOSSIER");
            perms.push_back("ORDER_LABS");
            perms.push_back("CHECK_CDSS");
            perms.push_back("PRESCRIBE_DRUGS");
            perms.push_back("DISCHARGE");
            reply["permissions"] = std::move(perms);
        } else {
            reply["displayName"] = "Nurse Sunita R. (Triage Charge Nurse)";
            std::vector<crow::json::wvalue> perms;
            perms.push_back("INTAKE_PATIENTS");
            perms.push_back("RE_TRIAGE");
            perms.push_back("ADMIT_BAY");
            perms.push_back("TRIGGER_MCI");
            reply["permissions"] = std::move(perms);
        }
        reply["token"] = "auth_" + role + "_token_verified";

        res.code = 200;
        res.set_header("Content-Type", "application/json");
        res.write(reply.dump());
        res.end();
    });

#ifdef _WIN32
    HWND hConsole = GetConsoleWindow();
    if (hConsole != NULL) {
        ShowWindow(hConsole, SW_HIDE);
    }

    std::thread([]() {
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        ShellExecuteA(NULL, "open", "http://localhost:8080", NULL, NULL, SW_SHOWNORMAL);
    }).detach();
#endif

    app.signal_clear();

    try {
        app.port(8080).multithreaded().run();
    } catch (const std::exception& e) {
        std::cerr << "[FATAL EXCEPTION] " << e.what() << std::endl;
    } catch (...) {
        std::cerr << "[FATAL EXCEPTION] Unknown exception in run()" << std::endl;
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
