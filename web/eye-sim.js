/**
 * EYES 466x466 Round AMOLED Live Simulator
 * Faithfully mirrors /firmware/src/eye_engine.cpp & /firmware/src/menu_ui.cpp
 */

export const EYE_COLORS = [
  { id: 0, name: "Yellow-Green", primary: "#B8F520", hi: "#EEFFA5", dim: "#608A0E" },
  { id: 1, name: "Warm Amber",   primary: "#F59E20", hi: "#FFE096", dim: "#8C4C0E" },
  { id: 2, name: "Ice Cyan",     primary: "#30E2FF", hi: "#BEF8FF", dim: "#10769B" },
  { id: 3, name: "Crimson",      primary: "#FF3644", hi: "#FFAFB4", dim: "#8A121A" },
  { id: 4, name: "Lavender",     primary: "#BA84FF", hi: "#EBD4FF", dim: "#5E3A96" },
  { id: 5, name: "Pure White",   primary: "#F2F6FC", hi: "#FFFFFF", dim: "#828C9B" },
];

export const CHARACTERS = [
  { id: 0, key: "grinchy", name: "Grinchy",     defaultColor: 0 },
  { id: 1, key: "pup",     name: "Scruffy Pup", defaultColor: 1 },
  { id: 2, key: "orbit",   name: "Orbit Bot",   defaultColor: 2 },
];

export const EMOTIONS = [
  { id: 0, name: "Idle" },
  { id: 1, name: "Happy" },
  { id: 2, name: "Smug" },
  { id: 3, name: "Angry" },
  { id: 4, name: "Dizzy" },
  { id: 5, name: "Sleepy" },
  { id: 6, name: "Surprised" },
];

export class EyeSimulator {
  constructor(canvas, onStateChange) {
    this.canvas = canvas;
    this.ctx = canvas.getContext("2d");
    this.onStateChange = onStateChange || (() => {});

    this.character = 0;
    this.colorId = 0;
    this.emotion = 0;
    this.emotionLocked = false;
    this.emotionUntil = 0;
    this.soundEnabled = true;
    this.menuOpen = false;
    this.menuPage = "main"; // main | debug

    this.gazeX = 0;
    this.gazeY = 0;
    this.targetGazeX = 0;
    this.targetGazeY = 0;
    this.pointerDown = false;
    this.lastTapMs = 0;

    this.blink = 0;
    this.blinking = false;
    this.blinkStart = 0;
    this.nextBlink = performance.now() + 2200;
    this.nextSaccade = performance.now() + 1600;
    this.phase = 0;
    this.dizzyAngle = 0;
    this.lastTs = performance.now();
    this.audioCtx = null;

    this._bindEvents();
    requestAnimationFrame((ts) => this._loop(ts));
  }

  _playTone(f0, f1, durSec = 0.1) {
    if (!this.soundEnabled) return;
    try {
      if (!this.audioCtx) {
        const AC = window.AudioContext || window.webkitAudioContext;
        if (!AC) return;
        this.audioCtx = new AC();
      }
      if (this.audioCtx.state === "suspended") this.audioCtx.resume();
      const now = this.audioCtx.currentTime;
      const osc = this.audioCtx.createOscillator();
      const gain = this.audioCtx.createGain();
      osc.type = "triangle";
      osc.frequency.setValueAtTime(f0, now);
      osc.frequency.linearRampToValueAtTime(f1, now + durSec);
      gain.gain.setValueAtTime(0.001, now);
      gain.gain.linearRampToValueAtTime(0.11, now + 0.015);
      gain.gain.exponentialRampToValueAtTime(0.001, now + durSec);
      osc.connect(gain).connect(this.audioCtx.destination);
      osc.start(now);
      osc.stop(now + durSec + 0.02);
    } catch {
      // Ignore autoplay restrictions
    }
  }

  setCharacter(id) {
    this.character = id;
    this.colorId = CHARACTERS[id].defaultColor;
    this._playTone(440, 680, 0.09);
    this.onStateChange(this.getState());
  }

  setColor(id) {
    this.colorId = id;
    this._playTone(620, 880, 0.06);
    this.onStateChange(this.getState());
  }

