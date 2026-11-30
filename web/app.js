// ============================================================================
// Hospital Emergency Triage & Acuity System - Client Web Controller
// Light SaaS Clinical Theme &bull; C++17 Crow REST Backend
// ============================================================================

const API_BASE = "";

// Global App State
let state = {
    queue: [],
    beds: [],
    doctors: [],
    selectedPatient: null,
    selectedBayId: null,
    activeAlertTimeout: null
};

// ============================================================================
// 1. LIFECYCLE & POLLING
// ============================================================================
document.addEventListener("DOMContentLoaded", () => {
    fetchSystemTelemetry();
    setInterval(fetchSystemTelemetry, 1500); // Poll backend every 1.5s
});

async function fetchSystemTelemetry() {
    try {
        const [statusRes, queueRes, bedsRes, docsRes] = await Promise.all([
            fetch(`${API_BASE}/api/status`).then(r => r.json()),
            fetch(`${API_BASE}/api/queue`).then(r => r.json()),
            fetch(`${API_BASE}/api/beds`).then(r => r.json()),
            fetch(`${API_BASE}/api/doctors`).then(r => r.json())
        ]);

        updateHeaderStats(statusRes);
        renderQueue(queueRes.queue || []);
        renderBeds(bedsRes.beds || []);
        renderDoctors(docsRes.doctors || []);

        // Default select Rank #1 if no selection yet
        if (!state.selectedPatient && queueRes.queue && queueRes.queue.length > 0) {
            selectPatient(queueRes.queue[0].id);
        } else if (state.selectedPatient) {
            // Keep fresh reference of selected patient
            const freshInQueue = (queueRes.queue || []).find(p => p.id === state.selectedPatient.id);
            if (freshInQueue) {
                state.selectedPatient = freshInQueue;
                renderDossier(state.selectedPatient);
            } else {
                // Check if in bed
                for (const b of (bedsRes.beds || [])) {
                    if (b.patient && b.patient.id === state.selectedPatient.id) {
                        state.selectedPatient = b.patient;
                        renderDossier(state.selectedPatient);
                        break;
                    }
                }
            }
        }
    } catch (err) {
        console.warn("Backend poll warning:", err);
    }
}

// ============================================================================
// 2. HEADER STATS
// ============================================================================
function updateHeaderStats(data) {
    if (!data) return;
    document.getElementById("stat-waiting").textContent = data.totalWaiting || 0;
    
    const occ = data.occupiedBeds || 0;
    const tot = data.totalBeds || 7;
    document.getElementById("stat-beds").textContent = `${occ}/${tot}`;
    const pct = Math.round((occ / tot) * 100);
    document.getElementById("stat-beds-pct").textContent = `${pct}% Occupied`;

    document.getElementById("stat-docs").textContent = `${data.readyDoctors || 0}/${data.totalDoctors || 4}`;
    document.getElementById("stat-clock").textContent = data.serverTime || new Date().toLocaleTimeString();
}

