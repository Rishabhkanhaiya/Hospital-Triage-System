// ============================================================================
// Hospital Emergency Command Center & Clinical Architecture - Web Controller
// C++17 Crow REST Backend • Two-Color Minimalist Theme • High Acuity Dot System
// ============================================================================

const API_BASE = "";

// Global State
let state = {
    activeView: "dashboard",
    activeFloorIndex: 0,
    queue: [],
    beds: [],
    doctors: [],
    floors: [],
    roster: [],
    diseases: [],
    selectedPatient: null,
    selectedBayId: null,
    currentUser: {
        role: "admin",
        name: "Administrator (Jhon)",
        label: "HOSPITAL ADMIN"
    },
    activeAlertTimeout: null
};

// ============================================================================
// 1. LIFECYCLE & POLLING
// ============================================================================
document.addEventListener("DOMContentLoaded", () => {
    const hash = window.location.hash.replace("#", "") || "dashboard";
    if (hash === "register") {
        switchView("patients");
        setTimeout(() => openModal("register-modal"), 300);
    } else if (hash === "optimizer") {
        switchView("patients");
        setTimeout(() => previewAndAutoFillCabins(), 300);
    } else {
        switchView(hash);
    }
    fetchSystemTelemetry();
    setInterval(fetchSystemTelemetry, 1500); // Live poll every 1.5s
    fetchFloorsData();
    fetchDoctorsRoster();
    fetchDiseasesTaxonomy();
    attachRegisterLiveCalcListeners();
});

window.addEventListener("hashchange", () => {
    const hash = window.location.hash.replace("#", "") || "dashboard";
    if (hash !== state.activeView) {
        switchView(hash);
    }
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
        updateDashboardCards(statusRes, queueRes.queue || [], bedsRes.beds || []);
        renderQueue(queueRes.queue || []);
        renderBeds(bedsRes.beds || []);
        state.beds = bedsRes.beds || [];
        state.doctors = docsRes.doctors || [];

        // Ensure floors & roster are populated
        if (!state.floors || state.floors.length === 0) {
            await fetchFloorsData();
        }
        if (!state.roster || state.roster.length === 0) {
            await fetchDoctorsRoster();
        }

        // Refresh Command Blueprint Floor Cabins
        renderCommandFloor(state.activeFloorIndex);

        // Keep fresh reference of selected patient
        if (!state.selectedPatient && queueRes.queue && queueRes.queue.length > 0) {
            selectPatient(queueRes.queue[0].id);
        } else if (state.selectedPatient) {
            const freshInQueue = (queueRes.queue || []).find(p => p.id === state.selectedPatient.id);
            if (freshInQueue) {
                state.selectedPatient = freshInQueue;
                renderDossier(state.selectedPatient);
            } else {
                for (const b of (bedsRes.beds || [])) {
                    if (b.patient && b.patient.id === state.selectedPatient.id) {
                        state.selectedPatient = b.patient;
                        renderDossier(state.selectedPatient);
                        break;
                    }
                }
            }
        }

        // Live update active view if in settings
        if (state.activeView === "dashboard") {
            updateDashboardCards(statusRes, queueRes.queue || [], bedsRes.beds || []);
        } else if (state.activeView === "settings") {
            renderAdminFacilityStats();
        }
    } catch (err) {
        console.warn("Backend poll warning:", err);
    }
}

// ============================================================================
// 2. DEDICATED LEFT SIDEBAR NAVIGATION & VIEW SWITCHER (DECREASED TO 4 TABS)
// ============================================================================
function switchView(viewName) {
    // Normalize aliases for backward compatibility
    if (viewName === "command") viewName = "patients";
    if (viewName === "floors" || viewName === "admin" || viewName === "diseases") viewName = "settings";
    if (viewName === "report") {
        downloadAuditTxtFile();
        return;
    }

    state.activeView = viewName;
    if (window.location.hash !== `#${viewName}`) {
        try { history.replaceState(null, "", `#${viewName}`); } catch (e) {}
    }

    // Update Sidebar Nav Button Highlights
    document.querySelectorAll(".sidebar-nav .nav-item").forEach(item => item.classList.remove("active"));
    const activeNav = document.getElementById(`nav-${viewName}`);
    if (activeNav) activeNav.classList.add("active");

    // Update Active View Panel
    document.querySelectorAll(".page-view").forEach(v => v.classList.remove("active"));
    const targetView = document.getElementById(`view-${viewName}`);
    if (targetView) targetView.classList.add("active");

    // Trigger View-Specific Renderers
    if (viewName === "dashboard") {
        updateDashboardCards();
    } else if (viewName === "patients") {
        renderCommandFloor(state.activeFloorIndex);
    } else if (viewName === "doctors") {
        fetchDoctorsRoster();
    } else if (viewName === "settings") {
        fetchFloorsData();
        renderAdminFacilityStats();
    }
}

// ============================================================================
// 3. TOPBAR HEADER STATS & GLOBAL KPIS
// ============================================================================
function updateHeaderStats(data) {
    if (!data) return;
    const waitEl = document.getElementById("stat-waiting");
    if (waitEl) waitEl.textContent = data.totalWaiting || 0;

    const occ = data.occupiedBeds || 0;
    const tot = data.totalBeds || 16;
    const bedsEl = document.getElementById("stat-beds");
    if (bedsEl) bedsEl.textContent = `${occ}/${tot}`;

    const docsEl = document.getElementById("stat-docs");
    if (docsEl) docsEl.textContent = `${data.readyDoctors || 0}/${data.totalDoctors || 7}`;

    const floorsEl = document.getElementById("stat-floors");
    if (floorsEl) floorsEl.textContent = "5 Active";
}

// ============================================================================
// 3B. MEDICARE DASHBOARD METRICS, CHARTS & CLINICAL REPORT DOWNLOADERS
// ============================================================================
function updateDashboardCards(statusData, queueList, bedsList) {
    const queue = queueList || state.queue || [];
    const beds = bedsList || state.beds || [];
    const status = statusData || {};

    const pEl = document.getElementById("stat-dash-patients");
    if (pEl) {
        const totalBase = 2015 + (queue.length);
        pEl.textContent = totalBase.toLocaleString();
    }

    const rEl = document.getElementById("stat-dash-rooms");
    if (rEl) {
        rEl.textContent = "800";
    }

    const rSubEl = document.getElementById("stat-dash-rooms-sub");
    if (rSubEl) {
        const availableBeds = beds.filter(b => !b.isOccupied).length;
        rSubEl.textContent = `${availableBeds} Available Bed Capacity.`;
    }

    const apptEl = document.getElementById("stat-dash-appts");
    if (apptEl) {
        apptEl.textContent = "500";
    }

    const surgEl = document.getElementById("stat-dash-surgery");
    if (surgEl) {
        surgEl.textContent = "10";
    }
}

function updateDashboardCharts(timeframe) {
    showAlert(`📊 Updating Medicare telemetry metrics for: ${timeframe.toUpperCase()}`);
    const visitorsEl = document.querySelector(".visitors-card .stat-big-num");
    const statusEl = document.querySelector(".patients-status-card .stat-big-num");
    if (timeframe === "today") {
        if (visitorsEl) visitorsEl.textContent = "32,410";
        if (statusEl) statusEl.textContent = "14,820";
    } else if (timeframe === "monthly") {
        if (visitorsEl) visitorsEl.textContent = "8,94,200";
        if (statusEl) statusEl.textContent = "4,28,600";
    } else {
        if (visitorsEl) visitorsEl.textContent = "2,15,025";
        if (statusEl) statusEl.textContent = "1,05,145";
    }
}

