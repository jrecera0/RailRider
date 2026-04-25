// RailRider Dashboard — dashboard.js

const socket = io();

// ── State ─────────────────────────────────────────────────────────────────────
let packetCount   = 0;
let lastPacketMs  = 0;
let hzSamples     = [];
let currentAxis   = "roll";
let pidValues     = { roll: {kp:1.0,ki:0.01,kd:0.1}, yaw: {kp:0.8,ki:0.005,kd:0.05}, drive: {kp:1.2,ki:0.02,kd:0.15} };
let keysHeld      = {};
let driveInterval = null;

// ── Chart setup ───────────────────────────────────────────────────────────────
const MAX_POINTS = 120;

const chartData = {
  labels: [],
  datasets: [
    { label: "Roll",  data: [], borderColor: "#00e5ff", borderWidth: 1.5, pointRadius: 0, tension: 0.3 },
    { label: "Pitch", data: [], borderColor: "#ff6b35", borderWidth: 1.5, pointRadius: 0, tension: 0.3 },
    { label: "Yaw",   data: [], borderColor: "#22d3a0", borderWidth: 1.5, pointRadius: 0, tension: 0.3 },
  ]
};

const chart = new Chart(document.getElementById("imu-chart"), {
  type: "line",
  data: chartData,
  options: {
    animation: false,
    responsive: true,
    maintainAspectRatio: false,
    interaction: { mode: "index", intersect: false },
    plugins: {
      legend: {
        labels: { color: "#64748b", font: { family: "'JetBrains Mono'", size: 11 }, boxWidth: 12 }
      }
    },
    scales: {
      x: { display: false },
      y: {
        grid:  { color: "#1e2229" },
        ticks: { color: "#64748b", font: { family: "'JetBrains Mono'", size: 11 } },
      }
    }
  }
});

function pushChartPoint(roll, pitch, yaw) {
  const t = new Date().toLocaleTimeString("en", { hour12: false });
  chartData.labels.push(t);
  chartData.datasets[0].data.push(roll);
  chartData.datasets[1].data.push(pitch);
  chartData.datasets[2].data.push(yaw);

  if (chartData.labels.length > MAX_POINTS) {
    chartData.labels.shift();
    chartData.datasets.forEach(d => d.shift ? d.shift() : d.data.shift());
  }
  chart.update("none");
}

// ── WebSocket events ──────────────────────────────────────────────────────────
socket.on("connect", () => {
  document.getElementById("conn-dot").classList.add("connected");
  document.getElementById("conn-label").textContent = "Connected";
  document.getElementById("live-badge").style.display = "flex";
});

socket.on("disconnect", () => {
  document.getElementById("conn-dot").classList.remove("connected");
  document.getElementById("conn-label").textContent = "Disconnected";
  document.getElementById("live-badge").style.display = "none";
});

let dropoffTimer = null;
socket.on("dropoff_data", (data) => {
    const panel = document.getElementById("dropoff-alert");
    if (data.detected) {
        panel.classList.add("active");
        panel.textContent = "DROP-OFF DETECTED";

        clearTimeout(dropoffTimer);
        dropoffTimer = setTimeout(() => {
            panel.classList.remove("active");
            panel.textContent = "";
        }, 1000);
    }
});

socket.on("sensor_data", (d) => {
  // Update readouts
  document.getElementById("val-roll").textContent  = d.roll.toFixed(2);
  document.getElementById("val-pitch").textContent = d.pitch.toFixed(2);
  document.getElementById("val-yaw").textContent   = d.yaw.toFixed(2);
  document.getElementById("val-drive").textContent = Math.round(d.drive_rpm) + " RPM";
  document.getElementById("val-fl").textContent    = Math.round(d.flywheel_l) + " RPM";
  document.getElementById("val-fr").textContent    = Math.round(d.flywheel_r) + " RPM";

  // Chart
  pushChartPoint(d.roll, d.pitch, d.yaw);

  // Hz counter
  const now = Date.now();
  if (lastPacketMs) {
    hzSamples.push(1000 / (now - lastPacketMs));
    if (hzSamples.length > 20) hzSamples.shift();
    const avgHz = hzSamples.reduce((a, b) => a + b, 0) / hzSamples.length;
    document.getElementById("hz-display").textContent = avgHz.toFixed(1) + " Hz";
  }
  lastPacketMs = now;

  // Status bar
  packetCount++;
  document.getElementById("packet-count").textContent = packetCount;
  document.getElementById("last-packet").textContent  = new Date().toLocaleTimeString();
  document.getElementById("esp-status").textContent   = "OK";
});

// ── WASD drive ────────────────────────────────────────────────────────────────
const KEY_MAP = { w: [1,0], s: [-1,0], a: [0,-1], d: [0,1] };

function computeDriveVec() {
  let vx = 0, vz = 0;
  if (keysHeld["w"]) vx += 1;
  if (keysHeld["s"]) vx -= 1;
  if (keysHeld["a"]) vz -= 1;
  if (keysHeld["d"]) vz += 1;
  return { vx, vz };
}

