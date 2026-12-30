/**
 * EYES Hub Main Controller (Phase 2) — Wires Live Eye Simulator (Particles, Mic Clap,
 * Desk-Knock Peek, 8-Ball/Dice, Clock/Pomodoro), Three.js 21-STL Outfit & Rocker Viewer,
 * Pinout Explorer, Assembly Checklist, and Web Serial Console.
 */

import { EyeSimulator, EYE_COLORS, CHARACTERS, EMOTIONS } from "./eye-sim.js";
import { CadViewer3D, CONFIG_PRESETS } from "./viewer3d.js";

const PINOUT_ROWS = [
  { sub: "AMOLED QSPI (CO5300)", signal: "D0 / D1 / D2 / D3", gpio: "GPIO4, 5, 6, 7", addr: "QSPI", note: "466×466 round AMOLED; mandatory col_offset1 = 6" },
  { sub: "AMOLED QSPI (CO5300)", signal: "CLK / CS / TE / RST", gpio: "GPIO38, 12, 13, 39", addr: "QSPI", note: "80 MHz QSPI DMA; CO5300 even/odd rounder" },
  { sub: "Shared I2C Bus", signal: "SDA / SCL", gpio: "GPIO15 / GPIO14", addr: "400 kHz", note: "Shared across all 7 onboard peripherals" },
  { sub: "Touch (CST9217)", signal: "INT / RST", gpio: "GPIO11 / GPIO40", addr: "0x5A", note: "16-bit reg 0xD000 + 0xAB ACK; mirrorXY(true, true)" },
  { sub: "Audio Codec (ES8311)", signal: "MCLK / BCLK / WS / DOUT", gpio: "GPIO42, 9, 45, 8", addr: "0x18", note: "I2S Master first, then ES8311 I2C init" },
  { sub: "Speaker Amp (NS4150B)", signal: "PA_CTRL", gpio: "GPIO46", addr: "GPIO", note: "Active-High strapping pin; wait >=175 ms ramp before audio" },
  { sub: "Dual-Mic ADC (ES7210)", signal: "I2S DIN (Capture)", gpio: "GPIO10", addr: "0x40", note: "Offline RMS clap detection & music groove bounce" },
  { sub: "PMIC / Charger (AXP2101)", signal: "I2C + BAT MX1.25", gpio: "GPIO15 / GPIO14", addr: "0x34", note: "3.7V 1000mAh 803040 LiPo (500 mA / 4.2V limit)" },
  { sub: "6-Axis IMU (QMI8658)", signal: "Accel + Gyro / INT2", gpio: "GPIO21", addr: "0x6B", note: "Tilt pupils, Shake Snowglobe, Desk-Knock Peek & 8-Ball roll" },
  { sub: "I/O Expander (TCA9554)", signal: "PWR Button (P4)", gpio: "I2C P4", addr: "0x20", note: "Conditioned active-high PWR input + IMU INT1" },
  { sub: "Real-Time Clock (PCF85063)", signal: "I2C RTC", gpio: "GPIO15 / GPIO14", addr: "0x51", note: "Nightstand Clock & Pomodoro Timer reference" },
  { sub: "MicroSD (1-bit SDMMC)", signal: "CMD / CLK / D0 / D3", gpio: "GPIO1, 2, 3, (41)", addr: "SDMMC", note: "GPIO41 is wired D3/CS — NOT a card-detect pin!" },
  { sub: "Buttons & Native USB", signal: "BOOT / USB D- / D+", gpio: "GPIO0 / 19 / 20", addr: "USB-C", note: "BOOT active-low; Native USB CDC + JTAG" },
  { sub: "8-Pin Expansion Header", signal: "TX / RX / IO16-18", gpio: "GPIO43, 44, 16, 17, 18", addr: "3.3V", note: "VBUS, GND, 3V3 — 3.3V logic ONLY!" },
];