// ============================================================================
// 3. LIVE TRIAGE QUEUE RENDERING
// ============================================================================
function renderQueue(queue) {
    state.queue = queue;
    const container = document.getElementById("queue-container");
    document.getElementById("queue-count").textContent = `${queue.length} Enqueued`;

    if (!queue || queue.length === 0) {
        container.innerHTML = `
            <div class="empty-state">
                <p>Waiting queue is currently empty.</p>
                <p style="margin-top:8px;">
                    <button class="btn btn-sm btn-outline" onclick="loadDemoCases()">Load 5 Demo Cases</button>
                </p>
            </div>`;
        return;
    }

    container.innerHTML = queue.map(p => {
        const isSelected = state.selectedPatient && state.selectedPatient.id === p.id;
        const tierClass = `tier-${p.esiTier}`;
        const isAlertVitals = p.vitals.spo2 <= 92 || p.vitals.heartRate >= 120 || p.vitals.systolicBP <= 90;

        return `
            <div class="queue-card ${tierClass} ${isSelected ? 'selected' : ''}" onclick="selectPatient(${p.id})">
                <div class="card-top-row">
                    <span class="rank-pill">RANK #${p.rank}</span>
                    <span class="acuity-pill ${tierClass}">${getAcuityTitle(p.esiTier)}</span>
                </div>
                <div class="card-patient-info">
                    <span class="patient-name-text">#${p.id} ${escapeHtml(p.name)}</span>
                    <span class="patient-meta-text">(${p.age}y / ${p.gender[0]})</span>
                </div>
                <div class="card-complaint">${escapeHtml(p.chiefComplaint)}</div>
                <div class="card-vitals-chips">
                    <span class="chip ${p.vitals.heartRate >= 110 ? 'alert' : ''}">HR: ${p.vitals.heartRate}</span>
                    <span class="chip ${p.vitals.systolicBP <= 90 ? 'alert' : ''}">BP: ${p.vitals.systolicBP}/${p.vitals.diastolicBP}</span>
                    <span class="chip ${p.vitals.spo2 <= 92 ? 'alert' : ''}">SpO2: ${p.vitals.spo2}%</span>
                    <span class="chip ${p.news2 >= 5 ? 'alert' : ''}">NEWS2: ${p.news2}</span>
                </div>
                <div class="card-footer-row">
                    <span>${escapeHtml(p.category)} &bull; ${escapeHtml(p.preferredWard)}</span>
                    <span>Wait: ${p.waitTimeMinutes}m</span>
                </div>
            </div>
        `;
    }).join("");
}

// ============================================================================
// 4. 2D FLOOR PLAN & BAYS RENDERING
// ============================================================================
function renderBeds(beds) {
    state.beds = beds;
    beds.forEach(b => {
        const el = document.getElementById(`bay-${b.bedId}`);
        if (!el) return;

        if (b.isOccupied && b.patient) {
            el.className = "bay-card occupied";
            el.innerHTML = `
                <div class="bay-top">
                    <span class="bay-id">${b.bedId}</span>
                    <span class="bay-pill pill-occupied">OCCUPIED</span>
                </div>
                <div class="bay-center">
                    <div class="bay-title">#${b.patient.id} ${escapeHtml(b.patient.name)}</div>
                    <div class="bay-desc">Attending: <strong>${escapeHtml(b.assignedDoctor)}</strong></div>
                    <div class="bay-desc text-emerald" style="font-weight:700; margin-top:2px;">
                        Bill: $${b.patient.billAmount.toFixed(2)}
                    </div>
                </div>
            `;
        } else {
            el.className = "bay-card vacant";
            el.innerHTML = `
                <div class="bay-top">
                    <span class="bay-id">${b.bedId}</span>
                    <span class="bay-pill pill-vacant">VACANT</span>
                </div>
                <div class="bay-center">
                    <div class="bay-title">Ready for Admission</div>
                    <div class="bay-desc">${b.bayType} Bay &bull; Click to admit selected</div>
                </div>
            `;
        }
    });
}

function renderDoctors(docs) {
    state.doctors = docs;
    const container = document.getElementById("doctors-container");
    if (!container) return;

    container.innerHTML = docs.map(d => `
        <div class="doctor-pill-card">
            <div class="doc-name-label">${escapeHtml(d.name)}</div>
            <div class="doc-spec-label">${escapeHtml(d.specialization)}</div>
            <div class="doc-status-tag ${d.isAvailable ? 'ready' : 'busy'}">
                ${d.isAvailable ? '● READY FOR ADMISSION' : '● ASSIGNED TO ' + d.assignedBay}
            </div>
        </div>
    `).join("");
}

