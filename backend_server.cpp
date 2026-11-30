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
// PART 5: DOCTOR CLASS (Derived from Person)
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
// PART 7: BED STRUCTURE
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
// PART 8: HOSPITAL SYSTEM CORE ENGINE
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
        beds.push_back({"TRAUMA-1", "TRAUMA", false, nullptr, "None"});
        beds.push_back({"TRAUMA-2", "TRAUMA", false, nullptr, "None"});
        beds.push_back({"ICU-1", "ICU", false, nullptr, "None"});
        beds.push_back({"ICU-2", "ICU", false, nullptr, "None"});
        beds.push_back({"OBS-1", "OBS", false, nullptr, "None"});
        beds.push_back({"OBS-2", "OBS", false, nullptr, "None"});
        beds.push_back({"OBS-3", "OBS", false, nullptr, "None"});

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

    // Heuristic Clinical Decision Support: Multi-Criteria Bed Optimization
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
                if (!b.isOccupied && b.bayType == pref) {
                    target = &b;
                    break;
                }
            }
            if (!target) {
                for (auto& b : beds) {
                    if (!b.isOccupied) {
                        target = &b;
                        break;
                    }
                }
            }

            if (!target) {
                ++it;
                continue;
            }

            // Find matching specialist
            std::string matchedDoc = "Dr. R. Mehta";
            for (auto& d : doctors) {
                if (d.getAvailability()) {
                    if ((pref == "ICU" && d.getSpecialization() == "Cardiology") ||
                        (pref == "TRAUMA" && d.getSpecialization() == "Trauma Surgery") ||
                        (pref == "PEDIATRICS" && d.getSpecialization() == "Pediatrics")) {
                        matchedDoc = d.getName();
                        break;
                    }
                }
            }

            crow::json::wvalue item;
            item["patientId"] = p->getId();
            item["patientName"] = p->getName();
            item["bedId"] = target->bedId;
            item["doctor"] = matchedDoc;
            item["acuity"] = p->getEsiTier();
            item["news2"] = p->getNews2Score();
            item["rationale"] = "Optimal match: ESI-" + std::to_string(p->getEsiTier()) + " with NEWS2=" + std::to_string(p->getNews2Score()) + " allocated to " + target->bayType + " bay under " + matchedDoc;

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
        res["assignments"] = std::move(assignments);
        res["message"] = "Smart Clinical Optimizer completed. " + std::to_string(matched) + " patients allocated to optimal bays & specialists.";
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

    // POST: Run Smart Clinical Allocation Optimizer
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

    std::cout << "[INFO] Hospital Emergency Triage Web Command Center ready!" << std::endl;
    std::cout << "[INFO] Listening on http://localhost:8080" << std::endl;

#ifdef _WIN32
    std::thread([]() {
        std::this_thread::sleep_for(std::chrono::milliseconds(300));
        ShellExecuteA(NULL, "open", "http://localhost:8080", NULL, NULL, SW_SHOWNORMAL);
    }).detach();
#endif

    try {
        app.port(8080).multithreaded().run();
    } catch (...) {
        // Multi-instance safe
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