const ASSEMBLY_STEPS = [
  { id: "step1", title: "Print Plate 1 (Core & Dock) or Pre-Sliced All-Black P1S Plates", detail: "Support-free 0.20mm print on Bambu Lab P1S (4 walls, 15% Gyroid). Confirm 10×3mm N52 magnet pockets." },
  { id: "step2", title: "Install Core Magnets (NORTH-OUT Polarity Rule)", detail: "Mark reference stack with Sharpie dot. Press 6× N52 10×3mm magnets (dot OUT) into core_body flange." },
  { id: "step3", title: "Verify 803040 LiPo MX1.25 Polarity With Multimeter", detail: "MANDATORY: Confirm RED (+) aligns with PCB '+' silkscreen on BAT header before plugging in!" },
  { id: "step4", title: "Flash eyes_merged_0x0.bin & Run 5-Second I2C Check", detail: "Double-tap AMOLED -> HW Debug -> verify all 7 I2C chips (0x18..0x6B), gyro & mic RMS." },
  { id: "step5", title: "Seat PCB, 803040 LiPo & 8Ω 2W Speaker Inside Core", detail: "Route battery behind 1.8mm anti-puncture bulkhead, seat speaker in core_backplate acoustic chamber, snap shut." },
  { id: "step6", title: "Snap On Character Shell, Phase 2 Outfit & Rocker/Dock Base", detail: "Load quarters/washers into Weeble-Wobble Rocker Base or Charging Dock, snap on Sunglasses/Headphones/Hat!" },
];

// ---------------------------------------------------------------------------
// 1. Mount Live 466x466 Eye Simulator (Phase 2)
// ---------------------------------------------------------------------------
const eyeCanvas = document.getElementById("eyeCanvas");
const simCharRow = document.getElementById("simCharRow");
const simEmoRow = document.getElementById("simEmoRow");
const simColorRow = document.getElementById("simColorRow");
const btnGroove = document.getElementById("btnGroove");

let sim = null;

function renderSimControls(state) {
  simCharRow.innerHTML = "";
  CHARACTERS.forEach((c) => {
    const b = document.createElement("button");
    b.className = `btn sm ${state.character === c.id ? "active" : ""}`;
    b.textContent = c.name;
    b.onclick = () => sim.setCharacter(c.id);
    simCharRow.appendChild(b);
  });

  simEmoRow.innerHTML = "";
  EMOTIONS.forEach((e) => {
    const b = document.createElement("button");
    b.className = `btn sm ${state.screenMode === "eyes" && state.emotion === e.id ? "active" : ""}`;
    b.textContent = e.name;
    b.onclick = () => sim.setEmotion(e.id, e.id !== 0);
    simEmoRow.appendChild(b);
  });

  simColorRow.innerHTML = "";
  EYE_COLORS.forEach((col) => {
    const sw = document.createElement("button");
    sw.className = `swatch ${state.colorId === col.id ? "active" : ""}`;
    sw.style.background = col.primary;
    sw.style.color = col.primary;
    sw.title = col.name;
    sw.setAttribute("aria-label", col.name);
    sw.onclick = () => sim.setColor(col.id);
    simColorRow.appendChild(sw);
  });

  if (btnGroove) {
    btnGroove.classList.toggle("active", !!state.musicGroove);
  }
}

sim = new EyeSimulator(eyeCanvas, renderSimControls);
renderSimControls(sim.getState());

document.getElementById("btnFirefly").onclick = () => sim.triggerFirefly();
document.getElementById("btnCare").onclick = () => sim.openUtility("care");
document.getElementById("btnShake").onclick = () => sim.triggerShake();
document.getElementById("btnKnock").onclick = () => sim.triggerDeskKnock();
document.getElementById("btnClap").onclick = () => sim.triggerMicClap();
btnGroove.onclick = () => sim.toggleGroove();
document.getElementById("btnOracle").onclick = () => sim.openOracle();
document.getElementById("btnClock").onclick = () => sim.openUtility("clock");
document.getElementById("btnPomo").onclick = () => sim.openUtility("pomo");
document.getElementById("btnMenu").onclick = () => sim.toggleMenu("menu");
document.getElementById("btnDebug").onclick = () => sim.toggleMenu("debug");