// ============================================================================
// 5. SELECTION & RICH PATIENT CLINICAL DOSSIER (Replaces ECG)
// ============================================================================
function selectPatient(patientId) {
    let patient = state.queue.find(p => p.id === patientId);
    if (!patient) {
        for (const b of state.beds) {
            if (b.patient && b.patient.id === patientId) {
                patient = b.patient;
                break;
            }
        }
    }
    if (!patient) return;

    state.selectedPatient = patient;
    renderDossier(patient);

    // Update queue highlight
    document.querySelectorAll(".queue-card").forEach(el => el.classList.remove("selected"));
    const cards = document.querySelectorAll(".queue-card");
    state.queue.forEach((p, idx) => {
        if (p.id === patientId && cards[idx]) {
            cards[idx].classList.add("selected");
        }
    });

    // Highlight recommended ward on 2D floor plan
    highlightRecommendedZone(patient.preferredWard);
}

function renderDossier(p) {
    if (!p) return;

    // Status Pill
    const statusPill = document.getElementById("dossier-status-pill");
    statusPill.textContent = (p.assignedBay === "Waiting Queue") ? "IN WAITING QUEUE" : `ADMITTED IN ${p.assignedBay}`;
    statusPill.style.background = (p.assignedBay === "Waiting Queue") ? "#EFF6FF" : "#ECFDF5";
    statusPill.style.color = (p.assignedBay === "Waiting Queue") ? "#2563EB" : "#059669";

    // Hero Avatar (Initials)
    const initials = p.name.split(" ").map(w => w[0]).join("").toUpperCase().slice(0, 2);
    document.getElementById("hero-avatar").textContent = initials || "PT";
    document.getElementById("hero-id").textContent = `ID #${p.id}`;
    document.getElementById("hero-cat").textContent = p.category;
    document.getElementById("hero-name").textContent = `${p.name} (${p.age}y / ${p.gender})`;
    document.getElementById("hero-complaint").textContent = p.chiefComplaint;

    // Acuity Card
    const esiLabel = document.getElementById("dossier-esi-label");
    esiLabel.textContent = `ESI LEVEL ${p.esiTier}: ${getAcuityTitle(p.esiTier).toUpperCase()}`;
    const acuityCard = document.querySelector(".acuity-card");
    if (acuityCard) {
        const tierColors = { 1: "#DC2626", 2: "#EA580C", 3: "#D97706", 4: "#059669", 5: "#0284C7" };
        acuityCard.style.borderLeftColor = tierColors[p.esiTier] || "#CBD5E1";
    }

    // NEWS2 Meter
    const news2Score = p.news2 || 0;
    document.getElementById("dossier-news2-score").textContent = `${news2Score} / 20`;
    const pct = Math.min(100, Math.round((news2Score / 20) * 100));
    const fillBar = document.getElementById("news2-meter-fill");
    fillBar.style.width = `${pct}%`;
    if (news2Score >= 7) {
        fillBar.style.background = "#DC2626";
    } else if (news2Score >= 5) {
        fillBar.style.background = "#D97706";
    } else {
        fillBar.style.background = "#059669";
    }

    // Vitals Tiles
    setVitalTile("hr", p.vitals.heartRate, "BPM", p.vitals.heartRate > 110 || p.vitals.heartRate < 50, 
                 p.vitals.heartRate > 110 ? "Tachycardia Alert" : (p.vitals.heartRate < 50 ? "Bradycardia Alert" : "Ref: 60-100"));
    
    setVitalTile("bp", `${p.vitals.systolicBP}/${p.vitals.diastolicBP}`, "mmHg", p.vitals.systolicBP <= 90 || p.vitals.systolicBP >= 160,
                 p.vitals.systolicBP <= 90 ? "Hypotension Alert" : (p.vitals.systolicBP >= 160 ? "Hypertension Alert" : "Ref: 120/80"));
    
    setVitalTile("spo2", `${p.vitals.spo2}%`, "O2", p.vitals.spo2 <= 92,
                 p.vitals.spo2 <= 92 ? "Hypoxia Critical" : "Ref: 95-100%");

    setVitalTile("rr", p.vitals.respRate, "bpm", p.vitals.respRate >= 24 || p.vitals.respRate <= 10,
                 p.vitals.respRate >= 24 ? "Tachypnea Alert" : (p.vitals.respRate <= 10 ? "Bradypnea Alert" : "Ref: 12-20"));

    setVitalTile("temp", p.vitals.temperatureC.toFixed(1), "°C", p.vitals.temperatureC >= 38.5 || p.vitals.temperatureC <= 35.5,
                 p.vitals.temperatureC >= 38.5 ? "Hyperpyrexia" : (p.vitals.temperatureC <= 35.5 ? "Hypothermia" : "Ref: 36.5-37.5"));

    document.getElementById("v-wait").textContent = p.waitTimeMinutes || 0;

    // Specialty Clinical Indicators
    document.getElementById("spec-ward").textContent = p.preferredWard;
    document.getElementById("spec-bay").textContent = p.assignedBay || "Waiting Queue";
    document.getElementById("spec-doctor").textContent = p.assignedDoctor || "Unassigned";

    let extraText = "Standard clinical monitoring";
    if (p.category === "Cardiology") {
        extraText = `Troponin-I: ${p.troponinLevel || 0.0} ng/mL ${p.stElevation ? "• [STEMI ST-ELEVATION PRESENT]" : ""}`;
    } else if (p.category === "Trauma Surgery") {
        extraText = `GCS Score: ${p.gcsScore || 15}/15 ${p.activeHemorrhage ? "• [ACTIVE ARTERIAL BLEED]" : ""}`;
    } else if (p.category === "Pediatrics") {
        extraText = `Weight: ${p.weightKg || 15} kg • Guardian: ${p.guardianName || "Parent"}`;
    }
    document.getElementById("spec-extra-val").textContent = extraText;

    // Labs & Bill
    document.getElementById("dossier-total-bill").textContent = `Total: $${p.billAmount.toFixed(2)}`;
    const labsList = document.getElementById("dossier-labs-list");
    if (p.orderedLabs && p.orderedLabs.length > 0) {
        labsList.innerHTML = p.orderedLabs.map(l => `
            <div class="lab-entry-row">
                <span><strong>${escapeHtml(l.test)}</strong></span>
                <span class="mono text-emerald" style="font-weight:700;">$${l.cost.toFixed(2)}</span>
            </div>
        `).join("");
    } else {
        labsList.innerHTML = `<div class="no-labs-msg">No STAT tests ordered yet. Click above buttons to order.</div>`;
    }

    // Action button state
    document.getElementById("btn-retriage-dossier").disabled = false;
    document.getElementById("btn-admit-dossier").disabled = (p.assignedBay !== "Waiting Queue");
}