async function downloadReportItem(reportName) {
    try {
        let content = `=======================================================\n` +
            `MEDICARE HOSPITAL SYSTEM - OFFICIAL CLINICAL REPORT\n` +
            `Document: ${reportName}\n` +
            `Date: ${new Date().toLocaleString()}\n` +
            `Attending Physician: Dr. Jhon / Specialist Duty Staff\n` +
            `=======================================================\n\n`;

        if (state.selectedPatient) {
            const p = state.selectedPatient;
            content += `PATIENT MEDICAL RECORD:\n` +
                `- ID: #${p.id}\n` +
                `- Name: ${p.name} (${p.age}y / ${p.gender})\n` +
                `- Category: ${p.category}\n` +
                `- Chief Complaint: ${p.chiefComplaint}\n` +
                `- ESI Acuity Tier: ${p.esiTier}\n` +
                `- NEWS2 Score: ${p.news2} / 20\n` +
                `- Physiological Vitals: HR ${p.vitals.heartRate} bpm | BP ${p.vitals.systolicBP}/${p.vitals.diastolicBP} mmHg | SpO2 ${p.vitals.spo2}% | Temp ${p.vitals.temperature}°C\n\n`;
        } else {
            content += `DEPARTMENT CENSUS & TELEMETRY:\n` +
                `- Total Enqueued Patients: ${state.queue.length}\n` +
                `- Total Active Cabins: ${state.beds.length}\n` +
                `- Active Specialist Doctors: 7\n` +
                `- Facility Floors: 5 Active\n\n`;
        }

        if (reportName.includes("Blood")) {
            content += `HEMATOLOGY & BIOCHEMISTRY FINDINGS:\n` +
                `- WBC: 11.2 x10^3/uL (Ref: 4.5-11.0)\n` +
                `- Hemoglobin: 13.8 g/dL (Ref: 12.0-16.0)\n` +
                `- Platelets: 240 x10^3/uL (Ref: 150-450)\n` +
                `- Blood Glucose: 118 mg/dL (Ref: 70-140)\n` +
                `- Serum Creatinine: 0.9 mg/dL (Ref: 0.6-1.2)\n` +
                `- Status: Verified by Central Automated Pathology\n`;
        } else if (reportName.includes("Heart")) {
            content += `CARDIOLOGY & ECHOCARDIOGRAM FINDINGS:\n` +
                `- Ejection Fraction (LVEF): 58% (Normal)\n` +
                `- Troponin-I: < 0.02 ng/mL (Ref: < 0.04)\n` +
                `- Wall Motion: Normal global left ventricular contractility\n` +
                `- Valvular Assessment: Trace mitral regurgitation, no stenosis\n` +
                `- Rhythm: Normal Sinus Rhythm, 72 bpm\n`;
        } else if (reportName.includes("ECG")) {
            content += `12-LEAD ELECTROCARDIOGRAM TELEMETRY:\n` +
                `- PR Interval: 156 ms\n` +
                `- QRS Duration: 88 ms\n` +
                `- QTc Interval: 420 ms\n` +
                `- ST-Segment: Isoelectric, no pathological elevation or depression\n` +
                `- Rhythm Diagnosis: Normal Sinus Rhythm at 74 bpm. No acute ischemic pattern.\n`;
        } else {
            content += `CLINICAL CONSULTATION & CHECK UP SUMMARY:\n` +
                `- General Appearance: Alert, oriented x3, in no acute distress\n` +
                `- HEENT: Normocephalic, atraumatic, pupils equal and reactive\n` +
                `- Cardiovascular: Regular rate and rhythm, S1/S2 present\n` +
                `- Pulmonary: Clear to auscultation bilaterally, unlabored breathing\n` +
                `- Abdomen: Soft, non-tender, non-distended\n` +
                `- Disposition: Continue scheduled monitoring under Medicare ER Protocol.\n`;
        }

        content += `\n=======================================================\n` +
            `Authenticated by C++17 Crow Engine • Medicare Digital Health\n`;

        const blob = new Blob([content], { type: "text/plain;charset=utf-8" });
        const url = URL.createObjectURL(blob);
        const a = document.createElement("a");
        a.href = url;
        const cleanName = reportName.replace(/\s+/g, "_");
        a.download = `Medicare_${cleanName}_${new Date().toISOString().slice(0, 10)}.txt`;
        document.body.appendChild(a);
        a.click();
        document.body.removeChild(a);
        URL.revokeObjectURL(url);
        showAlert(`📥 ${reportName} downloaded successfully.`);
    } catch (err) {
        console.error("Report download error:", err);
        showAlert("Error downloading clinical report.");
    }
}

function deleteReportItem(btn) {
    const item = btn.closest(".report-doc-item");
    if (item) {
        item.style.transition = "all 0.3s ease";
        item.style.opacity = "0";
        item.style.transform = "translateX(20px)";
        setTimeout(() => {
            item.remove();
            showAlert("📁 Document archived to Medicare records repository.");
        }, 300);
    }
}

function handleGlobalSearch(event) {
    const query = (event.target.value || "").toLowerCase().trim();
    if (!query) {
        renderQueue(state.queue);
        renderCommandFloor(state.activeFloorIndex);
        return;
    }
    // Filter queue
    if (state.queue && state.queue.length > 0) {
        const filtered = state.queue.filter(p =>
            (p.name && p.name.toLowerCase().includes(query)) ||
            (p.chiefComplaint && p.chiefComplaint.toLowerCase().includes(query)) ||
            (p.category && p.category.toLowerCase().includes(query)) ||
            String(p.id).includes(query)
        );
        renderQueue(filtered);
    }
}

function toggleThemeMode() {
    document.body.classList.toggle("dark-mode");
    const isDark = document.body.classList.contains("dark-mode");
    showAlert(isDark ? "🌙 Dark mode activated." : "☀️ Light clinical mode activated.");
}

function toggleFullScreen() {
    if (!document.fullscreenElement) {
        document.documentElement.requestFullscreen().catch(() => {});
        showAlert("⛶ Fullscreen enabled.");
    } else {
        if (document.exitFullscreen) {
            document.exitFullscreen().catch(() => {});
            showAlert("Exit fullscreen mode.");
        }
    }
}

// ============================================================================
// 4. LIVE TRIAGE QUEUE (STRICT TWO-COLOR THEME WITH SMALL RED DOT)
// ============================================================================
function renderQueue(queue) {
    state.queue = queue;
    const container = document.getElementById("queue-container");
    const countEl = document.getElementById("queue-count");
    if (countEl) countEl.textContent = `${queue.length} Enqueued`;
    if (!container) return;

    if (!queue || queue.length === 0) {
        container.innerHTML = `
            <div class="empty-state">
                <p>Waiting queue is currently empty.</p>
                <p style="margin-top:10px;">
                    <button class="btn btn-sm btn-outline" onclick="loadDemoCases()">Load 7 Benchmark Cases</button>
                </p>
            </div>`;
        return;
    }

    container.innerHTML = queue.map(p => {
        const isSelected = state.selectedPatient && state.selectedPatient.id === p.id;
        const isCritical = (p.esiTier === 1 || p.news2 >= 7);
        const isUrgent = (p.esiTier === 2 || p.esiTier === 3 || p.news2 >= 5);

        // Strictly small dot indicator: Red for high weightage, Amber for urgent, Slate for standard
        const dotClass = isCritical ? "dot-red" : (isUrgent ? "dot-amber" : "dot-slate");

        return `
            <div class="queue-card ${isSelected ? 'selected' : ''}" onclick="selectPatient(${p.id})">
                <div class="queue-card-header">
                    <span class="queue-rank-badge">RANK #${p.rank}</span>
                    <span class="queue-acuity-tag">
                        <span class="dot ${dotClass}"></span>
                        <span>${getAcuityTitle(p.esiTier)}</span>
                    </span>
                </div>
                <div class="queue-patient-title">#${p.id} ${escapeHtml(p.name)} (${p.age}y / ${p.gender})</div>
                <div class="queue-patient-complaint">${escapeHtml(p.chiefComplaint)}</div>
                <div class="queue-vitals-strip">
                    <span>HR: <strong>${p.vitals.heartRate}</strong></span>
                    <span>BP: <strong>${p.vitals.systolicBP}/${p.vitals.diastolicBP}</strong></span>
                    <span>SpO2: <strong>${p.vitals.spo2}%</strong></span>
                    <span>NEWS2: <strong>${p.news2}</strong></span>
                </div>
                <div class="queue-card-footer">
                    <span>${escapeHtml(p.category)} &bull; ${escapeHtml(p.preferredWard)}</span>
                    <span>Wait: ${p.waitTimeMinutes}m</span>
                </div>
            </div>
        `;
    }).join("");
}

// ============================================================================
// 5. 2D COMMAND BLUEPRINT: MULTI-FLOOR CABIN HIT-TESTING & SWITCHER
// ============================================================================
function switchCommandFloor(floorNum) {
    state.activeFloorIndex = floorNum;
    const tabButtons = document.querySelectorAll("#command-floor-tabs .floor-tab-btn");
    tabButtons.forEach((btn, idx) => {
        if (idx === floorNum) btn.classList.add("active");
        else btn.classList.remove("active");
    });
    renderCommandFloor(floorNum);
}

function groupCabinsBySection(cabins) {
    if (!cabins || cabins.length === 0) return [];
    const map = {};
    cabins.forEach(c => {
        const sec = c.section || c.sectionName || "General Section";
        if (!map[sec]) map[sec] = [];
        map[sec].push(c);
    });
    return Object.keys(map).map(secName => ({
        sectionName: secName,
        cabins: map[secName],
        occupiedCount: map[secName].filter(c => c.isOccupied).length,
        totalCabins: map[secName].length
    }));
}

function renderCommandFloor(floorNum) {
    const container = document.getElementById("command-floor-container");
    if (!container) return;

    let floor = (state.floors && state.floors.length > 0)
        ? (state.floors.find(f => f.floorNumber === floorNum) || state.floors[0])
        : null;

    let sections = [];
    if (floor) {
        sections = (floor.sections && floor.sections.length > 0)
            ? floor.sections
            : groupCabinsBySection(floor.cabins);
    } else if (state.beds && state.beds.length > 0) {
        const floorBeds = state.beds.filter(b => (b.floorNumber !== undefined ? b.floorNumber : (b.floor || 0)) === floorNum);
        sections = groupCabinsBySection(floorBeds);
    }

    if (!sections || sections.length === 0) {
        container.innerHTML = `<div class="empty-state">Loading Floor ${floorNum} blueprint from C++ engine...</div>`;
        return;
    }

    container.innerHTML = sections.map(sec => {
        const cabinsHtml = (sec.cabins || []).map(c => {
            const isOcc = c.isOccupied && c.patient;
            const isMaint = c.underMaintenance;
            const isSelected = state.selectedPatient && isOcc && (state.selectedPatient.id === c.patient.id);

            let statusTag = '<span class="cabin-status-tag"><span class="dot dot-slate"></span> VACANT</span>';
            let contentHtml = `<div class="cabin-action-hint">${c.bayType || 'Standard'} Cabin &bull; Click to admit</div>`;

            if (isMaint) {
                statusTag = '<span class="cabin-status-tag"><span class="dot dot-amber"></span> MAINTENANCE</span>';
                contentHtml = `<div class="cabin-action-hint">Cabin under maintenance hold</div>`;
            } else if (isOcc) {
                const isCrit = (c.patient.esiTier === 1 || c.patient.news2 >= 7);
                statusTag = `<span class="cabin-status-tag"><span class="dot ${isCrit ? 'dot-red' : 'dot-slate'}"></span> OCCUPIED</span>`;
                contentHtml = `
                    <div class="cabin-patient-name">#${c.patient.id} ${escapeHtml(c.patient.name)} (${c.patient.age}y/${c.patient.gender ? c.patient.gender[0] : 'U'})</div>
                    <div class="cabin-patient-vitals mono">HR:${c.patient.vitals ? c.patient.vitals.heartRate : '--'} BP:${c.patient.vitals ? (c.patient.vitals.systolicBP + '/' + c.patient.vitals.diastolicBP) : '--'} SpO2:${c.patient.vitals ? c.patient.vitals.spo2 : '--'}%</div>
                    <div class="cabin-doctor-tag">Dr. ${escapeHtml(c.assignedDoctor || 'Assigned')} &bull; $${c.patient.billAmount ? c.patient.billAmount.toFixed(0) : '0'}</div>
                `;
            }

            return `
                <div class="cabin-tile ${isOcc ? 'occupied' : ''} ${isMaint ? 'maintenance' : ''} ${isSelected ? 'selected' : ''}" onclick="handleCabinClick('${c.bedId}')">
                    <div class="cabin-tile-header">
                        <span class="cabin-id-code">${c.bedId}</span>
                        ${statusTag}
                    </div>
                    ${contentHtml}
                </div>
            `;
        }).join("");

        return `
            <div class="section-group">
                <div class="section-header-row">
                    <div class="section-header-title">${escapeHtml(sec.sectionName)}</div>
                    <div class="section-counter">${sec.occupiedCount} / ${sec.totalCabins} Cabins In Use</div>
                </div>
                <div class="cabin-grid">
                    ${cabinsHtml}
                </div>
            </div>
        `;
    }).join("");
}