  setEmotion(id, lock = true) {
    this.emotion = id;
    this.emotionLocked = lock;
    this.emotionUntil = lock ? 0 : performance.now() + 3400;
    if (id === 4) this._playTone(640, 220, 0.32);
    else if (id === 1) this._playTone(580, 1080, 0.14);
    else this._playTone(500, 660, 0.07);
    this.onStateChange(this.getState());
  }

  triggerShake() {
    this.menuOpen = false;
    this.setEmotion(4, false);
  }

  toggleMenu(page = "main") {
    if (this.menuOpen && this.menuPage === page) {
      this.menuOpen = false;
    } else {
      this.menuOpen = true;
      this.menuPage = page;
    }
    this._playTone(900, 1180, 0.04);
    this.onStateChange(this.getState());
  }

  getState() {
    return {
      character: this.character,
      colorId: this.colorId,
      emotion: this.emotion,
      emotionLocked: this.emotionLocked,
      menuOpen: this.menuOpen,
      menuPage: this.menuPage,
    };
  }

  _canvasCoords(ev) {
    const rect = this.canvas.getBoundingClientRect();
    const x = ((ev.clientX - rect.left) / rect.width) * 466;
    const y = ((ev.clientY - rect.top) / rect.height) * 466;
    return { x, y };
  }

  _bindEvents() {
    this.canvas.addEventListener("pointerdown", (ev) => {
      this.pointerDown = true;
      const { x, y } = this._canvasCoords(ev);
      if (this.menuOpen) {
        this._handleMenuClick(x, y);
        return;
      }
      this.targetGazeX = Math.max(-1, Math.min(1, (x - 233) / 145));
      this.targetGazeY = Math.max(-1, Math.min(1, (y - 233) / 145));

      const now = performance.now();
      if (now - this.lastTapMs < 320) {
        this.lastTapMs = 0;
        this.toggleMenu("main");
      } else {
        this.lastTapMs = now;
        this.setEmotion(1, false);
      }
    });

    this.canvas.addEventListener("pointermove", (ev) => {
      if (!this.pointerDown || this.menuOpen) return;
      const { x, y } = this._canvasCoords(ev);
      this.targetGazeX = Math.max(-1, Math.min(1, (x - 233) / 145));
      this.targetGazeY = Math.max(-1, Math.min(1, (y - 233) / 145));
    });

    window.addEventListener("pointerup", () => {
      this.pointerDown = false;
    });
  }

  _handleMenuClick(x, y) {
    if (y > 375) {
      if (this.menuPage === "debug") this.menuPage = "main";
      else this.menuOpen = false;
      this.onStateChange(this.getState());
      return;
    }
    if (this.menuPage === "main") {
      if (y >= 125 && y <= 175) {
        if (x < 175) this.setCharacter(0);
        else if (x < 290) this.setCharacter(1);
        else this.setCharacter(2);
      } else if (y >= 195 && y <= 255) {
        if (x < 233) this.setEmotion((this.emotion + 1) % EMOTIONS.length, true);
        else this.setColor((this.colorId + 1) % EYE_COLORS.length);
      } else if (y >= 265 && y <= 325) {
        if (x < 233) {
          this.soundEnabled = !this.soundEnabled;
          this._playTone(740, 980, 0.05);
        } else {
          this.menuPage = "debug";
        }
      }
      this.onStateChange(this.getState());
    }
  }