function setVitalTile(key, val, unit, isAlert, statusText) {
    const valEl = document.getElementById(`v-${key}`);
    const statusEl = document.getElementById(`v-${key}-status`);
    const tile = document.getElementById(`tile-${key}`);

    if (valEl) valEl.textContent = val;
    if (statusEl) statusEl.textContent = statusText;
    if (tile) {
        if (isAlert) tile.classList.add("alert-tile");
        else tile.classList.remove("alert-tile");
    }
}

function highlightRecommendedZone(ward) {
    document.querySelectorAll(".ward-block").forEach(z => {
        z.style.boxShadow = "var(--shadow-sm)";
    });
    if (ward === "TRAUMA") {
        document.getElementById("zone-trauma").style.boxShadow = "0 0 0 2px #EF4444, 0 8px 16px rgba(239, 68, 68, 0.15)";
    } else if (ward === "ICU") {
        document.getElementById("zone-icu").style.boxShadow = "0 0 0 2px #F59E0B, 0 8px 16px rgba(245, 158, 11, 0.15)";
    } else {
        document.getElementById("zone-obs").style.boxShadow = "0 0 0 2px #0EA5E9, 0 8px 16px rgba(14, 165, 233, 0.15)";
    }
}

// ============================================================================
// 6. 2D BED HIT-TESTING & CLICK WORKFLOWS
// ============================================================================
function handleBayClick(bedId) {
    const bed = state.beds.find(b => b.bedId === bedId);
    if (!bed) return;

    if (bed.isOccupied && bed.patient) {
        state.selectedBayId = bedId;
        state.selectedPatient = bed.patient;
        renderDossier(bed.patient);
        openBayModal(bed);
    } else {
        // Bed is vacant
        if (state.selectedPatient && state.selectedPatient.assignedBay === "Waiting Queue") {
            executeAdmit(state.selectedPatient.id, bedId);
        } else {
            showAlert(`Bay ${bedId} is vacant. Select a waiting patient from the queue, then click this bay to admit them.`);
        }
    }
}

