#define _WIN32_WINNT 0x0600
#include <windows.h>
#include <commctrl.h>
#include <vector>
#include <string>
#include <algorithm>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <stdexcept>

using namespace std;

// ==========================================
// Part 1: Vitals Class
// ==========================================
class Vitals {
private:
    int heartRate;
    int systolicBP;
    int spo2;

public:
    Vitals() : heartRate(75), systolicBP(120), spo2(98) {}

    Vitals(int hr, int bp, int o2) {
        setHeartRate(hr);
        setSystolicBP(bp);
        setSpo2(o2);
    }

    int getHeartRate() const { return heartRate; }
    int getSystolicBP() const { return systolicBP; }
    int getSpo2() const { return spo2; }

    void setHeartRate(int hr) {
        if (hr < 0 || hr > 300) {
            throw invalid_argument("Heart Rate must be between 0 and 300 bpm.");
        }
        heartRate = hr;
    }

    void setSystolicBP(int bp) {
        if (bp < 0 || bp > 300) {
            throw invalid_argument("Blood Pressure must be between 0 and 300 mmHg.");
        }
        systolicBP = bp;
    }

    void setSpo2(int o2) {
        if (o2 < 0 || o2 > 100) {
            throw invalid_argument("SpO2 oxygen saturation must be between 0 and 100%.");
        }
        spo2 = o2;
    }

    string toString() const {
        return "HR: " + to_string(heartRate) + " bpm | BP: " + to_string(systolicBP) + " mmHg | SpO2: " + to_string(spo2) + "%";
    }
};

// ==========================================
// Part 2: Person Class
// ==========================================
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

    virtual string getDetails() const {
        return "ID: " + id + " | Name: " + name + " | Age: " + to_string(age) + " | Phone: " + phone;
    }
};

// ==========================================
// Part 3: Doctor Class
// ==========================================
class Doctor : public Person {
private:
    string specialty;
    string cabinRoom;
    bool isAvailable;
    string currentPatientId;

public:
    Doctor(string id, string name, int age, string phone, string spec, string cabin)
        : Person(id, name, age, phone), specialty(spec), cabinRoom(cabin), isAvailable(true), currentPatientId("None") {}

    virtual ~Doctor() {}

    string getSpecialty() const { return specialty; }
    string getCabin() const { return cabinRoom; }
    bool checkAvailable() const { return isAvailable; }
    string getCurrentPatient() const { return currentPatientId; }

    void assignPatient(string patientId) {
        isAvailable = false;
        currentPatientId = patientId;
    }

    void releaseDoctor() {
        isAvailable = true;
        currentPatientId = "None";
    }

    virtual string getDetails() const override {
        return Person::getDetails() + " | Specialty: " + specialty + " | Room: " + cabinRoom + " | Status: " + (isAvailable ? "AVAILABLE" : ("BUSY with " + currentPatientId));
    }
};

// ==========================================
// Part 4: Patient Class
// ==========================================
class Patient : public Person {
protected:
    string chiefComplaint;
    Vitals vitals;
    int priorityLevel;
    int arrivalOrder;
    string assignedDoctorName;
    string assignedBed;

public:
    Patient(string id, string name, int age, string phone, string complaint, Vitals v, int order = 0)
        : Person(id, name, age, phone), chiefComplaint(complaint), vitals(v), priorityLevel(3), arrivalOrder(order),
          assignedDoctorName("Pending"), assignedBed("Waiting Hall") {}

    virtual ~Patient() {}

    Vitals getVitals() const { return vitals; }
    int getPriorityLevel() const { return priorityLevel; }
    string getComplaint() const { return chiefComplaint; }
    int getArrivalOrder() const { return arrivalOrder; }
    string getAssignedDoctor() const { return assignedDoctorName; }
    string getAssignedBed() const { return assignedBed; }

    void setPriorityLevel(int p) { priorityLevel = p; }
    void setArrivalOrder(int order) { arrivalOrder = order; }
    void updateVitals(const Vitals& v) { vitals = v; }
    void setAssignedDoctor(string doc) { assignedDoctorName = doc; }
    void setAssignedBed(string bed) { assignedBed = bed; }

    virtual string getPatientType() const { return "General"; }

    string getPriorityString() const {
        if (priorityLevel == 1) return "[LEVEL 1 - CRITICAL (RED)]";
        if (priorityLevel == 2) return "[LEVEL 2 - URGENT (YELLOW)]";
        return "[LEVEL 3 - NORMAL (GREEN)]";
    }

    virtual string getDetails() const override {
        return Person::getDetails() + " | Type: " + getPatientType() + " | Priority: " + getPriorityString() + "\n   Complaint: " + chiefComplaint + "\n   Vitals: " + vitals.toString() + "\n   Assigned: " + assignedDoctorName + " | Bed: " + assignedBed;
    }

    bool operator<(const Patient& other) const {
        if (this->priorityLevel != other.priorityLevel) {
            return this->priorityLevel < other.priorityLevel;
        }
        return this->arrivalOrder < other.arrivalOrder;
    }
};

// ==========================================
// Part 5: Specialized Patient Classes
// ==========================================
class CardiacPatient : public Patient {
private:
    bool severeChestPain;
    string ecgStatus;

public:
    CardiacPatient(string id, string name, int age, string phone, string complaint, 
                   Vitals v, bool chestPain, string ecg, int order = 0)
        : Patient(id, name, age, phone, complaint, v, order), 
          severeChestPain(chestPain), ecgStatus(ecg) {}

    virtual string getPatientType() const override { return "Cardiac"; }
    bool hasSevereChestPain() const { return severeChestPain; }
    string getECGStatus() const { return ecgStatus; }

    virtual string getDetails() const override {
        return Patient::getDetails() + "\n   [Cardiac] Chest Pain: " + (severeChestPain ? "YES" : "No") + " | ECG: " + ecgStatus;
    }
};

class TraumaPatient : public Patient {
private:
    string injuryType;
    bool activeBleeding;

public:
    TraumaPatient(string id, string name, int age, string phone, string complaint, 
                  Vitals v, string injury, bool bleeding, int order = 0)
        : Patient(id, name, age, phone, complaint, v, order), 
          injuryType(injury), activeBleeding(bleeding) {}

    virtual string getPatientType() const override { return "Trauma"; }
    string getInjuryType() const { return injuryType; }
    bool hasActiveBleeding() const { return activeBleeding; }

    virtual string getDetails() const override {
        return Patient::getDetails() + "\n   [Trauma] Injury: " + injuryType + " | Bleed: " + (activeBleeding ? "YES (High Risk)" : "No");
    }
};