  _loop(ts) {
    const dt = Math.min(0.05, (ts - this.lastTs) / 1000);
    this.lastTs = ts;
    this.phase += dt * 2.6;
    this.dizzyAngle += dt * 8.2;

    if (!this.emotionLocked && this.emotionUntil > 0 && ts >= this.emotionUntil) {
      this.emotion = 0;
      this.emotionUntil = 0;
      this.onStateChange(this.getState());
    }

    if (!this.pointerDown && ts >= this.nextSaccade) {
      this.nextSaccade = ts + 1400 + Math.random() * 2400;
      this.targetGazeX = this.emotion === 5 ? 0 : (Math.random() * 2 - 1) * 0.72;
      this.targetGazeY = this.emotion === 5 ? 0.25 : (Math.random() * 2 - 1) * 0.42;
    }

    this.gazeX += (this.targetGazeX - this.gazeX) * Math.min(1, dt * 10);
    this.gazeY += (this.targetGazeY - this.gazeY) * Math.min(1, dt * 10);

    if (this.emotion === 4 || this.emotion === 1) {
      this.blinking = false;
      this.blink = 0;
    } else if (!this.blinking && ts >= this.nextBlink) {
      this.blinking = true;
      this.blinkStart = ts;
      this.nextBlink = ts + 2400 + Math.random() * 3400;
    }

    if (this.blinking) {
      const p = (ts - this.blinkStart) / 175;
      if (p >= 1) {
        this.blinking = false;
        this.blink = 0;
      } else {
        this.blink = Math.sin(p * Math.PI);
      }
    }

    this._render();
    requestAnimationFrame((next) => this._loop(next));
  }

  _render() {
    const ctx = this.ctx;
    ctx.save();
    ctx.clearRect(0, 0, 466, 466);
    ctx.fillStyle = "#000000";
    ctx.fillRect(0, 0, 466, 466);

    ctx.beginPath();
    ctx.arc(233, 233, 232, 0, Math.PI * 2);
    ctx.clip();

    if (this.menuOpen) {
      this._drawMenu(ctx);
    } else {
      const col = EYE_COLORS[this.colorId];
      if (this.character === 0) this._drawGrinchy(ctx, col);
      else if (this.character === 1) this._drawPup(ctx, col);
      else this._drawOrbit(ctx, col);
    }
    ctx.restore();
  }

  _drawSpiral(ctx, cx, cy, maxR, angleOffset, col) {
    ctx.strokeStyle = col.primary;
    ctx.lineWidth = 6;
    ctx.lineCap = "round";
    ctx.beginPath();
    for (let i = 0; i <= 60; i++) {
      const f = i / 60;
      const a = angleOffset + f * 5.2 * Math.PI;
      const r = f * maxR;
      const x = cx + Math.cos(a) * r;
      const y = cy + Math.sin(a) * r;
      if (i === 0) ctx.moveTo(x, y);
      else ctx.lineTo(x, y);
    }
    ctx.stroke();
  }

  _drawZzz(ctx, col) {
    const fy = Math.sin(this.phase * 1.1) * 8;
    ctx.fillStyle = col.dim;
    ctx.font = "700 32px monospace";
    ctx.fillText("Z", 304, 108 + fy);
    ctx.font = "700 22px monospace";
    ctx.fillText("z", 334, 84 - fy * 0.5);
    ctx.font = "700 15px monospace";
    ctx.fillText("z", 354, 68 + fy * 0.5);
  }