async function executeAdmit(patientId, bedId) {
    try {
        const res = await fetch(`${API_BASE}/api/admit`, {
            method: "POST",
            headers: { "Content-Type": "application/json" },
            body: JSON.stringify({ patientId, bedId })
        }).then(r => r.json());

        if (res.success) {
            showAlert(`✅ ${res.message}`);
            fetchSystemTelemetry();
        } else {
            showAlert(`❌ ${res.error}`);
        }
    } catch (err) {
        showAlert("Error connecting to server for admission.");
    }
}

async function autoAdmitRank1() {
    try {
        const res = await fetch(`${API_BASE}/api/admit`, {
            method: "POST",
            headers: { "Content-Type": "application/json" },
            body: JSON.stringify({ autoRank1: true })
        }).then(r => r.json());

        if (res.success) {
            showAlert(`🩺 AUTO-ADMISSION SUCCESS: ${res.message}`);
            fetchSystemTelemetry();
        } else {
            showAlert(`Notice: ${res.message || res.error}`);
        }
    } catch (err) {
        showAlert("Error connecting to server.");
    }
}

function admitSelectedPatient() {
    if (!state.selectedPatient) return;
    const preferred = state.selectedPatient.preferredWard;

    let target = state.beds.find(b => !b.isOccupied && b.bayType === preferred);
    if (!target) target = state.beds.find(b => !b.isOccupied);

    if (target) {
        executeAdmit(state.selectedPatient.id, target.bedId);
    } else {
        showAlert("All 7 emergency bays are currently occupied!");
    }
}

// ============================================================================
// 7. STAT DIAGNOSTIC LABS ORDERING (Direct from Dossier)
// ============================================================================
async function orderLabFromDossier(testName, cost) {
    if (!state.selectedPatient) {
        showAlert("Please select a patient first.");
        return;
    }

    // Check if patient is in a bed
    const bed = state.beds.find(b => b.patient && b.patient.id === state.selectedPatient.id);
    if (!bed) {
        showAlert(`⚠️ Patient #${state.selectedPatient.id} is still in Waiting Queue. Please admit them to a 2D Bay first before running STAT lab diagnostics.`);
        return;
    }

    try {
        const res = await fetch(`${API_BASE}/api/order-lab`, {
            method: "POST",
            headers: { "Content-Type": "application/json" },
            body: JSON.stringify({ bedId: bed.bedId, test: testName, cost: cost })
        }).then(r => r.json());

        if (res.success) {
            showAlert(`🧪 STAT Lab Ordered: ${testName} ($${cost}) added to ${bed.bedId}`);
            fetchSystemTelemetry();
        } else {
            showAlert(`Error: ${res.error}`);
        }
    } catch (err) {
        showAlert("Error ordering STAT lab.");
    }
}

