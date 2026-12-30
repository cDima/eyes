/**
 * EYES 466x466 Round AMOLED Live Simulator (Phase 2)
 * Faithfully mirrors /firmware/src/eye_engine.cpp, utility_modes.cpp & menu_ui.cpp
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
  { id: 3, key: "avocado", name: "Avocado Pit", defaultColor: 5 },
  { id: 4, key: "neko",    name: "Neko Cat",    defaultColor: 1 },
  { id: 5, key: "bloub",   name: "Bloub",       defaultColor: 5 },
];

export const EMOTIONS = [
  { id: 0, name: "Idle" },
  { id: 1, name: "Happy" },
  { id: 2, name: "Smug" },
  { id: 3, name: "Angry" },
  { id: 4, name: "Dizzy" },
  { id: 5, name: "Sleepy" },
  { id: 6, name: "Surprised" },
  { id: 7, name: "Peek" },
];

const GRINCHY_ANSWERS = [
  "NOT A CHANCE",
  "FINE... YES",
  "ASK THE PUP",
  "SOUNDS EVIL!",
  "HARD PASS.",
  "DO IT. NOW.",
  "MAYBE LATER",
  "NOPE. NAP.",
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

    // Phase 2 screen modes: "eyes" | "menu" | "debug" | "utility" | "oracle"
    this.screenMode = "eyes";
    this.utilityTab = "clock"; // "clock" | "pomo"
    this.clockDimmed = false;
    this.pomoRunning = false;
    this.pomoIsBreak = false;
    this.pomoRemainSec = 25 * 60;
    this.pomoLastTick = performance.now();

    this.oracleMode = "8ball"; // "8ball" | "d6" | "d20"
    this.oracleRolling = false;
    this.oracleEndMs = 0;
    this.oracleResult = null;

    this.musicGroove = false;
    this.grooveLevel = 0;
    this.particles = [];

    // Phase 4: Glass Firefly Chaser & Tamagotchi Mini-Care stats
    this.fireflyActive = false;
    this.fireflyX = 233;
    this.fireflyY = 120;
    this.fireflyT = 0;
    this.fireflyUntil = 0;
    this.petFood = 85;
    this.petJoy = 90;
    this.petEnergy = 88;
    this.careFeedback = "";
    this.careHeartUntil = 0;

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

  spawnParticles() {
    this.particles = [];
    for (let i = 0; i < 24; i++) {
      const ang = (i / 24) * Math.PI * 2 + (Math.random() - 0.5) * 0.5;
      const spd = 65 + Math.random() * 115;
      this.particles.push({
        x: 233 + (Math.random() - 0.5) * 110,
        y: 233 + (Math.random() - 0.5) * 110,
        vx: Math.cos(ang) * spd,
        vy: Math.sin(ang) * spd - 45,
        life: 0.75 + Math.random() * 0.25,
        size: 4 + Math.random() * 5,
      });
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
    this.screenMode = "eyes";
    this.emotion = id;
    this.emotionLocked = lock;
    this.emotionUntil = lock ? 0 : performance.now() + 3400;
    if (id === 4) {
      this.spawnParticles();
      this._playTone(640, 220, 0.32);
    } else if (id === 7) {
      this._playTone(250, 195, 0.14);
    } else if (id === 1) {
      this._playTone(580, 1080, 0.14);
    } else {
      this._playTone(500, 660, 0.07);
    }
    this.onStateChange(this.getState());
  }

  triggerShake() {
    if (this.screenMode === "oracle") {
      this.rollOracle();
      return;
    }
    this.screenMode = "eyes";
    this.setEmotion(4, false);
  }

  triggerDeskKnock() {
    this.screenMode = "eyes";
    this.setEmotion(7, false);
  }

  triggerMicClap() {
    this.screenMode = "eyes";
    this.emotion = 6;
    this.emotionLocked = false;
    this.emotionUntil = performance.now() + 1200;
    this._playTone(760, 1280, 0.07);
    this.onStateChange(this.getState());
  }

  toggleGroove() {
    this.musicGroove = !this.musicGroove;
    this._playTone(this.musicGroove ? 520 : 380, this.musicGroove ? 780 : 280, 0.08);
    this.onStateChange(this.getState());
  }

  triggerFirefly() {
    this.screenMode = "eyes";
    this.emotion = 0;
    this.emotionLocked = false;
    this.fireflyActive = true;
    this.fireflyT = Math.random() * Math.PI * 2;
    this.fireflyUntil = performance.now() + 9500;
    this._playTone(920, 1420, 0.09);
    this.onStateChange(this.getState());
  }

  openUtility(tab = null) {
    if (tab) this.utilityTab = tab;
    this.screenMode = this.screenMode === "utility" && !tab ? "eyes" : "utility";
    this._playTone(820, 1040, 0.05);
    this.onStateChange(this.getState());
  }

  openOracle() {
    this.screenMode = "oracle";
    this.rollOracle();
  }

  rollOracle() {
    this.oracleRolling = true;
    this.oracleEndMs = performance.now() + 650;
    this._playTone(460, 960, 0.14);
    this.onStateChange(this.getState());
  }

  toggleMenu(page = "menu") {
    this.screenMode = this.screenMode === page ? "eyes" : page;
    this._playTone(900, 1180, 0.04);
    this.onStateChange(this.getState());
  }

  getState() {
    return {
      character: this.character,
      colorId: this.colorId,
      emotion: this.emotion,
      emotionLocked: this.emotionLocked,
      screenMode: this.screenMode,
      utilityTab: this.utilityTab,
      musicGroove: this.musicGroove,
    };
  }

  _canvasCoords(ev) {
    const rect = this.canvas.getBoundingClientRect();
    return {
      x: ((ev.clientX - rect.left) / rect.width) * 466,
      y: ((ev.clientY - rect.top) / rect.height) * 466,
    };
  }

  _bindEvents() {
    this.canvas.addEventListener("pointerdown", (ev) => {
      this.pointerDown = true;
      const { x, y } = this._canvasCoords(ev);
      if (this.screenMode === "menu" || this.screenMode === "debug") {
        this._handleMenuClick(x, y);
        return;
      }
      if (this.screenMode === "utility") {
        this._handleUtilityClick(x, y);
        return;
      }
      if (this.screenMode === "oracle") {
        this._handleOracleClick(x, y);
        return;
      }

      this.targetGazeX = Math.max(-1, Math.min(1, (x - 233) / 145));
      this.targetGazeY = Math.max(-1, Math.min(1, (y - 233) / 145));
      const now = performance.now();
      if (now - this.lastTapMs < 320) {
        this.lastTapMs = 0;
        this.toggleMenu("menu");
      } else {
        this.lastTapMs = now;
        if (this.fireflyActive) {
          this.fireflyActive = false;
          this.spawnParticles();
          this.petJoy = Math.min(100, this.petJoy + 6);
          this.setEmotion(1, false);
        } else {
          this.petJoy = Math.min(100, this.petJoy + 2);
          this.setEmotion(1, false);
        }
      }
    });

    this.canvas.addEventListener("pointermove", (ev) => {
      if (!this.pointerDown || this.screenMode !== "eyes") return;
      const { x, y } = this._canvasCoords(ev);
      this.targetGazeX = Math.max(-1, Math.min(1, (x - 233) / 145));
      this.targetGazeY = Math.max(-1, Math.min(1, (y - 233) / 145));
    });

    window.addEventListener("pointerup", () => {
      this.pointerDown = false;
    });
  }

  _handleUtilityClick(x, y) {
    if (y > 376) {
      this.screenMode = "eyes";
      this._playTone(720, 520, 0.05);
    } else if (y >= 122 && y <= 172) {
      if (x < 176) this.utilityTab = "clock";
      else if (x < 290) this.utilityTab = "pomo";
      else this.utilityTab = "care";
      this._playTone(880, 1080, 0.04);
    } else if (this.utilityTab === "clock" && y >= 305 && y <= 365) {
      this.clockDimmed = !this.clockDimmed;
      this._playTone(620, 780, 0.04);
    } else if (this.utilityTab === "pomo" && y >= 305 && y <= 365) {
      if (x < 195) {
        this.pomoRunning = !this.pomoRunning;
        this.pomoLastTick = performance.now();
      } else if (x < 295) {
        this.pomoRunning = false;
        this.pomoRemainSec = this.pomoIsBreak ? 300 : 1500;
      } else {
        this.pomoIsBreak = !this.pomoIsBreak;
        this.pomoRemainSec = this.pomoIsBreak ? 300 : 1500;
      }
      this._playTone(880, 1120, 0.05);
    } else if (this.utilityTab === "care" && y >= 305 && y <= 365) {
      if (x < 178) {
        this.petFood = Math.min(100, this.petFood + 24);
        this.petJoy = Math.min(100, this.petJoy + 8);
        this.careFeedback = "YUM! +FOOD";
      } else if (x < 288) {
        this.petJoy = Math.min(100, this.petJoy + 22);
        this.petEnergy = Math.max(0, this.petEnergy - 8);
        this.careFeedback = "WOO! +JOY";
      } else {
        this.petEnergy = Math.min(100, this.petEnergy + 28);
        this.careFeedback = "COZY! +ENE";
      }
      this.careHeartUntil = performance.now() + 1600;
      this._playTone(580, 1080, 0.12);
    }
    this.onStateChange(this.getState());
  }

  _handleOracleClick(x, y) {
    if (y > 376) {
      this.screenMode = "eyes";
      this._playTone(720, 520, 0.05);
    } else if (y >= 88 && y <= 138) {
      if (x < 178) this.oracleMode = "8ball";
      else if (x < 285) this.oracleMode = "d6";
      else this.oracleMode = "d20";
      this.oracleResult = null;
      this._playTone(820, 1020, 0.04);
    } else {
      this.rollOracle();
    }
    this.onStateChange(this.getState());
  }

  _handleMenuClick(x, y) {
    if (y > 378) {
      this.screenMode = this.screenMode === "debug" ? "menu" : "eyes";
      this.onStateChange(this.getState());
      return;
    }
    if (this.screenMode === "menu") {
      if (y >= 112 && y <= 164) {
        if (x < 175) this.setCharacter(0);
        else if (x < 290) this.setCharacter(1);
        else this.setCharacter(2);
      } else if (y >= 174 && y <= 228) {
        if (x < 233) this.setEmotion((this.emotion + 1) % EMOTIONS.length, true);
        else this.setColor((this.colorId + 1) % EYE_COLORS.length);
      } else if (y >= 238 && y <= 292) {
        if (x < 233) this.openOracle();
        else this.openUtility("clock");
      } else if (y >= 302 && y <= 354) {
        if (x < 233) this.toggleGroove();
        else this.screenMode = "debug";
      }
      this.onStateChange(this.getState());
    }
  }

  _loop(ts) {
    const dt = Math.min(0.05, (ts - this.lastTs) / 1000);
    this.lastTs = ts;
    this.phase += dt * 2.6;
    this.dizzyAngle += dt * 8.6;

    // Pomodoro tick
    if (this.pomoRunning && ts - this.pomoLastTick >= 1000) {
      this.pomoLastTick += 1000;
      if (this.pomoRemainSec > 0) this.pomoRemainSec--;
      if (this.pomoRemainSec === 0) {
        this.pomoIsBreak = !this.pomoIsBreak;
        this.pomoRemainSec = this.pomoIsBreak ? 300 : 1500;
        this._playTone(880, 1175, 0.2);
      }
    }

    // Oracle roll completion
    if (this.oracleRolling && ts >= this.oracleEndMs) {
      this.oracleRolling = false;
      if (this.oracleMode === "8ball") {
        this.oracleResult = GRINCHY_ANSWERS[Math.floor(Math.random() * GRINCHY_ANSWERS.length)];
      } else if (this.oracleMode === "d6") {
        this.oracleResult = String(1 + Math.floor(Math.random() * 6));
      } else {
        this.oracleResult = String(1 + Math.floor(Math.random() * 20));
      }
      this._playTone(580, 1040, 0.12);
    }

    // Simulated music groove beat
    const targetGroove = this.musicGroove ? 0.35 + 0.55 * Math.pow(Math.max(0, Math.sin(this.phase * 3.8)), 2) : 0;
    this.grooveLevel += (targetGroove - this.grooveLevel) * Math.min(1, dt * 12);

    // Update particles
    for (const p of this.particles) {
      if (p.life <= 0) continue;
      p.x += p.vx * dt;
      p.y += p.vy * dt;
      p.vy += 65 * dt;
      p.vx *= 0.985;
      p.life -= dt * 0.28;
    }

    if (!this.emotionLocked && this.emotionUntil > 0 && ts >= this.emotionUntil) {
      this.emotion = this.emotion === 7 ? 5 : 0;
      this.emotionUntil = 0;
      this.onStateChange(this.getState());
    }

    if (this.fireflyActive) {
      this.fireflyT += dt * 1.85;
      this.fireflyX = 233 + Math.sin(this.fireflyT * 1.3) * 142 + Math.cos(this.fireflyT * 2.9) * 28;
      this.fireflyY = 233 + Math.sin(this.fireflyT * 2.1) * 112 - 14;
      if (ts >= this.fireflyUntil || this.emotion === 5 || this.emotion === 4) {
        this.fireflyActive = false;
      } else if (!this.pointerDown) {
        this.targetGazeX = Math.max(-1, Math.min(1, (this.fireflyX - 233) / 135));
        this.targetGazeY = Math.max(-1, Math.min(1, (this.fireflyY - 233) / 135));
      }
    }

    if (!this.pointerDown && !this.fireflyActive && ts >= this.nextSaccade) {
      this.nextSaccade = ts + 1400 + Math.random() * 2400;
      if (this.emotion === 7) {
        this.targetGazeX = this.targetGazeX >= 0 ? -0.75 : 0.75;
        this.targetGazeY = -0.15;
      } else {
        this.targetGazeX = this.emotion === 5 ? 0 : (Math.random() * 2 - 1) * 0.72;
        this.targetGazeY = this.emotion === 5 ? 0.25 : (Math.random() * 2 - 1) * 0.42;
      }
    }

    this.gazeX += (this.targetGazeX - this.gazeX) * Math.min(1, dt * 10);
    this.gazeY += (this.targetGazeY - this.gazeY) * Math.min(1, dt * 10);

    if (this.emotion === 4 || this.emotion === 1 || this.emotion === 7) {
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

    if (this.screenMode === "menu" || this.screenMode === "debug") {
      this._drawMenu(ctx);
    } else if (this.screenMode === "utility") {
      this._drawUtility(ctx);
    } else if (this.screenMode === "oracle") {
      this._drawOracle(ctx);
    } else {
      const col = EYE_COLORS[this.colorId];
      if (this.character === 0) this._drawGrinchy(ctx, col);
      else if (this.character === 1) this._drawPup(ctx, col);
      else if (this.character === 3) this._drawAvocado(ctx, col);
      else if (this.character === 4) this._drawNeko(ctx, col);
      else if (this.character === 5) this._drawBloub(ctx, col);
      else this._drawOrbit(ctx, col);
      this._drawFirefly(ctx);
      this._drawParticles(ctx, col);
      this._drawGrooveBars(ctx, col);
    }
    ctx.restore();
  }

  _drawParticles(ctx, col) {
    for (const p of this.particles) {
      if (p.life <= 0.02) continue;
      const r = Math.max(2, p.size * p.life);
      ctx.save();
      ctx.globalAlpha = Math.min(1, p.life * 1.2);
      if (this.character === 0) {
        ctx.strokeStyle = p.life > 0.45 ? "#ffffff" : col.hi;
        ctx.lineWidth = 2;
        ctx.beginPath();
        ctx.moveTo(p.x - r, p.y); ctx.lineTo(p.x + r, p.y);
        ctx.moveTo(p.x, p.y - r); ctx.lineTo(p.x, p.y + r);
        ctx.moveTo(p.x - r * 0.7, p.y - r * 0.7); ctx.lineTo(p.x + r * 0.7, p.y + r * 0.7);
        ctx.moveTo(p.x - r * 0.7, p.y + r * 0.7); ctx.lineTo(p.x + r * 0.7, p.y - r * 0.7);
        ctx.stroke();
      } else if (this.character === 1) {
        ctx.fillStyle = col.hi;
        ctx.beginPath();
        ctx.moveTo(p.x, p.y - r * 1.3);
        ctx.lineTo(p.x + r * 0.5, p.y);
        ctx.lineTo(p.x, p.y + r * 1.3);
        ctx.lineTo(p.x - r * 0.5, p.y);
        ctx.closePath();
        ctx.fill();
      } else {
        ctx.fillStyle = col.primary;
        ctx.fillRect(p.x - r / 2, p.y - r / 2, r, r);
      }
      ctx.restore();
    }
  }

  _drawGrooveBars(ctx, col) {
    if (this.grooveLevel <= 0.12) return;
    ctx.fillStyle = col.dim;
    for (let i = -2; i <= 2; i++) {
      const h = 6 + this.grooveLevel * (24 - Math.abs(i) * 4);
      ctx.beginPath();
      ctx.roundRect(233 + i * 14 - 3, 418 - h, 6, h, 3);
      ctx.fill();
    }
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
    const gb = Math.abs(Math.sin(this.phase * 4.2)) * -10 * this.grooveLevel;
    const baseY = 233 + Math.sin(this.phase) * 3.5 + gb + (this.emotion === 1 ? -6 : 0);
    const sep = 88;
    const rx = 66 + this.grooveLevel * 5;
    const ry = (this.emotion === 6 ? 62 : 44) + this.grooveLevel * 4;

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

      if (this.emotion === 7 && side === -1) {
        ctx.fillStyle = col.dim;
        ctx.beginPath();
        ctx.roundRect(cx - 52, cy + 4, 104, 8, 4);
        ctx.fill();
        continue;
      }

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

      let browDrop = 16;
      if (this.emotion === 3) browDrop = 34;
      if (this.emotion === 2) browDrop = 26;
      if (this.emotion === 5) browDrop = 38;
      if (this.emotion === 7) browDrop = 30;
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

      // Seamless black OLED lid merges cleanly into the sculpted 3D brow bezel (no double eyebrow!)
      if (this.emotion === 2 || this.emotion === 3 || this.emotion === 7) {
        ctx.fillStyle = "#000";
        ctx.beginPath();
        ctx.ellipse(cx, cy + ry + 16, rx + 8, 28, 0, 0, Math.PI * 2);
        ctx.fill();
      }
    }
    if (this.emotion === 5) this._drawZzz(ctx, col);
  }

  _drawPup(ctx, col) {
    const gb = Math.abs(Math.sin(this.phase * 4.2)) * -12 * this.grooveLevel;
    const bounce = this.emotion === 1 ? -Math.abs(Math.sin(this.phase * 2.4)) * 14 : Math.sin(this.phase) * 3.5 + gb;
    const baseY = 233 + bounce;
    const sep = 88;
    const r = (this.emotion === 6 ? 68 : 62) + this.grooveLevel * 4;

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

      if (this.emotion === 7 && side === -1) {
        ctx.fillStyle = col.dim;
        ctx.beginPath();
        ctx.roundRect(cx - 48, cy + 6, 96, 10, 5);
        ctx.fill();
        continue;
      }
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
      } else if (this.emotion === 7) {
        ctx.fillStyle = "#000";
        ctx.fillRect(cx - r - 4, cy - r - 4, r * 2 + 8, 52);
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
    const gb = Math.abs(Math.sin(this.phase * 4.2)) * -11 * this.grooveLevel;
    const baseY = 233 + Math.sin(this.phase * 1.2) * 4 + gb;
    const sep = 86;

    if (this.emotion === 4) {
      this._drawSpiral(ctx, 233 - sep, baseY, 54, this.dizzyAngle, col);
      this._drawSpiral(ctx, 233 + sep, baseY, 54, -this.dizzyAngle, col);
      return;
    }

    const dx = this.gazeX * 32;
    const dy = this.gazeY * 22;
    let w = 104 + this.grooveLevel * 8;
    let h = 122 + this.grooveLevel * 8;
    if (this.emotion === 6) { w = 114; h = 136; }
    if (this.emotion === 5) h = 38;
    if (this.emotion === 2) h = 74;

    const effH = Math.max(8, h * (1 - this.blink));

    for (const side of [-1, 1]) {
      const cx = 233 + side * sep + dx;
      const cy = baseY + dy;

      if (this.emotion === 7 && side === -1) {
        ctx.fillStyle = col.dim;
        ctx.beginPath();
        ctx.roundRect(cx - w / 2, cy - 5, w, 10, 5);
        ctx.fill();
        continue;
      }
      const lh = this.emotion === 7 ? 54 : effH;
      const rad = Math.min(36, lh / 2);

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
      ctx.roundRect(cx - w / 2, cy - lh / 2, w, lh, rad);
      ctx.fill();
      ctx.shadowBlur = 0;

      if (lh > 32) {
        ctx.fillStyle = col.hi;
        ctx.beginPath();
        ctx.roundRect(cx - w / 2 + 14, cy - lh / 2 + 12, w - 28, 12, 6);
        ctx.fill();
      }
      if (this.emotion === 3) {
        ctx.fillStyle = "#000";
        ctx.beginPath();
        ctx.moveTo(cx - side * (w / 2 + 6), cy - lh / 2 - 4);
        ctx.lineTo(cx + side * (w / 2 + 6), cy - lh / 2 - 4);
        ctx.lineTo(cx - side * (w / 2 + 6), cy + 10);
        ctx.closePath();
        ctx.fill();
      }
    }
    if (this.emotion === 5) this._drawZzz(ctx, col);
  }

  _drawAvocado(ctx, col) {
    // Glossy chestnut-brown avocado pit hugging the 466x466 round AMOLED!
    const grad = ctx.createRadialGradient(175, 165, 25, 233, 233, 230);
    grad.addColorStop(0, "#7c4620");
    grad.addColorStop(0.55, "#4a2710");
    grad.addColorStop(1, "#2b1407");
    ctx.fillStyle = grad;
    ctx.beginPath();
    ctx.arc(233, 233, 228, 0, Math.PI * 2);
    ctx.fill();

    // Glossy pit specular sheen
    ctx.fillStyle = "rgba(255, 220, 185, 0.22)";
    ctx.beginPath();
    ctx.ellipse(135, 122, 42, 18, -0.55, 0, Math.PI * 2);
    ctx.fill();

    const gb = Math.abs(Math.sin(this.phase * 4.4)) * -12 * this.grooveLevel;
    const bounce = this.emotion === 1 ? -Math.abs(Math.sin(this.phase * 2.5)) * 12 : Math.sin(this.phase) * 3.5 + gb;
    const baseY = 227 + bounce;
    const sep = 78;
    const r = this.emotion === 6 ? 52 : 46;

    if (this.emotion === 4) {
      this._drawSpiral(ctx, 233 - sep, baseY, 48, this.dizzyAngle, col);
      this._drawSpiral(ctx, 233 + sep, baseY, 48, -this.dizzyAngle, col);
      return;
    }

    // Rosy kawaii avocado blush cheeks!
    ctx.fillStyle = "rgba(255, 118, 152, 0.78)";
    const blushRx = this.emotion === 1 ? 26 : 20;
    ctx.beginPath(); ctx.ellipse(233 - 122, baseY + 58, blushRx, 13, 0, 0, Math.PI * 2); ctx.fill();
    ctx.beginPath(); ctx.ellipse(233 + 122, baseY + 58, blushRx, 13, 0, 0, Math.PI * 2); ctx.fill();

    const pdx = this.gazeX * 18;
    const pdy = this.gazeY * 14;

    for (const side of [-1, 1]) {
      const cx = 233 + side * sep;
      const cy = baseY;

      if (this.emotion === 7 && side === -1) {
        ctx.fillStyle = "#120804";
        ctx.beginPath(); ctx.roundRect(cx - 38, cy + 4, 76, 8, 4); ctx.fill();
        continue;
      }
      if (this.emotion === 1) {
        ctx.strokeStyle = "#120804";
        ctx.lineWidth = 11;
        ctx.lineCap = "round";
        ctx.beginPath();
        ctx.arc(cx, cy + 12, 34, Math.PI * 1.12, Math.PI * 1.88);
        ctx.stroke();
        continue;
      }

      // Glossy kawaii dark pit eyes with bright starry catchlights
      ctx.fillStyle = "#0b0502";
      ctx.beginPath(); ctx.arc(cx + pdx * 0.5, cy + pdy * 0.5, r, 0, Math.PI * 2); ctx.fill();

      ctx.fillStyle = col.primary;
      ctx.beginPath(); ctx.arc(cx + pdx - 14, cy + pdy - 14, 13, 0, Math.PI * 2); ctx.fill();
      ctx.fillStyle = col.hi;
      ctx.beginPath(); ctx.arc(cx + pdx + 12, cy + pdy + 12, 6, 0, Math.PI * 2); ctx.fill();

      const blinkH = this.blink * (r * 2 + 12);
      if (blinkH > 0) {
        ctx.fillStyle = "#4a2710";
        ctx.fillRect(cx - r - 8, cy - r - 8, r * 2 + 16, blinkH);
      }
      if (this.emotion === 5) {
        ctx.fillStyle = "#4a2710";
        ctx.fillRect(cx - r - 8, cy - r - 8, r * 2 + 16, r + 12);
      } else if (this.emotion === 7) {
        ctx.fillStyle = "#4a2710";
        ctx.fillRect(cx - r - 8, cy - r - 8, r * 2 + 16, 40);
      } else if (this.emotion === 3) {
        ctx.fillStyle = "#4a2710";
        ctx.beginPath();
        ctx.moveTo(cx - side * (r + 8), cy - r - 6);
        ctx.lineTo(cx + side * (r + 8), cy - r - 6);
        ctx.lineTo(cx - side * (r + 8), cy - 2);
        ctx.closePath();
        ctx.fill();
      } else if (this.emotion === 2) {
        ctx.fillStyle = "#4a2710";
        ctx.fillRect(cx - r - 8, cy - r - 8, r * 2 + 16, 36);
      }
    }

    // Sweet kawaii mouth
    const my = baseY + 62;
    ctx.strokeStyle = "#120804";
    ctx.fillStyle = "#120804";
    ctx.lineWidth = 6;
    ctx.lineCap = "round";
    if (this.emotion === 6) {
      ctx.beginPath(); ctx.arc(233, my + 4, 11, 0, Math.PI * 2); ctx.fill();
    } else if (this.emotion === 3) {
      ctx.beginPath(); ctx.moveTo(214, my + 10); ctx.lineTo(252, my + 10); ctx.stroke();
    } else {
      ctx.beginPath(); ctx.arc(233, my - 2, 16, 0.15 * Math.PI, 0.85 * Math.PI); ctx.stroke();
    }

    if (this.emotion === 5) this._drawZzz(ctx, col);
  }

  _drawNeko(ctx, col) {
    const gb = Math.abs(Math.sin(this.phase * 4.5)) * -12 * this.grooveLevel;
    const baseY = 221 + Math.sin(this.phase * 1.1) * 3.5 + gb;
    const sep = 86;
    const rx = 60 + this.grooveLevel * 5;
    const ry = this.emotion === 6 ? 62 : 52;

    if (this.emotion === 4) {
      this._drawSpiral(ctx, 233 - sep, baseY, 52, this.dizzyAngle, col);
      this._drawSpiral(ctx, 233 + sep, baseY, 52, -this.dizzyAngle, col);
      return;
    }

    const pdx = this.gazeX * 22;
    const pdy = this.gazeY * 14;

    for (const side of [-1, 1]) {
      const cx = 233 + side * sep;
      const cy = baseY;
      if (this.emotion === 7 && side === -1) {
        ctx.fillStyle = col.dim;
        ctx.beginPath(); ctx.roundRect(cx - 46, cy + 4, 92, 8, 4); ctx.fill();
        continue;
      }
      if (this.emotion === 1) {
        ctx.strokeStyle = col.primary;
        ctx.lineWidth = 12;
        ctx.lineCap = "round";
        ctx.beginPath();
        ctx.arc(cx, cy + 16, 42, Math.PI * 1.12, Math.PI * 1.88);
        ctx.stroke();
        continue;
      }

      ctx.shadowColor = col.primary;
      ctx.shadowBlur = 16;
      ctx.fillStyle = col.primary;
      ctx.beginPath(); ctx.ellipse(cx, cy, rx, ry, 0, 0, Math.PI * 2); ctx.fill();
      ctx.shadowBlur = 0;

      // Dynamic feline pupil: wide & playful when chasing firefly/surprised, narrow vertical slit when smug/angry!
      let pRx = this.fireflyActive ? 28 : 16;
      let pRy = this.fireflyActive ? 34 : 38;
      if (this.emotion === 6) { pRx = 32; pRy = 38; }
      else if (this.emotion === 2 || this.emotion === 3) { pRx = 9; pRy = 40; }

      ctx.fillStyle = "#000";
      ctx.beginPath(); ctx.ellipse(cx + pdx, cy + pdy, pRx, pRy, 0, 0, Math.PI * 2); ctx.fill();
      ctx.fillStyle = "#fff";
      ctx.beginPath(); ctx.arc(cx + pdx - 10, cy + pdy - 14, 9, 0, Math.PI * 2); ctx.fill();
      ctx.fillStyle = col.hi;
      ctx.beginPath(); ctx.arc(cx + pdx + 9, cy + pdy + 12, 4, 0, Math.PI * 2); ctx.fill();

      const blinkH = this.blink * (ry * 2 + 12);
      if (blinkH > 0) { ctx.fillStyle = "#000"; ctx.fillRect(cx - rx - 6, cy - ry - 6, rx * 2 + 12, blinkH); }
      if (this.emotion === 5) { ctx.fillStyle = "#000"; ctx.fillRect(cx - rx - 6, cy - ry - 6, rx * 2 + 12, ry + 16); }
      else if (this.emotion === 2 || this.emotion === 7) { ctx.fillStyle = "#000"; ctx.fillRect(cx - rx - 6, cy - ry - 6, rx * 2 + 12, 36); }
      else if (this.emotion === 3) {
        ctx.fillStyle = "#000";
        ctx.beginPath();
        ctx.moveTo(cx - side * (rx + 6), cy - ry - 4);
        ctx.lineTo(cx + side * (rx + 6), cy - ry - 4);
        ctx.lineTo(cx - side * (rx + 6), cy + 2);
        ctx.closePath();
        ctx.fill();
      }
    }

    // Sakura pink triangle nose + ":3" cat mouth + glowing whisker ticks
    const ny = baseY + 66;
    ctx.strokeStyle = col.dim;
    ctx.lineWidth = 4;
    ctx.lineCap = "round";
    ctx.beginPath(); ctx.arc(233 - 14, ny + 12, 14, 0.1 * Math.PI, 0.9 * Math.PI); ctx.stroke();
    ctx.beginPath(); ctx.arc(233 + 14, ny + 12, 14, 0.1 * Math.PI, 0.9 * Math.PI); ctx.stroke();
    ctx.fillStyle = "#ff82aa";
    ctx.beginPath();
    ctx.moveTo(233 - 11, ny - 4); ctx.lineTo(233 + 11, ny - 4); ctx.lineTo(233, ny + 9); ctx.closePath(); ctx.fill();

    for (const side of [-1, 1]) {
      const wx = 233 + side * 124;
      ctx.beginPath(); ctx.moveTo(wx, ny - 4); ctx.lineTo(wx + side * 36, ny - 12); ctx.stroke();
      ctx.beginPath(); ctx.moveTo(wx, ny + 8); ctx.lineTo(wx + side * 38, ny + 10); ctx.stroke();
    }
    if (this.emotion === 5) this._drawZzz(ctx, col);
  }

  _drawBloub(ctx, col) {
    const gb = Math.sin(this.phase * 4.6) * this.grooveLevel * 14;
    const squash = Math.sin(this.phase * 1.4) * 8 + gb;
    const bodyRx = 148 + squash;
    const bodyRy = 136 - squash * 0.7;
    const bx = 233 + this.gazeX * 14;
    const by = 239 + this.gazeY * 10;

    // Orbit ring & satellite dot (Bloub signature!)
    ctx.strokeStyle = col.dim;
    ctx.lineWidth = 2.5;
    ctx.beginPath(); ctx.arc(233, 233, 196, 0, Math.PI * 2); ctx.stroke();
    const orbA = this.phase * 0.9;
    ctx.fillStyle = col.hi;
    ctx.beginPath(); ctx.arc(233 + Math.cos(orbA) * 196, 233 + Math.sin(orbA) * 172, 8, 0, Math.PI * 2); ctx.fill();

    // Luminous morphing organic blob body
    ctx.shadowColor = col.primary;
    ctx.shadowBlur = 18;
    ctx.fillStyle = col.primary;
    ctx.beginPath(); ctx.ellipse(bx, by + 12, bodyRx, bodyRy - 10, 0, 0, Math.PI * 2); ctx.fill();
    ctx.beginPath(); ctx.ellipse(bx, by - 22, bodyRx - 18, bodyRy - 18, 0, 0, Math.PI * 2); ctx.fill();
    ctx.shadowBlur = 0;

    ctx.fillStyle = col.hi;
    ctx.beginPath(); ctx.ellipse(bx - 48, by - 78, 36, 15, -0.45, 0, Math.PI * 2); ctx.fill();

    const fx = bx + this.gazeX * 34;
    const fy = by - 12 + this.gazeY * 22;
    const sep = 54;
    if (this.emotion === 4) {
      this._drawSpiral(ctx, fx - sep, fy, 36, this.dizzyAngle, { primary: "#000", hi: col.dim });
      this._drawSpiral(ctx, fx + sep, fy, 36, -this.dizzyAngle, { primary: "#000", hi: col.dim });
      return;
    }

    const eyeH = this.emotion === 6 ? 58 : (this.emotion === 5 ? 12 : 46);
    const effH = Math.max(6, eyeH * (1 - this.blink));
    for (const side of [-1, 1]) {
      const ex = fx + side * sep;
      const ey = fy;
      if (this.emotion === 7 && side === -1) {
        ctx.fillStyle = "#000";
        ctx.beginPath(); ctx.roundRect(ex - 18, ey - 3, 36, 6, 3); ctx.fill();
        continue;
      }
      if (this.emotion === 1) {
        ctx.strokeStyle = "#000";
        ctx.lineWidth = 8;
        ctx.lineCap = "round";
        ctx.beginPath(); ctx.arc(ex, ey + 8, 20, Math.PI * 1.15, Math.PI * 1.85); ctx.stroke();
        continue;
      }
      ctx.fillStyle = "#000";
      ctx.beginPath(); ctx.roundRect(ex - 15, ey - effH / 2, 30, effH, Math.min(15, effH / 2)); ctx.fill();
      if (effH > 20) {
        ctx.fillStyle = "#fff";
        ctx.beginPath(); ctx.arc(ex - 5, ey - effH / 4, 5, 0, Math.PI * 2); ctx.fill();
      }
    }
    if (this.emotion === 5) this._drawZzz(ctx, col);
  }

  _drawFirefly(ctx) {
    if (!this.fireflyActive) return;
    const fx = this.fireflyX;
    const fy = this.fireflyY;
    const wingY = Math.sin(this.phase * 16) * 5;
    ctx.save();
    ctx.shadowColor = "#e8ff6e";
    ctx.shadowBlur = 18;
    ctx.fillStyle = "rgba(255,255,255,0.85)";
    ctx.beginPath(); ctx.ellipse(fx - 7, fy - 5 + wingY, 7, 3.5, -0.3, 0, Math.PI * 2); ctx.fill();
    ctx.beginPath(); ctx.ellipse(fx + 7, fy - 5 - wingY, 7, 3.5, 0.3, 0, Math.PI * 2); ctx.fill();
    ctx.fillStyle = "#ebff70";
    ctx.beginPath(); ctx.arc(fx, fy, 6, 0, Math.PI * 2); ctx.fill();
    ctx.fillStyle = "#ffffff";
    ctx.beginPath(); ctx.arc(fx, fy, 3, 0, Math.PI * 2); ctx.fill();
    ctx.restore();
  }

  _drawMiniEyes(ctx, cx, cy, col, focusDetermined, happyBreak) {
    for (const side of [-1, 1]) {
      const ex = cx + side * 30;
      const ey = cy + Math.sin(this.phase) * 2;
      if (happyBreak) {
        ctx.fillStyle = col.primary;
        ctx.beginPath(); ctx.arc(ex, ey + 2, 16, 0, Math.PI * 2); ctx.fill();
        ctx.fillStyle = "#000";
        ctx.beginPath(); ctx.arc(ex, ey + 10, 16, 0, Math.PI * 2); ctx.fill();
        continue;
      }
      ctx.fillStyle = col.primary;
      ctx.beginPath();
      ctx.ellipse(ex, ey, 19, 14, 0, 0, Math.PI * 2);
      ctx.fill();
      ctx.fillStyle = "#000";
      ctx.beginPath();
      ctx.arc(ex, ey, 6, 0, Math.PI * 2);
      ctx.fill();
      if (focusDetermined) {
        ctx.fillStyle = "#000";
        ctx.beginPath();
        ctx.moveTo(ex - side * 22, ey - 20);
        ctx.lineTo(ex + side * 22, ey - 20);
        ctx.lineTo(ex - side * 22, ey - 2);
        ctx.closePath();
        ctx.fill();
      }
    }
  }

  _drawUtility(ctx) {
    const col = EYE_COLORS[this.colorId];
    const focusFace = this.utilityTab === "pomo" && this.pomoRunning && !this.pomoIsBreak;
    const breakFace = (this.utilityTab === "pomo" && this.pomoIsBreak) ||
                      (this.utilityTab === "care" && performance.now() < this.careHeartUntil);
    this._drawMiniEyes(ctx, 233, 76, col, focusFace, breakFace);

    const drawBtn = (x, y, w, h, label, active, accent = col.primary) => {
      ctx.fillStyle = active ? accent : "#181f2c";
      ctx.strokeStyle = active ? "#fff" : "#3a4b68";
      ctx.lineWidth = 2;
      ctx.beginPath(); ctx.roundRect(x, y, w, h, 14); ctx.fill(); ctx.stroke();
      ctx.fillStyle = active ? "#080a0f" : "#eef4ff";
      ctx.font = "700 17px sans-serif";
      ctx.textAlign = "center";
      ctx.fillText(label, x + w / 2, y + h / 2 + 6);
    };

    drawBtn(66, 126, 106, 40, "Clock", this.utilityTab === "clock");
    drawBtn(180, 126, 106, 40, "Pomo", this.utilityTab === "pomo");
    drawBtn(294, 126, 106, 40, "Care", this.utilityTab === "care");

    if (this.utilityTab === "clock") {
      ctx.strokeStyle = this.clockDimmed ? "#1e2533" : col.dim;
      ctx.lineWidth = 3;
      ctx.beginPath(); ctx.arc(233, 233, 224, 0, Math.PI * 2); ctx.stroke();

      const now = new Date();
      const hh = String(now.getHours()).padStart(2, "0");
      const mm = String(now.getMinutes()).padStart(2, "0");
      const ss = String(now.getSeconds()).padStart(2, "0");
      const sep = now.getSeconds() % 2 === 0 ? ":" : " ";

      ctx.fillStyle = this.clockDimmed ? col.dim : col.primary;
      ctx.font = "800 76px monospace";
      ctx.textAlign = "center";
      ctx.fillText(`${hh}${sep}${mm}`, 233, 256);

      ctx.fillStyle = "#8a99b5";
      ctx.font = "600 17px monospace";
      ctx.fillText(`:${ss}  PCF85063 RTC NIGHTSTAND`, 233, 290);

      drawBtn(143, 314, 180, 44, this.clockDimmed ? "Brighten" : "Night Dim", this.clockDimmed);
    } else if (this.utilityTab === "pomo") {
      const total = this.pomoIsBreak ? 300 : 1500;
      const frac = this.pomoRemainSec / total;
      const arcCol = this.pomoIsBreak ? "#3ddc84" : col.primary;

      ctx.strokeStyle = "#1a2232";
      ctx.lineWidth = 8;
      ctx.beginPath(); ctx.arc(233, 233, 220, 0, Math.PI * 2); ctx.stroke();
      ctx.strokeStyle = arcCol;
      ctx.beginPath(); ctx.arc(233, 233, 220, -Math.PI / 2, -Math.PI / 2 + frac * Math.PI * 2); ctx.stroke();

      ctx.fillStyle = arcCol;
      ctx.font = "700 18px monospace";
      ctx.textAlign = "center";
      ctx.fillText(this.pomoIsBreak ? "BREAK TIME (5m)" : "FOCUS MODE (25m)", 233, 198);

      const m = String(Math.floor(this.pomoRemainSec / 60)).padStart(2, "0");
      const s = String(this.pomoRemainSec % 60).padStart(2, "0");
      ctx.fillStyle = "#eef4ff";
      ctx.font = "800 68px monospace";
      ctx.fillText(`${m}:${s}`, 233, 272);

      drawBtn(78, 314, 114, 46, this.pomoRunning ? "Pause" : "Start", this.pomoRunning, arcCol);
      drawBtn(200, 314, 92, 46, "Reset", false, arcCol);
      drawBtn(300, 314, 88, 46, "Skip", false, arcCol);
    } else {
      ctx.strokeStyle = col.dim;
      ctx.lineWidth = 3;
      ctx.beginPath(); ctx.arc(233, 233, 224, 0, Math.PI * 2); ctx.stroke();
      const stats = [
        { lbl: "FOOD", val: this.petFood, col: "#84e84c" },
        { lbl: "JOY",  val: this.petJoy,  col: "#ff82af" },
        { lbl: "ENE",  val: this.petEnergy, col: "#40d2ff" },
      ];
      stats.forEach((st, i) => {
        const ry = 188 + i * 38;
        ctx.fillStyle = "#eef4ff";
        ctx.font = "700 15px monospace";
        ctx.textAlign = "left";
        ctx.fillText(st.lbl, 74, ry + 16);
        ctx.fillStyle = "#181f2c";
        ctx.beginPath(); ctx.roundRect(136, ry, 204, 22, 9); ctx.fill();
        ctx.fillStyle = st.col;
        ctx.beginPath(); ctx.roundRect(136, ry, Math.max(8, (st.val / 100) * 204), 22, 9); ctx.fill();
        ctx.fillStyle = "#93a1be";
        ctx.fillText(`${st.val}%`, 348, ry + 16);
      });
      if (performance.now() < this.careHeartUntil && this.careFeedback) {
        ctx.fillStyle = col.hi;
        ctx.font = "700 16px monospace";
        ctx.textAlign = "center";
        ctx.fillText(this.careFeedback, 233, 304);
      }
      drawBtn(74, 314, 98, 46, "Feed", false, "#84e84c");
      drawBtn(184, 314, 98, 46, "Play", false, "#ff82af");
      drawBtn(294, 314, 98, 46, "Nap",  false, "#40d2ff");
    }
    drawBtn(158, 384, 150, 42, "Eyes", false);
  }

  _drawOracle(ctx) {
    const col = EYE_COLORS[this.colorId];
    ctx.strokeStyle = col.primary;
    ctx.lineWidth = 3;
    ctx.beginPath(); ctx.arc(233, 233, 225, 0, Math.PI * 2); ctx.stroke();

    ctx.fillStyle = "#eef4ff";
    ctx.font = "700 20px sans-serif";
    ctx.textAlign = "center";
    ctx.fillText("ORACLE & DICE", 233, 58);

    const drawBtn = (x, y, w, h, label, active) => {
      ctx.fillStyle = active ? col.primary : "#181f2c";
      ctx.strokeStyle = active ? "#fff" : "#3a4b68";
      ctx.lineWidth = 2;
      ctx.beginPath(); ctx.roundRect(x, y, w, h, 14); ctx.fill(); ctx.stroke();
      ctx.fillStyle = active ? "#080a0f" : "#eef4ff";
      ctx.font = "700 16px sans-serif";
      ctx.fillText(label, x + w / 2, y + h / 2 + 6);
    };

    drawBtn(78, 90, 98, 42, "8-Ball", this.oracleMode === "8ball");
    drawBtn(184, 90, 98, 42, "D6", this.oracleMode === "d6");
    drawBtn(290, 90, 98, 42, "D20", this.oracleMode === "d20");

    const wob = this.oracleRolling ? Math.sin(this.phase * 18) * 14 : 0;
    const oy = 256;
    ctx.fillStyle = "#121622";
    ctx.strokeStyle = col.primary;
    ctx.lineWidth = 3;
    ctx.beginPath(); ctx.arc(233 + wob, oy, 94, 0, Math.PI * 2); ctx.fill(); ctx.stroke();

    if (this.oracleMode === "8ball") {
      ctx.fillStyle = "#172a54";
      ctx.beginPath();
      ctx.moveTo(233 + wob, oy - 70);
      ctx.lineTo(233 + wob - 66, oy + 46);
      ctx.lineTo(233 + wob + 66, oy + 46);
      ctx.closePath();
      ctx.fill();
      ctx.stroke();
    }

    if (this.oracleRolling) {
      ctx.fillStyle = col.hi;
      ctx.font = "800 38px monospace";
      ctx.fillText("???", 233 + wob, oy + 14);
    } else if (!this.oracleResult) {
      ctx.fillStyle = "#8a99b5";
      ctx.font = "700 17px monospace";
      ctx.fillText("SHAKE OR TAP", 233, oy + 6);
    } else if (this.oracleMode === "8ball") {
      ctx.fillStyle = col.hi;
      ctx.font = "800 17px monospace";
      ctx.fillText(this.oracleResult, 233, oy + 18);
    } else {
      ctx.fillStyle = col.primary;
      ctx.font = "800 72px monospace";
      ctx.fillText(this.oracleResult, 233, oy + 24);
    }

    drawBtn(158, 384, 150, 42, "Close", false);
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
    ctx.font = "600 17px monospace";
    ctx.textAlign = "center";
    ctx.fillText("CHG 94%  4.12V", 233, 48);

    ctx.fillStyle = "#eef4ff";
    ctx.font = "700 21px sans-serif";
    ctx.fillText(this.screenMode === "debug" ? "HW DEBUG & I2C" : "EYES SETTINGS v2", 233, 86);

    const drawBtn = (x, y, w, h, label, active) => {
      ctx.fillStyle = active ? col.primary : "#1a212e";
      ctx.strokeStyle = active ? "#fff" : "#3a4b68";
      ctx.lineWidth = 2;
      ctx.beginPath(); ctx.roundRect(x, y, w, h, 14); ctx.fill(); ctx.stroke();
      ctx.fillStyle = active ? "#080a0f" : "#eef4ff";
      ctx.font = "700 16px sans-serif";
      ctx.fillText(label, x + w / 2, y + h / 2 + 6);
    };

    if (this.screenMode === "menu") {
      drawBtn(64, 114, 108, 46, "Grinch", this.character === 0);
      drawBtn(179, 114, 108, 46, "Pup", this.character === 1);
      drawBtn(294, 114, 108, 46, "Orbit", this.character === 2);

      drawBtn(78, 174, 148, 48, `Emo: ${EMOTIONS[this.emotion].name}`, this.emotionLocked);
      drawBtn(240, 174, 148, 48, "Next Color", false);
      drawBtn(78, 236, 148, 48, "8-Ball/Dice", false);
      drawBtn(240, 236, 148, 48, "Clock/Pomo", false);
      drawBtn(78, 298, 148, 48, this.musicGroove ? "Mic: GROOVE" : "Mic: READY", this.musicGroove);
      drawBtn(240, 298, 148, 48, "I2C Debug", false);
      drawBtn(158, 384, 150, 42, "Close", false);
    } else {
      ctx.font = "600 15px monospace";
      ctx.fillStyle = "#eef4ff";
      ctx.fillText("FPS:60.0  GYR:0  MIC:OK  SD:OK", 233, 126);
      ctx.fillStyle = "#3ddc84";
      ctx.fillText("I2C BUS (7/7 ONLINE)", 233, 158);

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
        const rx = 74 + (i % 2) * 164;
        const ry = 180 + Math.floor(i / 2) * 42;
        ctx.fillStyle = "#123e22";
        ctx.strokeStyle = "#3ddc84";
        ctx.lineWidth = 1.5;
        ctx.beginPath(); ctx.roundRect(rx, ry, 154, 32, 8); ctx.fill(); ctx.stroke();
        ctx.fillStyle = "#eef4ff";
        ctx.font = "600 12px monospace";
        ctx.fillText(c, rx + 77, ry + 20);
      });
      drawBtn(158, 384, 150, 42, "< Back", false);
    }
  }
}