  _drawGrinchy(ctx, col) {
    const baseY = 233 + Math.sin(this.phase) * 3.5 + (this.emotion === 1 ? -6 : 0);
    const sep = 88;
    const rx = 66;
    const ry = this.emotion === 6 ? 62 : 44;

    if (this.emotion === 4) {
      this._drawSpiral(ctx, 233 - sep, baseY, 54, this.dizzyAngle, col);
      this._drawSpiral(ctx, 233 + sep, baseY, 54, -this.dizzyAngle, col);
      return;
    }

    const pdx = this.gazeX * 26;
    const pdy = this.gazeY * 16;

    for (const side of [-1, 1]) {
      const cx = 233 + side * sep;
      const cy = baseY;

      if (this.emotion === 1) {
        ctx.fillStyle = col.primary;
        ctx.beginPath();
        ctx.ellipse(cx, cy + 4, rx, 34, 0, 0, Math.PI * 2);
        ctx.fill();
        ctx.fillStyle = "#000";
        ctx.beginPath();
        ctx.ellipse(cx, cy + 20, rx + 5, 34, 0, 0, Math.PI * 2);
        ctx.fill();
        continue;
      }

      ctx.shadowColor = col.primary;
      ctx.shadowBlur = 18;
      ctx.fillStyle = col.dim;
      ctx.beginPath();
      ctx.ellipse(cx, cy, rx, ry, 0, 0, Math.PI * 2);
      ctx.fill();
      ctx.fillStyle = col.primary;
      ctx.beginPath();
      ctx.ellipse(cx, cy, rx - 5, ry - 5, 0, 0, Math.PI * 2);
      ctx.fill();
      ctx.shadowBlur = 0;

      // Vertical slit mischievous pupil
      const px = cx + pdx;
      const py = cy + pdy;
      const prx = this.emotion === 6 ? 10 : this.emotion === 3 ? 12 : 16;
      const pry = this.emotion === 6 ? 18 : 29;
      ctx.fillStyle = "#000";
      ctx.beginPath();
      ctx.ellipse(px, py, prx, pry, 0, 0, Math.PI * 2);
      ctx.fill();

      ctx.fillStyle = col.hi;
      ctx.beginPath();
      ctx.arc(px - 6, py - 9, 5, 0, Math.PI * 2);
      ctx.fill();

      // Furrowed slanted V-eyelid mask
      let browDrop = 16;
      if (this.emotion === 3) browDrop = 34;
      if (this.emotion === 2) browDrop = 26;
      if (this.emotion === 5) browDrop = 38;
      if (this.emotion === 6) browDrop = -14;

      const blinkDrop = this.blink * (ry * 2 + 12);
      const innerY = cy - ry + browDrop + blinkDrop;
      const outerY = cy - ry + (this.emotion === 5 ? browDrop : browDrop - 24) + blinkDrop;
      const xIn = cx - side * (rx + 14);
      const xOut = cx + side * (rx + 14);
      const yTop = cy - ry - 48;

      ctx.fillStyle = "#000";
      ctx.beginPath();
      ctx.moveTo(xIn, yTop);
      ctx.lineTo(xOut, yTop);
      ctx.lineTo(xOut, outerY);
      ctx.lineTo(xIn, innerY);
      ctx.closePath();
      ctx.fill();

      if (this.blink < 0.7) {
        ctx.strokeStyle = col.hi;
        ctx.lineWidth = 3;
        ctx.beginPath();
        ctx.moveTo(xIn, innerY);
        ctx.lineTo(xOut, outerY);
        ctx.stroke();
      }

      if (this.emotion === 2 || this.emotion === 3) {
        ctx.fillStyle = "#000";
        ctx.beginPath();
        ctx.ellipse(cx, cy + ry + 16, rx + 8, 28, 0, 0, Math.PI * 2);
        ctx.fill();
      }
    }

    if (this.emotion === 2 || this.emotion === 1) {
      ctx.strokeStyle = col.dim;
      ctx.lineWidth = 4;
      ctx.beginPath();
      for (let i = -42; i <= 42; i += 3) {
        const t = i / 42;
        const y = 336 - t * t * 18;
        if (i === -42) ctx.moveTo(233 + i, y);
        else ctx.lineTo(233 + i, y);
      }
      ctx.stroke();
    }

    if (this.emotion === 5) this._drawZzz(ctx, col);
  }

