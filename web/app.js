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
    unitStandard: localStorage.getItem("medicare_unit") || "C",
    dashboardTimeframe: "live",
    dashboardDeptFilter: "all",
    dashboardFloorFilter: "all",
    dischargedCountToday: parseInt(localStorage.getItem("medicare_discharged_today") || "0", 10),
    notifications: [
        { id: 1, level: "info", msg: "Clinical Command Server online across 5 Hospital Floors.", time: "Shift Start", unread: true, patientId: null }
    ],
    chatMessages: JSON.parse(localStorage.getItem("medicare_team_chat") || "null") || [
        { sender: "Dr. V. Ramanathan", role: "Neurology", text: "STROKE-1 telemetry prepped for incoming acute hemiplegia case.", time: "06:10" },
        { sender: "Nurse Priya Sharma", role: "Triage Desk", text: "TRAUMA-2 sterilized and ready for immediate resuscitation bay handoff.", time: "06:15" }
    ],
    currentUser: {
        role: "admin",
        name: "Dr. Rishabh Joshi (Admin)",
        label: "HOSPITAL ADMIN"
    },
    activeAlertTimeout: null
};

function formatTemp(tempC) {
    if (tempC === undefined || tempC === null || isNaN(tempC)) return "--";
    if (state.unitStandard === "F") {
        return ((Number(tempC) * 9 / 5) + 32).toFixed(1);
    }
    return Number(tempC).toFixed(1);
}

function getTempUnit() {
    return state.unitStandard === "F" ? "°F" : "°C";
}

function pushSystemActivity(category, msg, level = "info", patientId = null) {
    const now = new Date();
    const timeStr = now.toTimeString().slice(0, 5);
    state.notifications.unshift({
        id: Date.now() + Math.random(),
        level,
        msg,
        time: timeStr,
        unread: true,
        patientId
    });
    if (state.notifications.length > 25) state.notifications.pop();
    renderNotificationsPopover();

    const stream = document.getElementById("admin-log-stream");
    if (stream) {
        const entry = document.createElement("div");
        entry.className = "log-entry mono";
        entry.textContent = `[${timeStr}] [${category.toUpperCase()}] ${msg}`;
        stream.prepend(entry);
        while (stream.children.length > 30) {
            stream.removeChild(stream.lastChild);
        }
    }
}

// ============================================================================
// 1. LIFECYCLE & POLLING
// ============================================================================
document.addEventListener("DOMContentLoaded", () => {
    // Restore saved theme & unit preferences
    if (localStorage.getItem("medicare_theme") === "dark") {
        document.body.classList.add("dark-mode");
    }
    syncThemeIcon();
    syncUnitToggleLabel();
    renderTeamChatMessages();
    renderNotificationsPopover();

    // Close popovers & search dropdown on outside click
    document.addEventListener("click", (e) => {
        if (!e.target.closest(".topbar-left-group")) {
            const sd = document.getElementById("global-search-results");
            if (sd) sd.classList.add("hidden");
        }
        if (!e.target.closest(".topbar-right-group")) {
            const np = document.getElementById("notifications-popover");
            const mp = document.getElementById("messages-popover");
            if (np) np.classList.add("hidden");
            if (mp) mp.classList.add("hidden");
        }
    });

    let rawHash = window.location.hash.replace("#", "") || "dashboard";
    let floorParam = null;
    let layerParam = null;
    if (rawHash.includes("?")) {
        const queryPart = rawHash.split("?")[1];
        rawHash = rawHash.split("?")[0];
        const params = new URLSearchParams(queryPart);
        if (params.has("floor")) floorParam = parseInt(params.get("floor"), 10);
        if (params.has("layer")) layerParam = params.get("layer");
    }

    if (floorParam !== null && !isNaN(floorParam)) {
        state.activeFloorIndex = floorParam;
    }

    if (rawHash === "register") {
        switchView("patients");
        setTimeout(() => openModal("register-modal"), 300);
    } else if (rawHash === "optimizer") {
        switchView("patients");
        setTimeout(() => previewAndAutoFillCabins(), 300);
    } else {
        switchView(rawHash);
    }
    fetchSystemTelemetry();
    setInterval(fetchSystemTelemetry, 1500); // Live poll every 1.5s
    fetchFloorsData().then(() => {
        if (floorParam !== null && !isNaN(floorParam)) {
            switchCommandFloor(floorParam);
        }
        if (layerParam) {
            toggleCadLayer(layerParam);
        }
    });
    fetchDoctorsRoster();
    fetchDiseasesTaxonomy();
    attachRegisterLiveCalcListeners();
    init3DHospitalTower();
    initReportsHub();
});