// ==========================================
// Part 6: Bed & Facility Manager Class
// ==========================================
class BedManager {
private:
    int icuBedsAvailable;
    int icuBedsTotal;
    int traumaBaysAvailable;
    int traumaBaysTotal;
    int generalBedsAvailable;
    int generalBedsTotal;

public:
    BedManager() 
        : icuBedsAvailable(2), icuBedsTotal(2),
          traumaBaysAvailable(2), traumaBaysTotal(2),
          generalBedsAvailable(6), generalBedsTotal(6) {}

    string allocateBed(int priority, const string& patientType) {
        if (priority == 1) {
            if (patientType == "Trauma" && traumaBaysAvailable > 0) {
                traumaBaysAvailable--;
                return "Trauma Resuscitation Bay #" + to_string(traumaBaysTotal - traumaBaysAvailable);
            }
            if (icuBedsAvailable > 0) {
                icuBedsAvailable--;
                return "ICU Resuscitation Bed #" + to_string(icuBedsTotal - icuBedsAvailable);
            }
            if (traumaBaysAvailable > 0) {
                traumaBaysAvailable--;
                return "Emergency Bay #" + to_string(traumaBaysTotal - traumaBaysAvailable);
            }
        } else if (priority == 2) {
            if (generalBedsAvailable > 0) {
                generalBedsAvailable--;
                return "Observation Bed #" + to_string(generalBedsTotal - generalBedsAvailable);
            }
        } else {
            if (generalBedsAvailable > 0) {
                generalBedsAvailable--;
                return "Daycare Bed #" + to_string(generalBedsTotal - generalBedsAvailable);
            }
        }
        return "Overflow Ambulatory Bay";
    }

    void resetBeds() {
        icuBedsAvailable = icuBedsTotal;
        traumaBaysAvailable = traumaBaysTotal;
        generalBedsAvailable = generalBedsTotal;
    }

    int getICUAvailable() const { return icuBedsAvailable; }
    int getICUTotal() const { return icuBedsTotal; }
    int getTraumaAvailable() const { return traumaBaysAvailable; }
    int getTraumaTotal() const { return traumaBaysTotal; }
    int getGeneralAvailable() const { return generalBedsAvailable; }
    int getGeneralTotal() const { return generalBedsTotal; }
};

// ==========================================
// Part 7: Hospital System Controller
// ==========================================
class HospitalSystem {
private:
    vector<Patient*> waitingQueue;
    vector<Doctor> doctors;
    BedManager bedManager;
    int patientCounter;

    void initializeDoctors() {
        doctors.clear();
        doctors.push_back(Doctor("DOC01", "Dr. A. Kulkarni", 46, "+91-9822001122", "Cardiology", "Bay C-1"));
        doctors.push_back(Doctor("DOC02", "Dr. P. Deshmukh", 42, "+91-9822003344", "Trauma Surgery", "Bay T-1"));
        doctors.push_back(Doctor("DOC03", "Dr. S. Mehta", 38, "+91-9822005566", "General Emergency", "Bay G-1"));
        doctors.push_back(Doctor("DOC04", "Dr. N. Patil", 35, "+91-9822007788", "General Emergency", "Bay G-2"));
    }

public:
    HospitalSystem() : patientCounter(0) {
        initializeDoctors();
    }

    ~HospitalSystem() {
        clearQueue();
    }

    void clearQueue() {
        for (Patient* p : waitingQueue) {
            delete p;
        }
        waitingQueue.clear();
        patientCounter = 0;
        bedManager.resetBeds();
        initializeDoctors();
    }

    int calculatePriority(const Vitals& v) {
        int newsScore = 0;

        if (v.getSpo2() <= 91) newsScore += 3;
        else if (v.getSpo2() <= 93) newsScore += 2;
        else if (v.getSpo2() <= 95) newsScore += 1;

        if (v.getHeartRate() >= 131 || v.getHeartRate() <= 40) newsScore += 3;
        else if (v.getHeartRate() >= 111 || v.getHeartRate() <= 50) newsScore += 2;
        else if (v.getHeartRate() >= 91) newsScore += 1;

        if (v.getSystolicBP() <= 90 || v.getSystolicBP() >= 220) newsScore += 3;
        else if (v.getSystolicBP() <= 100) newsScore += 2;
        else if (v.getSystolicBP() <= 110) newsScore += 1;

        if (newsScore >= 5 || v.getSpo2() < 88 || v.getSystolicBP() < 80 || v.getHeartRate() > 130) {
            return 1;
        } else if (newsScore >= 2 || v.getSpo2() < 94 || v.getHeartRate() > 100) {
            return 2;
        }
        return 3;
    }

    void registerPatient(Patient* p) {
        patientCounter++;
        p->setArrivalOrder(patientCounter);

        int priority = calculatePriority(p->getVitals());
        p->setPriorityLevel(priority);

        waitingQueue.push_back(p);
        sortQueue();
    }

    void sortQueue() {
        sort(waitingQueue.begin(), waitingQueue.end(), [](Patient* a, Patient* b) {
            return (*a) < (*b);
        });
    }