function openBayModal(bed) {
    document.getElementById("bay-modal-title").textContent = `CLINICAL ACTIONS: ${bed.bedId}`;
    document.getElementById("bay-modal-summary").innerHTML = `
        <div style="font-size:14px; font-weight:800; color:#0F172A;">#${bed.patient.id} ${escapeHtml(bed.patient.name)} (${bed.patient.age}y/${bed.patient.gender})</div>
        <div style="font-size:12px; color:#475569; margin-top:2px;">Attending: <strong>${escapeHtml(bed.assignedDoctor)}</strong> &bull; Bay: ${bed.bedId}</div>
        <div style="font-size:13px; color:#059669; font-weight:800; margin-top:6px;">Current Total Bill: $${bed.patient.billAmount.toFixed(2)}</div>
    `;
    openModal("bay-modal");
}

async function orderStatLab(testName, cost) {
    if (!state.selectedBayId) return;
    try {
        const res = await fetch(`${API_BASE}/api/order-lab`, {
            method: "POST",
            headers: { "Content-Type": "application/json" },
            body: JSON.stringify({ bedId: state.selectedBayId, test: testName, cost: cost })
        }).then(r => r.json());

        if (res.success) {
            showAlert(`🧪 STAT Lab Ordered: ${testName} ($${cost})`);
            fetchSystemTelemetry();
            closeModal("bay-modal");
        } else {
            showAlert(`Error: ${res.error}`);
        }
    } catch (err) {
        showAlert("Error ordering lab.");
    }
}

async function dischargeActiveBay() {
    if (!state.selectedBayId) return;
    try {
        const res = await fetch(`${API_BASE}/api/discharge`, {
            method: "POST",
            headers: { "Content-Type": "application/json" },
            body: JSON.stringify({ bedId: state.selectedBayId })
        }).then(r => r.json());

        if (res.success) {
            showAlert(`🏁 DISCHARGE COMPLETE: #${res.patientId} ${res.patientName} discharged. Final Itemized Invoice: $${res.billAmount.toFixed(2)}.`);
            closeModal("bay-modal");
            state.selectedBayId = null;
            state.selectedPatient = null;
            fetchSystemTelemetry();
        } else {
            showAlert(`Error: ${res.message}`);
        }
    } catch (err) {
        showAlert("Error discharging bay.");
    }
}

// ============================================================================
// 8. DYNAMIC RE-TRIAGE & DETERIORATION SIMULATION
// ============================================================================
function openRetriageModalForSelected() {
    if (!state.selectedPatient) return;
    const p = state.selectedPatient;
    document.getElementById("retriage-id").value = p.id;
    document.getElementById("retriage-patient-info").innerHTML = `
        <strong>#${p.id} ${escapeHtml(p.name)}</strong> (${p.category})<br>
        Current: ESI-${p.esiTier} &bull; NEWS2: ${p.news2} &bull; HR: ${p.vitals.heartRate} &bull; SpO2: ${p.vitals.spo2}%
    `;
    document.getElementById("retriage-hr").value = p.vitals.heartRate;
    document.getElementById("retriage-sbp").value = p.vitals.systolicBP;
    document.getElementById("retriage-dbp").value = p.vitals.diastolicBP;
    document.getElementById("retriage-spo2").value = p.vitals.spo2;
    document.getElementById("retriage-rr").value = p.vitals.respRate;
    document.getElementById("retriage-temp").value = p.vitals.temperatureC;

    openModal("retriage-modal");
}