// ---------------------------------------------------------------------------
// 2. Mount Three.js 3D STL CAD & Outfit Viewer (Phase 2)
// ---------------------------------------------------------------------------
let viewer = null;
let activePresetKey = "avocado";
const viewerStatusEl = document.getElementById("viewerStatus");

// Default simulator to Avocado Pit so the 3D Standing Avocado opens with matching blinking pit eyes!
sim.setCharacter(3);

try {
  // Pass live #eyeCanvas so the animated 466x466 AMOLED eyes render directly onto the 3D model!
  viewer = new CadViewer3D(document.getElementById("viewer3d"), viewerStatusEl, eyeCanvas);
} catch (err) {
  viewerStatusEl.textContent = `3D preview unavailable in this browser (${err.message}); all STL/3MF downloads remain ready.`;
}

const presetRow = document.getElementById("viewerPresetRow");
function renderViewerPresets() {
  presetRow.innerHTML = "";
  Object.entries(CONFIG_PRESETS).forEach(([key, cfg]) => {
    const b = document.createElement("button");
    b.className = `btn sm ${activePresetKey === key ? "active" : ""}`;
    b.textContent = cfg.label;
    b.onclick = () => {
      activePresetKey = key;
      if (viewer) {
        viewer.setPreset(key);
        if (cfg.defaultBase) {
          viewer.setBaseMode(cfg.defaultBase);
          document.querySelectorAll("[data-base-mode]").forEach((bm) =>
            bm.classList.toggle("active", bm.dataset.baseMode === cfg.defaultBase)
          );
        }
      }
      renderViewerPresets();
      if (key === "avocado") sim.setCharacter(3);
      else if (key === "cat") sim.setCharacter(4);
      else if (key.startsWith("grinchy")) sim.setCharacter(0);
      else if (key === "pup") sim.setCharacter(1);
      else sim.setCharacter(2);
    };
    presetRow.appendChild(b);
  });
}
renderViewerPresets();

// Base selector buttons (Charging Dock / Weeble Rocker / None)
document.querySelectorAll("[data-base-mode]").forEach((btn) => {
  btn.addEventListener("click", () => {
    const mode = btn.dataset.baseMode;
    document.querySelectorAll("[data-base-mode]").forEach((b) => b.classList.toggle("active", b === btn));
    if (viewer) viewer.setBaseMode(mode);
  });
});

document.getElementById("btnRockTap").addEventListener("click", () => {
  if (viewer) {
    viewer.setBaseMode("rocker");
    document.querySelectorAll("[data-base-mode]").forEach((b) => b.classList.toggle("active", b.dataset.baseMode === "rocker"));
    viewer.impulseRock();
  }
});

document.getElementById("btnKickLegs").addEventListener("click", () => {
  if (viewer) {
    activePresetKey = "avocado";
    viewer.setPreset("avocado");
    viewer.setBaseMode("none");
    document.querySelectorAll("[data-base-mode]").forEach((b) => b.classList.toggle("active", b.dataset.baseMode === "none"));
    renderViewerPresets();
    sim.setCharacter(3);
    viewer.impulseLegKick();
  }
});

// Phase 2 Outfit accessory toggles
document.querySelectorAll("[data-acc-toggle]").forEach((chk) => {
  chk.addEventListener("change", () => {
    const group = chk.dataset.accToggle;
    if (chk.checked && group === "acc_top_hat") {
      const other = document.querySelector('[data-acc-toggle="acc_party_hat"]');
      if (other) other.checked = false;
    }
    if (chk.checked && group === "acc_party_hat") {
      const other = document.querySelector('[data-acc-toggle="acc_top_hat"]');
      if (other) other.checked = false;
    }
    if (viewer) viewer.setAccessory(group, chk.checked);
  });
});

const explodeSlider = document.getElementById("explodeSlider");
const explodeVal = document.getElementById("explodeVal");
explodeSlider.addEventListener("input", () => {
  const v = Number(explodeSlider.value);
  explodeVal.textContent = `${v}%`;
  if (viewer) viewer.setExplode(v / 100);
});

document.getElementById("toggleWireframe").addEventListener("change", (e) => {
  if (viewer) viewer.setWireframe(e.target.checked);
});
document.getElementById("btnResetCam").onclick = () => {
  if (viewer) viewer.resetCamera();
};