    Doctor* findBestDoctor(const string& patientType) {
        string targetSpecialty = "General Emergency";
        if (patientType == "Cardiac") targetSpecialty = "Cardiology";
        else if (patientType == "Trauma") targetSpecialty = "Trauma Surgery";

        for (Doctor& doc : doctors) {
            if (doc.getSpecialty() == targetSpecialty && doc.checkAvailable()) {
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

    Patient* admitNextPatient(Doctor*& outDoc, string& outBed) {
        if (waitingQueue.empty()) return nullptr;

        Patient* nextPatient = waitingQueue.front();
        waitingQueue.erase(waitingQueue.begin());

        outDoc = findBestDoctor(nextPatient->getPatientType());
        string docName = "Emergency Medical Officer (Rotational)";

        if (outDoc != nullptr) {
            outDoc->assignPatient(nextPatient->getId());
            docName = outDoc->getName() + " (" + outDoc->getSpecialty() + ")";
        }

        outBed = bedManager.allocateBed(nextPatient->getPriorityLevel(), nextPatient->getPatientType());
        nextPatient->setAssignedDoctor(docName);
        nextPatient->setAssignedBed(outBed);

        return nextPatient;
    }

    bool reTriagePatient(const string& id, int newHR, int newBP, int newSpO2, 
                         int& oldPri, int& newPri, int& oldRank, int& newRank, string& pName) {
        for (size_t i = 0; i < waitingQueue.size(); i++) {
            if (waitingQueue[i]->getId() == id) {
                oldRank = (int)i + 1;
                oldPri = waitingQueue[i]->getPriorityLevel();
                pName = waitingQueue[i]->getName();

                Vitals newV(newHR, newBP, newSpO2);
                waitingQueue[i]->updateVitals(newV);
                newPri = calculatePriority(newV);
                waitingQueue[i]->setPriorityLevel(newPri);

                sortQueue();

                for (size_t j = 0; j < waitingQueue.size(); j++) {
                    if (waitingQueue[j]->getId() == id) {
                        newRank = (int)j + 1;
                        break;
                    }
                }
                return true;
            }
        }
        return false;
    }

    void loadSamplePatients() {
        Vitals v1(72, 118, 99);
        registerPatient(new Patient("P101", "Siddharth Verma", 29, "+91-9876500001", "Mild ankle sprain", v1));

        Vitals v2(108, 125, 93);
        registerPatient(new Patient("P102", "Ananya Sen", 24, "+91-9876500002", "High fever with breathing difficulty", v2));

        Vitals v3(140, 75, 87);
        registerPatient(new CardiacPatient("P103", "Rajesh Sharma", 58, "+91-9876500003", 
                                           "Crushing chest pain radiating to left arm", v3, true, "ST Elevation Present"));

        Vitals v4(135, 78, 86);
        registerPatient(new TraumaPatient("P104", "Vikram Malhotra", 32, "+91-9876500004", 
                                          "Bike accident with severe bleeding", v4, "Compound Fracture", true));
    }

    bool saveReportToFile(string filename = "triage_report.txt") const {
        ofstream outFile(filename);
        if (!outFile) return false;

        outFile << "======================================================================\n";
        outFile << "               HOSPITAL EMERGENCY TRIAGE & BED AUDIT REPORT           \n";
        outFile << "======================================================================\n\n";

        outFile << "1. BED OCCUPANCY STATUS:\n";
        outFile << "   ICU Beds Available        : " << bedManager.getICUAvailable() << " / " << bedManager.getICUTotal() << "\n";
        outFile << "   Trauma Emergency Bays     : " << bedManager.getTraumaAvailable() << " / " << bedManager.getTraumaTotal() << "\n";
        outFile << "   General Observation Beds  : " << bedManager.getGeneralAvailable() << " / " << bedManager.getGeneralTotal() << "\n\n";

        outFile << "2. ON-DUTY DOCTOR ROSTER:\n";
        for (const Doctor& doc : doctors) {
            outFile << "   - " << doc.getName() << " (" << doc.getSpecialty() << ") | "
                    << (doc.checkAvailable() ? "AVAILABLE" : ("BUSY with " + doc.getCurrentPatient()))
                    << " | Room: " << doc.getCabin() << "\n";
        }
        outFile << "\n";

        outFile << "3. LIVE PATIENTS IN WAITING QUEUE:\n";
        if (waitingQueue.empty()) {
            outFile << "   No patients currently waiting in queue.\n";
        } else {
            int rank = 1;
            for (const Patient* p : waitingQueue) {
                outFile << "   Rank #" << rank++ << " | ID: " << p->getId() 
                        << " | Name: " << p->getName() << " | Type: " << p->getPatientType() 
                        << " | Age: " << p->getAge() << "\n";
                outFile << "   Priority : " << p->getPriorityString() << "\n";
                outFile << "   Complaint: " << p->getComplaint() << "\n";
                outFile << "   Vitals   : HR=" << p->getVitals().getHeartRate() 
                        << " bpm, BP=" << p->getVitals().getSystolicBP() 
                        << " mmHg, SpO2=" << p->getVitals().getSpo2() << "%\n";
                outFile << "   -------------------------------------------------------------------\n";
            }
        }
        outFile.close();
        return true;
    }

    const vector<Patient*>& getQueue() const { return waitingQueue; }
    const vector<Doctor>& getDoctors() const { return doctors; }
    const BedManager& getBedManager() const { return bedManager; }

    int getCountByPriority(int p) const {
        int count = 0;
        for (const Patient* pt : waitingQueue) {
            if (pt->getPriorityLevel() == p) count++;
        }
        return count;
    }
};

// Global Hospital System Instance
static HospitalSystem g_hospital;

// GUI Control IDs
#define ID_BTN_LOAD_SAMPLE    1001
#define ID_BTN_REGISTER       1002
#define ID_BTN_RETRIAGE       1003
#define ID_BTN_ADMIT          1004
#define ID_BTN_ROSTER         1005
#define ID_BTN_EXPORT         1006
#define ID_BTN_CLEAR          1007
#define ID_BTN_ABOUT          1008
#define ID_LISTVIEW           2001
#define ID_STATUSBAR          3001

// Global GUI Handles & Fonts
HWND g_hwndMain = NULL;
HWND g_hwndLV = NULL;
HWND g_hwndStatus = NULL;
HFONT g_hFontTitle = NULL;
HFONT g_hFontSub = NULL;
HFONT g_hFontBold = NULL;
HFONT g_hFontNormal = NULL;
HFONT g_hFontKPI = NULL;

// Forward Declarations
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
void RefreshQueueTable();
void UpdateKPIsAndStatus();
void ShowRegistrationDialog(HWND hwndParent);
void ShowReTriageDialog(HWND hwndParent);
void ShowDoctorBedDialog(HWND hwndParent);
void ShowAboutDialog(HWND hwndParent);

// ==========================================
// Part 8: Win32 GUI Main & Message Loop
// ==========================================
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    (void)hPrevInstance; (void)lpCmdLine;

    INITCOMMONCONTROLSEX icex;
    memset(&icex, 0, sizeof(icex));
    icex.dwSize = sizeof(INITCOMMONCONTROLSEX);
    icex.dwICC = ICC_LISTVIEW_CLASSES | ICC_BAR_CLASSES | ICC_STANDARD_CLASSES;
    InitCommonControlsEx(&icex);

    WNDCLASSEX wc;
    memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(WNDCLASSEX);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = "HospitalTriageGUIClass";

    if (!RegisterClassEx(&wc)) {
        MessageBox(NULL, "Window Registration Failed!", "Error", MB_ICONEXCLAMATION | MB_OK);
        return 0;
    }

    g_hFontTitle = CreateFont(22, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "Segoe UI");
    g_hFontSub = CreateFont(13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "Segoe UI");
    g_hFontBold = CreateFont(14, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "Segoe UI");
    g_hFontNormal = CreateFont(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "Segoe UI");
    g_hFontKPI = CreateFont(18, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "Segoe UI");

    int winWidth = 1240;
    int winHeight = 780;
    int scrWidth = GetSystemMetrics(SM_CXSCREEN);
    int scrHeight = GetSystemMetrics(SM_CYSCREEN);
    int posX = (scrWidth - winWidth) / 2;
    int posY = (scrHeight - winHeight) / 2;

    g_hwndMain = CreateWindowEx(
        0,
        "HospitalTriageGUIClass",
        "Hospital Emergency Triage & Clinical Acuity System (OOPS C++ GUI)",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        posX, posY, winWidth, winHeight,
        NULL, NULL, hInstance, NULL
    );

    if (!g_hwndMain) {
        MessageBox(NULL, "Window Creation Failed!", "Error", MB_ICONEXCLAMATION | MB_OK);
        return 0;
    }

    ShowWindow(g_hwndMain, nCmdShow);
    UpdateWindow(g_hwndMain);

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    DeleteObject(g_hFontTitle);
    DeleteObject(g_hFontSub);
    DeleteObject(g_hFontBold);
    DeleteObject(g_hFontNormal);
    DeleteObject(g_hFontKPI);

    return (int)msg.wParam;
}

// Window Procedure
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            HINSTANCE hInst = ((LPCREATESTRUCT)lParam)->hInstance;

            // Action Buttons
            int btnY = 150;
            int btnH = 34;

            HWND btn1 = CreateWindow("BUTTON", "⚡ Demo Patients", WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON, 20, btnY, 135, btnH, hwnd, (HMENU)ID_BTN_LOAD_SAMPLE, hInst, NULL);
            HWND btn2 = CreateWindow("BUTTON", "➕ Register Patient", WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON, 165, btnY, 145, btnH, hwnd, (HMENU)ID_BTN_REGISTER, hInst, NULL);
            HWND btn3 = CreateWindow("BUTTON", "🚨 Dynamic Re-Triage", WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON, 320, btnY, 160, btnH, hwnd, (HMENU)ID_BTN_RETRIAGE, hInst, NULL);
            HWND btn4 = CreateWindow("BUTTON", "🩺 Admit Patient (Rank #1)", WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON, 490, btnY, 185, btnH, hwnd, (HMENU)ID_BTN_ADMIT, hInst, NULL);
            HWND btn5 = CreateWindow("BUTTON", "🛏️ Beds & Doctors", WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON, 685, btnY, 135, btnH, hwnd, (HMENU)ID_BTN_ROSTER, hInst, NULL);
            HWND btn6 = CreateWindow("BUTTON", "📄 Export Report", WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON, 830, btnY, 130, btnH, hwnd, (HMENU)ID_BTN_EXPORT, hInst, NULL);
            HWND btn7 = CreateWindow("BUTTON", "🧹 Clear Queue", WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON, 970, btnY, 115, btnH, hwnd, (HMENU)ID_BTN_CLEAR, hInst, NULL);
            HWND btn8 = CreateWindow("BUTTON", "ℹ️ OOPS Info", WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON, 1095, btnY, 110, btnH, hwnd, (HMENU)ID_BTN_ABOUT, hInst, NULL);

            SendMessage(btn1, WM_SETFONT, (WPARAM)g_hFontBold, TRUE);
            SendMessage(btn2, WM_SETFONT, (WPARAM)g_hFontBold, TRUE);
            SendMessage(btn3, WM_SETFONT, (WPARAM)g_hFontBold, TRUE);
            SendMessage(btn4, WM_SETFONT, (WPARAM)g_hFontBold, TRUE);
            SendMessage(btn5, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);
            SendMessage(btn6, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);
            SendMessage(btn7, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);
            SendMessage(btn8, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);

            // Create ListView for Waiting Queue
            g_hwndLV = CreateWindowEx(
                0, WC_LISTVIEW, "",
                WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL | WS_BORDER,
                20, 195, 1185, 500,
                hwnd, (HMENU)ID_LISTVIEW, hInst, NULL
            );

            ListView_SetExtendedListViewStyle(g_hwndLV, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER);
            SendMessage(g_hwndLV, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);

            // Add ListView Columns
            LVCOLUMN lvc;
            memset(&lvc, 0, sizeof(lvc));
            lvc.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;

            struct ColDef { const char* title; int width; };
            ColDef cols[] = {
                { "Rank", 50 },
                { "Acuity Priority", 145 },
                { "ID", 65 },
                { "Patient Name", 140 },
                { "Age", 45 },
                { "Category", 85 },
                { "Chief Complaint", 230 },
                { "HR (bpm)", 65 },
                { "BP (mmHg)", 75 },
                { "SpO2 (%)", 65 },
                { "Bed / Bay Allocation", 130 },
                { "Attending Doctor", 160 }
            };

            for (int i = 0; i < 12; i++) {
                lvc.iSubItem = i;
                lvc.pszText = (LPSTR)cols[i].title;
                lvc.cx = cols[i].width;
                ListView_InsertColumn(g_hwndLV, i, &lvc);
            }

            // Create Status Bar
            g_hwndStatus = CreateWindowEx(
                0, STATUSCLASSNAME, "",
                WS_CHILD | WS_VISIBLE | SBARS_SIZEGRIP,
                0, 0, 0, 0, hwnd, (HMENU)ID_STATUSBAR, hInst, NULL
            );

            UpdateKPIsAndStatus();
            break;
        }

        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);

            // Top Header Banner
            RECT rcHeader = { 0, 0, 1240, 72 };
            HBRUSH hBrBanner = CreateSolidBrush(RGB(18, 52, 86));
            FillRect(hdc, &rcHeader, hBrBanner);
            DeleteObject(hBrBanner);

            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, RGB(255, 255, 255));
            SelectObject(hdc, g_hFontTitle);
            TextOut(hdc, 25, 12, "HOSPITAL EMERGENCY TRIAGE & ACUITY SYSTEM", 41);

            SetTextColor(hdc, RGB(180, 220, 245));
            SelectObject(hdc, g_hFontSub);
            TextOut(hdc, 26, 42, "Real-Time NEWS2 Acuity Prioritization, Dynamic Re-Triage & Doctor-Bed Matching | C++ OOPS Course Project", 104);

            // KPI Metric Cards (Y: 82 to 140)
            int kpiW = 227;
            int kpiH = 55;
            int kpiY = 82;

            struct KPICard {
                int x; COLORREF bg; COLORREF border; COLORREF textClr;
                string label; string value;
            };

            int cCrit = g_hospital.getCountByPriority(1);
            int cUrg = g_hospital.getCountByPriority(2);
            int cNorm = g_hospital.getCountByPriority(3);
            int icuAvail = g_hospital.getBedManager().getICUAvailable();
            int docAvail = 0;
            for (const auto& d : g_hospital.getDoctors()) if (d.checkAvailable()) docAvail++;

            KPICard cards[] = {
                { 20,  RGB(255, 235, 235), RGB(230, 80, 80),   RGB(180, 0, 0),   "CRITICAL (LEVEL 1)", to_string(cCrit) + " Patients" },
                { 260, RGB(255, 250, 225), RGB(230, 180, 60),  RGB(160, 100, 0), "URGENT (LEVEL 2)",   to_string(cUrg) + " Patients" },
                { 500, RGB(235, 255, 235), RGB(80, 180, 80),   RGB(0, 130, 30),  "NORMAL (LEVEL 3)",   to_string(cNorm) + " Patients" },
                { 740, RGB(235, 245, 255), RGB(80, 140, 220),  RGB(15, 80, 180), "ICU BEDS AVAIL",     to_string(icuAvail) + " / 2 Available" },
                { 980, RGB(245, 238, 255), RGB(160, 100, 230), RGB(100, 30, 180),"ON-DUTY DOCTORS",    to_string(docAvail) + " / 4 Available" }
            };

            for (int i = 0; i < 5; i++) {
                RECT rcCard = { cards[i].x, kpiY, cards[i].x + kpiW, kpiY + kpiH };
                HBRUSH hBr = CreateSolidBrush(cards[i].bg);
                HPEN hPen = CreatePen(PS_SOLID, 1, cards[i].border);
                SelectObject(hdc, hBr);
                SelectObject(hdc, hPen);
                RoundRect(hdc, rcCard.left, rcCard.top, rcCard.right, rcCard.bottom, 8, 8);
                DeleteObject(hBr);
                DeleteObject(hPen);

                SetTextColor(hdc, RGB(90, 90, 90));
                SelectObject(hdc, g_hFontSub);
                TextOut(hdc, cards[i].x + 12, kpiY + 7, cards[i].label.c_str(), (int)cards[i].label.length());

                SetTextColor(hdc, cards[i].textClr);
                SelectObject(hdc, g_hFontKPI);
                TextOut(hdc, cards[i].x + 12, kpiY + 24, cards[i].value.c_str(), (int)cards[i].value.length());
            }

            EndPaint(hwnd, &ps);
            break;
        }

        case WM_NOTIFY: {
            LPNMHDR pnmh = (LPNMHDR)lParam;
            if (pnmh->idFrom == ID_LISTVIEW && pnmh->code == NM_CUSTOMDRAW) {
                LPNMLVCUSTOMDRAW pLVCD = (LPNMLVCUSTOMDRAW)lParam;
                switch (pLVCD->nmcd.dwDrawStage) {
                    case CDDS_PREPAINT:
                        return CDRF_NOTIFYITEMDRAW;
                    case CDDS_ITEMPREPAINT: {
                        int itemIndex = (int)pLVCD->nmcd.dwItemSpec;
                        const auto& queue = g_hospital.getQueue();
                        if (itemIndex >= 0 && itemIndex < (int)queue.size()) {
                            int pri = queue[itemIndex]->getPriorityLevel();
                            if (pri == 1) {
                                pLVCD->clrTextBk = RGB(255, 232, 232);
                                pLVCD->clrText = RGB(170, 0, 0);
                            } else if (pri == 2) {
                                pLVCD->clrTextBk = RGB(255, 250, 225);
                                pLVCD->clrText = RGB(160, 100, 0);
                            } else {
                                pLVCD->clrTextBk = RGB(235, 255, 235);
                                pLVCD->clrText = RGB(0, 120, 30);
                            }
                        }
                        return CDRF_NEWFONT;
                    }
                    default:
                        return CDRF_DODEFAULT;
                }
            }
            break;
        }

        case WM_COMMAND: {
            int wmId = LOWORD(wParam);
            switch (wmId) {
                case ID_BTN_LOAD_SAMPLE: {
                    g_hospital.loadSamplePatients();
                    RefreshQueueTable();
                    UpdateKPIsAndStatus();
                    MessageBox(hwnd, "4 Clinical Sample Patients Successfully Loaded into Live Triage Queue!\nPatients have been automatically prioritized by NEWS2 physiological acuity.", "Demo Loaded", MB_OK | MB_ICONINFORMATION);
                    break;
                }

                case ID_BTN_REGISTER: {
                    ShowRegistrationDialog(hwnd);
                    break;
                }

                case ID_BTN_RETRIAGE: {
                    ShowReTriageDialog(hwnd);
                    break;
                }

                case ID_BTN_ADMIT: {
                    Doctor* assignedDoc = nullptr;
                    string assignedBed;
                    Patient* p = g_hospital.admitNextPatient(assignedDoc, assignedBed);

                    if (!p) {
                        MessageBox(hwnd, "Waiting Room is currently clear! No patient is in the triage queue.", "Queue Empty", MB_OK | MB_ICONINFORMATION);
                    } else {
                        string msgSlip = "=====================================================\n";
                        msgSlip += "        PATIENT ADMITTED & TRANSFERRED TO DOCTOR     \n";
                        msgSlip += "=====================================================\n\n";
                        msgSlip += "Patient ID    : " + p->getId() + "\n";
                        msgSlip += "Patient Name  : " + p->getName() + " (Age: " + to_string(p->getAge()) + ")\n";
                        msgSlip += "Acuity Level  : " + p->getPriorityString() + "\n";
                        msgSlip += "Category      : " + p->getPatientType() + " Emergency\n";
                        msgSlip += "Complaint     : " + p->getComplaint() + "\n";
                        msgSlip += "Vitals        : " + p->getVitals().toString() + "\n\n";
                        msgSlip += "--- CLINICAL RESOURCE ALLOCATION ---\n";
                        msgSlip += "Attending MD  : " + p->getAssignedDoctor() + "\n";
                        msgSlip += "Allocated Bay : " + p->getAssignedBed() + "\n";
                        if (assignedDoc) {
                            msgSlip += "Doctor Cabin  : " + assignedDoc->getCabin() + "\n";
                        }
                        msgSlip += "\nAction: Immediate transfer under doctor supervision.";

                        MessageBox(hwnd, msgSlip.c_str(), "Patient Admitted & Assigned", MB_OK | MB_ICONINFORMATION);
                        delete p;
                        RefreshQueueTable();
                        UpdateKPIsAndStatus();
                    }
                    break;
                }

                case ID_BTN_ROSTER: {
                    ShowDoctorBedDialog(hwnd);
                    break;
                }

                case ID_BTN_EXPORT: {
                    if (g_hospital.saveReportToFile("triage_report.txt")) {
                        MessageBox(hwnd, "Comprehensive Hospital Audit & Triage Report successfully exported to:\n'triage_report.txt'", "Report Exported", MB_OK | MB_ICONINFORMATION);
                    } else {
                        MessageBox(hwnd, "Failed to write audit report to file.", "Export Error", MB_OK | MB_ICONERROR);
                    }
                    break;
                }

                case ID_BTN_CLEAR: {
                    if (MessageBox(hwnd, "Are you sure you want to clear the triage queue and reset all doctor/bed allocations?", "Confirm Reset", MB_YESNO | MB_ICONQUESTION) == IDYES) {
                        g_hospital.clearQueue();
                        RefreshQueueTable();
                        UpdateKPIsAndStatus();
                    }
                    break;
                }

                case ID_BTN_ABOUT: {
                    ShowAboutDialog(hwnd);
                    break;
                }
            }
            break;
        }

        case WM_DESTROY: {
            PostQuitMessage(0);
            break;
        }

        default:
            return DefWindowProc(hwnd, msg, wParam, lParam);
    }
    return 0;
}