  _drawPup(ctx, col) {
    const bounce = this.emotion === 1 ? -Math.abs(Math.sin(this.phase * 2.4)) * 14 : Math.sin(this.phase) * 3.5;
    const baseY = 233 + bounce;
    const sep = 88;
    const r = this.emotion === 6 ? 68 : 62;

    if (this.emotion === 4) {
      this._drawSpiral(ctx, 233 - sep, baseY, 56, this.dizzyAngle, col);
      this._drawSpiral(ctx, 233 + sep, baseY, 56, -this.dizzyAngle, col);
      return;
    }

    const tilt = this.gazeX * 7;
    const pdx = this.gazeX * 22;
    const pdy = this.gazeY * 18;

    for (const side of [-1, 1]) {
      const cx = 233 + side * sep;
      const cy = baseY + side * tilt;

      if (this.emotion === 1) {
        ctx.fillStyle = col.primary;
        ctx.beginPath();
        ctx.arc(cx, cy + 8, r - 4, 0, Math.PI * 2);
        ctx.fill();
        ctx.fillStyle = "#000";
        ctx.beginPath();
        ctx.arc(cx, cy + 25, r - 4, 0, Math.PI * 2);
        ctx.fill();
        ctx.fillRect(cx - r, cy + 20, r * 2, r);
        continue;
      }

      ctx.shadowColor = col.primary;
      ctx.shadowBlur = 16;
      ctx.fillStyle = col.dim;
      ctx.beginPath();
      ctx.arc(cx, cy, r, 0, Math.PI * 2);
      ctx.fill();
      ctx.fillStyle = col.primary;
      ctx.beginPath();
      ctx.arc(cx, cy, r - 6, 0, Math.PI * 2);
      ctx.fill();
      ctx.shadowBlur = 0;

      const px = cx + pdx;
      const py = cy + pdy;
      const pr = this.emotion === 6 ? 24 : 36;
      ctx.fillStyle = "#000";
      ctx.beginPath();
      ctx.arc(px, py, pr, 0, Math.PI * 2);
      ctx.fill();

      // Dual glossy puppy catchlights
      ctx.fillStyle = "#FFF";
      ctx.beginPath();
      ctx.arc(px - 13, py - 14, 11, 0, Math.PI * 2);
      ctx.fill();
      ctx.fillStyle = col.hi;
      ctx.beginPath();
      ctx.arc(px + 11, py + 12, 5, 0, Math.PI * 2);
      ctx.fill();

      const blinkH = this.blink * (r * 2 + 8);
      if (blinkH > 0) {
        ctx.fillStyle = "#000";
        ctx.fillRect(cx - r - 4, cy - r - 4, r * 2 + 8, blinkH);
      }
      if (this.emotion === 5) {
        ctx.fillStyle = "#000";
        ctx.fillRect(cx - r - 4, cy - r - 4, r * 2 + 8, r + 12);
      } else if (this.emotion === 3) {
        ctx.fillStyle = "#000";
        ctx.beginPath();
        ctx.moveTo(cx - side * (r + 6), cy - r - 4);
        ctx.lineTo(cx + side * (r + 6), cy - r - 4);
        ctx.lineTo(cx - side * (r + 6), cy - 4);
        ctx.closePath();
        ctx.fill();
      } else if (this.emotion === 2) {
        ctx.fillStyle = "#000";
        ctx.fillRect(cx - r - 4, cy - r - 4, r * 2 + 8, 42);
      }
    }

    if (this.emotion === 1) {
      ctx.fillStyle = "#ff6e91";
      ctx.beginPath();
      ctx.roundRect(215, 318, 36, 34, 16);
      ctx.fill();
    }
    if (this.emotion === 5) this._drawZzz(ctx, col);
  }

  _drawOrbit(ctx, col) {
    const baseY = 233 + Math.sin(this.phase * 1.2) * 4;
    const sep = 86;

    if (this.emotion === 4) {
      this._drawSpiral(ctx, 233 - sep, baseY, 54, this.dizzyAngle, col);
      this._drawSpiral(ctx, 233 + sep, baseY, 54, -this.dizzyAngle, col);
      return;
    }

    const dx = this.gazeX * 32;
    const dy = this.gazeY * 22;
    let w = 104, h = 122;
    if (this.emotion === 6) { w = 114; h = 136; }
    if (this.emotion === 5) h = 38;
    if (this.emotion === 2) h = 74;

    const effH = Math.max(8, h * (1 - this.blink));
    const rad = Math.min(36, effH / 2);

    for (const side of [-1, 1]) {
      const cx = 233 + side * sep + dx;
      const cy = baseY + dy;

      if (this.emotion === 1) {
        ctx.fillStyle = col.primary;
        ctx.beginPath();
        ctx.roundRect(cx - w / 2, cy - 36, w, 74, 34);
        ctx.fill();
        ctx.fillStyle = "#000";
        ctx.beginPath();
        ctx.arc(cx, cy + 48, 56, 0, Math.PI * 2);
        ctx.fill();
        continue;
      }

      ctx.shadowColor = col.primary;
      ctx.shadowBlur = 18;
      ctx.fillStyle = col.primary;
      ctx.beginPath();
      ctx.roundRect(cx - w / 2, cy - effH / 2, w, effH, rad);
      ctx.fill();
      ctx.shadowBlur = 0;

      if (effH > 32) {
        ctx.fillStyle = col.hi;
        ctx.beginPath();
        ctx.roundRect(cx - w / 2 + 14, cy - effH / 2 + 12, w - 28, 12, 6);
        ctx.fill();
      }
      if (this.emotion === 3) {
        ctx.fillStyle = "#000";
        ctx.beginPath();
        ctx.moveTo(cx - side * (w / 2 + 6), cy - effH / 2 - 4);
        ctx.lineTo(cx + side * (w / 2 + 6), cy - effH / 2 - 4);
        ctx.lineTo(cx - side * (w / 2 + 6), cy + 10);
        ctx.closePath();
        ctx.fill();
      }
    }
    if (this.emotion === 5) this._drawZzz(ctx, col);
  }