document.querySelectorAll("[data-fil-slot]").forEach((btn) => {
  btn.addEventListener("click", () => {
    const slot = btn.dataset.filSlot;
    const hex = btn.dataset.filHex || null;
    if (viewer) viewer.setFilamentColor(slot, hex);
  });
});

// Load manifest independently so STL list & 3MF build plates ALWAYS populate
fetch("../cad/exports/manifest.json")
  .then((res) => {
    if (!res.ok) throw new Error(`HTTP ${res.status}`);
    return res.json();
  })
  .then((manifest) => {
    const partsList = document.getElementById("partsList");
    partsList.innerHTML = "";
    manifest.parts.forEach((p) => {
      const row = document.createElement("div");
      row.className = "part-item";
      row.innerHTML = `
        <div>
          <strong>${p.label}</strong>
          <div class="part-meta">${p.dims_mm.join("×")} mm • ~${p.est_weight_g}g • ${p.filament}</div>
        </div>
        <a class="btn sm" href="../${p.stl}" download>STL</a>
      `;
      partsList.appendChild(row);
    });

    const platesTbody = document.getElementById("platesTbody");
    platesTbody.innerHTML = "";
    manifest.plates.forEach((pl, idx) => {
      const tr = document.createElement("tr");
      tr.innerHTML = `
        <td><strong>Plate ${idx + 1}</strong></td>
        <td><code>${pl.name}</code></td>
        <td>${pl.parts.join(", ")}</td>
        <td>~${pl.est_weight_g} g</td>
        <td><a class="btn sm primary" href="../${pl.file}" download>Download .3mf</a></td>
      `;
      platesTbody.appendChild(tr);
    });

    if (viewer) return viewer.loadFromManifest(manifest);
    return manifest;
  })
  .catch((err) => {
    viewerStatusEl.textContent = `Manifest notice: ${err.message}`;
  });

// ---------------------------------------------------------------------------
// 3. Hardware Pinout Explorer
// ---------------------------------------------------------------------------
const pinoutTbody = document.getElementById("pinoutTbody");
const pinSearch = document.getElementById("pinSearch");

function renderPinoutTable(filter = "") {
  const q = filter.trim().toLowerCase();
  pinoutTbody.innerHTML = "";
  PINOUT_ROWS.filter(
    (r) =>
      !q ||
      r.sub.toLowerCase().includes(q) ||
      r.signal.toLowerCase().includes(q) ||
      r.gpio.toLowerCase().includes(q) ||
      r.addr.toLowerCase().includes(q) ||
      r.note.toLowerCase().includes(q)
  ).forEach((r) => {
    const tr = document.createElement("tr");
    tr.innerHTML = `
      <td><strong>${r.sub}</strong></td>
      <td>${r.signal}</td>
      <td><code>${r.gpio}</code></td>
      <td><code>${r.addr}</code></td>
      <td style="color:var(--muted)">${r.note}</td>
    `;
    pinoutTbody.appendChild(tr);
  });
}
pinSearch.addEventListener("input", () => renderPinoutTable(pinSearch.value));
renderPinoutTable();

// ---------------------------------------------------------------------------
// 4. Interactive Assembly Checklist
// ---------------------------------------------------------------------------
const checklistEl = document.getElementById("assemblyChecklist");
const savedChecks = JSON.parse(localStorage.getItem("eyes_assembly_checks") || "{}");

function renderChecklist() {
  checklistEl.innerHTML = "";
  ASSEMBLY_STEPS.forEach((step, idx) => {
    const checked = !!savedChecks[step.id];
    const label = document.createElement("label");
    label.className = `check-item ${checked ? "done" : ""}`;
    label.innerHTML = `
      <input type="checkbox" ${checked ? "checked" : ""} />
      <div>
        <strong>Step ${idx + 1}: ${step.title}</strong>
        <div style="color:var(--muted);font-size:0.84rem;margin-top:2px;">${step.detail}</div>
      </div>
    `;
    label.querySelector("input").addEventListener("change", (e) => {
      savedChecks[step.id] = e.target.checked;
      localStorage.setItem("eyes_assembly_checks", JSON.stringify(savedChecks));
      renderChecklist();
    });
    checklistEl.appendChild(label);
  });
}
renderChecklist();