// Refresh Table Function
void RefreshQueueTable() {
    ListView_DeleteAllItems(g_hwndLV);
    const auto& queue = g_hospital.getQueue();

    for (size_t i = 0; i < queue.size(); i++) {
        const Patient* p = queue[i];

        string rankStr = "#" + to_string(i + 1);
        string priStr = p->getPriorityString();
        string idStr = p->getId();
        string nameStr = p->getName();
        string ageStr = to_string(p->getAge());
        string typeStr = p->getPatientType();
        string compStr = p->getComplaint();
        string hrStr = to_string(p->getVitals().getHeartRate());
        string bpStr = to_string(p->getVitals().getSystolicBP());
        string o2Str = to_string(p->getVitals().getSpo2()) + "%";
        string bedStr = p->getAssignedBed();
        string docStr = p->getAssignedDoctor();

        LVITEM lvi;
        memset(&lvi, 0, sizeof(lvi));
        lvi.mask = LVIF_TEXT;
        lvi.iItem = (int)i;
        lvi.iSubItem = 0;
        lvi.pszText = (LPSTR)rankStr.c_str();
        ListView_InsertItem(g_hwndLV, &lvi);

        ListView_SetItemText(g_hwndLV, (int)i, 1, (LPSTR)priStr.c_str());
        ListView_SetItemText(g_hwndLV, (int)i, 2, (LPSTR)idStr.c_str());
        ListView_SetItemText(g_hwndLV, (int)i, 3, (LPSTR)nameStr.c_str());
        ListView_SetItemText(g_hwndLV, (int)i, 4, (LPSTR)ageStr.c_str());
        ListView_SetItemText(g_hwndLV, (int)i, 5, (LPSTR)typeStr.c_str());
        ListView_SetItemText(g_hwndLV, (int)i, 6, (LPSTR)compStr.c_str());
        ListView_SetItemText(g_hwndLV, (int)i, 7, (LPSTR)hrStr.c_str());
        ListView_SetItemText(g_hwndLV, (int)i, 8, (LPSTR)bpStr.c_str());
        ListView_SetItemText(g_hwndLV, (int)i, 9, (LPSTR)o2Str.c_str());
        ListView_SetItemText(g_hwndLV, (int)i, 10, (LPSTR)bedStr.c_str());
        ListView_SetItemText(g_hwndLV, (int)i, 11, (LPSTR)docStr.c_str());
    }
}