function handleCabinClick(bedId) {
    let bed = null;
    for (const f of state.floors) {
        for (const s of f.sections) {
            const found = s.cabins.find(c => c.bedId === bedId);
            if (found) { bed = found; break; }
        }
        if (bed) break;
    }
    if (!bed) bed = state.beds.find(b => b.bedId === bedId);
    if (!bed) return;

    if (bed.underMaintenance) {
        showAlert(`⚠️ Cabin ${bedId} is currently under maintenance hold.`);
        return;
    }

    if (bed.isOccupied && bed.patient) {
        state.selectedBayId = bedId;
        state.selectedPatient = bed.patient;
        renderDossier(bed.patient);
        openBayModal(bed);
    } else {
        if (state.selectedPatient && state.selectedPatient.assignedBay === "Waiting Queue") {
            executeAdmit(state.selectedPatient.id, bedId);
        } else {
            showAlert(`Cabin ${bedId} is vacant. Select an enqueued patient, then click this cabin to admit.`);
        }
    }
}

// Backward-compat for bed render calls
function renderBeds(beds) {
    state.beds = beds;
}

// ============================================================================
// 6. PATIENT CLINICAL DOSSIER (TWO-COLOR MINIMALIST CLINICAL CHARTS)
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
    if (!patient) {
        for (const f of state.floors) {
            for (const s of f.sections) {
                const c = s.cabins.find(c => c.patient && c.patient.id === patientId);
                if (c) { patient = c.patient; break; }
            }
            if (patient) break;
        }
    }
    if (!patient) return;

    state.selectedPatient = patient;
    renderDossier(patient);

    document.querySelectorAll(".queue-card").forEach(el => el.classList.remove("selected"));
    const cards = document.querySelectorAll(".queue-card");
    state.queue.forEach((p, idx) => {
        if (p.id === patientId && cards[idx]) {
            cards[idx].classList.add("selected");
        }
    });
}

function renderDossier(p) {
    if (!p) return;

    const statusPill = document.getElementById("dossier-status-pill");
    if (statusPill) {
        const inQueue = (p.assignedBay === "Waiting Queue");
        statusPill.textContent = inQueue ? "IN WAITING QUEUE" : `ADMITTED IN ${p.assignedBay}`;
        statusPill.style.background = inQueue ? "#F8FAFC" : "#F1F5F9";
        statusPill.style.color = "#0F172A";
    }

    const initials = p.name ? p.name.split(" ").map(w => w[0]).join("").toUpperCase().slice(0, 2) : "PT";
    document.getElementById("hero-avatar").textContent = initials;
    document.getElementById("hero-id").textContent = `ID #${p.id}`;
    document.getElementById("hero-cat").textContent = p.category;
    document.getElementById("hero-name").textContent = `${p.name} (${p.age}y / ${p.gender})`;
    document.getElementById("hero-complaint").textContent = p.chiefComplaint;

    // Smart Clinical Admission Recommendation in Dossier
    const admissionCard = document.getElementById("dossier-admission-card");
    if (admissionCard) {
        const inQueue = (p.assignedBay === "Waiting Queue" || !p.assignedBay || p.assignedBay === "None");
        if (inQueue) {
            admissionCard.style.display = "block";
            fetch(`${API_BASE}/api/recommend-cabin`, {
                method: "POST",
                headers: { "Content-Type": "application/json" },
                body: JSON.stringify({ patientId: p.id })
            })
            .then(r => r.json())
            .then(rec => {
                state.selectedPatientRecommendation = rec;
                const bedEl = document.getElementById("dossier-sugg-bed");
                const flrEl = document.getElementById("dossier-sugg-floor");
                const docEl = document.getElementById("dossier-sugg-doc");
                const availEl = document.getElementById("dossier-sugg-bed-avail");
                const ratEl = document.getElementById("dossier-sugg-rationale");
                const btnBedText = document.getElementById("dossier-btn-bed-text");
                const btnAdmit = document.getElementById("btn-dossier-approve-admit");

                if (bedEl) bedEl.textContent = `${rec.bedId} (${rec.section || ''})`;
                if (flrEl) flrEl.textContent = rec.floorName || `Floor ${rec.floor}`;
                if (docEl) docEl.textContent = `${rec.doctor} (${rec.department || ''})`;
                if (availEl) {
                    availEl.textContent = rec.isBedVacant ? "Vacant & Prepared" : "Beds Occupied (Queue Priority)";
                    availEl.className = rec.isBedVacant ? "badge-growth-green" : "sugg-status-tag occupied";
                }
                if (ratEl) ratEl.textContent = rec.rationale || "Algorithmic match based on clinical category and ESI severity.";
                if (btnBedText) btnBedText.textContent = rec.bedId;
                if (btnAdmit) {
                    btnAdmit.disabled = !rec.isBedVacant;
                    btnAdmit.innerHTML = rec.isBedVacant ? `✅ Staff Approve: Admit to <strong>${rec.bedId}</strong>` : `⚠️ All Matching Cabins Occupied`;
                }
            })
            .catch(() => {});
        } else {
            admissionCard.style.display = "none";
        }
    }

    const isHighWeight = (p.esiTier === 1 || p.news2 >= 7);
    const esiLabel = document.getElementById("dossier-esi-label");
    if (esiLabel) {
        esiLabel.innerHTML = `<span class="dot ${isHighWeight ? 'dot-red' : 'dot-slate'}" style="margin-right:4px;"></span> ESI LEVEL ${p.esiTier}: ${getAcuityTitle(p.esiTier).toUpperCase()}`;
    }

    const news2Score = p.news2 || 0;
    document.getElementById("dossier-news2-score").textContent = `${news2Score} / 20`;
    const pct = Math.min(100, Math.round((news2Score / 20) * 100));
    const fillBar = document.getElementById("news2-meter-fill");
    if (fillBar) {
        fillBar.style.width = `${pct}%`;
        fillBar.style.background = (news2Score >= 7) ? "var(--dot-red)" : "var(--color-dark)";
    }

    // Trajectory & Risk
    const trajBadge = document.getElementById("dossier-trajectory-badge");
    const trajText = document.getElementById("dossier-trajectory-text");
    const mortVal = document.getElementById("dossier-mortality-val");
    const mortFill = document.getElementById("dossier-mortality-fill");

    const risk = p.mortalityRisk || 0;
    if (mortVal) mortVal.textContent = `${risk.toFixed(1)}%`;
    if (mortFill) {
        mortFill.style.width = `${Math.min(100, risk)}%`;
        mortFill.style.background = (risk >= 50) ? "var(--dot-red)" : "var(--color-dark)";
    }
    const trajectory = p.trajectory || "STABLE PHYSIOLOGY (Low Risk)";
    if (trajBadge) trajBadge.textContent = trajectory.split("(")[0].trim();
    if (trajText) trajText.textContent = trajectory;

    // Vitals Tiles
    setVitalTile("hr", p.vitals.heartRate, "BPM", p.vitals.heartRate > 110 ? "Tachycardia Alert" : (p.vitals.heartRate < 50 ? "Bradycardia Alert" : "Ref: 60-100"));
    setVitalTile("bp", `${p.vitals.systolicBP}/${p.vitals.diastolicBP}`, "mmHg", p.vitals.systolicBP <= 90 ? "Hypotension Alert" : (p.vitals.systolicBP >= 160 ? "Hypertension Alert" : "Ref: 120/80"));
    setVitalTile("spo2", `${p.vitals.spo2}%`, "O2", p.vitals.spo2 <= 92 ? "Hypoxia Critical" : "Ref: 95-100%");
    setVitalTile("rr", p.vitals.respRate, "bpm", p.vitals.respRate >= 24 ? "Tachypnea Alert" : (p.vitals.respRate <= 10 ? "Bradypnea Alert" : "Ref: 12-20"));
    setVitalTile("temp", p.vitals.temperatureC.toFixed(1), "°C", p.vitals.temperatureC >= 38.5 ? "Hyperpyrexia" : (p.vitals.temperatureC <= 35.5 ? "Hypothermia" : "Ref: 36.5-37.5"));
    document.getElementById("v-wait").textContent = p.waitTimeMinutes || 0;

    // Trends
    const trendsContainer = document.getElementById("dossier-trends-container");
    if (trendsContainer && p.trends && p.trends.length > 0) {
        trendsContainer.innerHTML = p.trends.map(t => `
            <div class="trend-cell ${t.offsetMinutes === 0 ? 'current' : ''}">
                <div class="trend-time">${t.offsetMinutes === 0 ? 'NOW' : t.offsetMinutes + 'm'}</div>
                <div class="trend-metrics">
                    <div class="trend-row-item"><span>HR:</span><strong>${t.hr}</strong></div>
                    <div class="trend-row-item"><span>BP:</span><strong>${t.sbp}</strong></div>
                    <div class="trend-row-item"><span>SpO2:</span><strong>${t.spo2}%</strong></div>
                    <div class="trend-row-item"><span>RR:</span><strong>${t.rr}</strong></div>
                </div>
            </div>
        `).join("");
    }

    document.getElementById("spec-ward").textContent = p.preferredWard;
    document.getElementById("spec-bay").textContent = p.assignedBay || "Waiting Queue";
    document.getElementById("spec-doctor").textContent = p.assignedDoctor || "Unassigned";

    let extraText = "Standard physiological monitoring";
    if (p.category === "Cardiology") {
        extraText = `Troponin-I: ${p.troponinLevel || 0.0} ng/mL ${p.stElevation ? "• [STEMI ST-ELEVATION]" : ""}`;
    } else if (p.category === "Trauma Surgery") {
        extraText = `GCS Score: ${p.gcsScore || 15}/15 ${p.activeHemorrhage ? "• [ACTIVE ARTERIAL BLEED]" : ""}`;
    } else if (p.category === "Pediatrics") {
        extraText = `Weight: ${p.weightKg || 15} kg • Guardian: ${p.guardianName || "Parent"}`;
    } else if (p.category === "Neurology & Stroke") {
        extraText = `NIHSS: ${p.nihssScore || 18} • Onset: ${p.onsetMinutes || 90}m • tPA Candidate: ${p.tpaCandidate ? "YES" : "NO"}`;
    } else if (p.category === "Pulmonology") {
        extraText = `Peak Flow: ${p.peakFlow || 35}% • Stridor: ${p.wheezingPresent ? "YES" : "NO"}`;
    }
    document.getElementById("spec-extra-val").textContent = extraText;

    // CDSS Milestones
    const protoContainer = document.getElementById("cdss-protocol-list");
    const protoTitle = document.getElementById("cdss-protocol-title");
    if (protoTitle) {
        if (p.category === "Cardiology") protoTitle.textContent = "AHA/ACC STEMI REPERFUSION BUNDLE";
        else if (p.category === "Trauma Surgery") protoTitle.textContent = "ATLS LEVEL-1 RESUSCITATION BUNDLE";
        else if (p.category === "Pediatrics") protoTitle.textContent = "PALS / BROSELOW PEDIATRIC BUNDLE";
        else if (p.category === "Neurology & Stroke") protoTitle.textContent = "AHA/ASA ACUTE ISCHEMIC STROKE BUNDLE";
        else if (p.category === "Pulmonology") protoTitle.textContent = "GINA SEVERE ACUTE ASTHMA/ARDS BUNDLE";
        else protoTitle.textContent = "SURVIVING SEPSIS 1-HOUR BUNDLE";
    }

    if (protoContainer && p.protocols && p.protocols.length > 0) {
        protoContainer.innerHTML = p.protocols.map(m => `
            <div class="cdss-milestone-item ${m.completed ? 'completed' : ''}" onclick="toggleMilestone(${p.id}, ${m.id})">
                <input type="checkbox" class="cdss-checkbox" ${m.completed ? 'checked' : ''} onclick="event.stopPropagation(); toggleMilestone(${p.id}, ${m.id})">
                <div class="cdss-milestone-text">
                    <strong>${escapeHtml(m.title)}</strong> &bull; <small style="color:var(--text-secondary);">${escapeHtml(m.guideline)}</small>
                    ${m.completed ? `<span style="font-weight:700; margin-left:6px; color:#059669;">&bull; Done</span>` : ''}
                </div>
            </div>
        `).join("");
    } else if (protoContainer) {
        protoContainer.innerHTML = `<div style="color:var(--text-muted); font-size:11px; padding:8px;">No protocol milestones active.</div>`;
    }

    // Emergency Pharmacology
    const pharmaTbody = document.getElementById("pharma-tbody");
    if (pharmaTbody && p.drugs && p.drugs.length > 0) {
        pharmaTbody.innerHTML = p.drugs.map(d => `
            <tr>
                <td><strong>${escapeHtml(d.name)}</strong></td>
                <td>${escapeHtml(d.indication)}</td>
                <td><strong class="mono">${d.calculatedDose} ${escapeHtml(d.unit)}</strong></td>
                <td>${escapeHtml(d.route)}</td>
                <td style="color:var(--text-secondary); font-size:10px;">${escapeHtml(d.instructions)}</td>
            </tr>
        `).join("");
    } else if (pharmaTbody) {
        pharmaTbody.innerHTML = `<tr><td colspan="5" style="text-align:center; color:var(--text-muted); padding:10px;">Standard emergency medications.</td></tr>`;
    }

    // Labs & Bill
    document.getElementById("dossier-total-bill").textContent = `Total: $${p.billAmount.toFixed(2)}`;
    const labsList = document.getElementById("dossier-labs-list");
    if (p.orderedLabs && p.orderedLabs.length > 0) {
        labsList.innerHTML = p.orderedLabs.map(l => `
            <div class="lab-item-row">
                <span><strong>${escapeHtml(l.test)}</strong></span>
                <span class="mono" style="font-weight:700;">$${l.cost.toFixed(2)}</span>
            </div>
        `).join("");
    } else {
        labsList.innerHTML = `<div class="no-labs-msg">No STAT tests ordered yet. Click buttons above.</div>`;
    }

    document.getElementById("btn-retriage-dossier").disabled = false;
    document.getElementById("btn-admit-dossier").disabled = (p.assignedBay !== "Waiting Queue");
}