  _drawMenu(ctx) {
    const col = EYE_COLORS[this.colorId];
    ctx.fillStyle = "#0c0f16";
    ctx.fillRect(0, 0, 466, 466);
    ctx.strokeStyle = col.primary;
    ctx.lineWidth = 3;
    ctx.beginPath();
    ctx.arc(233, 233, 228, 0, Math.PI * 2);
    ctx.stroke();

    ctx.fillStyle = "#3ddc84";
    ctx.font = "600 18px monospace";
    ctx.textAlign = "center";
    ctx.fillText("CHG 94%  4.12V", 233, 52);

    ctx.fillStyle = "#eef4ff";
    ctx.font = "700 22px sans-serif";
    ctx.fillText(this.menuPage === "debug" ? "HW DEBUG & I2C" : "EYES SETTINGS", 233, 92);

    const drawBtn = (x, y, w, h, label, active) => {
      ctx.fillStyle = active ? col.primary : "#1a212e";
      ctx.strokeStyle = active ? "#fff" : "#3a4b68";
      ctx.lineWidth = 2;
      ctx.beginPath();
      ctx.roundRect(x, y, w, h, 14);
      ctx.fill();
      ctx.stroke();
      ctx.fillStyle = active ? "#080a0f" : "#eef4ff";
      ctx.font = "700 17px sans-serif";
      ctx.fillText(label, x + w / 2, y + h / 2 + 6);
    };

    if (this.menuPage === "main") {
      drawBtn(64, 126, 108, 48, "Grinch", this.character === 0);
      drawBtn(179, 126, 108, 48, "Pup", this.character === 1);
      drawBtn(294, 126, 108, 48, "Orbit", this.character === 2);

      drawBtn(78, 196, 148, 52, `Emo: ${EMOTIONS[this.emotion].name}`, this.emotionLocked);
      drawBtn(240, 196, 148, 52, "Next Color", false);
      drawBtn(78, 266, 148, 52, this.soundEnabled ? "SFX: ON" : "SFX: OFF", this.soundEnabled);
      drawBtn(240, 266, 148, 52, "I2C Debug", false);
      drawBtn(158, 384, 150, 44, "Close", false);
    } else {
      ctx.font = "600 16px monospace";
      ctx.fillStyle = "#eef4ff";
      ctx.fillText("FPS: 60.0   SD: READY", 233, 130);
      ctx.fillStyle = "#3ddc84";
      ctx.fillText("I2C BUS (7/7 ONLINE)", 233, 164);

      const chips = [
        "0x18 ES8311 DAC",
        "0x20 TCA9554 IO",
        "0x34 AXP2101 PMU",
        "0x40 ES7210 ADC",
        "0x51 PCF85063 RTC",
        "0x5A CST9217 TP",
        "0x6B QMI8658 IMU",
      ];
      chips.forEach((c, i) => {
        const colIdx = i % 2;
        const rowIdx = Math.floor(i / 2);
        const rx = 74 + colIdx * 164;
        const ry = 186 + rowIdx * 42;
        ctx.fillStyle = "#123e22";
        ctx.strokeStyle = "#3ddc84";
        ctx.lineWidth = 1.5;
        ctx.beginPath();
        ctx.roundRect(rx, ry, 154, 32, 8);
        ctx.fill();
        ctx.stroke();
        ctx.fillStyle = "#eef4ff";
        ctx.font = "600 12px monospace";
        ctx.fillText(c, rx + 77, ry + 20);
      });
      drawBtn(158, 384, 150, 44, "< Back", false);
    }
  }
}
