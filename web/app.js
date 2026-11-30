// ============================================================================
// Hospital Emergency Triage & Acuity System - Client Web Controller
// Connects to Pure C++17 Crow REST API on http://localhost:8080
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
    initECGMonitor();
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

        // Refresh selected patient reference if present
        if (state.selectedPatient) {
            const freshInQueue = (queueRes.queue || []).find(p => p.id === state.selectedPatient.id);
            if (freshInQueue) {
                state.selectedPatient = freshInQueue;
                renderInspector(state.selectedPatient);
            } else {
                // Check if in bed
                for (const b of (bedsRes.beds || [])) {
                    if (b.patient && b.patient.id === state.selectedPatient.id) {
                        state.selectedPatient = b.patient;
                        renderInspector(state.selectedPatient);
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
    document.getElementById("stat-beds").textContent = `${data.occupiedBeds || 0}/${data.totalBeds || 7}`;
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
                <p style="margin-top:6px;"><button class="btn btn-sm btn-outline" onclick="loadDemoCases()">Load 5 Demo Cases</button></p>
            </div>`;
        return;
    }

    container.innerHTML = queue.map(p => {
        const isSelected = state.selectedPatient && state.selectedPatient.id === p.id;
        const tierClass = `tier-${p.esiTier}`;
        const isAlertVitals = p.vitals.spo2 <= 92 || p.vitals.heartRate >= 120;

        return `
            <div class="queue-card ${tierClass} ${isSelected ? 'selected' : ''}" onclick="selectPatient(${p.id})">
                <div class="card-top">
                    <span class="rank-badge">RANK #${p.rank}</span>
                    <span class="tier-badge ${tierClass}">${getAcuityTitle(p.esiTier)}</span>
                </div>
                <div class="patient-title">#${p.id} ${escapeHtml(p.name)} (${p.age}y/${p.gender[0]})</div>
                <div class="patient-complaint">${escapeHtml(p.chiefComplaint)}</div>
                <div class="card-vitals-row">
                    <span class="v-chip ${isAlertVitals ? 'alert' : ''}">HR: ${p.vitals.heartRate}</span>
                    <span class="v-chip">BP: ${p.vitals.systolicBP}/${p.vitals.diastolicBP}</span>
                    <span class="v-chip ${p.vitals.spo2 <= 92 ? 'alert' : ''}">SpO2: ${p.vitals.spo2}%</span>
                    <span class="v-chip">NEWS2: ${p.news2}</span>
                </div>
                <div class="card-footer">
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
                <div class="bay-head">
                    <span class="bay-code">${b.bedId}</span>
                    <span class="bay-status-badge">OCCUPIED</span>
                </div>
                <div class="bay-body">
                    <div class="bay-patient-name">#${b.patient.id} ${escapeHtml(b.patient.name)}</div>
                    <div class="bay-meta">Attending: ${escapeHtml(b.assignedDoctor)}</div>
                    <div class="bay-meta text-emerald">Bill: $${b.patient.billAmount.toFixed(2)}</div>
                </div>
            `;
        } else {
            el.className = "bay-card vacant";
            el.innerHTML = `
                <div class="bay-head">
                    <span class="bay-code">${b.bedId}</span>
                    <span class="bay-status-badge">VACANT</span>
                </div>
                <div class="bay-body">
                    <div class="bay-patient-name">Ready for Admission</div>
                    <div class="bay-meta">${b.bayType} Bay &bull; Click to admit</div>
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
        <div class="doc-chip">
            <div class="doc-name">${escapeHtml(d.name)}</div>
            <div class="doc-spec">${escapeHtml(d.specialization)}</div>
            <div class="doc-status ${d.isAvailable ? 'ready' : 'busy'}">
                ${d.isAvailable ? '● READY FOR ADMISSION' : '● ASSIGNED TO ' + d.assignedBay}
            </div>
        </div>
    `).join("");
}

// ============================================================================
// 5. SELECTION & INSPECTOR
// ============================================================================
function selectPatient(patientId) {
    const patient = state.queue.find(p => p.id === patientId);
    if (!patient) return;

    state.selectedPatient = patient;
    renderInspector(patient);

    // Update selection styling in queue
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

function renderInspector(p) {
    if (!p) return;

    const tierClass = `tier-${p.esiTier}`;
    const badge = document.getElementById("insp-acuity");
    badge.className = `inspector-badge ${tierClass}`;
    badge.textContent = `ESI TIER ${p.esiTier} - ${getAcuityTitle(p.esiTier).toUpperCase()}`;

    document.getElementById("insp-id").textContent = `PATIENT #${p.id}`;
    document.getElementById("insp-name").textContent = `${p.name} (${p.age}y / ${p.gender})`;
    document.getElementById("insp-sub").textContent = p.chiefComplaint;

    // Vitals
    document.getElementById("v-hr").textContent = p.vitals.heartRate;
    document.getElementById("v-bp").textContent = `${p.vitals.systolicBP}/${p.vitals.diastolicBP}`;
    document.getElementById("v-spo2").textContent = `${p.vitals.spo2}%`;
    document.getElementById("v-rr").textContent = p.vitals.respRate;
    document.getElementById("v-temp").textContent = p.vitals.temperatureC.toFixed(1);
    document.getElementById("v-news2").textContent = p.news2;

    // Details
    document.getElementById("insp-cat").textContent = p.category;
    document.getElementById("insp-complaint").textContent = p.chiefComplaint;
    document.getElementById("insp-bay").textContent = p.assignedBay || "Waiting Queue";
    document.getElementById("insp-doc").textContent = p.assignedDoctor || "Unassigned";

    // Bill & Labs
    document.getElementById("insp-bill").textContent = `$${p.billAmount.toFixed(2)}`;
    const labsList = document.getElementById("insp-labs-list");
    if (p.orderedLabs && p.orderedLabs.length > 0) {
        labsList.innerHTML = p.orderedLabs.map(l => `
            <div class="lab-item">
                <span>${escapeHtml(l.test)}</span>
                <span class="mono text-emerald">$${l.cost.toFixed(2)}</span>
            </div>
        `).join("");
    } else {
        labsList.innerHTML = `<div class="no-labs">No STAT diagnostic labs ordered yet.</div>`;
    }

    // Action button state
    document.getElementById("btn-retriage-selected").disabled = false;
    document.getElementById("btn-admit-selected").disabled = (p.assignedBay !== "Waiting Queue");
}

function highlightRecommendedZone(ward) {
    document.querySelectorAll(".zone-box").forEach(z => z.style.boxShadow = "none");
    if (ward === "TRAUMA") {
        document.getElementById("zone-trauma").style.boxShadow = "0 0 16px rgba(239, 68, 68, 0.4)";
    } else if (ward === "ICU") {
        document.getElementById("zone-icu").style.boxShadow = "0 0 16px rgba(245, 158, 11, 0.4)";
    } else {
        document.getElementById("zone-obs").style.boxShadow = "0 0 16px rgba(6, 182, 212, 0.4)";
    }
}

// ============================================================================
// 6. 2D BED HIT-TESTING & CLICK WORKFLOWS
// ============================================================================
function handleBayClick(bedId) {
    const bed = state.beds.find(b => b.bedId === bedId);
    if (!bed) return;

    if (bed.isOccupied && bed.patient) {
        // Open Bay Action Modal
        state.selectedBayId = bedId;
        state.selectedPatient = bed.patient;
        renderInspector(bed.patient);
        openBayModal(bed);
    } else {
        // Bed is vacant
        if (state.selectedPatient && state.selectedPatient.assignedBay === "Waiting Queue") {
            // Click-to-admit workflow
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
            state.selectedPatient = null;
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
    
    // Find matching vacant bed
    let target = state.beds.find(b => !b.isOccupied && b.bayType === preferred);
    if (!target) target = state.beds.find(b => !b.isOccupied);

    if (target) {
        executeAdmit(state.selectedPatient.id, target.bedId);
    } else {
        showAlert("All 7 ER bays are currently occupied!");
    }
}

// ============================================================================
// 7. STAT DIAGNOSTIC LABS & DISCHARGE
// ============================================================================
function openBayModal(bed) {
    document.getElementById("bay-modal-title").textContent = `CLINICAL ACTIONS: ${bed.bedId}`;
    document.getElementById("bay-modal-summary").innerHTML = `
        <div style="font-size:13px; font-weight:700; color:#FFF;">#${bed.patient.id} ${escapeHtml(bed.patient.name)}</div>
        <div style="font-size:11px; color:#94A3B8; margin-top:2px;">Attending: <strong>${escapeHtml(bed.assignedDoctor)}</strong> &bull; Bay: ${bed.bedId}</div>
        <div style="font-size:12px; color:#10B981; font-weight:700; margin-top:4px;">Total Current Bill: $${bed.patient.billAmount.toFixed(2)}</div>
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
            showAlert(`🏁 DISCHARGE COMPLETE: #${res.patientId} ${res.patientName} discharged. Final Invoice: $${res.billAmount.toFixed(2)}.`);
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
// 11. 60 FPS PQRST ECG WAVEFORM CANVAS GENERATOR
// ============================================================================
let ecgX = 0;
let ecgLastY = 0;
let ecgPhase = 0;

function initECGMonitor() {
    const canvas = document.getElementById("ecgCanvas");
    if (!canvas) return;
    const ctx = canvas.getContext("2d");

    // Clear canvas
    ctx.fillStyle = "#020617";
    ctx.fillRect(0, 0, canvas.width, canvas.height);
    drawGrid(ctx, canvas.width, canvas.height);

    ecgLastY = canvas.height / 2;

    function renderFrame() {
        const hr = (state.selectedPatient && state.selectedPatient.vitals) 
                    ? state.selectedPatient.vitals.heartRate : 75;
        document.getElementById("ecg-bpm-label").textContent = `HR: ${hr} BPM`;

        const hasSTElev = (state.selectedPatient && state.selectedPatient.stElevation);
        const w = canvas.width;
        const h = canvas.height;
        const midY = h / 2;

        // Waveform calculation speed based on HR
        const speed = (hr / 60) * 0.055;
        ecgPhase = (ecgPhase + speed) % 1;

        // Calculate PQRST height
        let signal = 0;
        const p = ecgPhase;

        if (p > 0.10 && p < 0.20) {
            // P wave
            signal = Math.sin((p - 0.10) / 0.10 * Math.PI) * 12;
        } else if (p >= 0.22 && p < 0.25) {
            // Q wave
            signal = -Math.sin((p - 0.22) / 0.03 * Math.PI) * 10;
        } else if (p >= 0.25 && p < 0.30) {
            // R peak
            signal = Math.sin((p - 0.25) / 0.05 * Math.PI) * 58;
        } else if (p >= 0.30 && p < 0.34) {
            // S wave
            signal = -Math.sin((p - 0.30) / 0.04 * Math.PI) * 20;
        } else if (p >= 0.34 && p < 0.45) {
            // ST segment (elevated if STEMI)
            signal = hasSTElev ? 14 : 0;
        } else if (p >= 0.45 && p < 0.65) {
            // T wave
            signal = Math.sin((p - 0.45) / 0.20 * Math.PI) * 20 + (hasSTElev ? 8 : 0);
        }

        const nextY = midY - signal;

        // Draw sweeping beam
        ctx.fillStyle = "#020617";
        ctx.fillRect(ecgX + 1, 0, 16, h); // Erase trail ahead

        // Redraw grid lines in erased zone
        drawGridSection(ctx, ecgX + 1, 16, h);

        // Draw ECG line segment
        ctx.strokeStyle = hasSTElev ? "#EF4444" : "#10B981";
        ctx.lineWidth = 2.0;
        ctx.beginPath();
        ctx.moveTo(ecgX, ecgLastY);
        ctx.lineTo(ecgX + 2, nextY);
        ctx.stroke();

        ecgLastY = nextY;
        ecgX = (ecgX + 2) % w;

        requestAnimationFrame(renderFrame);
    }

    requestAnimationFrame(renderFrame);
}

function drawGrid(ctx, w, h) {
    ctx.strokeStyle = "rgba(30, 41, 59, 0.4)";
    ctx.lineWidth = 1;
    for (let x = 0; x < w; x += 20) {
        ctx.beginPath(); ctx.moveTo(x, 0); ctx.lineTo(x, h); ctx.stroke();
    }
    for (let y = 0; y < h; y += 20) {
        ctx.beginPath(); ctx.moveTo(0, y); ctx.lineTo(w, y); ctx.stroke();
    }
}

function drawGridSection(ctx, xStart, width, h) {
    ctx.strokeStyle = "rgba(30, 41, 59, 0.4)";
    ctx.lineWidth = 1;
    for (let x = Math.floor(xStart / 20) * 20; x < xStart + width; x += 20) {
        if (x >= xStart) {
            ctx.beginPath(); ctx.moveTo(x, 0); ctx.lineTo(x, h); ctx.stroke();
        }
    }
    for (let y = 0; y < h; y += 20) {
        ctx.beginPath(); ctx.moveTo(xStart, y); ctx.lineTo(xStart + width, y); ctx.stroke();
    }
}

// ============================================================================
// 12. UTILITY & MODAL HELPERS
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