function setVitalTile(key, val, unit, statusText) {
    const valEl = document.getElementById(`v-${key}`);
    const statusEl = document.getElementById(`v-${key}-status`);
    if (valEl) valEl.textContent = val;
    if (statusEl) statusEl.textContent = statusText;
}

// ============================================================================
// 7. VIEW 2: HOSPITAL FLOORS & CABINS FULL ARCHITECTURE
// ============================================================================
async function fetchFloorsData() {
    try {
        const res = await fetch(`${API_BASE}/api/floors`).then(r => r.json());
        if (res.floors) {
            state.floors = res.floors;
            renderFloorsView();
            renderCommandFloor(state.activeFloorIndex);
        }
    } catch (err) {
        console.warn("Error fetching floors:", err);
    }
}

function renderFloorsView() {
    const container = document.getElementById("floors-container");
    if (!container) return;

    if (!state.floors || state.floors.length === 0) {
        container.innerHTML = `<div class="empty-state">Loading multi-floor infrastructure from C++ engine...</div>`;
        return;
    }

    container.innerHTML = state.floors.map(f => {
        const occPct = f.totalCabins > 0 ? Math.round((f.occupiedCabins / f.totalCabins) * 100) : 0;
        const sections = (f.sections && f.sections.length > 0)
            ? f.sections
            : groupCabinsBySection(f.cabins);

        const sectionsHtml = sections.map(s => {
            const cabinItems = (s.cabins || []).map(c => {
                const isOcc = c.isOccupied && c.patient;
                const isCrit = isOcc && (c.patient.esiTier === 1 || c.patient.news2 >= 7);
                const dotClass = c.underMaintenance ? "dot-amber" : (isCrit ? "dot-red" : (isOcc ? "dot-slate" : "dot-green"));

                return `
                    <div class="cabin-tile ${isOcc ? 'occupied' : ''} ${c.underMaintenance ? 'maintenance' : ''}" onclick="handleCabinClick('${c.bedId}')">
                        <div class="cabin-tile-header">
                            <span class="cabin-id-code">${c.bedId}</span>
                            <span class="cabin-status-tag">
                                <span class="dot ${dotClass}"></span>
                                ${c.underMaintenance ? 'MAINTENANCE' : (isOcc ? 'OCCUPIED' : 'VACANT')}
                            </span>
                        </div>
                        ${isOcc ? `
                            <div class="cabin-patient-name">#${c.patient.id} ${escapeHtml(c.patient.name)}</div>
                            <div class="cabin-doctor-tag">Dr. ${escapeHtml(c.assignedDoctor || 'Assigned')} &bull; $${c.patient.billAmount ? c.patient.billAmount.toFixed(0) : '0'}</div>
                        ` : `
                            <div class="cabin-action-hint">${c.bayType || 'Standard'} Cabin &bull; ${c.underMaintenance ? 'Service hold' : 'Ready'}</div>
                        `}
                    </div>
                `;
            }).join("");

            return `
                <div class="section-group" style="margin-top:10px;">
                    <div class="section-header-row">
                        <div class="section-header-title">${escapeHtml(s.sectionName)}</div>
                        <div class="section-counter">${s.occupiedCount} / ${s.totalCabins} Occupied</div>
                    </div>
                    <div class="cabin-grid">
                        ${cabinItems}
                    </div>
                </div>
            `;
        }).join("");

        return `
            <div class="floor-card">
                <div class="floor-card-header">
                    <div class="floor-title-group">
                        <div class="floor-badge">F${f.floorNumber}</div>
                        <div>
                            <div class="floor-name">${escapeHtml(f.floorName)}</div>
                            <div class="panel-subtitle">${sections.length} Clinical Sections &bull; ${f.totalCabins} Registered Cabins</div>
                        </div>
                    </div>
                    <div class="floor-stats-pill">
                        <strong>${f.occupiedCabins}/${f.totalCabins} Cabins</strong> (${occPct}% Occupancy)
                    </div>
                </div>
                ${sectionsHtml}
            </div>
        `;
    }).join("");
}