function applyCrashPreset(type) {
    if (type === "cardiac") {
        document.getElementById("retriage-hr").value = 148;
        document.getElementById("retriage-sbp").value = 70;
        document.getElementById("retriage-dbp").value = 45;
        document.getElementById("retriage-spo2").value = 84;
        document.getElementById("retriage-rr").value = 28;
        document.getElementById("retriage-temp").value = 37.2;
    } else if (type === "septic") {
        document.getElementById("retriage-hr").value = 136;
        document.getElementById("retriage-sbp").value = 78;
        document.getElementById("retriage-dbp").value = 40;
        document.getElementById("retriage-spo2").value = 91;
        document.getElementById("retriage-rr").value = 30;
        document.getElementById("retriage-temp").value = 40.2;
    } else if (type === "hypoxia") {
        document.getElementById("retriage-hr").value = 125;
        document.getElementById("retriage-sbp").value = 105;
        document.getElementById("retriage-dbp").value = 65;
        document.getElementById("retriage-spo2").value = 78;
        document.getElementById("retriage-rr").value = 38;
        document.getElementById("retriage-temp").value = 37.6;
    }
}

async function handleRetriageSubmit(e) {
    e.preventDefault();
    const patientId = parseInt(document.getElementById("retriage-id").value);
    const payload = {
        patientId: patientId,
        hr: parseInt(document.getElementById("retriage-hr").value),
        sbp: parseInt(document.getElementById("retriage-sbp").value),
        dbp: parseInt(document.getElementById("retriage-dbp").value),
        spo2: parseInt(document.getElementById("retriage-spo2").value),
        rr: parseInt(document.getElementById("retriage-rr").value),
        temp: parseFloat(document.getElementById("retriage-temp").value)
    };

    try {
        const res = await fetch(`${API_BASE}/api/retriage`, {
            method: "POST",
            headers: { "Content-Type": "application/json" },
            body: JSON.stringify(payload)
        }).then(r => r.json());

        if (res.success) {
            showAlert(`🚨 DYNAMIC RE-TRIAGE: Patient #${patientId} vitals updated. Queue re-ranked!`);
            closeModal("retriage-modal");
            fetchSystemTelemetry();
        } else {
            showAlert(`Error: ${res.error}`);
        }
    } catch (err) {
        showAlert("Error executing re-triage.");
    }
}

async function triggerDeterioration() {
    try {
        const res = await fetch(`${API_BASE}/api/simulate-deterioration`, {
            method: "POST"
        }).then(r => r.json());

        if (res.escalated) {
            showCodeBlueAlert(res.message);
            fetchSystemTelemetry();
        } else {
            showAlert(res.message || "Simulation cycle complete.");
            fetchSystemTelemetry();
        }
    } catch (err) {
        showAlert("Simulation error.");
    }
}

// ============================================================================
// 9. PATIENT INTAKE FORM (SUBCLASS SELECTION)
// ============================================================================
function openRegisterModal() {
    openModal("register-modal");
    toggleCategoryFields();
}

function toggleCategoryFields() {
    const cat = document.getElementById("reg-category").value;
    document.getElementById("dynamic-fields-cardiac").style.display = (cat === "Cardiac") ? "block" : "none";
    document.getElementById("dynamic-fields-trauma").style.display = (cat === "Trauma") ? "block" : "none";
    document.getElementById("dynamic-fields-pediatric").style.display = (cat === "Pediatric") ? "block" : "none";
}

function checkAgeCategory() {
    const age = parseInt(document.getElementById("reg-age").value);
    if (age <= 12) {
        document.getElementById("reg-category").value = "Pediatric";
        toggleCategoryFields();
    }
}