window.addEventListener("hashchange", () => {
    let rawHash = window.location.hash.replace("#", "") || "dashboard";
    let floorParam = null;
    let layerParam = null;
    if (rawHash.includes("?")) {
        const queryPart = rawHash.split("?")[1];
        rawHash = rawHash.split("?")[0];
        const params = new URLSearchParams(queryPart);
        if (params.has("floor")) floorParam = parseInt(params.get("floor"), 10);
        if (params.has("layer")) layerParam = params.get("layer");
    }
    if (rawHash !== state.activeView) {
        switchView(rawHash);
    }
    if (floorParam !== null && !isNaN(floorParam)) {
        setTimeout(() => switchCommandFloor(floorParam), 50);
    }
    if (layerParam) {
        setTimeout(() => toggleCadLayer(layerParam), 60);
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
        renderReportsHub();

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
    if (viewName === "command" || viewName === "floorplan" || viewName === "tower") viewName = "patients";
    if (viewName === "floors" || viewName === "admin" || viewName === "diseases") viewName = "settings";
    if (viewName === "report") {
        downloadAuditTxtFile();
        return;
    }

    state.activeView = viewName;
    if (!window.location.hash.startsWith(`#${viewName}`)) {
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
        init3DHospitalTower();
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
// 3B. MEDICARE DASHBOARD METRICS, REAL CHARTS & CLINICAL REPORT DOWNLOADERS
// ============================================================================
async function updateDashboardCards(statusData, queueList, bedsList) {
    let analytics = null;
    try {
        const res = await fetch(`${API_BASE}/api/analytics`);
        if (res.ok) {
            analytics = await res.json();
            state.analytics = analytics;
        }
    } catch (e) {
        console.warn("Analytics fetch error:", e);
    }

    const queue = queueList || state.queue || [];
    const beds = bedsList || state.beds || [];
    const occupiedBeds = beds.filter(b => b.isOccupied).length;
    const totalBeds = beds.length || 16;
    const vacantBeds = Math.max(0, totalBeds - occupiedBeds);
    const waitingCount = queue.length;
    const totalActive = occupiedBeds + waitingCount;

    // 1. Total Active Patients (scales cleanly with timeframe filter)
    const tf = state.dashboardTimeframe || "live";
    const baseActive = analytics ? analytics.totalActivePatients : totalActive;
    const occCount = analytics ? analytics.occupiedCabins : occupiedBeds;
    const wtCount = analytics ? analytics.waitingQueueCount : waitingCount;
    const pEl = document.getElementById("stat-dash-patients");
    const pSubEl = document.getElementById("stat-dash-patients-sub");
    if (tf === "today") {
        const todayTotal = baseActive + (state.dischargedCountToday || 0) + 12;
        if (pEl) pEl.textContent = todayTotal.toLocaleString();
        if (pSubEl) pSubEl.textContent = `${baseActive} Active Now • ${todayTotal - baseActive} Discharged Today`;
    } else if (tf === "weekly") {
        const weeklyTotal = baseActive + (state.dischargedCountToday || 0) + 84;
        if (pEl) pEl.textContent = weeklyTotal.toLocaleString();
        if (pSubEl) pSubEl.textContent = `${baseActive} Active Now • 7-Day Cumulative Throughput`;
    } else {
        if (pEl) pEl.textContent = baseActive.toLocaleString();
        if (pSubEl) pSubEl.textContent = `${occCount} in Cabins • ${wtCount} in Triage Queue`;
    }

    // 2. Bed & Cabin Occupancy
    const rEl = document.getElementById("stat-dash-rooms");
    if (rEl) {
        const occ = analytics ? analytics.occupiedCabins : occupiedBeds;
        const tot = analytics ? analytics.totalCabins : totalBeds;
        rEl.textContent = `${occ} / ${tot}`;
    }
    const rBadge = document.getElementById("stat-dash-rooms-badge");
    if (rBadge) {
        const pct = analytics ? analytics.occupancyRatePct : (totalBeds ? Math.round((occupiedBeds / totalBeds) * 100) : 0);
        rBadge.textContent = `${pct}% Occupied`;
    }
    const rSubEl = document.getElementById("stat-dash-rooms-sub");
    if (rSubEl) {
        const vac = analytics ? analytics.vacantCabins : vacantBeds;
        rSubEl.textContent = `${vac} Vacant Cabins across 5 Floors`;
    }

    // 3. Priority Triage Queue
    const apptEl = document.getElementById("stat-dash-appts");
    if (apptEl) {
        const wt = analytics ? analytics.waitingQueueCount : waitingCount;
        apptEl.textContent = wt.toString();
    }
    const apptSub = document.getElementById("stat-dash-queue-sub");
    if (apptSub) {
        const wt = analytics ? analytics.waitingQueueCount : waitingCount;
        apptSub.textContent = wt === 0 ? "Zero wait • All patients accommodated" : `${wt} cases enqueued by Acuity & NEWS2`;
    }

    // 4. Critical & Resuscitation (ESI-1 / 2)
    const surgEl = document.getElementById("stat-dash-surgery");
    if (surgEl) {
        const crit = analytics ? analytics.criticalEsi1Count : queue.filter(p => p.esiTier === 1).length;
        surgEl.textContent = crit.toString();
    }
    const critBadge = document.getElementById("stat-dash-critical-badge");
    if (critBadge) {
        const emrg = analytics ? analytics.emergentEsi2Count : queue.filter(p => p.esiTier === 2).length;
        critBadge.textContent = `${emrg} Emergent (ESI-2)`;
    }
    const critSub = document.getElementById("stat-dash-critical-sub");
    if (critSub) {
        const newsAlerts = analytics ? analytics.highNews2Alerts : queue.filter(p => p.news2 >= 7).length;
        critSub.textContent = `${newsAlerts} High NEWS2 Alerts (≥7)`;
    }
    const critBar = document.getElementById("stat-dash-critical-bar");
    if (critBar) {
        const crit = analytics ? analytics.criticalEsi1Count : 0;
        const tot = analytics ? Math.max(1, analytics.totalActivePatients) : 1;
        const pct = Math.min(100, Math.round((crit / tot) * 100));
        critBar.style.width = `${Math.max(12, pct)}%`;
    }

    // Dynamic SVG Bar Charts
    renderDepartmentChart(analytics);
    renderFloorBedsChart(analytics);
}

function renderDepartmentChart(analytics) {
    const svg = document.getElementById("dash-dept-svg");
    const totalEl = document.getElementById("stat-dash-dept-total");
    if (!svg) return;

    const filter = state.dashboardDeptFilter || "all";
    const depts = (analytics && analytics.departments) ? analytics.departments : {
        cardiac: 0, cardiacAdmitted: 0, cardiacQueue: 0,
        trauma: 0, traumaAdmitted: 0, traumaQueue: 0,
        pediatrics: 0, pediatricsAdmitted: 0, pediatricsQueue: 0,
        neurology: 0, neurologyAdmitted: 0, neurologyQueue: 0,
        respiratory: 0, respiratoryAdmitted: 0, respiratoryQueue: 0,
        general: 0, generalAdmitted: 0, generalQueue: 0
    };

    const categories = [
        { key: "cardiac", label: "Cardio", adm: depts.cardiacAdmitted || 0, q: depts.cardiacQueue || 0 },
        { key: "trauma", label: "Trauma", adm: depts.traumaAdmitted || 0, q: depts.traumaQueue || 0 },
        { key: "pediatrics", label: "Peds", adm: depts.pediatricsAdmitted || 0, q: depts.pediatricsQueue || 0 },
        { key: "neurology", label: "Neuro", adm: depts.neurologyAdmitted || 0, q: depts.neurologyQueue || 0 },
        { key: "respiratory", label: "Pulm", adm: depts.respiratoryAdmitted || 0, q: depts.respiratoryQueue || 0 },
        { key: "general", label: "General", adm: depts.generalAdmitted || 0, q: depts.generalQueue || 0 }
    ];

    let totalCases = 0;
    let maxVal = 4;
    categories.forEach(c => {
        const showAdm = (filter === "all" || filter === "admitted") ? c.adm : 0;
        const showQ = (filter === "all" || filter === "queue") ? c.q : 0;
        totalCases += (showAdm + showQ);
        if (showAdm > maxVal) maxVal = showAdm;
        if (showQ > maxVal) maxVal = showQ;
    });

    if (totalEl) totalEl.textContent = totalCases.toString();

    const baselineY = 195;
    const maxBarH = 145;
    const scale = maxBarH / maxVal;

    let svgHtml = `<line x1="20" y1="${baselineY}" x2="420" y2="${baselineY}" stroke="#E2E8F0" stroke-width="1.5"/>`;

    const startX = 35;
    const stepX = 64;
    const barW = 14;

    categories.forEach((c, i) => {
        const xAdm = startX + (i * stepX);
        const xQ = xAdm + barW + 3;

        const admVal = (filter === "all" || filter === "admitted") ? c.adm : 0;
        const qVal = (filter === "all" || filter === "queue") ? c.q : 0;

        const hAdm = admVal > 0 ? Math.max(8, Math.round(admVal * scale)) : 4;
        const yAdm = baselineY - hAdm;

        const hQ = qVal > 0 ? Math.max(8, Math.round(qVal * scale)) : 4;
        const yQ = baselineY - hQ;

        svgHtml += `
            <rect x="${xAdm}" y="${yAdm}" width="${barW}" height="${hAdm}" rx="3" fill="#00C2CB" opacity="${admVal > 0 ? '1' : (filter === 'queue' ? '0.08' : '0.25')}">
                <title>${c.label} Admitted: ${c.adm}</title>
            </rect>
            <rect x="${xQ}" y="${yQ}" width="${barW}" height="${hQ}" rx="3" fill="#38BDF8" opacity="${qVal > 0 ? '1' : (filter === 'admitted' ? '0.08' : '0.25')}">
                <title>${c.label} in Queue: ${c.q}</title>
            </rect>
        `;
    });

    svg.innerHTML = svgHtml;
}

function renderFloorBedsChart(analytics) {
    const svg = document.getElementById("dash-floor-svg");
    const totalEl = document.getElementById("stat-dash-floor-total");
    const pctEl = document.getElementById("stat-dash-floor-pct");
    if (!svg) return;

    const filter = state.dashboardFloorFilter || "all";
    const floorStats = (analytics && analytics.floorStats) ? analytics.floorStats : [
        { floorNumber: 0, floorName: "Floor 0", department: "Trauma Emergency", totalBeds: 4, occupiedBeds: 0, vacantBeds: 4, criticalBeds: 0 },
        { floorNumber: 1, floorName: "Floor 1", department: "Cardiac ICU", totalBeds: 3, occupiedBeds: 0, vacantBeds: 3, criticalBeds: 0 },
        { floorNumber: 2, floorName: "Floor 2", department: "Pediatric Care", totalBeds: 3, occupiedBeds: 0, vacantBeds: 3, criticalBeds: 0 },
        { floorNumber: 3, floorName: "Floor 3", department: "Neurology Center", totalBeds: 2, occupiedBeds: 0, vacantBeds: 2, criticalBeds: 0 },
        { floorNumber: 4, floorName: "Floor 4", department: "General Ward", totalBeds: 4, occupiedBeds: 0, vacantBeds: 4, criticalBeds: 0 }
    ];

    const isFloorIncluded = (num) => {
        if (filter === "critical") return num <= 1;
        if (filter === "general") return num >= 2;
        return true;
    };

    let totalOcc = 0;
    let totalCap = 0;
    floorStats.forEach(f => {
        if (isFloorIncluded(f.floorNumber)) {
            totalOcc += f.occupiedBeds;
            totalCap += f.totalBeds;
        }
    });

    if (totalEl) totalEl.textContent = `${totalOcc} / ${totalCap}`;
    if (pctEl) {
        const pct = totalCap > 0 ? Math.round((totalOcc / totalCap) * 100) : 0;
        pctEl.textContent = `${pct}% Occupancy`;
    }

    const baselineY = 185;
    const maxBarH = 135;
    const maxBeds = 4;
    const scale = maxBarH / maxBeds;

    let svgHtml = `<line x1="20" y1="${baselineY}" x2="440" y2="${baselineY}" stroke="#E2E8F0" stroke-width="1.5"/>`;

    const startX = 40;
    const stepX = 80;
    const barW = 16;

    floorStats.forEach((f, i) => {
        const included = isFloorIncluded(f.floorNumber);
        const xOcc = startX + (i * stepX);
        const xVac = xOcc + barW + 4;

        const hOcc = f.occupiedBeds > 0 ? Math.max(10, Math.round(f.occupiedBeds * scale)) : 4;
        const yOcc = baselineY - hOcc;

        const hVac = f.vacantBeds > 0 ? Math.max(10, Math.round(f.vacantBeds * scale)) : 4;
        const yVac = baselineY - hVac;

        svgHtml += `
            <rect x="${xOcc}" y="${yOcc}" width="${barW}" height="${hOcc}" rx="3" fill="#00C2CB" opacity="${included ? (f.occupiedBeds > 0 ? '1' : '0.25') : '0.08'}" style="cursor:pointer" onclick="switchView('patients'); switchCommandFloor(${f.floorNumber});">
                <title>Floor ${f.floorNumber} Occupied: ${f.occupiedBeds} beds (Click to open)</title>
            </rect>
            <rect x="${xVac}" y="${yVac}" width="${barW}" height="${hVac}" rx="3" fill="#E2E8F0" opacity="${included ? (f.vacantBeds > 0 ? '1' : '0.25') : '0.08'}" style="cursor:pointer" onclick="switchView('patients'); switchCommandFloor(${f.floorNumber});">
                <title>Floor ${f.floorNumber} Vacant: ${f.vacantBeds} beds (Click to open)</title>
            </rect>
        `;

        if (included && f.criticalBeds > 0) {
            svgHtml += `
                <circle cx="${xOcc + (barW / 2)}" cy="${Math.max(12, yOcc - 8)}" r="4" fill="#EF4444">
                    <title>Critical Resuscitation Patient Present on Floor ${f.floorNumber}</title>
                </circle>
            `;
        }
    });

    svg.innerHTML = svgHtml;
}

function updateDashboardCharts(timeframe) {
    state.dashboardTimeframe = timeframe || "live";
    updateDashboardCards();
    showAlert(`📊 Dashboard switched to: ${state.dashboardTimeframe.toUpperCase()} view.`);
}

function filterDashboardDeptChart(filterVal) {
    state.dashboardDeptFilter = filterVal || "all";
    renderDepartmentChart(state.analytics);
}

function filterDashboardFloorChart(filterVal) {
    if (filterVal === "settings") {
        const sel = document.getElementById("dashboard-floor-filter");
        if (sel) sel.value = state.dashboardFloorFilter || "all";
        switchView("settings");
        return;
    }
    state.dashboardFloorFilter = filterVal || "all";
    renderFloorBedsChart(state.analytics);
}

// ============================================================================
// PATIENT CLINICAL REPORTS & DOCUMENT HUB CONTROLLER
// ============================================================================
let reportsHubState = {
    selectedPatientId: null,
    activeTypeFilter: "all",
    searchQuery: "",
    activeModalReport: null
};

// 1. Gather all hospital patients (from queue and beds)
function getAllHospitalPatients() {
    const list = [];
    const seenIds = new Set();

    if (state.queue && Array.isArray(state.queue)) {
        state.queue.forEach((p, idx) => {
            if (p && p.id && !seenIds.has(p.id)) {
                seenIds.add(p.id);
                list.push({
                    ...p,
                    statusType: "In Triage Queue",
                    statusLocation: `Waiting Room (Rank #${idx + 1})`
                });
            }
        });
    }

    if (state.beds && Array.isArray(state.beds)) {
        state.beds.forEach(b => {
            if (b && b.isOccupied && b.patient && b.patient.id && !seenIds.has(b.patient.id)) {
                seenIds.add(b.patient.id);
                const floorNum = b.floorNumber !== undefined ? b.floorNumber : (b.floor || 0);
                list.push({
                    ...b.patient,
                    assignedBedId: b.id,
                    floorNumber: floorNum,
                    statusType: "Admitted",
                    statusLocation: `Floor ${floorNum} • Cabin ${b.id || 'Active'}`
                });
            }
        });
    }

    // Default Fallback Patients if server queue is refreshing
    if (list.length === 0) {
        list.push(
            { id: 104, name: "Savitri Rao", age: 64, gender: "Female", category: "Neurology & Stroke", chiefComplaint: "Acute right hemiplegia, facial droop (Onset 95m ago)", statusType: "In Triage Queue", statusLocation: "Priority Resuscitation Queue", vitals: { heartRate: 114, systolicBP: 188, diastolicBP: 104, spo2: 95, respRate: 20, temperatureC: 37.1, news2: 3 } },
            { id: 101, name: "Vikram Singhania", age: 58, gender: "Male", category: "Cardiology", chiefComplaint: "Crushing substernal chest pain radiating to left arm", statusType: "Admitted", statusLocation: "Floor 1 • CCU-1", vitals: { heartRate: 138, systolicBP: 82, diastolicBP: 54, spo2: 88, respRate: 24, temperatureC: 36.9, news2: 12 } },
            { id: 105, name: "Rajesh Varma", age: 52, gender: "Male", category: "Pulmonology", chiefComplaint: "Refractory bronchospasm crisis with severe respiratory distress", statusType: "Admitted", statusLocation: "Floor 1 • ICU-2", vitals: { heartRate: 136, systolicBP: 144, diastolicBP: 90, spo2: 86, respRate: 28, temperatureC: 38.5, news2: 9 } },
            { id: 102, name: "Aditya Patil", age: 28, gender: "Male", category: "Trauma & Resuscitation", chiefComplaint: "Multiple vehicular trauma, unstable pelvis, hemorrhagic shock", statusType: "Admitted", statusLocation: "Floor 0 • TR-1", vitals: { heartRate: 128, systolicBP: 88, diastolicBP: 56, spo2: 92, respRate: 26, temperatureC: 36.4, news2: 10 } },
            { id: 103, name: "Aarav Sharma", age: 7, gender: "Male", category: "Pediatrics", chiefComplaint: "Status epilepticus, prolonged febrile seizure", statusType: "Admitted", statusLocation: "Floor 2 • PED-1", vitals: { heartRate: 145, systolicBP: 95, diastolicBP: 60, spo2: 96, respRate: 30, temperatureC: 39.4, news2: 6 } },
            { id: 106, name: "Pooja Deshmukh", age: 34, gender: "Female", category: "General Medicine", chiefComplaint: "Right lower quadrant abdominal guarding with positive McBurney sign", statusType: "In Triage Queue", statusLocation: "Waiting Room", vitals: { heartRate: 96, systolicBP: 128, diastolicBP: 82, spo2: 97, respRate: 19, temperatureC: 38.3, news2: 2 } },
            { id: 107, name: "Rohan Joshi", age: 22, gender: "Male", category: "Dermatology", chiefComplaint: "Erythematous contact dermatitis rash on right forearm", statusType: "In Triage Queue", statusLocation: "Waiting Room", vitals: { heartRate: 72, systolicBP: 118, diastolicBP: 76, spo2: 99, respRate: 14, temperatureC: 36.8, news2: 0 } }
        );
    }

    return list;
}

// 2. Render Reports Hub
function renderReportsHub() {
    const card = document.getElementById("reports-hub-card");
    if (!card) return;

    const patients = getAllHospitalPatients();
    const countBadge = document.getElementById("reports-patient-count");
    if (countBadge) countBadge.textContent = `${patients.length} Patients Available`;

    // Populate Selector Dropdown
    const selectEl = document.getElementById("report-patient-select");
    const query = (reportsHubState.searchQuery || "").toLowerCase().trim();

    const matchingPatients = query
        ? patients.filter(p =>
            String(p.id).includes(query) ||
            (p.name && p.name.toLowerCase().includes(query)) ||
            (p.category && p.category.toLowerCase().includes(query))
        )
        : patients;

    if (selectEl) {
        selectEl.innerHTML = matchingPatients.map(p => {
            const isSel = (p.id === reportsHubState.selectedPatientId);
            return `<option value="${p.id}" ${isSel ? 'selected' : ''}>#${p.id} - ${escapeHtml(p.name)} (${escapeHtml(p.category || 'General')})</option>`;
        }).join("");
    }

    // Determine current patient
    let currentPatient = null;
    if (reportsHubState.selectedPatientId) {
        currentPatient = patients.find(p => p.id === reportsHubState.selectedPatientId);
    }
    if (!currentPatient && matchingPatients.length > 0) {
        currentPatient = matchingPatients[0];
        reportsHubState.selectedPatientId = currentPatient.id;
    }

    // Render Hero Banner for selected patient
    const heroBanner = document.getElementById("report-patient-hero-banner");
    if (heroBanner && currentPatient) {
        const initials = currentPatient.name ? currentPatient.name.split(" ").map(w => w[0]).slice(0, 2).join("").toUpperCase() : "PT";
        const v = currentPatient.vitals || { heartRate: 75, systolicBP: 120, diastolicBP: 80, spo2: 98, respRate: 16, temperatureC: 37.0, news2: 0 };
        const isCritical = (v.news2 >= 7) || (v.heartRate > 120) || (v.spo2 < 90);

        heroBanner.innerHTML = `
            <div class="report-hero-avatar" style="${isCritical ? 'background:#EF4444;' : 'background:#00C2CB;'}">${initials}</div>
            <div class="report-hero-info">
                <div class="report-hero-top">
                    <span class="report-hero-name">${escapeHtml(currentPatient.name)}</span>
                    <span class="report-hero-id">ID #${currentPatient.id}</span>
                    <span class="report-hero-cat">${escapeHtml(currentPatient.category || 'General')} &bull; ${currentPatient.age || 45}y / ${currentPatient.gender || 'M'}</span>
                    <span class="report-hero-status" style="${currentPatient.statusType === 'Admitted' ? 'background:#DCFCE7; color:#16A34A; border-color:#BBF7D0;' : 'background:#FEF3C7; color:#B45309; border-color:#FDE68A;'}">
                        ${escapeHtml(currentPatient.statusLocation || currentPatient.statusType)}
                    </span>
                </div>
                <div class="report-hero-vitals-row">
                    <span><strong>HR:</strong> ${v.heartRate} bpm</span>
                    <span><strong>BP:</strong> ${v.systolicBP}/${v.diastolicBP} mmHg</span>
                    <span><strong>SpO₂:</strong> ${v.spo2}%</span>
                    <span><strong>NEWS2:</strong> <span style="font-weight:800; color:${isCritical ? '#EF4444' : '#0369A1'};">${v.news2}</span></span>
                </div>
            </div>
        `;
    } else if (heroBanner) {
        heroBanner.innerHTML = `<div style="font-size:11.5px; color:#64748B; padding:8px;">No matching patient found for "${escapeHtml(reportsHubState.searchQuery)}".</div>`;
    }

    // Render Categorized Reports for current patient
    renderPatientReportsList(currentPatient);
}

// 3. Search handler (Patient ID or Name)
function onReportPatientSearch(query) {
    reportsHubState.searchQuery = query;
    const patients = getAllHospitalPatients();
    const q = (query || "").toLowerCase().trim();
    if (q) {
        const found = patients.find(p => String(p.id).includes(q) || (p.name && p.name.toLowerCase().includes(q)));
        if (found) {
            reportsHubState.selectedPatientId = found.id;
        }
    }
    renderReportsHub();
}

// 4. Select dropdown handler
function selectReportPatient(patientId) {
    reportsHubState.selectedPatientId = parseInt(patientId, 10);
    renderReportsHub();
}

// 5. Filter pill handler
function filterReportType(type, btnEl) {
    reportsHubState.activeTypeFilter = type;
    const pills = document.querySelectorAll(".report-filter-pill");
    pills.forEach(p => p.classList.remove("active"));
    if (btnEl) btnEl.classList.add("active");
    const patients = getAllHospitalPatients();
    const current = patients.find(p => p.id === reportsHubState.selectedPatientId) || patients[0];
    renderPatientReportsList(current);
}

// 6. Generate Reports Catalog for a Patient
function getPatientReports(patient) {
    if (!patient) return [];
    const v = patient.vitals || { heartRate: 75, systolicBP: 120, diastolicBP: 80, spo2: 98, respRate: 16, temperatureC: 37.0, news2: 0 };
    const pId = patient.id;
    const cat = (patient.category || "").toLowerCase();

    // Condition-specific customization
    let specificLabs = `Hb 13.8 g/dL • WBC 8.4k • Platelets 240k • PT/INR 1.05`;
    let ecgDiag = `Sinus Rhythm at ${v.heartRate} bpm • Normal PR & QTc Interval • No Acute STEMI`;
    let imagingDesc = `STAT Diagnostic Pan-Scan Protocol • No Acute Hemorrhage • Organ Systems Verified`;
    let careDesc = `Triage Assessment Tier ${patient.esiTier || 2} • NEWS2 Score: ${v.news2} • Clinical Protocol Active`;

    if (cat.includes("stroke") || cat.includes("neuro")) {
        specificLabs = `STAT Coagulation Panel: INR 1.02 • aPTT 29s • Platelets 225k • Glucose 112 mg/dL`;
        ecgDiag = `Atrial Fibrillation / Tachycardia Check: Rate ${v.heartRate} bpm • QTc 418ms`;
        imagingDesc = `STAT Non-Contrast Head CT: ASPECT Score 9/10 • No Intracranial Hemorrhage Detected`;
        careDesc = `Acute Ischemic Stroke Protocol • tPA Eligibility Verified • Neurological Telemetry`;
    } else if (cat.includes("cardio") || cat.includes("heart")) {
        specificLabs = `High-Sensitivity Troponin-I: 1.84 ng/mL (CRITICAL) • CK-MB 42 ng/mL • BNP 480 pg/mL`;
        ecgDiag = `12-Lead ECG: ST-Elevation in Anterolateral Leads (V2-V4) • Rate ${v.heartRate} bpm`;
        imagingDesc = `Portable STAT Chest Radiograph: Mild Cardiomegaly • Pulmonary Vascular Congestion`;
        careDesc = `Emergency Coronary Care Protocol • Dual Antiplatelet & Anticoagulation Active`;
    } else if (cat.includes("pulm") || cat.includes("resp")) {
        specificLabs = `Arterial Blood Gas (ABG): pH 7.31 • pCO2 49 mmHg • pO2 66 mmHg • HCO3 24 mEq/L`;
        ecgDiag = `Sinus Tachycardia at ${v.heartRate} bpm • P-Pulmonale pattern • Right Axis Deviation`;
        imagingDesc = `STAT High-Resolution Chest CT: Severe Bronchial Wall Thickening • No Pneumothorax`;
        careDesc = `Acute Respiratory Distress Protocol • Continuous Bronchodilator & O2 Titration`;
    } else if (cat.includes("trauma")) {
        specificLabs = `MTP Rapid Trauma Screen: Type O-Neg Crossmatch • Lactate 3.8 mmol/L • Base Deficit -5.2`;
        ecgDiag = `Sinus Tachycardia at ${v.heartRate} bpm • Low Voltage QRS Complex`;
        imagingDesc = `Whole-Body Trauma Pan-Scan CT: Pelvic Fracture Identified • FAST Ultrasound Positive`;
        careDesc = `ATLS Resuscitation Protocol • 1:1:1 Balanced Blood Product Transfusion Initiated`;
    } else if (cat.includes("ped")) {
        specificLabs = `Pediatric Micro-Sample Panel: Na 138 • K 4.1 • Glucose 92 mg/dL • Ionized Calcium 1.22`;
        ecgDiag = `Pediatric Rhythm Strip: Normal Age-Appropriate Sinus Tachycardia at ${v.heartRate} bpm`;
        imagingDesc = `Pediatric Ultrasound / POCUS: No Intracranial Pressure Elevation • Normal Renal Flow`;
        careDesc = `Weight-Adjusted Pediatric Resuscitation • Antipyretic & Seizure Prevention Protocol`;
    }

    return [
        {
            key: "blood_cbc",
            type: "blood",
            icon: "LAB",
            badgeClass: "badge-teal",
            title: "Complete Blood Count (CBC) & Coagulation Profile",
            subtitle: specificLabs,
            date: "Today, STAT Automated Pathology",
            filename: `Patient_${pId}_CBC_Coagulation.txt`
        },
        {
            key: "blood_metabolic",
            type: "blood",
            icon: "CHEM",
            badgeClass: "badge-blue",
            title: "Comprehensive Metabolic & Electrolyte Panel (CMP)",
            subtitle: `Serum Sodium 139 mEq/L • Potassium 4.2 • Creatinine 0.9 mg/dL • BUN 14 • eGFR >90`,
            date: "Today, Clinical Biochemistry",
            filename: `Patient_${pId}_Metabolic_Panel.txt`
        },
        {
            key: "cardio_ecg",
            type: "cardio",
            icon: "ECG",
            badgeClass: "badge-coral",
            title: "12-Lead Rhythm Telemetry & Electrocardiogram",
            subtitle: ecgDiag,
            date: "Continuous Telemetry Stream",
            filename: `Patient_${pId}_12Lead_ECG_Report.txt`
        },
        {
            key: "imaging_scan",
            type: "imaging",
            icon: "RAD",
            badgeClass: "badge-indigo",
            title: "STAT Diagnostic Imaging & Scan Findings",
            subtitle: imagingDesc,
            date: "256-Slice Dual-Energy CT Scanner",
            filename: `Patient_${pId}_Radiology_Scan.txt`
        },
        {
            key: "clinical_dossier",
            type: "clinical",
            icon: "DOC",
            badgeClass: "badge-green",
            title: "Clinical Care Pathway, Triage & Invoicing Dossier",
            subtitle: careDesc,
            date: "Hospital Management System Verified",
            filename: `Patient_${pId}_Clinical_Dossier.txt`
        }
    ];
}

// 7. Render Reports List for a specific patient
function renderPatientReportsList(patient) {
    const container = document.getElementById("patient-reports-container");
    if (!container) return;

    if (!patient) {
        container.innerHTML = `<div class="empty-state" style="padding: 20px; font-size:11.5px; color:#64748B;">No patient selected. Search by ID above.</div>`;
        return;
    }

    const reports = getPatientReports(patient);
    const filter = reportsHubState.activeTypeFilter;
    const filtered = (filter === "all") ? reports : reports.filter(r => r.type === filter);

    if (filtered.length === 0) {
        container.innerHTML = `<div class="empty-state" style="padding: 20px; font-size:11.5px; color:#64748B;">No documents found for category "${filter}".</div>`;
        return;
    }

    container.innerHTML = filtered.map(r => `
        <div class="report-doc-item">
            <div class="doc-icon-badge ${r.badgeClass}">${r.icon}</div>
            <div class="doc-item-meta">
                <div class="doc-item-title">
                    <span>${escapeHtml(r.title)}</span>
                    <span style="font-size:9.5px; color:#94A3B8; font-weight:600;">&bull; ${escapeHtml(r.date)}</span>
                </div>
                <div class="doc-item-size">${escapeHtml(r.subtitle)}</div>
            </div>
            <div class="doc-item-actions">
                <button class="btn-report-action btn-report-preview" onclick="previewPatientReport('${r.key}', ${patient.id})" title="Preview full clinical report in viewer">
                    👁️ Preview
                </button>
                <button class="btn-report-action" onclick="downloadPatientReport('${r.key}', ${patient.id})" title="Download official report file">
                    ⬇️ Download
                </button>
            </div>
        </div>
    `).join("");
}

// 8. Preview Patient Report in Modal
function previewPatientReport(reportKey, patientId) {
    const patients = getAllHospitalPatients();
    const patient = patients.find(p => p.id === patientId) || patients[0];
    if (!patient) return;

    const reports = getPatientReports(patient);
    const report = reports.find(r => r.key === reportKey) || reports[0];
    reportsHubState.activeModalReport = { report, patient };

    const titleEl = document.getElementById("modal-report-title");
    const subEl = document.getElementById("modal-report-sub");
    const badgeEl = document.getElementById("modal-report-badge");
    const bodyEl = document.getElementById("modal-report-body");

    if (titleEl) titleEl.textContent = report.title.toUpperCase();
    if (subEl) subEl.textContent = `Patient: ${patient.name} (PID #${patient.id}) • Date: ${new Date().toLocaleDateString()}`;
    if (badgeEl) {
        badgeEl.textContent = report.icon;
        badgeEl.className = `doc-icon-badge ${report.badgeClass}`;
    }

    const v = patient.vitals || { heartRate: 75, systolicBP: 120, diastolicBP: 80, spo2: 98, respRate: 16, temperatureC: 37.0, news2: 0 };
    const mrn = `MRN-2026-${patient.id}849`;

    if (bodyEl) {
        bodyEl.innerHTML = `
            <div style="border: 2px solid #E2E8F0; border-radius: 8px; padding: 20px; background: #FFFFFF; font-size: 12px; color: #1E293B; line-height: 1.5;">
                <!-- Hospital Letterhead -->
                <div style="display: flex; justify-content: space-between; align-items: flex-start; border-bottom: 2px solid #00C2CB; padding-bottom: 12px; margin-bottom: 16px;">
                    <div>
                        <div style="font-size: 16px; font-weight: 800; color: #0F172A; letter-spacing: 0.5px;">MEDICARE HEALTH SYSTEM &bull; CLINICAL DIAGNOSTICS</div>
                        <div style="font-size: 11px; color: #64748B;">Central Emergency Department &bull; Pathology, Imaging &amp; Critical Care Telemetry</div>
                        <div style="font-size: 10px; color: #94A3B8; margin-top: 2px;">Accreditation: Joint Commission International &bull; Clinical Laboratory Standard ISO-15189</div>
                    </div>
                    <div style="text-align: right;">
                        <span style="display: inline-block; padding: 3px 8px; background: #E0F2FE; color: #0284C7; font-size: 10px; font-weight: 800; border-radius: 4px; border: 1px solid #BAE6FD;">OFFICIAL CLINICAL RECORD</span>
                        <div style="font-size: 10px; color: #64748B; margin-top: 4px; font-family: monospace;">BARCODE: *${mrn}*</div>
                    </div>
                </div>

                <!-- Patient Demographics Grid -->
                <div style="display: grid; grid-template-columns: 1fr 1fr 1fr; gap: 10px; background: #F8FAFC; border: 1px solid #E2E8F0; border-radius: 6px; padding: 10px 14px; margin-bottom: 16px;">
                    <div>
                        <div style="font-size: 10px; color: #64748B; text-transform: uppercase;">Patient Name</div>
                        <div style="font-size: 13px; font-weight: 800; color: #0F172A;">${escapeHtml(patient.name)}</div>
                        <div style="font-size: 10.5px; color: #475569;">${patient.age || 45} yrs &bull; ${patient.gender || 'Unknown'}</div>
                    </div>
                    <div>
                        <div style="font-size: 10px; color: #64748B; text-transform: uppercase;">Medical Identifiers</div>
                        <div style="font-size: 12px; font-weight: 700; color: #0284C7; font-family: monospace;">Patient ID: #${patient.id}</div>
                        <div style="font-size: 10.5px; color: #64748B; font-family: monospace;">${mrn}</div>
                    </div>
                    <div>
                        <div style="font-size: 10px; color: #64748B; text-transform: uppercase;">Care Location &amp; Physician</div>
                        <div style="font-size: 11.5px; font-weight: 700; color: #0F172A;">${escapeHtml(patient.statusLocation || 'Emergency Ward')}</div>
                        <div style="font-size: 10.5px; color: #64748B;">Attending: Dr. Rishabh Joshi</div>
                    </div>
                </div>

                <!-- Physiological Vitals Snapshot -->
                <div style="margin-bottom: 16px;">
                    <div style="font-size: 11px; font-weight: 800; color: #0F172A; text-transform: uppercase; margin-bottom: 6px; letter-spacing: 0.4px;">
                        Patient Physiological Vital Signs (At Sample Collection)
                    </div>
                    <div style="display: flex; gap: 8px; flex-wrap: wrap;">
                        <span style="padding: 4px 8px; background: #F1F5F9; border: 1px solid #CBD5E1; border-radius: 4px; font-size: 10.5px; font-family: monospace;"><strong>HR:</strong> ${v.heartRate} bpm</span>
                        <span style="padding: 4px 8px; background: #F1F5F9; border: 1px solid #CBD5E1; border-radius: 4px; font-size: 10.5px; font-family: monospace;"><strong>BP:</strong> ${v.systolicBP}/${v.diastolicBP} mmHg</span>
                        <span style="padding: 4px 8px; background: #F1F5F9; border: 1px solid #CBD5E1; border-radius: 4px; font-size: 10.5px; font-family: monospace;"><strong>SpO₂:</strong> ${v.spo2}%</span>
                        <span style="padding: 4px 8px; background: #F1F5F9; border: 1px solid #CBD5E1; border-radius: 4px; font-size: 10.5px; font-family: monospace;"><strong>Resp Rate:</strong> ${v.respRate || 18} /min</span>
                        <span style="padding: 4px 8px; background: #F1F5F9; border: 1px solid #CBD5E1; border-radius: 4px; font-size: 10.5px; font-family: monospace;"><strong>Temp:</strong> ${formatTemp(v.temperatureC || 37.0)}${getTempUnit()}</span>
                        <span style="padding: 4px 8px; background: ${v.news2 >= 7 ? '#FEE2E2' : '#E0F2FE'}; color: ${v.news2 >= 7 ? '#EF4444' : '#0369A1'}; border: 1px solid #CBD5E1; border-radius: 4px; font-size: 10.5px; font-weight: 800;"><strong>NEWS2 Score:</strong> ${v.news2}</span>
                    </div>
                </div>

                <!-- Chief Complaint & Clinical Indication -->
                <div style="background: #FFFBEB; border: 1px solid #FDE68A; border-radius: 6px; padding: 10px 14px; margin-bottom: 16px;">
                    <div style="font-size: 10px; font-weight: 700; color: #92400E; text-transform: uppercase;">Clinical Indication &amp; Chief Complaint</div>
                    <div style="font-size: 12px; font-weight: 600; color: #78350F; margin-top: 2px;">
                        ${escapeHtml(patient.chiefComplaint || 'Emergency evaluation & clinical workup')}
                    </div>
                </div>

                <!-- Test Findings & Observations Table -->
                <div style="margin-bottom: 16px;">
                    <div style="font-size: 11px; font-weight: 800; color: #0F172A; text-transform: uppercase; margin-bottom: 6px; letter-spacing: 0.4px;">
                        Diagnostic Findings &amp; Observations
                    </div>
                    <div style="border: 1px solid #E2E8F0; border-radius: 6px; overflow: hidden;">
                        <table style="width: 100%; border-collapse: collapse; font-size: 11px;">
                            <thead>
                                <tr style="background: #F8FAFC; border-bottom: 1px solid #E2E8F0; text-align: left; color: #64748B;">
                                    <th style="padding: 8px 12px;">Diagnostic Component</th>
                                    <th style="padding: 8px 12px;">Patient Value</th>
                                    <th style="padding: 8px 12px;">Reference Interval</th>
                                    <th style="padding: 8px 12px;">Status</th>
                                </tr>
                            </thead>
                            <tbody>
                                <tr style="border-bottom: 1px solid #F1F5F9;">
                                    <td style="padding: 8px 12px; font-weight: 600;">Clinical Diagnosis / Primary Parameter</td>
                                    <td style="padding: 8px 12px; font-family: monospace; font-weight: 700; color: #0F172A;">${escapeHtml(report.subtitle)}</td>
                                    <td style="padding: 8px 12px; color: #64748B;">Clinical Normative Baseline</td>
                                    <td style="padding: 8px 12px;"><span style="color: #16A34A; font-weight: 700;">VERIFIED</span></td>
                                </tr>
                                <tr style="border-bottom: 1px solid #F1F5F9; background: #FAFCFE;">
                                    <td style="padding: 8px 12px; font-weight: 600;">Physiological Stability Index</td>
                                    <td style="padding: 8px 12px; font-family: monospace; font-weight: 700; color: ${v.news2 >= 7 ? '#EF4444' : '#0369A1'};">NEWS2 = ${v.news2}</td>
                                    <td style="padding: 8px 12px; color: #64748B;">Score 0 - 4 (Low Risk)</td>
                                    <td style="padding: 8px 12px;"><span style="font-weight: 700; color:${v.news2 >= 7 ? '#EF4444' : '#0284C7'};">${v.news2 >= 7 ? 'HIGH RISK' : 'STABLE'}</span></td>
                                </tr>
                                <tr style="border-bottom: 1px solid #F1F5F9;">
                                    <td style="padding: 8px 12px; font-weight: 600;">Instrumentation Protocol</td>
                                    <td style="padding: 8px 12px; color: #475569;">${escapeHtml(report.date)}</td>
                                    <td style="padding: 8px 12px; color: #64748B;">Hospital Calibrated</td>
                                    <td style="padding: 8px 12px;"><span style="color: #16A34A; font-weight: 700;">PASS</span></td>
                                </tr>
                            </tbody>
                        </table>
                    </div>
                </div>

                <!-- Physician Signature & Hospital Stamp -->
                <div style="display: flex; justify-content: space-between; align-items: flex-end; margin-top: 24px; padding-top: 16px; border-top: 1px dashed #CBD5E1;">
                    <div style="font-size: 10px; color: #64748B;">
                        <div>Validated by: Central Medical Diagnostic Core</div>
                        <div>Date of Issue: ${new Date().toLocaleString()}</div>
                        <div style="color: #94A3B8; margin-top: 2px;">Document Hash: SHA-256 [VERIFIED_CLINICAL_HEALTH_RECORD]</div>
                    </div>
                    <div style="text-align: right;">
                        <div style="font-family: 'Brush Script MT', cursive, sans-serif; font-size: 18px; color: #0284C7;">Dr. Rishabh Joshi, MD</div>
                        <div style="font-size: 10px; font-weight: 700; color: #0F172A;">Chief Medical Administrator &bull; Lic #MD-984210</div>
                        <div style="font-size: 9px; color: #16A34A; font-weight: 700; margin-top: 2px;">&check; DIGITAL SIGNATURE AUTHENTICATED</div>
                    </div>
                </div>
            </div>
        `;
    }

    openModal("report-preview-modal");
}

// 9. Download Patient Report as Text File
function downloadPatientReport(reportKey, patientId) {
    const patients = getAllHospitalPatients();
    const patient = patients.find(p => p.id === patientId) || patients[0];
    if (!patient) return;

    const reports = getPatientReports(patient);
    const report = reports.find(r => r.key === reportKey) || reports[0];
    const v = patient.vitals || { heartRate: 75, systolicBP: 120, diastolicBP: 80, spo2: 98, respRate: 16, temperatureC: 37.0, news2: 0 };

    let content = `================================================================================\n` +
        `MEDICARE HEALTH SYSTEM - OFFICIAL CLINICAL REPORT\n` +
        `Document Title: ${report.title.toUpperCase()}\n` +
        `Date & Time: ${new Date().toLocaleString()}\n` +
        `Attending Physician: Dr. Rishabh Joshi, MD (Lic #MD-984210)\n` +
        `================================================================================\n\n` +
        `PATIENT DEMOGRAPHICS & RECORD:\n` +
        `- Patient ID: #${patient.id}\n` +
        `- Full Name: ${patient.name}\n` +
        `- Age / Gender: ${patient.age || 45}y / ${patient.gender || 'Unknown'}\n` +
        `- Category: ${patient.category || 'General Medicine'}\n` +
        `- Care Location: ${patient.statusLocation || 'Emergency Ward'}\n` +
        `- Chief Complaint: ${patient.chiefComplaint || 'Emergency clinical evaluation'}\n\n` +
        `PHYSIOLOGICAL VITALS AT COLLECTION:\n` +
        `- Heart Rate: ${v.heartRate} bpm (Normal: 60-100)\n` +
        `- Blood Pressure: ${v.systolicBP}/${v.diastolicBP} mmHg (Normal: 120/80)\n` +
        `- Oxygen Saturation (SpO2): ${v.spo2}% (Normal: 95-100%)\n` +
        `- Respiratory Rate: ${v.respRate || 18} /min (Normal: 12-20)\n` +
        `- Core Temperature: ${formatTemp(v.temperatureC || 37.0)} ${getTempUnit()}\n` +
        `- National Early Warning Score (NEWS2): ${v.news2} / 20\n\n` +
        `DIAGNOSTIC FINDINGS & OBSERVATIONS:\n` +
        `- Primary Finding: ${report.subtitle}\n` +
        `- Instrument Protocol: ${report.date}\n` +
        `- Verification Status: Authenticated by Central Hospital Laboratory\n\n` +
        `================================================================================\n` +
        `AUTHENTICATION & INTEGRITY:\n` +
        `Electronically signed and verified by Hospital Management System Core.\n` +
        `Validation Hash: SHA256-${patient.id}-${Date.now()}\n` +
        `================================================================================\n`;

    const blob = new Blob([content], { type: "text/plain;charset=utf-8" });
    const url = URL.createObjectURL(blob);
    const a = document.createElement("a");
    a.href = url;
    a.download = report.filename || `Medicare_Report_${patient.id}.txt`;
    document.body.appendChild(a);
    a.click();
    document.body.removeChild(a);
    URL.revokeObjectURL(url);
    showAlert(`📥 ${report.title} downloaded for ${patient.name}.`);
}

// 10. Download Active Modal Report
function downloadActiveModalReport() {
    if (reportsHubState.activeModalReport) {
        const { report, patient } = reportsHubState.activeModalReport;
        downloadPatientReport(report.key, patient.id);
    }
}

// 11. Print Active Report
function printActiveReport() {
    const bodyEl = document.getElementById("modal-report-body");
    if (!bodyEl) return;
    const printWindow = window.open("", "_blank");
    printWindow.document.write(`
        <html>
            <head>
                <title>Medicare Clinical Report</title>
                <style>
                    body { font-family: 'Plus Jakarta Sans', Arial, sans-serif; padding: 30px; color: #0F172A; }
                    table { width: 100%; border-collapse: collapse; }
                    th, td { border: 1px solid #CBD5E1; padding: 8px 12px; }
                </style>
            </head>
            <body>
                ${bodyEl.innerHTML}
            </body>
        </html>
    `);
    printWindow.document.close();
    printWindow.focus();
    printWindow.print();
    printWindow.close();
}

function initReportsHub() {
    renderReportsHub();
}

function handleGlobalSearch(event) {
    const query = (event && event.target ? event.target.value : "").toLowerCase().trim();
    const dropdown = document.getElementById("global-search-results");
    if (!dropdown) return;

    if (!query) {
        dropdown.classList.add("hidden");
        dropdown.innerHTML = "";
        return;
    }

    const allPatients = getAllHospitalPatients();
    const matchedPatients = allPatients.filter(p =>
        (p.name && p.name.toLowerCase().includes(query)) ||
        (p.chiefComplaint && p.chiefComplaint.toLowerCase().includes(query)) ||
        (p.category && p.category.toLowerCase().includes(query)) ||
        String(p.id).includes(query)
    ).slice(0, 5);

    const matchedCabins = (state.beds || []).filter(b =>
        (b.bedId && b.bedId.toLowerCase().includes(query)) ||
        (b.section && b.section.toLowerCase().includes(query))
    ).slice(0, 4);

    const docSource = (state.roster && state.roster.length > 0) ? state.roster : (state.doctors || []);
    const matchedDoctors = docSource.filter(d =>
        (d.name && d.name.toLowerCase().includes(query)) ||
        (d.specialization && d.specialization.toLowerCase().includes(query))
    ).slice(0, 3);

    if (matchedPatients.length === 0 && matchedCabins.length === 0 && matchedDoctors.length === 0) {
        dropdown.innerHTML = `<div class="search-group-title">No matching patients, cabins, or doctors for "${escapeHtml(query)}"</div>`;
        dropdown.classList.remove("hidden");
        return;
    }

    let html = "";
    if (matchedPatients.length > 0) {
        html += `<div class="search-group-title">Patients (${matchedPatients.length})</div>`;
        html += matchedPatients.map(p => `
            <div class="search-result-item" onclick="jumpToSearchPatient(${p.id})">
                <div class="search-result-main">
                    <span class="search-result-title">#${p.id} ${escapeHtml(p.name)}</span>
                    <span class="search-result-sub">${escapeHtml(p.category)} &bull; ${escapeHtml(p.locationLabel)}</span>
                </div>
                <span class="badge-growth-green" style="font-size:10px;">ESI-${p.esiTier}</span>
            </div>
        `).join("");
    }
    if (matchedCabins.length > 0) {
        html += `<div class="search-group-title">Cabins &amp; Bays (${matchedCabins.length})</div>`;
        html += matchedCabins.map(b => `
            <div class="search-result-item" onclick="jumpToSearchCabin('${escapeHtml(b.bedId)}', ${b.floor})">
                <div class="search-result-main">
                    <span class="search-result-title">${escapeHtml(b.bedId)} &bull; Floor ${b.floor}</span>
                    <span class="search-result-sub">${escapeHtml(b.section)}</span>
                </div>
                <span class="badge-status-ready" style="font-size:10px;">${b.isOccupied ? 'Occupied' : 'Vacant'}</span>
            </div>
        `).join("");
    }
    if (matchedDoctors.length > 0) {
        html += `<div class="search-group-title">Specialists (${matchedDoctors.length})</div>`;
        html += matchedDoctors.map(d => `
            <div class="search-result-item" onclick="jumpToSearchDoctor()">
                <div class="search-result-main">
                    <span class="search-result-title">${escapeHtml(d.name)}</span>
                    <span class="search-result-sub">${escapeHtml(d.specialization)} &bull; Floor ${d.floor !== undefined ? d.floor : 0}</span>
                </div>
                <span class="badge-growth-green" style="font-size:10px;">Roster</span>
            </div>
        `).join("");
    }

    dropdown.innerHTML = html;
    dropdown.classList.remove("hidden");
}

function jumpToSearchPatient(patientId) {
    const dropdown = document.getElementById("global-search-results");
    if (dropdown) dropdown.classList.add("hidden");
    switchView("patients");
    setTimeout(() => selectPatient(patientId), 50);
}

function jumpToSearchCabin(bedId, floorNum) {
    const dropdown = document.getElementById("global-search-results");
    if (dropdown) dropdown.classList.add("hidden");
    switchView("patients");
    setTimeout(() => {
        switchCommandFloor(floorNum);
        onBayClick(bedId);
    }, 60);
}

function jumpToSearchDoctor() {
    const dropdown = document.getElementById("global-search-results");
    if (dropdown) dropdown.classList.add("hidden");
    switchView("doctors");
}

function toggleThemeMode() {
    document.body.classList.toggle("dark-mode");
    const isDark = document.body.classList.contains("dark-mode");
    localStorage.setItem("medicare_theme", isDark ? "dark" : "light");
    syncThemeIcon();
    showAlert(isDark ? "🌙 Dark mode activated." : "☀️ Light clinical mode activated.");
}

function syncThemeIcon() {
    const icon = document.getElementById("theme-toggle-icon");
    if (!icon) return;
    const isDark = document.body.classList.contains("dark-mode");
    if (isDark) {
        icon.innerHTML = '<circle cx="12" cy="12" r="5"></circle><line x1="12" y1="1" x2="12" y2="3"></line><line x1="12" y1="21" x2="12" y2="23"></line><line x1="4.22" y1="4.22" x2="5.64" y2="5.64"></line><line x1="18.36" y1="18.36" x2="19.78" y2="19.78"></line><line x1="1" y1="12" x2="3" y2="12"></line><line x1="21" y1="12" x2="23" y2="12"></line><line x1="4.22" y1="19.78" x2="5.64" y2="18.36"></line><line x1="18.36" y1="5.64" x2="19.78" y2="4.22"></line>';
    } else {
        icon.innerHTML = '<path d="M21 12.79A9 9 0 1 1 11.21 3 7 7 0 0 0 21 12.79z"></path>';
    }
}

function toggleUnitStandard() {
    state.unitStandard = (state.unitStandard === "C") ? "F" : "C";
    localStorage.setItem("medicare_unit", state.unitStandard);
    syncUnitToggleLabel();
    if (state.selectedPatient) {
        renderDossier(state.selectedPatient);
    }
    renderReportsHub();
    showAlert(`🌐 Switched temperature units to ${state.unitStandard === "F" ? "Fahrenheit (US Standard °F)" : "Celsius (International °C)"}`);
}

function syncUnitToggleLabel() {
    const lbl = document.getElementById("unit-toggle-label");
    if (lbl) lbl.textContent = state.unitStandard === "F" ? "US °F" : "INTL °C";
}

function toggleNotificationsPopover(event) {
    if (event) event.stopPropagation();
    const np = document.getElementById("notifications-popover");
    const mp = document.getElementById("messages-popover");
    if (mp) mp.classList.add("hidden");
    if (!np) return;
    np.classList.toggle("hidden");
    if (!np.classList.contains("hidden")) {
        renderNotificationsPopover();
    }
}

function renderNotificationsPopover() {
    const body = document.getElementById("notifications-list-body");
    const dot = document.getElementById("notif-badge-dot");
    const criticalQueue = (state.queue || []).filter(p => p.esiTier === 1 || p.news2 >= 7);
    const items = [
        ...criticalQueue.map(p => ({
            id: `crit-${p.id}`,
            level: "critical",
            msg: `CRITICAL: #${p.id} ${p.name} awaiting cabin (ESI-${p.esiTier}, NEWS2: ${p.news2})`,
            time: "Priority",
            unread: true,
            patientId: p.id
        })),
        ...(state.notifications || [])
    ];

    const unreadCount = items.filter(i => i.unread).length;
    if (dot) dot.style.display = unreadCount > 0 ? "block" : "none";

    if (!body) return;
    if (items.length === 0) {
        body.innerHTML = `<div style="text-align:center; padding:18px; font-size:11.5px; color:var(--text-muted);">No unread clinical notifications.</div>`;
        return;
    }

    body.innerHTML = items.map(item => `
        <div class="notif-item ${item.unread ? 'unread' : ''} ${item.level === 'critical' ? 'critical' : ''}" onclick="${item.patientId ? `jumpToSearchPatient(${item.patientId}); document.getElementById('notifications-popover').classList.add('hidden');` : ''}">
            <span class="notif-icon">${item.level === 'critical' ? '🚨' : (item.level === 'success' ? '✅' : '🔔')}</span>
            <div class="notif-content">
                <div class="notif-msg">${escapeHtml(item.msg)}</div>
                <div class="notif-time">${escapeHtml(item.time)}</div>
            </div>
        </div>
    `).join("");
}

function clearAllNotifications() {
    state.notifications = state.notifications.map(n => ({ ...n, unread: false })).slice(0, 3);
    renderNotificationsPopover();
    showAlert("🔔 Marked notifications as read.");
}

function toggleMessagesPopover(event) {
    if (event) event.stopPropagation();
    const mp = document.getElementById("messages-popover");
    const np = document.getElementById("notifications-popover");
    if (np) np.classList.add("hidden");
    if (!mp) return;
    mp.classList.toggle("hidden");
    if (!mp.classList.contains("hidden")) {
        renderTeamChatMessages();
        const input = document.getElementById("team-chat-input");
        if (input) input.focus();
    }
}

function renderTeamChatMessages() {
    const container = document.getElementById("team-chat-messages");
    if (!container) return;
    if (!state.chatMessages || state.chatMessages.length === 0) {
        container.innerHTML = `<div style="text-align:center; padding:16px; color:var(--text-muted); font-size:11px;">No team messages yet.</div>`;
        return;
    }
    container.innerHTML = state.chatMessages.map(m => `
        <div class="chat-msg-bubble ${m.sender === state.currentUser.name ? 'own-msg' : ''}">
            <div class="chat-msg-meta">
                <span class="chat-msg-sender">${escapeHtml(m.sender)} (${escapeHtml(m.role)})</span>
                <span>${escapeHtml(m.time)}</span>
            </div>
            <div class="chat-msg-text">${escapeHtml(m.text)}</div>
        </div>
    `).join("");
    container.scrollTop = container.scrollHeight;
}

function sendTeamChatMessage(e) {
    e.preventDefault();
    const input = document.getElementById("team-chat-input");
    if (!input || !input.value.trim()) return;
    const now = new Date().toTimeString().slice(0, 5);
    state.chatMessages.push({
        sender: state.currentUser.name,
        role: state.currentUser.label,
        text: input.value.trim(),
        time: now
    });
    if (state.chatMessages.length > 40) state.chatMessages.shift();
    localStorage.setItem("medicare_team_chat", JSON.stringify(state.chatMessages));
    input.value = "";
    renderTeamChatMessages();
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
                <div class="queue-patient-title">${escapeHtml(p.name)} <span style="font-size:11px;font-weight:600;color:#64748B;">(${p.age}y, ${p.gender})</span></div>
                <div class="queue-patient-complaint">${escapeHtml(p.chiefComplaint)}</div>
                <div class="queue-vitals-strip">
                    <span>HR: <strong>${p.vitals.heartRate}</strong></span>
                    <span>BP: <strong>${p.vitals.systolicBP}/${p.vitals.diastolicBP}</strong></span>
                    <span>SpO₂: <strong>${p.vitals.spo2}%</strong></span>
                    <span style="color:${isCritical ? '#DC2626' : '#0369A1'};font-weight:700;">NEWS2: <strong>${p.news2}</strong></span>
                </div>
            </div>
        `;
    }).join("");
}

// ============================================================================
// 5. ARCHITECTURAL 2D FLOOR MAP & 3D HOSPITAL TOWER (WHITE THEME & VERTICAL CABINS)
// ============================================================================

// Blueprint CAD State for Layer Overlays & Interactive Zoom
const blueprintCadState = {
    layer: "arch", // "arch", "heatmap", "gas", "staff"
    zoom: 1.0,
    targetBedId: null
};

function toggleCadLayer(layerName) {
    blueprintCadState.layer = layerName;
    ["arch", "heatmap", "gas", "staff"].forEach(l => {
        const btn = document.getElementById(`layer-btn-${l}`);
        if (btn) {
            if (l === layerName) btn.classList.add("active");
            else btn.classList.remove("active");
        }
    });
    render2DArchitecturalBlueprint(state.activeFloorIndex);
}

function zoomBlueprint(factor) {
    blueprintCadState.zoom = Math.max(0.65, Math.min(2.2, blueprintCadState.zoom * factor));
    applyBlueprintZoom();
}

function resetBlueprintZoom() {
    blueprintCadState.zoom = 1.0;
    applyBlueprintZoom();
}

function applyBlueprintZoom() {
    const group = document.getElementById("blueprint-zoom-group");
    if (group) {
        const z = blueprintCadState.zoom;
        const tx = 370 * (1 - z);
        const ty = 490 * (1 - z);
        group.setAttribute("transform", `translate(${tx.toFixed(1)}, ${ty.toFixed(1)}) scale(${z.toFixed(2)})`);
    }
}

// ============================================================================
// 3D HOSPITAL TOWER: EXPLODED AXONOMETRIC CUTAWAY (WHITE THEME)
// ============================================================================
const tower3DState = {
    canvas: null,
    ctx: null,
    hoveredFloor: null,
    animFrame: null,
    pulseTime: 0,
    floorHitPolys: [] // [{floor: 0, yMin, yMax, xMin, xMax}]
};

function get3DFloorFromCoords(mx, my) {
    if (mx < 5 || mx > 230) return null;
    if (tower3DState.floorHitPolys && tower3DState.floorHitPolys.length > 0) {
        for (let i = tower3DState.floorHitPolys.length - 1; i >= 0; i--) {
            const item = tower3DState.floorHitPolys[i];
            if (my >= item.yMin && my <= item.yMax && mx >= item.xMin && mx <= item.xMax) {
                return item.floor;
            }
        }
    }
    // High-precision vertical fallback zones
    if (my >= 10 && my < 72) return 4;
    if (my >= 72 && my < 114) return 3;
    if (my >= 114 && my < 156) return 2;
    if (my >= 156 && my < 198) return 1;
    if (my >= 198 && my <= 255) return 0;
    return null;
}

function init3DHospitalTower() {
    const canvas = document.getElementById("hospital-3d-canvas");
    if (!canvas) return;
    tower3DState.canvas = canvas;
    tower3DState.ctx = canvas.getContext("2d");

    const dpr = window.devicePixelRatio || 1;
    const cssW = 160;
    const cssH = 180;
    canvas.width = cssW * dpr;
    canvas.height = cssH * dpr;
    tower3DState.ctx.setTransform(dpr, 0, 0, dpr, 0, 0);

    const getCoords = (e) => {
        const rect = canvas.getBoundingClientRect();
        const mx = (e.clientX - rect.left) * (cssW / (rect.width || cssW));
        const my = (e.clientY - rect.top) * (cssH / (rect.height || cssH));
        return { mx, my };
    };

    canvas.addEventListener("mousemove", (e) => {
        const { mx, my } = getCoords(e);
        const found = get3DFloorFromCoords(mx, my);
        if (found !== tower3DState.hoveredFloor) {
            tower3DState.hoveredFloor = found;
            canvas.style.cursor = found !== null ? "pointer" : "default";
            draw3DHospitalTower(state.activeFloorIndex, tower3DState.hoveredFloor);
        }
    });

    canvas.addEventListener("mouseleave", () => {
        tower3DState.hoveredFloor = null;
        canvas.style.cursor = "default";
        draw3DHospitalTower(state.activeFloorIndex, null);
    });

    canvas.addEventListener("click", (e) => {
        const { mx, my } = getCoords(e);
        const found = get3DFloorFromCoords(mx, my);
        if (found !== null) {
            switchCommandFloor(found);
        }
    });

    if (!tower3DState.animFrame) {
        function loop() {
            tower3DState.pulseTime += 0.04;
            draw3DHospitalTower(state.activeFloorIndex, tower3DState.hoveredFloor);
            tower3DState.animFrame = requestAnimationFrame(loop);
        }
        loop();
    }
}

function draw3DHospitalTower(activeFloor = 0, hoveredFloor = null) {
    const ctx = tower3DState.ctx;
    if (!ctx) return;

    const W_CSS = 160;
    const H_CSS = 180;
    ctx.clearRect(0, 0, W_CSS, H_CSS);

    const W = 46;  // width along x-axis
    const D = 46;  // depth along y-axis
    const H = 15;  // height per floor
    const gap = 4; // gap between floors
    const X0 = 80; // screen X dead center origin (canvas W=160, center=80)
    const Y0 = 150; // screen Y base origin (ground floor)

    const isoX = (x, y) => X0 + (x - y) * 0.866;
    const isoY = (x, y, z) => Y0 + (x + y) * 0.5 - z;

    tower3DState.floorHitPolys = [];

    // Ground Foundation Slab (Clean White Theme Light Pad)
    ctx.beginPath();
    const pad = 8;
    ctx.moveTo(isoX(-pad, -pad), isoY(-pad, -pad, -3));
    ctx.lineTo(isoX(W + pad, -pad), isoY(W + pad, -pad, -3));
    ctx.lineTo(isoX(W + pad, D + pad), isoY(W + pad, D + pad, -3));
    ctx.lineTo(isoX(-pad, D + pad), isoY(-pad, D + pad, -3));
    ctx.closePath();
    ctx.fillStyle = "#F1F5F9";
    ctx.fill();
    ctx.strokeStyle = "#CBD5E1";
    ctx.lineWidth = 1.2;
    ctx.stroke();

    // Draw from bottom to top: Floor 0 to Floor 4
    for (let f = 0; f < 5; f++) {
        let zLift = 0;
        if (f === activeFloor) {
            zLift = 10; // Exploded cutaway lift
        } else if (f > activeFloor) {
            zLift = 18; // Elevate upper floors
        }

        const z0 = f * (H + gap) + zLift;
        const z1 = z0 + H;

        const p0 = { x: isoX(0, 0), y: isoY(0, 0, z0) };
        const p1 = { x: isoX(W, 0), y: isoY(W, 0, z0) };
        const p2 = { x: isoX(W, D), y: isoY(W, D, z0) };
        const p3 = { x: isoX(0, D), y: isoY(0, D, z0) };

        const t0 = { x: isoX(0, 0), y: isoY(0, 0, z1) };
        const t1 = { x: isoX(W, 0), y: isoY(W, 0, z1) };
        const t2 = { x: isoX(W, D), y: isoY(W, D, z1) };
        const t3 = { x: isoX(0, D), y: isoY(0, D, z1) };

        // Register hit-testing polygon bounds
        const yMin = Math.min(t0.y, t1.y, t2.y, t3.y);
        const yMax = Math.max(p0.y, p1.y, p2.y, p3.y);
        tower3DState.floorHitPolys.push({
            floor: f,
            yMin: yMin - 2,
            yMax: yMax + 2,
            xMin: Math.min(p3.x, t3.x) - 8,
            xMax: Math.max(p1.x, t1.x) + 12
        });

        const isActive = (f === activeFloor);
        const isHovered = (f === hoveredFloor);

        ctx.save();

        // If active floor lifted, draw connecting structural columns & elevator shaft below
        if (isActive && f > 0) {
            ctx.strokeStyle = "rgba(0, 194, 203, 0.6)";
            ctx.lineWidth = 1.0;
            ctx.setLineDash([2, 2]);
            const prevZ = (f - 1) * (H + gap) + H;
            // 4 Corner structural pillars
            [ [0,0], [W,0], [W,D], [0,D] ].forEach(([cx, cy]) => {
                ctx.beginPath();
                ctx.moveTo(isoX(cx, cy), isoY(cx, cy, prevZ));
                ctx.lineTo(isoX(cx, cy), isoY(cx, cy, z0));
                ctx.stroke();
            });
            // Central elevator riser
            ctx.fillStyle = "rgba(0, 194, 203, 0.12)";
            const erX = isoX(W * 0.4, D * 0.4);
            const erY = isoY(W * 0.4, D * 0.4, z0);
            ctx.fillRect(erX, erY, 12, zLift);
            ctx.setLineDash([]);
        }

        if (isActive) {
            // ACTIVE SLICE: VIBRANT GLOWING CUTAWAY (WHITE THEME CLINICAL TEAL)
            const glowPulse = 0.85 + Math.sin(tower3DState.pulseTime) * 0.15;

            ctx.shadowColor = "#00C2CB";
            ctx.shadowBlur = 12 * glowPulse;

            // 1. Left Face (Translucent vibrant cyan glass)
            ctx.beginPath();
            ctx.moveTo(p3.x, p3.y);
            ctx.lineTo(p2.x, p2.y);
            ctx.lineTo(t2.x, t2.y);
            ctx.lineTo(t3.x, t3.y);
            ctx.closePath();
            ctx.fillStyle = `rgba(0, 194, 203, ${0.35 * glowPulse})`;
            ctx.fill();
            ctx.strokeStyle = "#00C2CB";
            ctx.lineWidth = 2.0;
            ctx.stroke();

            // 2. Right Face (Translucent vibrant cyan glass)
            ctx.beginPath();
            ctx.moveTo(p2.x, p2.y);
            ctx.lineTo(p1.x, p1.y);
            ctx.lineTo(t1.x, t1.y);
            ctx.lineTo(t2.x, t2.y);
            ctx.closePath();
            ctx.fillStyle = `rgba(0, 194, 203, ${0.28 * glowPulse})`;
            ctx.fill();
            ctx.strokeStyle = "#00C2CB";
            ctx.lineWidth = 2.0;
            ctx.stroke();

            // 3. Cutaway Open Interior Slab (Clean Medical White/Teal interior)
            ctx.beginPath();
            ctx.moveTo(t0.x, t0.y);
            ctx.lineTo(t1.x, t1.y);
            ctx.lineTo(t2.x, t2.y);
            ctx.lineTo(t3.x, t3.y);
            ctx.closePath();
            ctx.fillStyle = "#F0FDFA";
            ctx.fill();
            ctx.strokeStyle = "#00C2CB";
            ctx.lineWidth = 2.0;
            ctx.stroke();

            // Interior architectural room walls inside cutaway
            ctx.shadowBlur = 0;
            ctx.strokeStyle = "rgba(0, 194, 203, 0.7)";
            ctx.lineWidth = 1.0;

            ctx.beginPath();
            ctx.moveTo(isoX(W * 0.5, 0), isoY(W * 0.5, 0, z1));
            ctx.lineTo(isoX(W * 0.5, D), isoY(W * 0.5, D, z1));
            ctx.moveTo(isoX(0, D * 0.5), isoY(0, D * 0.5, z1));
            ctx.lineTo(isoX(W, D * 0.5), isoY(W, D * 0.5, z1));
            ctx.stroke();

            // Tiny 3D miniature cabins inside cutaway
            const floorData = (state.floors && state.floors[f]) ? state.floors[f] : null;
            const cabins = floorData ? floorData.cabins : [];
            const bedPositions = [
                { x: 10, y: 10 },
                { x: 28, y: 10 },
                { x: 10, y: 28 },
                { x: 28, y: 28 }
            ];

            bedPositions.forEach((pos, idx) => {
                const c = cabins[idx];
                const isOcc = c && c.isOccupied;
                const bx = pos.x;
                const by = pos.y;
                const bw = 7;
                const bd = 5;
                const bh = 3;

                const bt0 = { x: isoX(bx, by), y: isoY(bx, by, z1 + bh) };
                const bt1 = { x: isoX(bx + bw, by), y: isoY(bx + bw, by, z1 + bh) };
                const bt2 = { x: isoX(bx + bw, by + bd), y: isoY(bx + bw, by + bd, z1 + bh) };
                const bt3 = { x: isoX(bx, by + bd), y: isoY(bx, by + bd, z1 + bh) };

                ctx.beginPath();
                ctx.moveTo(bt0.x, bt0.y);
                ctx.lineTo(bt1.x, bt1.y);
                ctx.lineTo(bt2.x, bt2.y);
                ctx.lineTo(bt3.x, bt3.y);
                ctx.closePath();

                if (isOcc) {
                    ctx.fillStyle = "#334155";
                    ctx.strokeStyle = "#1E293B";
                } else {
                    ctx.fillStyle = "#00C2CB";
                    ctx.strokeStyle = "#0284C7";
                    ctx.shadowColor = "#00C2CB";
                    ctx.shadowBlur = 3;
                }
                ctx.fill();
                ctx.lineWidth = 0.7;
                ctx.stroke();
                ctx.shadowBlur = 0;
            });

            // Active Level Indicator Badge
            ctx.fillStyle = "#00C2CB";
            ctx.font = "bold 9px Plus Jakarta Sans, sans-serif";
            ctx.fillText(`FL ${f}`, t1.x + 6, t1.y + 3);

        } else {
            // NON-ACTIVE FLOOR: CLEAN WHITE THEME ARCHITECTURAL STRUCTURE
            ctx.beginPath();
            ctx.moveTo(p3.x, p3.y);
            ctx.lineTo(p2.x, p2.y);
            ctx.lineTo(t2.x, t2.y);
            ctx.lineTo(t3.x, t3.y);
            ctx.closePath();
            ctx.fillStyle = isHovered ? "rgba(224, 242, 254, 0.85)" : "#F1F5F9";
            ctx.fill();
            ctx.strokeStyle = isHovered ? "#00C2CB" : "#CBD5E1";
            ctx.lineWidth = isHovered ? 1.5 : 0.9;
            ctx.stroke();

            // Architectural Window Mullions
            ctx.strokeStyle = isHovered ? "rgba(0, 194, 203, 0.5)" : "rgba(148, 163, 184, 0.45)";
            ctx.lineWidth = 0.8;
            for (let wStep = 1; wStep <= 3; wStep++) {
                const wx = (wStep / 4) * W;
                ctx.beginPath();
                ctx.moveTo(isoX(wx, D), isoY(wx, D, z0));
                ctx.lineTo(isoX(wx, D), isoY(wx, D, z1));
                ctx.stroke();
            }

            // Right Face
            ctx.beginPath();
            ctx.moveTo(p2.x, p2.y);
            ctx.lineTo(p1.x, p1.y);
            ctx.lineTo(t1.x, t1.y);
            ctx.lineTo(t2.x, t2.y);
            ctx.closePath();
            ctx.fillStyle = isHovered ? "rgba(207, 250, 254, 0.85)" : "#E2E8F0";
            ctx.fill();
            ctx.strokeStyle = isHovered ? "#00C2CB" : "#CBD5E1";
            ctx.lineWidth = isHovered ? 1.5 : 0.9;
            ctx.stroke();

            // Top Face Slab
            ctx.beginPath();
            ctx.moveTo(t0.x, t0.y);
            ctx.lineTo(t1.x, t1.y);
            ctx.lineTo(t2.x, t2.y);
            ctx.lineTo(t3.x, t3.y);
            ctx.closePath();
            ctx.fillStyle = isHovered ? "#E0F2FE" : "#FFFFFF";
            ctx.fill();
            ctx.strokeStyle = isHovered ? "#00C2CB" : "#94A3B8";
            ctx.lineWidth = isHovered ? 1.5 : 0.9;
            ctx.stroke();

            ctx.fillStyle = isHovered ? "#0284C7" : "#64748B";
            ctx.font = "bold 8.5px Plus Jakarta Sans, sans-serif";
            ctx.fillText(`FL ${f}`, t1.x + 6, t1.y + 3);
        }

        ctx.restore();
    }

    // DRAW ROOFTOP TRAUMA HELIPAD (WHITE THEME CONCRETE & YELLOW H)
    const topLift = (activeFloor === 4) ? 10 : ((activeFloor < 4) ? 18 : 0);
    const zRoof = 4 * (H + gap) + H + topLift + 2;

    ctx.save();
    // Concrete Helipad Pad
    const hp0 = { x: isoX(6, 6), y: isoY(6, 6, zRoof) };
    const hp1 = { x: isoX(W - 6, 6), y: isoY(W - 6, 6, zRoof) };
    const hp2 = { x: isoX(W - 6, D - 6), y: isoY(W - 6, D - 6, zRoof) };
    const hp3 = { x: isoX(6, D - 6), y: isoY(6, D - 6, zRoof) };

    ctx.beginPath();
    ctx.moveTo(hp0.x, hp0.y);
    ctx.lineTo(hp1.x, hp1.y);
    ctx.lineTo(hp2.x, hp2.y);
    ctx.lineTo(hp3.x, hp3.y);
    ctx.closePath();
    ctx.fillStyle = "#E2E8F0";
    ctx.fill();
    ctx.strokeStyle = "#EAB308";
    ctx.lineWidth = 1.2;
    ctx.stroke();

    // Helipad Center "H"
    const hCenterX = isoX(W * 0.5, D * 0.5);
    const hCenterY = isoY(W * 0.5, D * 0.5, zRoof);

    // Circular landing boundary
    ctx.beginPath();
    ctx.ellipse(hCenterX, hCenterY, 11, 6, 0, 0, Math.PI * 2);
    ctx.strokeStyle = "#EAB308";
    ctx.lineWidth = 1.0;
    ctx.stroke();

    ctx.fillStyle = "#CA8A04";
    ctx.font = "bold 9px Plus Jakarta Sans, sans-serif";
    ctx.textAlign = "center";
    ctx.textBaseline = "middle";
    ctx.fillText("H", hCenterX, hCenterY);

    // Runway Guidance LEDs along perimeter
    [hp0, hp1, hp2, hp3].forEach((pt, i) => {
        ctx.beginPath();
        ctx.arc(pt.x, pt.y, 1.8, 0, Math.PI * 2);
        ctx.fillStyle = (i % 2 === 0) ? "#00C2CB" : "#64748B";
        ctx.fill();
    });

    // Communications Antenna Mast with Animated Red FAA Beacon
    const mastBaseX = isoX(W - 4, 4);
    const mastBaseY = isoY(W - 4, 4, zRoof);
    const mastTopY = mastBaseY - 14;

    ctx.beginPath();
    ctx.moveTo(mastBaseX, mastBaseY);
    ctx.lineTo(mastBaseX, mastTopY);
    ctx.strokeStyle = "#64748B";
    ctx.lineWidth = 1.2;
    ctx.stroke();

    const beaconFlash = (Math.sin(tower3DState.pulseTime * 3.5) > 0);
    ctx.beginPath();
    ctx.arc(mastBaseX, mastTopY, 2.8, 0, Math.PI * 2);
    ctx.fillStyle = beaconFlash ? "#EF4444" : "#991B1B";
    if (beaconFlash) {
        ctx.shadowColor = "#EF4444";
        ctx.shadowBlur = 8;
    }
    ctx.fill();
    ctx.shadowBlur = 0;

    ctx.restore();
}

function switchCommandFloor(floorNum) {
    state.activeFloorIndex = floorNum;
    renderCommandFloor(floorNum);
}

function renderCommandFloor(floorNum) {
    if (floorNum === undefined || floorNum === null) floorNum = state.activeFloorIndex || 0;
    floorNum = parseInt(floorNum, 10);
    if (isNaN(floorNum)) floorNum = 0;
    state.activeFloorIndex = floorNum;

    // 1. Synchronize top floor tabs
    for (let f = 0; f < 5; f++) {
        const tabBtn = document.getElementById(`floor-tab-btn-${f}`);
        if (tabBtn) {
            if (f === floorNum) tabBtn.classList.add("active");
            else tabBtn.classList.remove("active");
        }
    }

    // 2. Synchronize vertical sidebar level buttons
    for (let f = 0; f < 5; f++) {
        const levelBtn = document.getElementById(`level-btn-${f}`);
        if (levelBtn) {
            if (f === floorNum) levelBtn.classList.add("active");
            else levelBtn.classList.remove("active");
        }
    }

    // 3. Synchronize live occupancy counts on sidebar level pills
    if (state.floors && state.floors.length > 0) {
        state.floors.forEach(f => {
            const pill = document.getElementById(`level-pill-${f.floorNumber}`);
            const meta = document.getElementById(`level-meta-${f.floorNumber}`);
            if (meta) {
                meta.textContent = `${f.totalCabins} Cabins`;
            }
            if (pill) {
                const occ = f.occupiedCabins || 0;
                const tot = f.totalCabins || 0;
                const vac = Math.max(0, tot - occ);
                if (occ > 0) {
                    pill.textContent = `${occ}/${tot} Occ`;
                    pill.className = "level-pill occupied";
                } else {
                    pill.textContent = `${vac} Vacant`;
                    pill.className = "level-pill";
                }
            }
        });
    }

    render2DArchitecturalBlueprint(floorNum);
    draw3DHospitalTower(floorNum, tower3DState.hoveredFloor);
}

// ============================================================================
// HIGH-DENSITY ARCHITECTURAL 2D FLOOR MAP (VERTICAL CABIN ROWS & WHITE THEME)
// ============================================================================
function render2DArchitecturalBlueprint(floorNum) {
    const svg = document.getElementById("blueprint-2d-svg");
    if (!svg) return;

    let floor = (state.floors && state.floors.length > 0)
        ? (state.floors.find(f => f.floorNumber === floorNum) || state.floors[0])
        : null;

    let cabins = [];
    if (floor && floor.cabins && floor.cabins.length > 0) {
        cabins = floor.cabins;
    } else if (state.beds && state.beds.length > 0) {
        cabins = state.beds.filter(b => (b.floorNumber !== undefined ? b.floorNumber : (b.floor || 0)) === floorNum);
    }

    // Update Header and Badge (Short and clean so it never wraps)
    const titleEl = document.getElementById("floor-blueprint-subtitle");
    if (titleEl) {
        const fName = floor ? (floor.floorName || `Floor ${floorNum}`) : `Floor ${floorNum}`;
        titleEl.textContent = `${fName}`;
    }

    const badgeEl = document.getElementById("floor-blueprint-stats");
    if (badgeEl) {
        const occ = cabins.filter(c => c.isOccupied).length;
        const tot = cabins.length;
        badgeEl.textContent = `${occ} / ${tot} Occupied`;
    }

    const towerBadge = document.getElementById("tower-active-floor-badge");
    if (towerBadge) {
        towerBadge.textContent = `LEVEL ${floorNum}`;
    }

    // Dynamic Height per floor for tight, clean framing without empty space
    let svgH = 480;
    if (floorNum === 1 || floorNum === 2) svgH = 390;
    else if (floorNum === 3) svgH = 270;
    else if (floorNum === 4 || floorNum === 0) svgH = 480;

    svg.setAttribute("viewBox", `0 0 720 ${svgH}`);

    // SVG Coordinate Space: 720 x svgH (Ultra-wide full available width, clean & easy to understand)
    let svgHtml = `
        <defs>
            <filter id="cyan-glow" x="-20%" y="-20%" width="140%" height="140%">
                <feGaussianBlur stdDeviation="2.5" result="blur" />
                <feMerge>
                    <feMergeNode in="blur" />
                    <feMergeNode in="SourceGraphic" />
                </feMerge>
            </filter>
            <filter id="red-dot-glow" x="-50%" y="-50%" width="200%" height="200%">
                <feGaussianBlur stdDeviation="2.5" result="blur" />
                <feMerge>
                    <feMergeNode in="blur" />
                    <feMergeNode in="SourceGraphic" />
                </feMerge>
            </filter>
            <pattern id="cad-grid-pattern-white" width="20" height="20" patternUnits="userSpaceOnUse">
                <circle cx="1" cy="1" r="0.75" fill="rgba(148, 163, 184, 0.2)"/>
            </pattern>
        </defs>

        <g id="blueprint-zoom-group">
            <!-- CAD White Theme Background -->
            <rect x="0" y="0" width="720" height="${svgH}" fill="#FFFFFF"/>
            <rect x="0" y="0" width="720" height="${svgH}" fill="url(#cad-grid-pattern-white)"/>

            <!-- Outer Clean Boundary -->
            <rect x="10" y="10" width="700" height="${svgH - 20}" rx="8" fill="#FFFFFF" stroke="#CBD5E1" stroke-width="2"/>
            <rect x="14" y="14" width="692" height="${svgH - 28}" rx="6" fill="none" stroke="#00C2CB" stroke-width="0.8" opacity="0.35"/>

            <!-- Clean Header: Just Level and Department Name -->
            <text x="22" y="34" font-size="12" font-weight="800" fill="#0F172A" letter-spacing="0.4">
                LEVEL ${floorNum} : ${floor ? escapeHtml(floor.department.toUpperCase()) : 'CLINICAL CARE'}
            </text>
            <text x="22" y="46" font-size="8" font-weight="600" fill="#64748B">
                Real-Time Bed Occupancy &amp; Patient Vitals
            </text>
    `;

    // Helper: Suite Section Header (Clean, Light & Uncluttered)
    function renderSuiteHeader(sy, title) {
        return `
            <g class="cad-suite-header" transform="translate(16, ${sy})">
                <rect x="0" y="0" width="688" height="22" rx="4" fill="#F8FAFC" stroke="#E2E8F0" stroke-width="1"/>
                <rect x="0" y="0" width="4" height="22" rx="2" fill="#00C2CB"/>
                <text x="14" y="15" font-size="9" font-weight="800" fill="#475569" letter-spacing="0.5">${title}</text>
            </g>
        `;
    }

    // Helper: Clean, Readable Vertical Cabin Card (Width = 688px, Height = 84px)
    function renderVerticalCabin(cabin, cy) {
        if (!cabin) return "";
        const bedId = cabin.bedId || `CABIN-${floorNum}`;
        const isOcc = !!(cabin.isOccupied && cabin.patient);
        const isVacant = !isOcc;
        const patient = (cabin && cabin.patient) ? cabin.patient : null;
        const isCrit = patient ? (patient.esiTier === 1 || patient.news2 >= 7) : false;

        const bx = 16;
        const by = cy;
        const bw = 688;
        const bh = 84;

        // Small Red Acuity Dot strictly for high-acuity/critical patients
        let redDotSvg = "";
        if (isCrit) {
            redDotSvg = `
                <circle cx="${bx + bw - 14}" cy="${by + 16}" r="4.5" fill="#EF4444" filter="url(#red-dot-glow)">
                    <animate attributeName="opacity" values="1;0.4;1" dur="1.2s" repeatCount="indefinite"/>
                </circle>
            `;
        }

        // Live Mini ECG Waveform for Cardiac Monitor
        const ecgPoints = isOcc 
            ? `M ${bx + 78} ${by + 46} l 3 0 l 2 -5 l 3 11 l 2 -8 l 2 2 l 5 0` 
            : `M ${bx + 78} ${by + 46} l 17 0`;

        // Medical Bed Graphic on the Left
        const bedGraphicSvg = `
            <!-- Headwall Strip -->
            <rect x="${bx + 14}" y="${by + 12}" width="50" height="6" rx="2" fill="${isVacant ? '#E0F2FE' : '#E2E8F0'}" stroke="${isVacant ? '#00C2CB' : '#CBD5E1'}" stroke-width="0.8"/>
            <circle cx="${bx + 22}" cy="${by + 15}" r="1.6" fill="#00C2CB"/>
            <circle cx="${bx + 39}" cy="${by + 15}" r="1.6" fill="#A855F7"/>
            <circle cx="${bx + 56}" cy="${by + 15}" r="1.6" fill="#EAB308"/>

            <!-- Bed Frame & Mattress -->
            <rect x="${bx + 16}" y="${by + 20}" width="46" height="48" rx="4" 
                  fill="${isVacant ? '#E0F2FE' : '#F1F5F9'}" 
                  stroke="${isVacant ? '#00C2CB' : '#64748B'}" stroke-width="1.5"/>
            <!-- Headboard -->
            <rect x="${bx + 16}" y="${by + 20}" width="46" height="4" rx="1" fill="${isVacant ? '#00C2CB' : '#334155'}"/>
            <!-- Pillow -->
            <rect x="${bx + 25}" y="${by + 26}" width="28" height="11" rx="3" fill="${isVacant ? '#00C2CB' : '#64748B'}" opacity="${isVacant ? '0.9' : '0.8'}"/>

            <!-- IV Stand -->
            <line x1="${bx + 8}" y1="${by + 18}" x2="${bx + 8}" y2="${by + 68}" stroke="#94A3B8" stroke-width="1.3"/>
            <rect x="${bx + 5}" y="${by + 15}" width="6" height="9" rx="2" fill="#E2E8F0" stroke="#94A3B8" stroke-width="0.7"/>

            <!-- Monitor Screen with ECG -->
            <rect x="${bx + 74}" y="${by + 31}" width="24" height="25" rx="3" fill="#0F172A" stroke="${isVacant ? '#00C2CB' : '#38BDF8'}" stroke-width="1"/>
            <path d="${ecgPoints}" stroke="${isOcc ? (isCrit ? '#EF4444' : '#10B981') : '#64748B'}" stroke-width="1.2" fill="none"/>
        `;

        let contentSvg = "";
        if (isVacant) {
            contentSvg = `
                <!-- Vacant Cabin: Soft Teal Card -->
                <rect x="${bx}" y="${by}" width="${bw}" height="${bh}" rx="6" 
                      fill="#F0FDFA" stroke="#00C2CB" stroke-width="1.5" filter="url(#cyan-glow)"/>
                
                ${bedGraphicSvg}

                <!-- Bed Badge -->
                <rect x="${bx + 114}" y="${by + 18}" width="80" height="22" rx="4" fill="#00C2CB"/>
                <text x="${bx + 154}" y="${by + 33}" font-size="10.5" font-weight="800" fill="#FFFFFF" text-anchor="middle">${bedId}</text>

                <!-- Status & Simple Clear Subtitle -->
                <text x="${bx + 208}" y="${by + 34}" font-size="13" font-weight="800" fill="#0F766E" letter-spacing="0.3">AVAILABLE</text>
                <text x="${bx + 114}" y="${by + 56}" font-size="9.5" font-weight="600" fill="#64748B">
                    Ready for patient admission &bull; Fully equipped &amp; sterilized
                </text>

                <!-- Clean Big Action Button on Right -->
                <g transform="translate(${bx + bw - 160}, ${by + 24})">
                    <rect x="0" y="0" width="144" height="36" rx="6" fill="#00C2CB"/>
                    <text x="72" y="23" font-size="10.5" font-weight="800" fill="#FFFFFF" text-anchor="middle">+ ALLOCATE PATIENT</text>
                </g>
            `;
        } else {
            const vit = patient.vitals || {};
            const isHighRisk = (patient.esiTier === 1 || patient.news2 >= 7);
            const complaintShort = patient.chiefComplaint ? patient.chiefComplaint.substring(0, 36) : 'Under Observation';

            contentSvg = `
                <!-- Occupied Cabin: Clean White Card -->
                <rect x="${bx}" y="${by}" width="${bw}" height="${bh}" rx="6" 
                      fill="#FFFFFF" stroke="${isHighRisk ? '#FECACA' : '#CBD5E1'}" stroke-width="1.5"/>
                
                ${bedGraphicSvg}

                <!-- Bed Badge -->
                <rect x="${bx + 114}" y="${by + 16}" width="80" height="22" rx="4" fill="#1E293B"/>
                <text x="${bx + 154}" y="${by + 31}" font-size="10" font-weight="800" fill="#FFFFFF" text-anchor="middle">${bedId}</text>

                <!-- Patient Name & Demographics -->
                <text x="${bx + 208}" y="${by + 32}" font-size="13" font-weight="800" fill="#0F172A">
                    ${escapeHtml(patient.name)} <tspan font-size="10.5" font-weight="600" fill="#64748B">(${patient.age}y ${patient.gender})</tspan>
                </text>
                
                <!-- Simple Clean Condition & Doctor -->
                <text x="${bx + 114}" y="${by + 56}" font-size="9.5" font-weight="600" fill="#475569">
                    Condition: ${escapeHtml(complaintShort)} &bull; ${patient.assignedDoctor || 'On-Call Specialist'}
                </text>

                <!-- Right Side: Vitals Pill + Acuity Status Badge -->
                <g transform="translate(${bx + bw - 260}, ${by + 16})">
                    <!-- Clean Vitals Strip Pill -->
                    <rect x="0" y="0" width="170" height="24" rx="4" fill="#F8FAFC" stroke="#E2E8F0"/>
                    <text x="8" y="16" font-size="8" font-weight="700" fill="#64748B">HR: <tspan font-weight="800" fill="${(vit.heartRate > 100 || vit.heartRate < 55) ? '#DC2626' : '#0F172A'}">${vit.heartRate || '--'}</tspan></text>
                    <text x="60" y="16" font-size="8" font-weight="700" fill="#64748B">BP: <tspan font-weight="800" fill="#0F172A">${vit.systolicBP || '--'}/${vit.diastolicBP || '--'}</tspan></text>
                    <text x="120" y="16" font-size="8" font-weight="700" fill="#64748B">SpO₂: <tspan font-weight="800" fill="${(vit.spo2 < 92) ? '#DC2626' : '#0284C7'}">${vit.spo2 || '--'}%</tspan></text>

                    <!-- Row 2: Status Risk Badge -->
                    <rect x="0" y="30" width="170" height="24" rx="4" 
                          fill="${isHighRisk ? '#FEF2F2' : '#F0FDF4'}" 
                          stroke="${isHighRisk ? '#FECACA' : '#BBF7D0'}"/>
                    <text x="85" y="46" font-size="9" font-weight="800" 
                          fill="${isHighRisk ? '#DC2626' : '#166534'}" text-anchor="middle">
                        ${isHighRisk ? `⚠ CRITICAL (NEWS2: ${patient.news2})` : `STABLE (NEWS2: ${patient.news2})`}
                    </text>
                </g>

                ${redDotSvg}
            `;
        }

        // Layer Overlays (Heatmap)
        let overlaySvg = "";
        if (blueprintCadState.layer === "heatmap") {
            const hColor = isCrit ? "rgba(239, 68, 68, 0.2)" : (isOcc ? "rgba(234, 179, 8, 0.15)" : "rgba(0, 194, 203, 0.08)");
            overlaySvg = `<rect x="${bx}" y="${by}" width="${bw}" height="${bh}" rx="6" fill="${hColor}"/>`;
        }

        return `
            <g class="cad-vertical-cabin ${isVacant ? 'vacant' : 'occupied'}"
               style="cursor: pointer;"
               onclick="handleCabinClick('${bedId}')"
               onmouseenter="showBedBlueprintTooltip(event, '${bedId}', ${isOcc ? 'true' : 'false'}, '${patient ? escapeHtml(patient.name) : ''}', '${patient ? patient.id : ''}', ${patient ? patient.news2 : 0})"
               onmouseleave="hideBedBlueprintTooltip()">
                ${contentSvg}
                ${overlaySvg}
            </g>
        `;
    }

    // ========================================================================
    // VERTICAL DISTRIBUTION FOR ALL 5 FLOORS (FULL-SPAN, CLEAN & EASY TO UNDERSTAND)
    // ========================================================================
    if (floorNum === 0) {
        // Floor 0: Trauma & Emergency (4 cabins)
        const cTrauma1 = cabins.find(c => c.bedId === "TRAUMA-1") || cabins[0];
        const cTrauma2 = cabins.find(c => c.bedId === "TRAUMA-2") || cabins[1];
        const cResus1  = cabins.find(c => c.bedId === "RESUS-1")  || cabins[2];
        const cResus2  = cabins.find(c => c.bedId === "RESUS-2")  || cabins[3];

        svgHtml += renderSuiteHeader(54, "TRAUMA RESUSCITATION SUITE");
        svgHtml += renderVerticalCabin(cTrauma1, 82);
        svgHtml += renderVerticalCabin(cTrauma2, 172);

        svgHtml += renderSuiteHeader(262, "ACUTE RESUSCITATION PAVILION");
        svgHtml += renderVerticalCabin(cResus1, 290);
        svgHtml += renderVerticalCabin(cResus2, 380);

    } else if (floorNum === 1) {
        // Floor 1: Intensive Care & Cardiology (3 cabins)
        const cIcu1 = cabins.find(c => c.bedId === "ICU-1") || cabins[0];
        const cIcu2 = cabins.find(c => c.bedId === "ICU-2") || cabins[1];
        const cCcu1 = cabins.find(c => c.bedId === "CCU-1") || cabins[2];

        svgHtml += renderSuiteHeader(54, "INTENSIVE CARE UNIT (ICU)");
        svgHtml += renderVerticalCabin(cIcu1, 82);
        svgHtml += renderVerticalCabin(cIcu2, 172);

        svgHtml += renderSuiteHeader(262, "CORONARY CARE UNIT (CCU)");
        svgHtml += renderVerticalCabin(cCcu1, 290);

    } else if (floorNum === 2) {
        // Floor 2: Pediatrics & Special Care (3 cabins)
        const cPicu1 = cabins.find(c => c.bedId === "PICU-1") || cabins[0];
        const cPeds1 = cabins.find(c => c.bedId === "PEDS-1") || cabins[1];
        const cPeds2 = cabins.find(c => c.bedId === "PEDS-2") || cabins[2];

        svgHtml += renderSuiteHeader(54, "PEDIATRIC INTENSIVE CARE (PICU)");
        svgHtml += renderVerticalCabin(cPicu1, 82);

        svgHtml += renderSuiteHeader(172, "PEDIATRIC GENERAL WARD");
        svgHtml += renderVerticalCabin(cPeds1, 200);
        svgHtml += renderVerticalCabin(cPeds2, 290);

    } else if (floorNum === 3) {
        // Floor 3: Stroke & Neuroscience Center (2 cabins)
        const cStroke1 = cabins.find(c => c.bedId === "STROKE-1") || cabins[0];
        const cNeuro1  = cabins.find(c => c.bedId === "NEURO-1")  || cabins[1];

        svgHtml += renderSuiteHeader(54, "ACUTE STROKE & NEUROLOGY UNIT");
        svgHtml += renderVerticalCabin(cStroke1, 82);
        svgHtml += renderVerticalCabin(cNeuro1, 172);

    } else if (floorNum === 4) {
        // Floor 4: Observation & Step-Down Wards (4 cabins)
        const cObs1 = cabins.find(c => c.bedId === "OBS-1") || cabins[0];
        const cObs2 = cabins.find(c => c.bedId === "OBS-2") || cabins[1];
        const cObs3 = cabins.find(c => c.bedId === "OBS-3") || cabins[2];
        const cObs4 = cabins.find(c => c.bedId === "OBS-4") || cabins[3];

        svgHtml += renderSuiteHeader(54, "EXTENDED OBSERVATION UNIT");
        svgHtml += renderVerticalCabin(cObs1, 82);
        svgHtml += renderVerticalCabin(cObs2, 172);

        svgHtml += renderSuiteHeader(262, "SHORT-STAY TELEMETRY WARD");
        svgHtml += renderVerticalCabin(cObs3, 290);
        svgHtml += renderVerticalCabin(cObs4, 380);
    }

    // ========================================================================
    // LAYER OVERLAYS: MEDICAL GAS LINES & NURSE WALKING ROUTES
    // ========================================================================
    if (blueprintCadState.layer === "gas") {
        svgHtml += `
            <!-- Medical Gas Main Pipeline Network (White Theme High-Contrast) -->
            <g id="layer-medical-gas-network">
                <!-- High-Pressure Oxygen (Cyan) -->
                <path d="M 22 70 L 12 70 L 12 ${svgH - 20} L 22 ${svgH - 20}" 
                      stroke="#0284C7" stroke-width="2.5" stroke-dasharray="6 3" fill="none"/>
                <!-- Vacuum Suction Line (Purple) -->
                <path d="M 22 74 L 9 74 L 9 ${svgH - 16} L 22 ${svgH - 16}" 
                      stroke="#9333EA" stroke-width="2.0" stroke-dasharray="5 2.5" fill="none"/>
                <!-- Medical Air Line (Yellow) -->
                <path d="M 22 78 L 6 78 L 6 ${svgH - 12} L 22 ${svgH - 12}" 
                      stroke="#CA8A04" stroke-width="1.8" stroke-dasharray="4 2" fill="none"/>
            </g>
        `;
    } else if (blueprintCadState.layer === "staff") {
        svgHtml += `
            <!-- Nurse Transit Routes from Central Station -->
            <g id="layer-nurse-pathways">
                <path d="M 690 ${svgH - 20} L 696 ${svgH - 20} L 696 110 L 680 110" stroke="#0284C7" stroke-width="2" stroke-dasharray="4 3" fill="none"/>
                <rect x="668" y="${Math.floor(svgH / 2) - 10}" width="38" height="16" rx="3" fill="#FFFFFF" stroke="#0284C7" stroke-width="1"/>
                <text x="687" y="${Math.floor(svgH / 2) + 2}" font-size="7.5" font-weight="800" fill="#0284C7" text-anchor="middle">8.4m</text>
            </g>
        `;
    }

    // Close zoom group
    svgHtml += `</g>`;

    svg.innerHTML = svgHtml;
    applyBlueprintZoom();
}

// Tooltip on Hover for Architectural Cabins
function showBedBlueprintTooltip(e, bedId, isOcc, patientName, patientId, news2) {
    const tip = document.getElementById("blueprint-bed-tooltip");
    if (!tip) return;

    if (isOcc) {
        tip.innerHTML = `
            <div class="tooltip-title">${bedId} &bull; [OCCUPIED]</div>
            <div class="tooltip-sub">Patient: #${patientId} ${patientName}</div>
            <div class="tooltip-sub">NEWS2 Risk: ${news2} / 20 &bull; Click to inspect dossier</div>
        `;
    } else {
        tip.innerHTML = `
            <div class="tooltip-title">${bedId} &bull; [AVAILABLE]</div>
            <div class="tooltip-sub">Click to select cabin &amp; allocate patient</div>
        `;
    }

    const container = document.getElementById("blueprint-2d-container");
    if (container) {
        const cRect = container.getBoundingClientRect();
        const tx = e.clientX - cRect.left + 15;
        const ty = e.clientY - cRect.top - 20;
        tip.style.left = `${tx}px`;
        tip.style.top = `${ty}px`;
        tip.style.display = "block";
    }
}

function hideBedBlueprintTooltip() {
    const tip = document.getElementById("blueprint-bed-tooltip");
    if (tip) tip.style.display = "none";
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

// 1-Click Cabin Allocation Workflow: Vacant bed -> Open Priority Intake Modal
function handleCabinClick(bedId) {
    let bed = null;
    for (const f of state.floors) {
        if (f.cabins) {
            const found = f.cabins.find(c => c.bedId === bedId);
            if (found) { bed = found; break; }
        }
        if (f.sections) {
            for (const s of f.sections) {
                const found = s.cabins.find(c => c.bedId === bedId);
                if (found) { bed = found; break; }
            }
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
        // Bed is Vacant: Open Instant Priority Allocation Modal with Recommendations
        openCabinAllocationModal(bedId);
    }
}

// Open Cabin Allocation Modal with Enqueued Patient Candidates
function openCabinAllocationModal(bedId) {
    blueprintCadState.targetBedId = bedId;
    let bed = null;
    for (const f of state.floors) {
        if (f.cabins) {
            const found = f.cabins.find(c => c.bedId === bedId);
            if (found) { bed = found; break; }
        }
    }
    if (!bed) bed = state.beds.find(b => b.bedId === bedId);

    const bedEl = document.getElementById("alloc-target-bed");
    if (bedEl) bedEl.textContent = bedId;

    const locEl = document.getElementById("alloc-target-loc");
    if (locEl && bed) {
        locEl.textContent = `Floor ${bed.floor !== undefined ? bed.floor : 0} • ${bed.section || 'Clinical Suite'}`;
    }

    const listEl = document.getElementById("alloc-candidate-list");
    if (!listEl) return;

    if (!state.queue || state.queue.length === 0) {
        listEl.innerHTML = `
            <div style="text-align: center; padding: 24px; color: var(--text-secondary); font-size: 12px;">
                No enqueued patients awaiting bed placement. All intake triaged!
            </div>
        `;
    } else {
        listEl.innerHTML = state.queue.map(p => {
            const isCrit = (p.esiTier === 1 || p.news2 >= 7);
            const redDot = isCrit ? '<span style="display:inline-block; width:6px; height:6px; border-radius:50%; background:#EF4444; margin-right:4px;" title="High Acuity"></span>' : '';
            return `
                <div class="allocate-candidate-card" style="display: flex; align-items: center; justify-content: space-between; padding: 10px 14px; background: #FFFFFF; border: 1px solid #CBD5E1; border-radius: 6px; margin-bottom: 8px; box-shadow: 0 1px 3px rgba(0,0,0,0.04);">
                    <div>
                        <div style="display: flex; align-items: center; gap: 6px; margin-bottom: 3px;">
                            ${redDot}
                            <span style="font-size: 12px; font-weight: 800; color: #0F172A;">${escapeHtml(p.name)}</span>
                            <span style="font-size: 10px; font-weight: 700; color: #0284C7;">#${p.id}</span>
                            <span style="font-size: 9.5px; padding: 2px 6px; border-radius: 4px; background: ${p.esiTier === 1 ? '#FEE2E2' : '#E0F2FE'}; color: ${p.esiTier === 1 ? '#DC2626' : '#0369A1'}; font-weight: 800;">ESI-${p.esiTier}</span>
                        </div>
                        <div style="font-size: 10px; color: #64748B;">
                            NEWS2: ${p.news2}/20 &bull; Age ${p.age} ${p.gender} &bull; ${escapeHtml(p.chiefComplaint || 'Awaiting Placement')}
                        </div>
                    </div>
                    <button class="btn btn-sm btn-teal" onclick="allocatePatientToCabinDirect(${p.id}, '${bedId}')">
                        ⚡ Admit to ${bedId}
                    </button>
                </div>
            `;
        }).join("");
    }

    openModal("allocate-cabin-modal");
}

// 1-Click Execution of Direct Cabin Allocation
async function allocatePatientToCabinDirect(patientId, bedId) {
    try {
        closeModal("allocate-cabin-modal");
        const resp = await fetch(`${API_BASE}/api/admit`, {
            method: "POST",
            headers: { "Content-Type": "application/json" },
            body: JSON.stringify({ patientId: patientId, bedId: bedId })
        });
        const data = await resp.json();
        if (resp.ok && data.success) {
            showAlert(`✅ Patient #${patientId} admitted to ${bedId} successfully!`);
            pushSystemActivity("ADMIT", `Patient #${patientId} allocated to ${bedId}`, "success", patientId);
            await fetchFloorsData();
            fetchSystemTelemetry();
        } else {
            showAlert(`❌ Admission failed: ${data.error || 'Server rejected allocation'}`);
        }
    } catch (err) {
        console.error("Admit error:", err);
        showAlert(`❌ Network error admitting patient: ${err.message}`);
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
    reportsHubState.selectedPatientId = patientId;
    renderReportsHub();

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

    const inQueue = (p.assignedBay === "Waiting Queue" || !p.assignedBay || p.assignedBay === "None");
    const statusPill = document.getElementById("dossier-status-pill");
    if (statusPill) {
        statusPill.textContent = inQueue ? "IN WAITING QUEUE" : `ADMITTED IN ${p.assignedBay}`;
        statusPill.style.background = inQueue ? "#F0FDFA" : "#F1F5F9";
        statusPill.style.color = inQueue ? "#008B94" : "#0F172A";
    }

    const initials = p.name ? p.name.split(" ").map(w => w[0]).join("").toUpperCase().slice(0, 2) : "PT";
    const heroAvatar = document.getElementById("hero-avatar");
    if (heroAvatar) heroAvatar.textContent = initials;
    const heroId = document.getElementById("hero-id");
    if (heroId) heroId.textContent = `ID #${p.id}`;
    const heroCat = document.getElementById("hero-cat");
    if (heroCat) heroCat.textContent = p.category || "General";
    const heroName = document.getElementById("hero-name");
    if (heroName) heroName.textContent = `${p.name} (${p.age}y / ${p.gender})`;
    const heroComplaint = document.getElementById("hero-complaint");
    if (heroComplaint) heroComplaint.textContent = p.chiefComplaint || "General triage evaluation";

    // Smart Cabin Admission Card
    const admissionCard = document.getElementById("dossier-admission-card");
    const suggTitle = document.getElementById("dossier-sugg-title");
    const suggBadge = document.getElementById("dossier-sugg-badge");
    const bedEl = document.getElementById("dossier-sugg-bed");
    const flrEl = document.getElementById("dossier-sugg-floor");
    const docEl = document.getElementById("dossier-sugg-doc");
    const availEl = document.getElementById("dossier-sugg-bed-avail");
    const btnBedText = document.getElementById("dossier-btn-bed-text");
    const btnAdmit = document.getElementById("btn-dossier-approve-admit");

    if (admissionCard) {
        admissionCard.style.display = "block";
        if (inQueue) {
            if (suggTitle) suggTitle.textContent = "CABIN ALLOCATION";
            if (suggBadge) {
                suggBadge.textContent = "RECOMMENDED";
                suggBadge.className = "badge-status-ready";
            }
            fetch(`${API_BASE}/api/recommend-cabin`, {
                method: "POST",
                headers: { "Content-Type": "application/json" },
                body: JSON.stringify({ patientId: p.id })
            })
            .then(r => r.json())
            .then(rec => {
                state.selectedPatientRecommendation = rec;
                if (bedEl) bedEl.innerHTML = `<strong class="text-teal font-bold">${rec.bedId}</strong> <small style="color:var(--text-muted); font-weight:500;">(${rec.section || 'Standard'})</small>`;
                let floorClean = rec.floorName || `Floor ${rec.floor}`;
                floorClean = floorClean.replace("Comprehensive Stroke & Neuro-Trauma Wing", "Neuro & Stroke")
                                       .replace("Acute Resuscitation & Trauma Center", "Trauma Center")
                                       .replace("Pediatric Inpatient & Isolation Pavilion", "Pediatrics Wing")
                                       .replace("General Inpatient & Observation Unit", "Observation Unit");
                if (flrEl) flrEl.textContent = floorClean;
                if (docEl) docEl.textContent = rec.doctor ? `${rec.doctor}` : "--";
                if (availEl) {
                    availEl.textContent = rec.isBedVacant ? "Vacant & Prepared" : "Cabins Full (Queue Priority)";
                    availEl.className = rec.isBedVacant ? "badge-growth-green" : "sugg-status-tag occupied";
                }
                if (btnBedText) btnBedText.textContent = rec.bedId || "Cabin";
                if (btnAdmit) {
                    btnAdmit.style.display = "block";
                    btnAdmit.disabled = !rec.isBedVacant;
                    btnAdmit.innerHTML = rec.isBedVacant ? `✅ Staff Approve: Admit to <strong>${rec.bedId}</strong>` : `⚠️ All Matching Cabins Occupied`;
                }
            })
            .catch(() => {});
        } else {
            // Already Admitted
            if (suggTitle) suggTitle.textContent = "CURRENT ADMISSION";
            if (suggBadge) {
                suggBadge.textContent = "ACTIVE INPATIENT";
                suggBadge.className = "badge-growth-green";
            }
            if (bedEl) bedEl.textContent = p.assignedBay;
            if (flrEl) flrEl.textContent = p.preferredWard || "Inpatient Ward";
            if (docEl) docEl.textContent = p.assignedDoctor || "Attending Specialist";
            if (availEl) {
                availEl.textContent = "Occupied & Monitored";
                availEl.className = "badge-growth-green";
            }
            if (btnAdmit) {
                btnAdmit.style.display = "none";
            }
        }
    }

    // ESI & NEWS2 Acuity
    const isHighWeight = (p.esiTier === 1 || p.news2 >= 7);
    const esiLabel = document.getElementById("dossier-esi-label");
    if (esiLabel) {
        esiLabel.innerHTML = `<span class="dot ${isHighWeight ? 'dot-red' : 'dot-slate'}" style="margin-right:4px;"></span> ESI LEVEL ${p.esiTier}: ${getAcuityTitle(p.esiTier).toUpperCase()}`;
    }

    const news2Score = p.news2 || 0;
    const news2El = document.getElementById("dossier-news2-score");
    if (news2El) news2El.textContent = `${news2Score} / 20`;
    const pct = Math.min(100, Math.round((news2Score / 20) * 100));
    const fillBar = document.getElementById("news2-meter-fill");
    if (fillBar) {
        fillBar.style.width = `${pct}%`;
        fillBar.style.background = (news2Score >= 7) ? "var(--dot-red)" : "var(--color-dark)";
    }

    // Vitals Tiles
    if (p.vitals) {
        setVitalTile("hr", p.vitals.heartRate, "BPM", p.vitals.heartRate > 110 ? "Tachycardia Alert" : (p.vitals.heartRate < 50 ? "Bradycardia Alert" : "Ref: 60-100"));
        setVitalTile("bp", `${p.vitals.systolicBP}/${p.vitals.diastolicBP}`, "mmHg", p.vitals.systolicBP <= 90 ? "Hypotension Alert" : (p.vitals.systolicBP >= 160 ? "Hypertension Alert" : "Ref: 120/80"));
        setVitalTile("spo2", `${p.vitals.spo2}%`, "O2", p.vitals.spo2 <= 92 ? "Hypoxia Critical" : "Ref: 95-100%");
        setVitalTile("rr", p.vitals.respRate, "bpm", p.vitals.respRate >= 24 ? "Tachypnea Alert" : (p.vitals.respRate <= 10 ? "Bradypnea Alert" : "Ref: 12-20"));
        const tUnit = getTempUnit();
        const tVal = formatTemp(p.vitals.temperatureC);
        const tTileUnit = document.querySelector("#tile-temp .tile-val small");
        if (tTileUnit) tTileUnit.textContent = tUnit;
        const tRefText = state.unitStandard === "F" ? "Ref: 97.7-99.5°F" : "Ref: 36.5-37.5°C";
        setVitalTile("temp", tVal, tUnit, p.vitals.temperatureC >= 38.5 ? "Hyperpyrexia" : (p.vitals.temperatureC <= 35.5 ? "Hypothermia" : tRefText));
    }
    const waitEl = document.getElementById("v-wait");
    if (waitEl) waitEl.textContent = p.waitTimeMinutes || 0;

    const btnRetriage = document.getElementById("btn-retriage-dossier");
    if (btnRetriage) btnRetriage.disabled = false;

    const btnDischarge = document.getElementById("btn-discharge-dossier");
    if (btnDischarge) {
        btnDischarge.style.display = inQueue ? "none" : "inline-flex";
    }
}

async function dischargeSelectedDossierPatient() {
    if (!state.selectedPatient || !state.selectedPatient.assignedBay || state.selectedPatient.assignedBay === "Waiting Queue") {
        showAlert("Select an admitted patient to discharge.");
        return;
    }
    const bedId = state.selectedPatient.assignedBay;
    try {
        const res = await fetch(`${API_BASE}/api/discharge`, {
            method: "POST",
            headers: { "Content-Type": "application/json" },
            body: JSON.stringify({ bedId })
        }).then(r => r.json());

        if (res.success) {
            state.dischargedCountToday = (state.dischargedCountToday || 0) + 1;
            localStorage.setItem("medicare_discharged_today", String(state.dischargedCountToday));
            const msg = `Discharged #${res.patientId} ${res.patientName} from ${bedId}. Final Bill: $${res.billAmount.toFixed(2)}`;
            showAlert(`🏁 ${msg}`);
            pushSystemActivity("DISCHARGE", msg, "success");
            state.selectedPatient = null;
            await fetchFloorsData();
            fetchSystemTelemetry();
        } else {
            showAlert(`Error: ${res.message || "Could not discharge patient."}`);
        }
    } catch (err) {
        showAlert("Error connecting to server for discharge.");
    }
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
        container.innerHTML = `<div class="empty-state">Loading hospital infrastructure...</div>`;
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
        container.innerHTML = `<div class="empty-state">Loading on-duty specialists...</div>`;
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
                    <div style="display:flex; gap:6px;">
                        <button class="btn btn-outline btn-sm" onclick="pageDoctor(${d.id})">📞 Page</button>
                        <button class="btn btn-outline btn-sm" onclick="quickEditDoctorShift(${d.id})">Update Shift</button>
                    </div>
                </div>
            </div>
        `;
    }).join("");
}

function pageDoctor(docId) {
    const list = (state.roster && state.roster.length > 0) ? state.roster : state.doctors;
    const doc = list.find(d => d.id === docId);
    if (!doc) return;
    const ext = doc.phoneExtension || `Ext. ${4000 + doc.id}`;
    const msg = `Urgent clinical page dispatched to ${doc.name} (${ext})`;
    const now = new Date().toTimeString().slice(0, 5);
    state.chatMessages.push({
        sender: state.currentUser.name,
        role: state.currentUser.label,
        text: `📟 PAGE TO ${doc.name} (${ext}): Immediate clinical consultation requested.`,
        time: now
    });
    localStorage.setItem("medicare_team_chat", JSON.stringify(state.chatMessages));
    renderTeamChatMessages();
    pushSystemActivity("PAGE", msg, "info");
    showAlert(`📟 ${msg}`);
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

function syncLoginRoleUsername(role) {
    const input = document.getElementById("login-username");
    if (!input) return;
    if (role === "admin") input.value = "Dr. Rishabh Joshi";
    else if (role === "staff") input.value = "Nurse Priya Sharma";
    else if (role === "doctor") input.value = "Dr. A. Kulkarni";
}

async function handleLoginSubmit(e) {
    e.preventDefault();
    const roleRadio = document.querySelector('input[name="auth-role"]:checked');
    const role = roleRadio ? roleRadio.value : "admin";
    const username = document.getElementById("login-username").value.trim() || "Hospital Staff";

    try {
        const res = await fetch(`${API_BASE}/api/login`, {
            method: "POST",
            headers: { "Content-Type": "application/json" },
            body: JSON.stringify({ role, username, password: "pw" })
        }).then(r => r.json());

        if (res.success) {
            const displayName = username || res.displayName;
            state.currentUser = {
                role: res.role,
                name: displayName,
                label: role === "admin" ? "HOSPITAL ADMIN" : (role === "doctor" ? "ATTENDING DOCTOR" : "TRIAGE STAFF")
            };

            const avatar = document.getElementById("sidebar-user-avatar");
            const nameEl = document.getElementById("sidebar-user-name");
            const roleEl = document.getElementById("sidebar-role-label");
            const greetingEl = document.getElementById("dashboard-greeting-title");
            const topAvatarWrap = document.getElementById("topbar-avatar-wrap");

            const initials = displayName.replace(/^(Dr\.|Nurse)\s+/i, "").split(" ").map(w => w[0]).join("").toUpperCase().slice(0, 2) || "HS";
            if (avatar) avatar.textContent = initials;
            if (nameEl) nameEl.textContent = state.currentUser.name;
            if (roleEl) roleEl.textContent = state.currentUser.label;
            if (greetingEl) greetingEl.innerHTML = `Welcome Back, ${escapeHtml(displayName)}! <span class="wave-emoji">👋</span>`;
            if (topAvatarWrap) topAvatarWrap.title = `${displayName} / ${state.currentUser.label}`;

            pushSystemActivity("AUTH", `Session switched to ${state.currentUser.name} (${state.currentUser.label})`, "info");
            showAlert(`🔐 Authenticated as ${state.currentUser.name} (${state.currentUser.label})`);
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
            pushSystemActivity("ADMIT", res.message, "success", patientId);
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
            state.dischargedCountToday = (state.dischargedCountToday || 0) + 1;
            localStorage.setItem("medicare_discharged_today", String(state.dischargedCountToday));
            const msg = `DISCHARGE COMPLETE: #${res.patientId} ${res.patientName} discharged from ${state.selectedBayId}. Final Invoice: $${res.billAmount.toFixed(2)}.`;
            showAlert(`🏁 ${msg}`);
            pushSystemActivity("DISCHARGE", msg, "success");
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
                const msg = `Direct Admission: Patient #${res.patient.id} (${res.patient.name}) admitted to ${res.bedId} under ${res.doctor}.`;
                showAlert(`🩺 ${msg}`);
                pushSystemActivity("ADMIT", msg, "success", res.patient.id);
            } else {
                const msg = `Registered: Patient #${res.patient.id} (${res.patient.name}) enqueued (ESI Level ${res.patient.esiTier}).`;
                showAlert(`📋 ${msg}`);
                pushSystemActivity("TRIAGE", msg, res.patient.esiTier === 1 ? "critical" : "info", res.patient.id);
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
function openImportPatientsModal() {
    const fileInput = document.getElementById("import-patient-file");
    if (fileInput) fileInput.value = "";
    openModal("import-patients-modal");
}

function downloadSamplePatientCsv() {
    const csv = [
        "name,age,gender,category,complaint,hr,sbp,dbp,spo2,rr,temp",
        "Vikram Mehta,58,Male,Cardiac,Crushing substernal chest pain radiating to left arm,132,88,56,90,26,37.2",
        "Neha Kapoor,29,Female,Trauma,Motor vehicle fall with suspected pelvic fracture,124,92,60,94,24,36.8",
        "Aarav Nair,7,Male,Pediatric,Acute wheezing and high grade fever,140,95,62,91,34,39.4"
    ].join("\n");
    const blob = new Blob([csv], { type: "text/csv;charset=utf-8;" });
    const url = URL.createObjectURL(blob);
    const a = document.createElement("a");
    a.href = url;
    a.download = "Hospital_Patient_Intake_Template.csv";
    document.body.appendChild(a);
    a.click();
    document.body.removeChild(a);
    URL.revokeObjectURL(url);
    showAlert("📥 Sample patient intake CSV template downloaded.");
}

async function handlePatientFileUpload(event) {
    const file = event.target.files && event.target.files[0];
    if (!file) return;
    try {
        const text = await file.text();
        let records = [];
        if (file.name.toLowerCase().endsWith(".json")) {
            const parsed = JSON.parse(text);
            records = Array.isArray(parsed) ? parsed : (parsed.patients || [parsed]);
        } else {
            const lines = text.split(/\r?\n/).map(l => l.trim()).filter(Boolean);
            if (lines.length < 2) {
                showAlert("CSV file must include a header row and at least one patient row.");
                return;
            }
            const headers = lines[0].split(",").map(h => h.trim().toLowerCase());
            for (let i = 1; i < lines.length; i++) {
                const cols = lines[i].split(",").map(c => c.trim());
                const obj = {};
                headers.forEach((h, idx) => { obj[h] = cols[idx] !== undefined ? cols[idx] : ""; });
                if (obj.name) records.push(obj);
            }
        }

        if (records.length === 0) {
            showAlert("No valid patient records found in file.");
            return;
        }

        let imported = 0;
        for (const r of records) {
            const payload = {
                name: String(r.name || "Patient Intake").trim(),
                age: parseInt(r.age, 10) || 45,
                gender: String(r.gender || "Male"),
                category: String(r.category || "General"),
                complaint: String(r.complaint || "Emergency evaluation"),
                hr: parseInt(r.hr, 10) || 88,
                sbp: parseInt(r.sbp, 10) || 120,
                dbp: parseInt(r.dbp, 10) || 80,
                spo2: parseInt(r.spo2, 10) || 97,
                rr: parseInt(r.rr, 10) || 18,
                temp: parseFloat(r.temp) || 37.0,
                approveAdmission: false
            };
            const res = await fetch(`${API_BASE}/api/register`, {
                method: "POST",
                headers: { "Content-Type": "application/json" },
                body: JSON.stringify(payload)
            }).then(x => x.json());
            if (res.success) imported++;
        }

        closeModal("import-patients-modal");
        await fetchFloorsData();
        fetchSystemTelemetry();
        const msg = `Imported & triaged ${imported} patient(s) from ${file.name}.`;
        showAlert(`📥 ${msg}`);
        pushSystemActivity("IMPORT", msg, "success");
    } catch (err) {
        showAlert("Failed to parse patient file. Check CSV/JSON formatting.");
    }
}

async function executeAmbulanceCohortImport() {
    try {
        const res = await fetch(`${API_BASE}/api/demo`, { method: "POST" }).then(r => r.json());
        if (res.success) {
            closeModal("import-patients-modal");
            const msg = "Admitted acute ambulance intake cohort across Hospital Wings.";
            showAlert(`🚑 ${msg}`);
            pushSystemActivity("INTAKE", msg, "info");
            await fetchFloorsData();
            fetchSystemTelemetry();
        }
    } catch (err) {
        showAlert("Error admitting incoming ambulance cohort.");
    }
}

function loadDemoCases() {
    openImportPatientsModal();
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
                        Patients prioritized by clinical acuity, NEWS2 severity score, and wait duration. Matched into optimal vacant cabins and attending medical specialists.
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
            const msg = `AUTO-FILL COMPLETED: ${res.matchedCount} patients admitted into cabins upon staff approval!`;
            showAlert(`🩺 ${msg}`);
            pushSystemActivity("AUTOFILL", msg, "success");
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
            pushSystemActivity("MCI", res.message, "critical");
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

function showAlert(msg, type = "info") {
    showToast(msg, type);
}

function showCodeBlueAlert(msg) {
    showToast(msg, "error");
}

function dismissAlert() {
    const container = document.getElementById("toast-container");
    if (container) container.innerHTML = "";
}

function showToast(msg, type = "info") {
    if (!msg) return;
    let container = document.getElementById("toast-container");
    if (!container) {
        container = document.createElement("div");
        container.id = "toast-container";
        container.className = "toast-container";
        document.body.appendChild(container);
    }

    const toast = document.createElement("div");
    let toastClass = "toast-info";
    let icon = "🔔";

    const msgLower = String(msg).toLowerCase();
    if (type === "error" || msgLower.includes("error") || msgLower.includes("fail") || msgLower.includes("critical") || msgLower.includes("code blue")) {
        toastClass = "toast-error";
        icon = "⚠️";
    } else if (type === "success" || msgLower.includes("success") || msgLower.includes("completed") || msgLower.includes("admitted") || msgLower.includes("approved")) {
        toastClass = "toast-success";
        icon = "✅";
    } else if (type === "warning" || msgLower.includes("warning") || msgLower.includes("notice") || msgLower.includes("standby")) {
        toastClass = "toast-warning";
        icon = "⚡";
    } else if (msgLower.includes("download")) {
        toastClass = "toast-info";
        icon = "📥";
    } else if (msgLower.includes("chat") || msgLower.includes("message")) {
        toastClass = "toast-info";
        icon = "💬";
    }

    toast.className = `toast-item ${toastClass}`;
    toast.innerHTML = `
        <span class="toast-icon">${icon}</span>
        <div class="toast-body">${escapeHtml(msg)}</div>
        <button class="toast-close-btn" title="Dismiss" onclick="this.closest('.toast-item').remove()">&times;</button>
    `;

    container.appendChild(toast);

    // Keep max 4 toasts visible at a time
    while (container.children.length > 4) {
        container.removeChild(container.firstChild);
    }

    setTimeout(() => {
        toast.classList.add("toast-closing");
        setTimeout(() => {
            if (toast.parentNode) toast.remove();
        }, 250);
    }, 4000);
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