// Cabin Config Modal & Submit
function openCabinConfigModal() {
    openModal("login-modal"); // prompt admin if needed, or open modal
    switchView("admin");
}

async function handleCabinConfigSubmit(e) {
    e.preventDefault();
    const floor = parseInt(document.getElementById("cfg-floor").value);
    const section = document.getElementById("cfg-section").value.trim();
    const cabinId = document.getElementById("cfg-cabin-id").value.trim().toUpperCase();
    const action = document.getElementById("cfg-action").value;

    try {
        const res = await fetch(`${API_BASE}/api/floors/config`, {
            method: "POST",
            headers: { "Content-Type": "application/json" },
            body: JSON.stringify({ floor, section, cabinId, action })
        }).then(r => r.json());

        if (res.success) {
            showAlert(`🏢 Floor Cabin Config: ${res.message}`);
            // Log to admin stream
            const stream = document.getElementById("admin-log-stream");
            if (stream) {
                const entry = document.createElement("div");
                entry.className = "log-entry mono";
                entry.textContent = `[CABIN CONFIG] ${res.message}`;
                stream.prepend(entry);
            }
            await fetchFloorsData();
            fetchSystemTelemetry();
        } else {
            showAlert(`❌ Config Error: ${res.error}`);
        }
    } catch (err) {
        showAlert("Error updating cabin configuration.");
    }
}

// ============================================================================
// 8. VIEW 3: SPECIALIST DOCTORS DIRECTORY & SHIFT ROSTER
// ============================================================================
async function fetchDoctorsRoster() {
    try {
        const res = await fetch(`${API_BASE}/api/doctors/roster`).then(r => r.json());
        const rosterList = res.doctors || res.roster || [];
        state.roster = rosterList;
        renderDoctorsRosterView();
        populateDoctorSelectDropdown(rosterList);
    } catch (err) {
        console.warn("Error fetching doctors roster:", err);
    }
}

function renderDoctorsRosterView() {
    const container = document.getElementById("doctors-roster-grid");
    if (!container) return;

    const list = (state.roster && state.roster.length > 0) ? state.roster : state.doctors;
    if (!list || list.length === 0) {
        container.innerHTML = `<div class="empty-state">Loading on-duty specialists from C++ engine...</div>`;
        return;
    }

    container.innerHTML = list.map(d => {
        const initials = d.name ? d.name.replace("Dr. ", "").split(" ").map(w => w[0]).join("").toUpperCase().slice(0, 2) : "DR";
        const isBusy = (d.assignedBay && d.assignedBay !== "None");
        const floorNum = d.floor !== undefined ? d.floor : (d.floorAssignment || 0);

        return `
            <div class="doctor-roster-card">
                <div class="doc-card-top">
                    <div class="doc-avatar">${initials}</div>
                    <div class="doc-main-info">
                        <div class="doc-name">${escapeHtml(d.name)}</div>
                        <div class="doc-specialty">${escapeHtml(d.specialization)}</div>
                    </div>
                </div>

                <div class="doc-details-grid">
                    <div class="doc-detail-item">
                        <span class="doc-detail-label">DEPARTMENT:</span>
                        <span class="doc-detail-val">${escapeHtml(d.department || "Emergency Medicine")}</span>
                    </div>
                    <div class="doc-detail-item">
                        <span class="doc-detail-label">FLOOR:</span>
                        <span class="doc-detail-val">Floor ${floorNum}</span>
                    </div>
                    <div class="doc-detail-item">
                        <span class="doc-detail-label">DUTY SHIFT:</span>
                        <span class="doc-detail-val">${escapeHtml(d.shift || "Morning Shift (08:00 - 16:00)")}</span>
                    </div>
                    <div class="doc-detail-item">
                        <span class="doc-detail-label">HOURS:</span>
                        <span class="doc-detail-val mono">${escapeHtml(d.workingHours || "08:00 - 16:00")}</span>
                    </div>
                    <div class="doc-detail-item">
                        <span class="doc-detail-label">EXTENSION:</span>
                        <span class="doc-detail-val mono">${escapeHtml(d.phoneExtension || ("Ext. " + (4000 + d.id)))}</span>
                    </div>
                    <div class="doc-detail-item">
                        <span class="doc-detail-label">LOCATION:</span>
                        <span class="doc-detail-val mono">${isBusy ? d.assignedBay : "Station"}</span>
                    </div>
                </div>

                <div class="doc-card-footer">
                    <div class="doc-status-indicator">
                        <span class="dot ${isBusy ? 'dot-slate' : 'dot-green'}"></span>
                        <span>${isBusy ? 'Attending ' + d.assignedBay : 'On Duty (Available)'}</span>
                    </div>
                    <button class="btn btn-outline btn-sm" onclick="quickEditDoctorShift(${d.id})">Update Shift</button>
                </div>
            </div>
        `;
    }).join("");
}

function populateDoctorSelectDropdown(roster) {
    const sel = document.getElementById("sched-doc-id");
    if (!sel) return;
    const list = (roster && roster.length > 0) ? roster : (state.roster && state.roster.length > 0 ? state.roster : state.doctors);
    if (!list || list.length === 0) return;
    sel.innerHTML = list.map(d => `
        <option value="${d.id}">${escapeHtml(d.name)} (${escapeHtml(d.specialization)})</option>
    `).join("");
}

function quickEditDoctorShift(docId) {
    openDoctorScheduleModal();
    const sel = document.getElementById("sched-doc-id");
    if (sel) sel.value = docId;
}

function openDoctorScheduleModal() {
    populateDoctorSelectDropdown(state.roster);
    openModal("doctor-schedule-modal");
}

async function handleDoctorScheduleSubmit(e) {
    e.preventDefault();
    const docId = parseInt(document.getElementById("sched-doc-id").value);
    const shift = document.getElementById("sched-shift").value;
    const hours = document.getElementById("sched-hours").value.trim();

    try {
        const res = await fetch(`${API_BASE}/api/doctors/schedule`, {
            method: "POST",
            headers: { "Content-Type": "application/json" },
            body: JSON.stringify({ docId, shift, hours })
        }).then(r => r.json());

        if (res.success) {
            showAlert(`📅 Schedule Updated: ${res.message}`);
            closeModal("doctor-schedule-modal");
            fetchDoctorsRoster();
        } else {
            showAlert(`Error: ${res.error}`);
        }
    } catch (err) {
        showAlert("Error updating doctor schedule.");
    }
}

// ============================================================================
// 9. VIEW 4: CLINICAL DISEASE TAXONOMY (8 SPECIALIZED CATEGORIES)
// ============================================================================
async function fetchDiseasesTaxonomy() {
    try {
        const res = await fetch(`${API_BASE}/api/diseases`).then(r => r.json());
        if (res.categories) {
            state.diseases = res.categories;
            renderDiseasesView();
        }
    } catch (err) {
        console.warn("Error fetching disease taxonomy:", err);
    }
}

function renderDiseasesView() {
    const container = document.getElementById("diseases-grid");
    if (!container || !state.diseases) return;

    container.innerHTML = state.diseases.map(cat => {
        const conditionsList = (cat.conditions || []).map(c => `<li>${escapeHtml(c)}</li>`).join("");

        return `
            <div class="disease-card">
                <div class="disease-header">
                    <div class="disease-name">${escapeHtml(cat.title || cat.categoryName)}</div>
                    <span class="disease-ward-badge">Floor ${cat.preferredFloor !== undefined ? cat.preferredFloor : 0} &bull; ${escapeHtml(cat.department || "General")}</span>
                </div>
                <div class="disease-desc">Specialized clinical division operating under <strong>${escapeHtml(cat.department || "Clinical Medicine")}</strong> with rapid resuscitation protocols and evidence-based clinical care bundles.</div>

                <div class="disease-section-box">
                    <div class="disease-subhead">HIGH-ACUITY EMERGENCY CONDITIONS &amp; TRIAGE CRITERIA:</div>
                    <ul class="disease-list">
                        ${conditionsList}
                    </ul>
                </div>
            </div>
        `;
    }).join("");
}