async function handleRegisterSubmit(e) {
    e.preventDefault();
    const cat = document.getElementById("reg-category").value;
    const payload = {
        category: cat,
        name: document.getElementById("reg-name").value,
        age: parseInt(document.getElementById("reg-age").value),
        gender: document.getElementById("reg-gender").value,
        complaint: document.getElementById("reg-complaint").value,
        hr: parseInt(document.getElementById("reg-hr").value),
        sbp: parseInt(document.getElementById("reg-sbp").value),
        dbp: parseInt(document.getElementById("reg-dbp").value),
        spo2: parseInt(document.getElementById("reg-spo2").value),
        rr: parseInt(document.getElementById("reg-rr").value),
        temp: parseFloat(document.getElementById("reg-temp").value)
    };

    if (cat === "Cardiac") {
        payload.troponin = parseFloat(document.getElementById("reg-troponin").value);
        payload.stElevation = document.getElementById("reg-st-elevation").checked;
    } else if (cat === "Trauma") {
        payload.gcs = parseInt(document.getElementById("reg-gcs").value);
        payload.hemorrhage = document.getElementById("reg-hemorrhage").checked;
    } else if (cat === "Pediatric") {
        payload.weight = parseFloat(document.getElementById("reg-weight").value);
        payload.guardian = document.getElementById("reg-guardian").value;
    }

    try {
        const res = await fetch(`${API_BASE}/api/register`, {
            method: "POST",
            headers: { "Content-Type": "application/json" },
            body: JSON.stringify(payload)
        }).then(r => r.json());

        if (res.success) {
            showAlert(`✅ Patient #${res.patient.id} registered into Triage Queue as ESI-${res.patient.esiTier}!`);
            closeModal("register-modal");
            document.getElementById("register-form").reset();
            fetchSystemTelemetry();
        } else {
            showAlert(`Validation Error: ${res.error}`);
        }
    } catch (err) {
        showAlert("Error connecting to server to register patient.");
    }
}

// ============================================================================
// 10. DEMO BENCHMARK CASES & AUDIT REPORT
// ============================================================================
async function loadDemoCases() {
    try {
        const res = await fetch(`${API_BASE}/api/demo`, { method: "POST" }).then(r => r.json());
        if (res.success) {
            showAlert("⚡ Loaded 5 Benchmark Clinical Cases (Cardiac, Trauma, Pediatric, Urgent, Normal)");
            fetchSystemTelemetry();
        }
    } catch (err) {
        showAlert("Error loading demo cases.");
    }
}

async function viewAuditReport() {
    try {
        const res = await fetch(`${API_BASE}/api/audit-report`).then(r => r.json());
        if (res.success) {
            document.getElementById("audit-text").textContent = res.report;
            openModal("audit-modal");
        }
    } catch (err) {
        showAlert("Error fetching audit report.");
    }
}

function copyAuditReport() {
    const text = document.getElementById("audit-text").textContent;
    navigator.clipboard.writeText(text).then(() => {
        showAlert("Audit report copied to clipboard!");
    });
}

// ============================================================================
// 11. UTILITY & MODAL HELPERS
// ============================================================================
function getAcuityTitle(tier) {
    switch (tier) {
        case 1: return "Resuscitation (Immediate)";
        case 2: return "Emergent (<15m)";
        case 3: return "Urgent (<30m)";
        case 4: return "Semi-Urgent (<60m)";
        default: return "Non-Urgent (<120m)";
    }
}

function openModal(id) {
    document.getElementById(id).classList.add("active");
}

function closeModal(id) {
    document.getElementById(id).classList.remove("active");
}

function showAlert(msg) {
    showCodeBlueAlert(msg, false);
}

function showCodeBlueAlert(msg, isCodeBlue = true) {
    const banner = document.getElementById("code-blue-banner");
    const textEl = document.getElementById("alert-text");
    textEl.innerHTML = `<strong>${isCodeBlue ? '🚨 CODE BLUE ALERT:' : 'ℹ️'}</strong> ${escapeHtml(msg)}`;
    banner.classList.remove("hidden");

    if (state.activeAlertTimeout) clearTimeout(state.activeAlertTimeout);
    state.activeAlertTimeout = setTimeout(() => {
        banner.classList.add("hidden");
    }, 8000);
}

function dismissAlert() {
    document.getElementById("code-blue-banner").classList.add("hidden");
}

function escapeHtml(str) {
    if (!str) return "";
    return String(str)
        .replace(/&/g, "&amp;")
        .replace(/</g, "&lt;")
        .replace(/>/g, "&gt;")
        .replace(/"/g, "&quot;")
        .replace(/'/g, "&#039;");
}