function sendDrive() {
  const v = computeDriveVec();
  socket.emit("drive_cmd", v);
}

document.addEventListener("keydown", (e) => {
  const k = e.key.toLowerCase();
  if (!KEY_MAP[k] || keysHeld[k]) return;
  keysHeld[k] = true;
  document.getElementById(`key-${k}`)?.classList.add("active");
  if (!driveInterval) {
    sendDrive();
    driveInterval = setInterval(sendDrive, 80);   // 12.5 Hz repeat
  }
});

document.addEventListener("keyup", (e) => {
  const k = e.key.toLowerCase();
  if (!KEY_MAP[k]) return;
  keysHeld[k] = false;
  document.getElementById(`key-${k}`)?.classList.remove("active");
  if (!Object.values(keysHeld).some(Boolean)) {
    clearInterval(driveInterval);
    driveInterval = null;
    socket.emit("drive_cmd", { vx: 0, vz: 0 });
  }
});

// Click/touch on WASD keys
document.querySelectorAll(".key").forEach(el => {
  const k = el.dataset.key;

  el.addEventListener("mousedown",  () => { keysHeld[k] = true;  el.classList.add("active");    sendDrive(); driveInterval = driveInterval || setInterval(sendDrive, 80); });
  el.addEventListener("mouseup",    () => { keysHeld[k] = false; el.classList.remove("active"); if (!Object.values(keysHeld).some(Boolean)) { clearInterval(driveInterval); driveInterval = null; socket.emit("drive_cmd", {vx:0,vz:0}); } });
  el.addEventListener("mouseleave", () => { keysHeld[k] = false; el.classList.remove("active"); });
});

// ── PID tabs ──────────────────────────────────────────────────────────────────
document.querySelectorAll(".pid-tab").forEach(tab => {
  tab.addEventListener("click", () => {
    document.querySelectorAll(".pid-tab").forEach(t => t.classList.remove("active"));
    tab.classList.add("active");
    currentAxis = tab.dataset.axis;
    loadPIDSliders(currentAxis);
  });
});

function loadPIDSliders(axis) {
  const v = pidValues[axis];
  setSlider("kp", v.kp);
  setSlider("ki", v.ki);
  setSlider("kd", v.kd);
}

function setSlider(name, value) {
  const slider  = document.getElementById(`${name}-slider`);
  const display = document.getElementById(`${name}-display`);
  slider.value  = value;
  display.textContent = parseFloat(value).toFixed(3);
  updateSliderTrack(slider);
}

function updateSlider(name, value) {
  const display = document.getElementById(`${name}-display`);
  display.textContent = parseFloat(value).toFixed(3);
  pidValues[currentAxis][name] = parseFloat(value);
  updateSliderTrack(document.getElementById(`${name}-slider`));
}

function updateSliderTrack(slider) {
  const pct = ((slider.value - slider.min) / (slider.max - slider.min)) * 100;
  slider.style.setProperty("--pct", pct + "%");
}

// Init slider tracks
["kp","ki","kd"].forEach(n => {
  const s = document.getElementById(`${n}-slider`);
  updateSliderTrack(s);
});

function sendPID() {
  const v = pidValues[currentAxis];
  socket.emit("pid_update", {
    axis: currentAxis,
    kp: v.kp,
    ki: v.ki,
    kd: v.kd,
  });

  // Flash button feedback
  const btn = document.querySelector(".pid-send-btn");
  btn.textContent = "Sent ✓";
  btn.style.background = "var(--green)";
  btn.style.borderColor = "var(--green)";
  btn.style.color = "var(--bg0)";
  setTimeout(() => {
    btn.textContent = "Send to Robot";
    btn.style.background = "";
    btn.style.borderColor = "";
    btn.style.color = "";
  }, 1200);
}

// Load initial sliders
loadPIDSliders("roll");

socket.on("obstacle_data", (data) => {
    const panel   = document.getElementById("obstacle-panel");
    const list    = document.getElementById("obstacle-list");
    const badge   = document.getElementById("obstacle-badge");

    if (!panel) return;

    const detections = data.detections || [];
    badge.textContent = detections.length;
    badge.style.background = detections.length > 0 ? "var(--red)" : "var(--green)";

    if (detections.length === 0) {
        list.innerHTML = `<div class="obs-empty">No tags detected</div>`;
        panel.classList.remove("obs-alert");
        return;
    }

    panel.classList.add("obs-alert");

    list.innerHTML = detections.map(d => {
        const colorMap = { CLOSE: "#f43f5e", MEDIUM: "#fbbf24", FAR: "#22d3a0" };
        const color    = colorMap[d.distance] || "#64748b";
        return `
        <div class="obs-row">
            <span class="obs-id">ID ${d.id}</span>
            <span class="obs-dist" style="color:${color}">${d.distance}</span>
            <span class="obs-ratio">${(d.area_ratio * 100).toFixed(1)}%</span>
        </div>`;
    }).join("");
});