// ============================================================================
// 10. VIEW 5: STRUCTURED CLINICAL AUDIT REPORT (TWO-COLOR EXECUTIVE VIEW)
// ============================================================================
function renderStructuredReport() {
    const queue = state.queue || [];
    const beds = state.beds || [];
    const roster = state.roster.length > 0 ? state.roster : state.doctors;

    const totalPatients = queue.length + beds.filter(b => b.isOccupied).length;
    const criticalPatients = queue.filter(p => p.esiTier <= 2 || p.news2 >= 7).length +
                             beds.filter(b => b.patient && (b.patient.esiTier <= 2 || b.patient.news2 >= 7)).length;
    const occupiedBeds = beds.filter(b => b.isOccupied).length;
    const totalCabinsCount = beds.length > 0 ? beds.length : 16;
    const bedPct = Math.round((occupiedBeds / totalCabinsCount) * 100);

    let totalBilling = 0;
    queue.forEach(p => totalBilling += (p.billAmount || 250));
    beds.forEach(b => { if (b.isOccupied && b.patient) totalBilling += b.patient.billAmount; });

    // Update KPI Tiles
    document.getElementById("rep-kpi-total").textContent = totalPatients;
    document.getElementById("rep-kpi-critical-num").textContent = criticalPatients;
    document.getElementById("rep-kpi-occupancy").textContent = `${bedPct}%`;
    document.getElementById("rep-kpi-beds-detail").textContent = `${occupiedBeds} / ${totalCabinsCount} Cabins In Use`;
    document.getElementById("rep-kpi-docs").textContent = `${roster.filter(d => d.isAvailable !== false).length} / ${roster.length}`;
    document.getElementById("rep-kpi-billing").textContent = `$${totalBilling.toFixed(2)}`;
    document.getElementById("rep-queue-count").textContent = `${queue.length} Patients`;
    document.getElementById("rep-beds-count").textContent = `${totalCabinsCount} Cabins`;
    document.getElementById("report-generated-time").textContent = new Date().toLocaleTimeString();

    // 1. Queue Table
    const qTbody = document.getElementById("report-queue-tbody");
    if (queue.length === 0) {
        qTbody.innerHTML = `<tr><td colspan="10" style="text-align:center; padding:20px; color:var(--text-muted);">Waiting queue is empty.</td></tr>`;
    } else {
        qTbody.innerHTML = queue.map(p => {
            const isCrit = (p.esiTier === 1 || p.news2 >= 7);
            const dotClass = isCrit ? "dot-red" : (p.esiTier <= 3 ? "dot-amber" : "dot-slate");

            return `
                <tr>
                    <td><strong>#${p.rank}</strong></td>
                    <td>#${p.id} ${escapeHtml(p.name)}</td>
                    <td>${p.age}y / ${p.gender}</td>
                    <td>${escapeHtml(p.category)}</td>
                    <td>${escapeHtml(p.chiefComplaint)}</td>
                    <td>
                        <span class="dot ${dotClass}" style="margin-right:4px;"></span>
                        ${getAcuityTitle(p.esiTier)}
                    </td>
                    <td><strong class="mono">${p.news2}/20</strong></td>
                    <td class="mono">HR:${p.vitals.heartRate} BP:${p.vitals.systolicBP}/${p.vitals.diastolicBP} SpO2:${p.vitals.spo2}%</td>
                    <td>${p.waitTimeMinutes}m</td>
                    <td>${escapeHtml(p.preferredWard)}</td>
                </tr>
            `;
        }).join("");
    }

    // 2. Cabins Table
    const bTbody = document.getElementById("report-beds-tbody");
    if (beds.length === 0) {
        bTbody.innerHTML = `<tr><td colspan="7" style="text-align:center; padding:20px; color:var(--text-muted);">No cabin telemetry.</td></tr>`;
    } else {
        bTbody.innerHTML = beds.map(b => {
            const isOcc = b.isOccupied && b.patient;
            const labsText = isOcc && b.patient.orderedLabs && b.patient.orderedLabs.length > 0
                ? b.patient.orderedLabs.map(l => `${escapeHtml(l.test)} ($${l.cost.toFixed(0)})`).join(", ")
                : '<span style="color:var(--text-muted);">None</span>';

            const dotClass = b.underMaintenance ? "dot-amber" : (isOcc ? "dot-slate" : "dot-green");

            return `
                <tr>
                    <td><strong class="mono">${b.bedId}</strong></td>
                    <td>Floor ${b.floorNumber || 0} &bull; ${escapeHtml(b.sectionName || b.bayType)}</td>
                    <td>
                        <span class="dot ${dotClass}" style="margin-right:4px;"></span>
                        ${b.underMaintenance ? 'MAINTENANCE' : (isOcc ? 'OCCUPIED' : 'VACANT')}
                    </td>
                    <td>${isOcc ? `#${b.patient.id} ${escapeHtml(b.patient.name)} (${b.patient.category})` : '<span style="color:var(--text-muted);">Vacant</span>'}</td>
                    <td>${isOcc ? `Dr. ${escapeHtml(b.assignedDoctor)}` : '-'}</td>
                    <td>${labsText}</td>
                    <td><strong class="mono">$${isOcc ? b.patient.billAmount.toFixed(2) : '0.00'}</strong></td>
                </tr>
            `;
        }).join("");
    }

    // 3. Doctors Table
    const dTbody = document.getElementById("report-doctors-tbody");
    if (roster.length === 0) {
        dTbody.innerHTML = `<tr><td colspan="6" style="text-align:center; padding:20px; color:var(--text-muted);">No doctor telemetry.</td></tr>`;
    } else {
        dTbody.innerHTML = roster.map(d => `
            <tr>
                <td class="mono">#${d.id}</td>
                <td><strong>${escapeHtml(d.name)}</strong></td>
                <td>${escapeHtml(d.specialization)}</td>
                <td>${escapeHtml(d.shift || 'Rotational')} (${escapeHtml(d.workingHours || '08:00 - 16:00')})</td>
                <td class="mono">Ext. ${d.phoneExtension || 4100 + d.id}</td>
                <td>
                    <span class="dot ${d.isAvailable === false ? 'dot-slate' : 'dot-green'}" style="margin-right:4px;"></span>
                    ${d.isAvailable === false ? 'Assigned' : 'Available'}
                </td>
            </tr>
        `).join("");
    }
}

function printReportDocument() {
    switchView("report");
    setTimeout(() => { window.print(); }, 200);
}

async function copyFormattedReportText() {
    try {
        const res = await fetch(`${API_BASE}/api/audit-report`).then(r => r.json());
        if (res.report) {
            navigator.clipboard.writeText(res.report);
            showAlert("✅ Clinical audit report copied to clipboard!");
        }
    } catch (err) {
        showAlert("Error copying audit report.");
    }
}

async function downloadAuditTxtFile() {
    try {
        const res = await fetch(`${API_BASE}/api/audit-report`).then(r => r.json());
        if (res.report) {
            const blob = new Blob([res.report], { type: "text/plain" });
            const url = URL.createObjectURL(blob);
            const a = document.createElement("a");
            a.href = url;
            a.download = `Clinical_Audit_Report_${new Date().toISOString().slice(0, 10)}.txt`;
            a.click();
            URL.revokeObjectURL(url);
            showAlert("📥 Clinical report downloaded.");
        }
    } catch (err) {
        showAlert("Error downloading file.");
    }
}

// ============================================================================
// 11. VIEW 6: ADMIN FACILITY SETTINGS & INVENTORY
// ============================================================================
function renderAdminFacilityStats() {
    const statsContainer = document.getElementById("admin-facility-stats");
    if (!statsContainer) return;

    const floorsCount = state.floors.length || 5;
    let totalCabins = 0;
    let occupiedCabins = 0;
    state.floors.forEach(f => {
        totalCabins += f.totalCabins || 0;
        occupiedCabins += f.occupiedCabins || 0;
    });

    statsContainer.innerHTML = `
        <div class="admin-stat-item">
            <span class="admin-stat-label">TOTAL HOSPITAL FLOORS:</span>
            <span class="admin-stat-val">${floorsCount} Floors</span>
        </div>
        <div class="admin-stat-item">
            <span class="admin-stat-label">REGISTERED CABINS:</span>
            <span class="admin-stat-val">${totalCabins || 16} Cabins</span>
        </div>
        <div class="admin-stat-item">
            <span class="admin-stat-label">CABINS OCCUPIED:</span>
            <span class="admin-stat-val">${occupiedCabins} In Use</span>
        </div>
        <div class="admin-stat-item">
            <span class="admin-stat-label">ON-DUTY SPECIALISTS:</span>
            <span class="admin-stat-val">${state.roster.length || 7} Physicians</span>
        </div>
    `;
}

// ============================================================================
// 12. ROLE-BASED ACCESS CONTROL (RBAC) & SESSION SWITCHER
// ============================================================================
function openLoginModal() {
    openModal("login-modal");
}

async function handleLoginSubmit(e) {
    e.preventDefault();
    const roleRadio = document.querySelector('input[name="auth-role"]:checked');
    const role = roleRadio ? roleRadio.value : "admin";
    const username = document.getElementById("login-username").value;

    try {
        const res = await fetch(`${API_BASE}/api/login`, {
            method: "POST",
            headers: { "Content-Type": "application/json" },
            body: JSON.stringify({ role, username, password: "pw" })
        }).then(r => r.json());

        if (res.success) {
            state.currentUser = {
                role: res.role,
                name: res.name || username,
                label: `${res.role.toUpperCase()} PORTAL`
            };

            // Update Left Sidebar Profile Card
            const avatar = document.getElementById("sidebar-user-avatar");
            const nameEl = document.getElementById("sidebar-user-name");
            const roleEl = document.getElementById("sidebar-role-label");
            if (avatar) avatar.textContent = res.role.slice(0, 2).toUpperCase();
            if (nameEl) nameEl.textContent = state.currentUser.name;
            if (roleEl) roleEl.textContent = state.currentUser.label;

            showAlert(`🔐 Authenticated as ${state.currentUser.name} (${res.role.toUpperCase()})`);
            closeModal("login-modal");
        } else {
            showAlert("Authentication failed.");
        }
    } catch (err) {
        showAlert("Error connecting to login endpoint.");
    }
}

// ============================================================================
// 13. ADMISSION, STAT LABS, RETRIAGE & CLINICAL ACTIONS
// ============================================================================
async function executeAdmit(patientId, bedId) {
    try {
        const res = await fetch(`${API_BASE}/api/admit`, {
            method: "POST",
            headers: { "Content-Type": "application/json" },
            body: JSON.stringify({ patientId, bedId })
        }).then(r => r.json());

        if (res.success) {
            showAlert(`✅ ${res.message}`);
            await fetchFloorsData();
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
            showAlert(`🩺 AUTO-ADMISSION: ${res.message}`);
            await fetchFloorsData();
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

    let target = state.beds.find(b => !b.isOccupied && !b.underMaintenance && b.bayType === preferred);
    if (!target) target = state.beds.find(b => !b.isOccupied && !b.underMaintenance);

    if (target) {
        executeAdmit(state.selectedPatient.id, target.bedId);
    } else {
        showAlert("All registered hospital cabins are currently occupied!");
    }
}

async function orderLabFromDossier(testName, cost) {
    if (!state.selectedPatient) {
        showAlert("Please select a patient first.");
        return;
    }

    const bed = state.beds.find(b => b.patient && b.patient.id === state.selectedPatient.id);
    if (!bed) {
        showAlert(`⚠️ Patient #${state.selectedPatient.id} is in Waiting Queue. Please admit them to a cabin first before ordering STAT labs.`);
        return;
    }

    try {
        const res = await fetch(`${API_BASE}/api/order-lab`, {
            method: "POST",
            headers: { "Content-Type": "application/json" },
            body: JSON.stringify({ bedId: bed.bedId, test: testName, cost })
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
    document.getElementById("bay-modal-title").textContent = `CLINICAL CABIN: ${bed.bedId}`;
    document.getElementById("bay-modal-summary").innerHTML = `
        <div style="font-size:13.5px; font-weight:800; color:var(--text-primary);">#${bed.patient.id} ${escapeHtml(bed.patient.name)} (${bed.patient.age}y/${bed.patient.gender})</div>
        <div style="font-size:11.5px; color:var(--text-secondary); margin-top:2px;">Attending: <strong>Dr. ${escapeHtml(bed.assignedDoctor)}</strong> &bull; Cabin: ${bed.bedId}</div>
        <div style="font-size:12.5px; color:var(--text-primary); font-weight:800; margin-top:6px;">Current Total Bill: $${bed.patient.billAmount.toFixed(2)}</div>
    `;
    openModal("bay-modal");
}

async function orderStatLab(testName, cost) {
    if (!state.selectedBayId) return;
    try {
        const res = await fetch(`${API_BASE}/api/order-lab`, {
            method: "POST",
            headers: { "Content-Type": "application/json" },
            body: JSON.stringify({ bedId: state.selectedBayId, test: testName, cost })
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
            await fetchFloorsData();
            fetchSystemTelemetry();
        } else {
            showAlert(`Error: ${res.message}`);
        }
    } catch (err) {
        showAlert("Error discharging bay.");
    }
}

// Re-Triage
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
        patientId,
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
        const res = await fetch(`${API_BASE}/api/simulate-deterioration`, { method: "POST" }).then(r => r.json());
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
// 14. PATIENT INTAKE FORM (SUBCLASS SELECTION - 8 CATEGORIES)
// ============================================================================
function openRegisterModal() {
    openModal("register-modal");
    toggleCategoryFields();
}

function toggleCategoryFields() {
    const cat = document.getElementById("reg-category").value;
    const cardiacEl = document.getElementById("dynamic-fields-cardiac");
    const traumaEl = document.getElementById("dynamic-fields-trauma");
    const pedsEl = document.getElementById("dynamic-fields-pediatric");
    const neuroEl = document.getElementById("dynamic-fields-neurology");
    const respEl = document.getElementById("dynamic-fields-respiratory");

    if (cardiacEl) cardiacEl.style.display = (cat === "Cardiac") ? "block" : "none";
    if (traumaEl) traumaEl.style.display = (cat === "Trauma") ? "block" : "none";
    if (pedsEl) pedsEl.style.display = (cat === "Pediatric") ? "block" : "none";
    if (neuroEl) neuroEl.style.display = (cat === "Neurology") ? "block" : "none";
    if (respEl) respEl.style.display = (cat === "Respiratory") ? "block" : "none";
}

function checkAgeCategory() {
    const age = parseInt(document.getElementById("reg-age").value);
    if (age <= 12) {
        document.getElementById("reg-category").value = "Pediatric";
        toggleCategoryFields();
    }
}

let regCalcTimer = null;
function debouncedUpdateRegRecommendation() {
    clearTimeout(regCalcTimer);
    regCalcTimer = setTimeout(updateRegistrationRecommendation, 150);
}

function attachRegisterLiveCalcListeners() {
    const form = document.getElementById("register-form");
    if (!form) return;
    const inputs = form.querySelectorAll("input, select");
    inputs.forEach(input => {
        input.addEventListener("input", debouncedUpdateRegRecommendation);
        input.addEventListener("change", debouncedUpdateRegRecommendation);
    });
}

async function updateRegistrationRecommendation() {
    const catEl = document.getElementById("reg-category");
    if (!catEl) return;
    const cat = catEl.value;
    const age = parseInt(document.getElementById("reg-age").value) || 45;
    const complaint = document.getElementById("reg-complaint").value || "";
    const hr = parseInt(document.getElementById("reg-hr").value) || 84;
    const sbp = parseInt(document.getElementById("reg-sbp").value) || 122;
    const dbp = parseInt(document.getElementById("reg-dbp").value) || 78;
    const spo2 = parseInt(document.getElementById("reg-spo2").value) || 98;
    const rr = parseInt(document.getElementById("reg-rr").value) || 16;
    const temp = parseFloat(document.getElementById("reg-temp").value) || 37.0;

    const payload = { category: cat, age, complaint, hr, sbp, dbp, spo2, rr, temp };
    if (cat === "Cardiac") {
        const st = document.getElementById("reg-st-elevation");
        if (st) payload.stElevation = st.checked;
    } else if (cat === "Trauma") {
        const hem = document.getElementById("reg-hemorrhage");
        if (hem) payload.hemorrhage = hem.checked;
    }

    try {
        const res = await fetch(`${API_BASE}/api/recommend-cabin`, {
            method: "POST",
            headers: { "Content-Type": "application/json" },
            body: JSON.stringify(payload)
        }).then(r => r.json());

        state.currentRegRecommendation = res;

        const flrEl = document.getElementById("reg-sugg-floor");
        const cabEl = document.getElementById("reg-sugg-cabin");
        const docEl = document.getElementById("reg-sugg-doc");
        const acuEl = document.getElementById("reg-sugg-acuity");
        const ratEl = document.getElementById("reg-sugg-rationale");
        const statusEl = document.getElementById("reg-sugg-vacant-status");
        const btnTag = document.getElementById("btn-reg-cabin-tag");
        const btnAdmit = document.getElementById("btn-reg-approve-admit");

        if (flrEl) flrEl.textContent = res.floorName || `Floor ${res.floor}`;
        if (cabEl) cabEl.textContent = `${res.bedId} (${res.section || ''})`;
        if (docEl) docEl.textContent = `${res.doctor} (${res.department || ''})`;
        if (acuEl) acuEl.textContent = `ESI Tier ${res.acuityTier} • NEWS2: ${res.news2}`;
        if (ratEl) ratEl.textContent = res.rationale || "Algorithmic match based on clinical category and ESI severity.";
        if (statusEl) {
            statusEl.textContent = res.isBedVacant ? "Vacant & Prepared" : "Cabins Occupied (Queue Priority)";
            statusEl.className = `sugg-status-tag ${res.isBedVacant ? '' : 'occupied'}`;
        }
        if (btnTag) btnTag.textContent = res.bedId;
        if (btnAdmit) {
            btnAdmit.disabled = !res.isBedVacant;
            btnAdmit.innerHTML = res.isBedVacant ? `✅ Staff Approve &amp; Admit to <strong>${res.bedId}</strong>` : `⚠️ All Matching Cabins Occupied`;
        }
    } catch (e) {
        // Fallback
    }
}

async function handleRegisterSubmit(e) {
    if (e) e.preventDefault();
    submitRegistration(true);
}

async function submitRegistration(approveAdmission) {
    const cat = document.getElementById("reg-category").value;
    const nameInput = document.getElementById("reg-name");
    const complaintInput = document.getElementById("reg-complaint");

    if (!nameInput.value.trim()) {
        showAlert("Please enter patient name.");
        nameInput.focus();
        return;
    }
    if (!complaintInput.value.trim()) {
        showAlert("Please enter chief complaint.");
        complaintInput.focus();
        return;
    }

    const payload = {
        category: cat,
        name: nameInput.value.trim(),
        age: parseInt(document.getElementById("reg-age").value) || 45,
        gender: document.getElementById("reg-gender").value,
        complaint: complaintInput.value.trim(),
        hr: parseInt(document.getElementById("reg-hr").value) || 84,
        sbp: parseInt(document.getElementById("reg-sbp").value) || 122,
        dbp: parseInt(document.getElementById("reg-dbp").value) || 78,
        spo2: parseInt(document.getElementById("reg-spo2").value) || 98,
        rr: parseInt(document.getElementById("reg-rr").value) || 16,
        temp: parseFloat(document.getElementById("reg-temp").value) || 37.0,
        approveAdmission: approveAdmission
    };

    if (cat === "Cardiac") {
        payload.troponin = parseFloat(document.getElementById("reg-troponin").value) || 0.0;
        payload.stElevation = document.getElementById("reg-st-elevation").checked;
    } else if (cat === "Trauma") {
        payload.gcs = parseInt(document.getElementById("reg-gcs").value) || 15;
        payload.hemorrhage = document.getElementById("reg-hemorrhage").checked;
    } else if (cat === "Pediatric") {
        payload.weight = parseFloat(document.getElementById("reg-weight").value) || 15.0;
        payload.guardian = document.getElementById("reg-guardian").value || "Parent";
    } else if (cat === "Neurology") {
        payload.nihss = parseInt(document.getElementById("reg-nihss").value) || 10;
        payload.onset = parseInt(document.getElementById("reg-onset").value) || 60;
    } else if (cat === "Respiratory") {
        payload.peakflow = parseInt(document.getElementById("reg-peakflow").value) || 45;
        payload.wheeze = document.getElementById("reg-wheeze").checked;
    }

    if (approveAdmission && state.currentRegRecommendation && state.currentRegRecommendation.isBedVacant) {
        payload.bedId = state.currentRegRecommendation.bedId;
        payload.doctor = state.currentRegRecommendation.doctor;
    }

    try {
        const res = await fetch(`${API_BASE}/api/register`, {
            method: "POST",
            headers: { "Content-Type": "application/json" },
            body: JSON.stringify(payload)
        }).then(r => r.json());

        if (res.success) {
            if (res.admitted) {
                showAlert(`🩺 Direct Admission Approved: Patient #${res.patient.id} (${res.patient.name}) admitted into ${res.bedId} under ${res.doctor}!`);
            } else {
                showAlert(`📋 Registered: Patient #${res.patient.id} (${res.patient.name}) enqueued into Priority Triage Queue (ESI Level ${res.patient.esiTier}).`);
            }
            closeModal("register-modal");
            document.getElementById("register-form").reset();
            await fetchFloorsData();
            fetchSystemTelemetry();
        } else {
            showAlert(`Validation Error: ${res.error}`);
        }
    } catch (err) {
        showAlert("Error connecting to server to register patient.");
    }
}

async function approveSuggestedDossierAdmission() {
    if (!state.selectedPatient) {
        showAlert("Please select an enqueued patient first.");
        return;
    }
    const rec = state.selectedPatientRecommendation;
    if (!rec || !rec.isBedVacant) {
        showAlert("No vacant recommended cabin available right now.");
        return;
    }
    try {
        const res = await fetch(`${API_BASE}/api/admit`, {
            method: "POST",
            headers: { "Content-Type": "application/json" },
            body: JSON.stringify({
                patientId: state.selectedPatient.id,
                bedId: rec.bedId,
                doctor: rec.doctor
            })
        }).then(r => r.json());

        if (res.success) {
            showAlert(`✅ Staff Approved Admission: Patient #${state.selectedPatient.id} admitted into ${rec.bedId} under ${rec.doctor}!`);
            await fetchFloorsData();
            fetchSystemTelemetry();
        } else {
            showAlert(`Admission notice: ${res.error || res.message}`);
        }
    } catch (err) {
        showAlert("Error communicating with triage server.");
    }
}

// ============================================================================
// 15. BENCHMARK CASES, SMART OPTIMIZER, DISASTER SURGE & CDSS
// ============================================================================
async function loadDemoCases() {
    try {
        const res = await fetch(`${API_BASE}/api/demo`, { method: "POST" }).then(r => r.json());
        if (res.success) {
            showAlert("⚡ Loaded 7 Benchmark Clinical Cases across all Hospital Wings");
            fetchSystemTelemetry();
        }
    } catch (err) {
        showAlert("Error loading demo cases.");
    }
}

async function toggleMilestone(patientId, milestoneId) {
    try {
        const res = await fetch(`${API_BASE}/api/milestone`, {
            method: "POST",
            headers: { "Content-Type": "application/json" },
            body: JSON.stringify({ patientId, milestoneId })
        }).then(r => r.json());

        if (res.success) {
            fetchSystemTelemetry();
        } else {
            showAlert("Could not toggle milestone.");
        }
    } catch (err) {
        showAlert("Error updating milestone.");
    }
}

async function previewAndAutoFillCabins() {
    try {
        const res = await fetch(`${API_BASE}/api/cabins/preview-autofill`, {
            method: "POST"
        }).then(r => r.json());

        if (!res.success) {
            showAlert(`Auto-Fill Notice: ${res.message || "Failed"}`);
            return;
        }

        const body = document.getElementById("optimizer-modal-body");
        const execBtn = document.getElementById("btn-execute-autofill");

        if (res.proposedCount === 0) {
            body.innerHTML = `
                <div style="text-align:center; padding:32px 20px; color:var(--text-muted);">
                    <div style="font-size:36px; margin-bottom:12px;">🛏️</div>
                    <h4 style="font-size:15px; color:var(--text-primary);">No Pending Cabin Allocations</h4>
                    <p style="margin-top:6px; font-size:12px; color:var(--text-secondary);">
                        ${res.pendingQueueCount === 0 ? "The priority waiting queue is empty. No patients currently awaiting cabin admission." : "All registered hospital cabins across all 5 floors are currently occupied. Patients are prioritized in the waiting queue."}
                    </p>
                </div>`;
            if (execBtn) execBtn.style.display = "none";
        } else {
            if (execBtn) {
                execBtn.style.display = "inline-flex";
                execBtn.innerHTML = `✅ Staff Approve &amp; Execute All (${res.proposedCount}) Allocations`;
            }
            body.innerHTML = `
                <div style="margin-bottom:14px; background:#F8FAFC; border:1px solid #00C2CB; border-radius:8px; padding:12px;">
                    <div style="display:flex; justify-content:space-between; align-items:center;">
                        <strong style="color:var(--text-primary); font-size:13px;">🤖 Clinical Priority Heuristic Auto-Fill: ${res.proposedCount} Proposed Allocations</strong>
                        <span class="badge-growth-green">Ready for Staff Approval</span>
                    </div>
                    <p style="font-size:11.5px; color:var(--text-secondary); margin-top:4px; line-height:1.45;">
                        Patients ordered by ESI Acuity Tiers, NEWS2 severity score, and FIFO wait duration. Matched into optimal vacant cabins and attending medical specialists.
                    </p>
                </div>
                <div style="overflow-x:auto;">
                    <table class="autofill-proposal-table">
                        <thead>
                            <tr>
                                <th>#</th>
                                <th>Patient</th>
                                <th>Acuity Tier</th>
                                <th>Proposed Cabin</th>
                                <th>Floor &amp; Unit</th>
                                <th>Attending Specialist</th>
                                <th>Clinical Match Rationale</th>
                            </tr>
                        </thead>
                        <tbody>
                            ${res.assignments.map((a, idx) => {
                                const isCritical = (a.acuity === 1 || a.news2 >= 7);
                                return `
                                <tr>
                                    <td><strong>${idx + 1}</strong></td>
                                    <td>
                                        <strong>#${a.patientId} ${escapeHtml(a.patientName)}</strong>
                                        <div style="font-size:10px; color:var(--text-secondary);">${a.age}y / ${a.gender} &bull; ${escapeHtml(a.category)}</div>
                                    </td>
                                    <td>
                                        <span class="dot ${isCritical ? 'dot-red' : 'dot-slate'}" style="margin-right:4px;"></span>
                                        <strong>ESI ${a.acuity}</strong>
                                        <div style="font-size:10px; color:var(--text-secondary);">NEWS2: ${a.news2}</div>
                                    </td>
                                    <td>
                                        <strong class="text-teal font-bold">${a.bedId}</strong>
                                        <div style="font-size:10px; color:var(--text-secondary);">${escapeHtml(a.section)}</div>
                                    </td>
                                    <td>
                                        <span>${escapeHtml(a.floorName || 'Floor ' + a.floor)}</span>
                                    </td>
                                    <td>
                                        <strong>${escapeHtml(a.doctor)}</strong>
                                    </td>
                                    <td style="font-size:11px; color:var(--text-secondary); max-width:260px;">
                                        💡 ${escapeHtml(a.rationale)}
                                    </td>
                                </tr>
                                `;
                            }).join("")}
                        </tbody>
                    </table>
                </div>
            `;
        }

        openModal("optimizer-modal");
    } catch (err) {
        showAlert("Error connecting to server for auto-fill preview.");
    }
}

async function executeAutoFillCabins() {
    try {
        const res = await fetch(`${API_BASE}/api/cabins/execute-autofill`, {
            method: "POST"
        }).then(r => r.json());

        if (res.success) {
            closeModal("optimizer-modal");
            showAlert(`🩺 AUTO-FILL COMPLETED: ${res.matchedCount} patients admitted into cabins upon staff approval!`);
            await fetchFloorsData();
            fetchSystemTelemetry();
        } else {
            showAlert(`Auto-fill notice: ${res.message || "Failed"}`);
        }
    } catch (err) {
        showAlert("Error executing auto-fill on server.");
    }
}

async function runSmartOptimizer() {
    previewAndAutoFillCabins();
}

function openMciModal() {
    openModal("mci-modal");
}

async function executeMciSurge() {
    const scenario = document.getElementById("mci-scenario-select").value;
    try {
        const res = await fetch(`${API_BASE}/api/mci`, {
            method: "POST",
            headers: { "Content-Type": "application/json" },
            body: JSON.stringify({ scenario })
        }).then(r => r.json());

        if (res.success) {
            closeModal("mci-modal");
            showCodeBlueAlert(`🚨 ${res.message}`);
            fetchSystemTelemetry();
        } else {
            showAlert("Could not activate disaster mode.");
        }
    } catch (err) {
        showAlert("Error triggering MCI surge.");
    }
}

// ============================================================================
// 16. MODAL & UTILITY HELPERS
// ============================================================================
function getAcuityTitle(tier) {
    switch (tier) {
        case 1: return "Resuscitation";
        case 2: return "Emergent";
        case 3: return "Urgent";
        case 4: return "Semi-Urgent";
        default: return "Non-Urgent";
    }
}

function openModal(id) {
    const el = document.getElementById(id);
    if (el) {
        el.classList.add("open");
        el.classList.add("active");
        if (id === "register-modal") {
            updateRegistrationRecommendation();
        }
    }
}

function closeModal(id) {
    const el = document.getElementById(id);
    if (el) {
        el.classList.remove("open");
        el.classList.remove("active");
    }
}

function showAlert(msg) {
    showCodeBlueAlert(msg, false);
}

function showCodeBlueAlert(msg, isCodeBlue = true) {
    const banner = document.getElementById("code-blue-banner");
    const textEl = document.getElementById("alert-text");
    if (!banner || !textEl) return;
    textEl.innerHTML = `<strong>${isCodeBlue ? 'CODE BLUE ALERT:' : 'STATUS:'}</strong> ${escapeHtml(msg)}`;
    banner.classList.remove("hidden");

    if (state.activeAlertTimeout) clearTimeout(state.activeAlertTimeout);
    state.activeAlertTimeout = setTimeout(() => {
        banner.classList.add("hidden");
    }, 7000);
}

function dismissAlert() {
    const banner = document.getElementById("code-blue-banner");
    if (banner) banner.classList.add("hidden");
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