// Update Top Cards and Status Bar
void UpdateKPIsAndStatus() {
    RECT rcCards = { 0, 75, 1240, 145 };
    InvalidateRect(g_hwndMain, &rcCards, TRUE);

    int total = (int)g_hospital.getQueue().size();
    string statusText = "System Status: Online | Total Patients Waiting in ER: " + to_string(total) + " | Ready for Intake / Consultation";
    SendMessage(g_hwndStatus, SB_SETTEXT, 0, (LPARAM)statusText.c_str());
}

// ==========================================
// Dialog: Register New Patient
// ==========================================
static HWND hEdRegId, hEdRegName, hEdRegAge, hEdRegPhone, hEdRegComplaint, hCbRegType;
static HWND hEdRegHR, hEdRegBP, hEdRegSpO2;

LRESULT CALLBACK RegDlgProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            HINSTANCE hInst = ((LPCREATESTRUCT)lParam)->hInstance;

            auto createLbl = [&](const char* text, int x, int y, int w) {
                HWND h = CreateWindow("STATIC", text, WS_CHILD | WS_VISIBLE, x, y, w, 20, hwnd, NULL, hInst, NULL);
                SendMessage(h, WM_SETFONT, (WPARAM)g_hFontBold, TRUE);
                return h;
            };

            createLbl("Patient ID:", 20, 20, 100);
            hEdRegId = CreateWindowEx(WS_EX_CLIENTEDGE, "EDIT", "P105", WS_CHILD | WS_VISIBLE | WS_BORDER, 130, 18, 120, 24, hwnd, NULL, hInst, NULL);

            createLbl("Full Name:", 20, 55, 100);
            hEdRegName = CreateWindowEx(WS_EX_CLIENTEDGE, "EDIT", "Rohit Deshmukh", WS_CHILD | WS_VISIBLE | WS_BORDER, 130, 53, 220, 24, hwnd, NULL, hInst, NULL);

            createLbl("Age:", 20, 90, 100);
            hEdRegAge = CreateWindowEx(WS_EX_CLIENTEDGE, "EDIT", "34", WS_CHILD | WS_VISIBLE | WS_BORDER, 130, 88, 60, 24, hwnd, NULL, hInst, NULL);

            createLbl("Phone:", 205, 90, 60);
            hEdRegPhone = CreateWindowEx(WS_EX_CLIENTEDGE, "EDIT", "+91-9822334455", WS_CHILD | WS_VISIBLE | WS_BORDER, 265, 88, 140, 24, hwnd, NULL, hInst, NULL);

            createLbl("Category:", 20, 125, 100);
            hCbRegType = CreateWindow("COMBOBOX", "", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL, 130, 123, 220, 120, hwnd, NULL, hInst, NULL);
            SendMessage(hCbRegType, CB_ADDSTRING, 0, (LPARAM)"1. General Emergency");
            SendMessage(hCbRegType, CB_ADDSTRING, 0, (LPARAM)"2. Cardiac Emergency");
            SendMessage(hCbRegType, CB_ADDSTRING, 0, (LPARAM)"3. Trauma Emergency");
            SendMessage(hCbRegType, CB_SETCURSEL, 0, 0);

            createLbl("Complaint:", 20, 160, 100);
            hEdRegComplaint = CreateWindowEx(WS_EX_CLIENTEDGE, "EDIT", "Acute dizziness & chest discomfort", WS_CHILD | WS_VISIBLE | WS_BORDER, 130, 158, 275, 24, hwnd, NULL, hInst, NULL);

            createLbl("--- Physiological Vitals ---", 20, 200, 250);

            createLbl("Heart Rate (bpm):", 20, 230, 130);
            hEdRegHR = CreateWindowEx(WS_EX_CLIENTEDGE, "EDIT", "115", WS_CHILD | WS_VISIBLE | WS_BORDER, 160, 228, 70, 24, hwnd, NULL, hInst, NULL);

            createLbl("BP (Systolic mmHg):", 20, 265, 135);
            hEdRegBP = CreateWindowEx(WS_EX_CLIENTEDGE, "EDIT", "135", WS_CHILD | WS_VISIBLE | WS_BORDER, 160, 263, 70, 24, hwnd, NULL, hInst, NULL);

            createLbl("SpO2 (% Saturation):", 20, 300, 135);
            hEdRegSpO2 = CreateWindowEx(WS_EX_CLIENTEDGE, "EDIT", "92", WS_CHILD | WS_VISIBLE | WS_BORDER, 160, 298, 70, 24, hwnd, NULL, hInst, NULL);

            HWND btnSave = CreateWindow("BUTTON", "Submit & Triage Patient", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON, 70, 345, 180, 32, hwnd, (HMENU)IDOK, hInst, NULL);
            HWND btnCancel = CreateWindow("BUTTON", "Cancel", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 265, 345, 100, 32, hwnd, (HMENU)IDCANCEL, hInst, NULL);

            SendMessage(btnSave, WM_SETFONT, (WPARAM)g_hFontBold, TRUE);
            SendMessage(btnCancel, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);
            break;
        }

        case WM_COMMAND: {
            if (LOWORD(wParam) == IDOK) {
                char idBuf[64], nameBuf[128], ageBuf[32], phoneBuf[64], compBuf[256];
                char hrBuf[32], bpBuf[32], o2Buf[32];

                GetWindowText(hEdRegId, idBuf, 64);
                GetWindowText(hEdRegName, nameBuf, 128);
                GetWindowText(hEdRegAge, ageBuf, 32);
                GetWindowText(hEdRegPhone, phoneBuf, 64);
                GetWindowText(hEdRegComplaint, compBuf, 256);
                GetWindowText(hEdRegHR, hrBuf, 32);
                GetWindowText(hEdRegBP, bpBuf, 32);
                GetWindowText(hEdRegSpO2, o2Buf, 32);

                int typeIdx = (int)SendMessage(hCbRegType, CB_GETCURSEL, 0, 0);

                try {
                    int age = atoi(ageBuf);
                    int hr = atoi(hrBuf);
                    int bp = atoi(bpBuf);
                    int o2 = atoi(o2Buf);

                    Vitals v(hr, bp, o2);

                    if (typeIdx == 1) {
                        g_hospital.registerPatient(new CardiacPatient(idBuf, nameBuf, age, phoneBuf, compBuf, v, true, "ST Changes Detected"));
                    } else if (typeIdx == 2) {
                        g_hospital.registerPatient(new TraumaPatient(idBuf, nameBuf, age, phoneBuf, compBuf, v, "Blunt Impact", false));
                    } else {
                        g_hospital.registerPatient(new Patient(idBuf, nameBuf, age, phoneBuf, compBuf, v));
                    }

                    RefreshQueueTable();
                    UpdateKPIsAndStatus();
                    DestroyWindow(hwnd);
                    MessageBox(g_hwndMain, "Patient registered successfully and ranked in the queue!", "Registration Complete", MB_OK | MB_ICONINFORMATION);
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

void ShowRegistrationDialog(HWND hwndParent) {
    WNDCLASSEX wc;
    memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(WNDCLASSEX);
    wc.lpfnWndProc = RegDlgProc;
    wc.hInstance = GetModuleHandle(NULL);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = "RegDlgClass";
    RegisterClassEx(&wc);

    HWND hDlg = CreateWindowEx(
        WS_EX_DLGMODALFRAME, "RegDlgClass", "Register New Patient (Clinical Intake)",
        WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
        400, 200, 440, 430,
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
}

// ==========================================
// Dialog: Dynamic Re-Triage Simulator
// ==========================================
static HWND hCbRetPatient, hEdRetHR, hEdRetBP, hEdRetSpO2;

LRESULT CALLBACK ReTriageDlgProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            HINSTANCE hInst = ((LPCREATESTRUCT)lParam)->hInstance;

            HWND lblTitle = CreateWindow("STATIC", "Select a patient to simulate physiological deterioration:", WS_CHILD | WS_VISIBLE, 20, 15, 380, 20, hwnd, NULL, hInst, NULL);
            SendMessage(lblTitle, WM_SETFONT, (WPARAM)g_hFontBold, TRUE);

            hCbRetPatient = CreateWindow("COMBOBOX", "", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL, 20, 40, 380, 150, hwnd, NULL, hInst, NULL);
            const auto& q = g_hospital.getQueue();
            for (size_t i = 0; i < q.size(); i++) {
                string entry = "Rank #" + to_string(i + 1) + ": " + q[i]->getName() + " (" + q[i]->getId() + ") - " + q[i]->getPriorityString();
                SendMessage(hCbRetPatient, CB_ADDSTRING, 0, (LPARAM)entry.c_str());
            }
            if (!q.empty()) SendMessage(hCbRetPatient, CB_SETCURSEL, (WPARAM)(q.size() - 1), 0);

            HWND lblSec = CreateWindow("STATIC", "Simulate Acute Crash Vitals (Shock / Severe Hypoxia):", WS_CHILD | WS_VISIBLE, 20, 85, 380, 20, hwnd, NULL, hInst, NULL);
            SendMessage(lblSec, WM_SETFONT, (WPARAM)g_hFontBold, TRUE);

            HWND l1 = CreateWindow("STATIC", "New Heart Rate (bpm):", WS_CHILD | WS_VISIBLE, 20, 118, 160, 20, hwnd, NULL, hInst, NULL);
            hEdRetHR = CreateWindowEx(WS_EX_CLIENTEDGE, "EDIT", "148", WS_CHILD | WS_VISIBLE | WS_BORDER, 190, 116, 70, 24, hwnd, NULL, hInst, NULL);

            HWND l2 = CreateWindow("STATIC", "New Systolic BP (mmHg):", WS_CHILD | WS_VISIBLE, 20, 153, 160, 20, hwnd, NULL, hInst, NULL);
            hEdRetBP = CreateWindowEx(WS_EX_CLIENTEDGE, "EDIT", "72", WS_CHILD | WS_VISIBLE | WS_BORDER, 190, 151, 70, 24, hwnd, NULL, hInst, NULL);

            HWND l3 = CreateWindow("STATIC", "New SpO2 (% Saturation):", WS_CHILD | WS_VISIBLE, 20, 188, 160, 20, hwnd, NULL, hInst, NULL);
            hEdRetSpO2 = CreateWindowEx(WS_EX_CLIENTEDGE, "EDIT", "81", WS_CHILD | WS_VISIBLE | WS_BORDER, 190, 186, 70, 24, hwnd, NULL, hInst, NULL);

            HWND btnApply = CreateWindow("BUTTON", "⚡ Execute Dynamic Re-Triage", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON, 40, 235, 210, 34, hwnd, (HMENU)IDOK, hInst, NULL);
            HWND btnCancel = CreateWindow("BUTTON", "Cancel", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 265, 235, 100, 34, hwnd, (HMENU)IDCANCEL, hInst, NULL);

            SendMessage(l1, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);
            SendMessage(l2, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);
            SendMessage(l3, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);
            SendMessage(btnApply, WM_SETFONT, (WPARAM)g_hFontBold, TRUE);
            SendMessage(btnCancel, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);
            break;
        }

        case WM_COMMAND: {
            if (LOWORD(wParam) == IDOK) {
                int curSel = (int)SendMessage(hCbRetPatient, CB_GETCURSEL, 0, 0);
                const auto& q = g_hospital.getQueue();
                if (curSel < 0 || curSel >= (int)q.size()) {
                    MessageBox(hwnd, "Please select a patient from the queue.", "Selection Error", MB_OK | MB_ICONEXCLAMATION);
                    break;
                }

                string pid = q[curSel]->getId();
                char hrBuf[32], bpBuf[32], o2Buf[32];
                GetWindowText(hEdRetHR, hrBuf, 32);
                GetWindowText(hEdRetBP, bpBuf, 32);
                GetWindowText(hEdRetSpO2, o2Buf, 32);

                try {
                    int hr = atoi(hrBuf);
                    int bp = atoi(bpBuf);
                    int o2 = atoi(o2Buf);

                    int oldP, newP, oldR, newR;
                    string pName;
                    if (g_hospital.reTriagePatient(pid, hr, bp, o2, oldP, newP, oldR, newR, pName)) {
                        RefreshQueueTable();
                        UpdateKPIsAndStatus();
                        DestroyWindow(hwnd);

                        string res = "🚨 DYNAMIC RE-TRIAGE EXECUTED SUCCESSFULLY!\n\n";
                        res += "Patient       : " + pName + " (" + pid + ")\n";
                        res += "Acuity Shift  : Level " + to_string(oldP) + " ---> LEVEL " + to_string(newP) + " [CRITICAL RED]\n";
                        res += "Queue Promotion : Rank #" + to_string(oldR) + " Straight to RANK #" + to_string(newR) + "!\n\n";
                        res += "The patient has been automatically elevated to highest priority on the emergency queue board.";

                        MessageBox(g_hwndMain, res.c_str(), "Dynamic Re-Triage Alert", MB_OK | MB_ICONWARNING);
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

void ShowReTriageDialog(HWND hwndParent) {
    if (g_hospital.getQueue().empty()) {
        MessageBox(hwndParent, "No patients in queue to re-triage! Please load sample patients or register one first.", "Queue Empty", MB_OK | MB_ICONINFORMATION);
        return;
    }

    WNDCLASSEX wc;
    memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(WNDCLASSEX);
    wc.lpfnWndProc = ReTriageDlgProc;
    wc.hInstance = GetModuleHandle(NULL);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = "ReTriageDlgClass";
    RegisterClassEx(&wc);

    HWND hDlg = CreateWindowEx(
        WS_EX_DLGMODALFRAME, "ReTriageDlgClass", "Simulate Dynamic Clinical Re-Triage",
        WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
        420, 220, 430, 330,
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
}

// ==========================================
// Dialog: Bed & Doctor Roster
// ==========================================
void ShowDoctorBedDialog(HWND hwndParent) {
    const auto& bm = g_hospital.getBedManager();
    const auto& docs = g_hospital.getDoctors();

    string s = "=====================================================\n";
    s += "           HOSPITAL REAL-TIME INFRASTRUCTURE STATUS          \n";
    s += "=====================================================\n\n";
    s += "1. REAL-TIME BED OCCUPANCY:\n";
    s += "   - ICU Resuscitation Beds    : " + to_string(bm.getICUAvailable()) + " / " + to_string(bm.getICUTotal()) + " Available\n";
    s += "   - Trauma Emergency Bays     : " + to_string(bm.getTraumaAvailable()) + " / " + to_string(bm.getTraumaTotal()) + " Available\n";
    s += "   - General Observation Beds  : " + to_string(bm.getGeneralAvailable()) + " / " + to_string(bm.getGeneralTotal()) + " Available\n\n";

    s += "2. ON-DUTY EMERGENCY PHYSICIANS:\n";
    for (const auto& d : docs) {
        s += "   - " + d.getName() + " (" + d.getSpecialty() + ")\n";
        s += "     Location: " + d.getCabin() + " | Status: " + (d.checkAvailable() ? "🟢 AVAILABLE" : ("🔴 BUSY with " + d.getCurrentPatient())) + "\n";
    }

    MessageBox(hwndParent, s.c_str(), "Hospital Beds & Doctor Roster", MB_OK | MB_ICONINFORMATION);
}

// ==========================================
// Dialog: OOPS Architecture & Viva Info
// ==========================================
void ShowAboutDialog(HWND hwndParent) {
    string about = "🏥 HOSPITAL EMERGENCY TRIAGE & ACUITY SYSTEM\n";
    about += "Department of Computer Science & Engineering (AI)\n";
    about += "Vishwakarma Institute of Technology, Pune\n\n";
    about += "PROJECT TEAM:\n";
    about += "1. Rishabh Joshi (1251070307)\n";
    about += "2. Ujjwal Jain (1251071062)\n";
    about += "3. Shubham Kale (1251071039)\n\n";
    about += "CORE OOPS CONCEPTS DEMONSTRATED IN C++:\n";
    about += "* Encapsulation: Vitals class with input validation\n";
    about += "* Inheritance: Base Person class inherited by Patient & Doctor\n";
    about += "* Hierarchical: CardiacPatient & TraumaPatient derived from Patient\n";
    about += "* Polymorphism: Runtime virtual functions & Compile-time operator<\n";
    about += "* Composition: BedManager & Doctor arrays in HospitalSystem\n";
    about += "* File I/O: Audit report generation (triage_report.txt)\n";

    MessageBox(hwndParent, about.c_str(), "About Project & OOPS Architecture", MB_OK | MB_ICONINFORMATION);
}