// ---------------------------------------------------------------------------
// 5. Web Serial Flasher & Binary Verification Section
// ---------------------------------------------------------------------------
const binStatusEl = document.getElementById("binStatus");
const serialLogEl = document.getElementById("serialLog");
const btnConnectSerial = document.getElementById("btnConnectSerial");
const btnCopyCmd = document.getElementById("btnCopyCmd");

let serialPort = null;
let serialWriter = null;

function appendLog(msg) {
  serialLogEl.textContent += `${msg}\n`;
  serialLogEl.scrollTop = serialLogEl.scrollHeight;
}

async function checkFirmwareBinaries() {
  try {
    const [mergedRes, appRes] = await Promise.all([
      fetch("../firmware/release/eyes_merged_0x0.bin", { method: "HEAD" }),
      fetch("../firmware/release/firmware.bin", { method: "HEAD" }),
    ]);
    if (mergedRes.ok && appRes.ok) {
      const mKb = Math.round(Number(mergedRes.headers.get("content-length") || 0) / 1024);
      const aKb = Math.round(Number(appRes.headers.get("content-length") || 0) / 1024);
      binStatusEl.textContent = `Verified v2.0 Release • eyes_merged_0x0.bin (${mKb} KB) & firmware.bin (${aKb} KB)`;
      binStatusEl.style.color = "var(--ok)";
    } else {
      binStatusEl.textContent = "Run scripts/build_firmware.sh to populate firmware/release/*.bin";
    }
  } catch {
    binStatusEl.textContent = "Serve via HTTP (e.g. python3 -m http.server) to enable live binary inspection";
  }
}
checkFirmwareBinaries();

btnCopyCmd.addEventListener("click", async () => {
  const cmd = document.getElementById("esptoolCmd").textContent.trim();
  try {
    await navigator.clipboard.writeText(cmd);
    btnCopyCmd.textContent = "Copied!";
    setTimeout(() => (btnCopyCmd.textContent = "Copy esptool Command"), 1600);
  } catch {
    appendLog("Clipboard unavailable — copy manually from box above.");
  }
});

if (!("serial" in navigator)) {
  btnConnectSerial.textContent = "Web Serial Requires Chrome / Edge";
  btnConnectSerial.disabled = true;
  appendLog("[INFO] Web Serial API unavailable in this browser. Use Chrome/Edge or esptool CLI.");
} else {
  btnConnectSerial.addEventListener("click", async () => {
    try {
      serialPort = await navigator.serial.requestPort({
        filters: [{ usbVendorId: 0x303a }],
      });
      await serialPort.open({ baudRate: 115200 });
      appendLog("[USB] Connected to ESP32-S3 (115200 baud). Streaming live console...");

      const decoder = new TextDecoderStream();
      serialPort.readable.pipeTo(decoder.writable).catch(() => {});
      const reader = decoder.readable.getReader();

      const encoder = new TextEncoderStream();
      encoder.readable.pipeTo(serialPort.writable).catch(() => {});
      serialWriter = encoder.writable.getWriter();

      await serialWriter.write("i");

      (async () => {
        try {
          while (true) {
            const { value, done } = await reader.read();
            if (done) break;
            if (value) appendLog(value.trimEnd());
          }
        } catch (err) {
          appendLog(`[USB] Disconnected: ${err.message}`);
        }
      })();
    } catch (err) {
      appendLog(`[USB] Connection cancelled: ${err.message}`);
    }
  });
}

document.querySelectorAll("[data-serial-cmd]").forEach((btn) => {
  btn.addEventListener("click", async () => {
    const ch = btn.dataset.serialCmd;
    if (!serialWriter) {
      appendLog(`[HINT] Connect Waveshare USB-C first to send live command '${ch}'.`);
      return;
    }
    await serialWriter.write(ch);
    appendLog(`[TX] Sent command '${ch}'`);
  });
});
