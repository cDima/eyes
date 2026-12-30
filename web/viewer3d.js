/**
 * EYES Three.js Interactive 3D CAD & Outfit Remix Viewer (Phase 2)
 * Dynamically loads all 21 watertight binary STLs directly from ../cad/exports/stl/
 * Supports Shell Presets, Base Switcher (Charging Dock / Weeble Rocker / None),
 * Phase 2 Outfit Toggles (Sunglasses, Headphones, Mini Top Hat, Party Hat, Halo Diffuser),
 * Exploded View, Filament Colors, and physical Weeble-Wobble Rocking simulation!
 */

import * as THREE from "three";
import { OrbitControls } from "three/addons/controls/OrbitControls.js";
import { STLLoader } from "three/addons/loaders/STLLoader.js";

export const CONFIG_PRESETS = {
  avocado: {
    label: "Avocado v2 (3D + Yellow Insert + PIP Legs)",
    groups: ["core", "avocado"],
    excludeIds: [],
    eyeHex: "#FFFFFF",
    defaultBase: "none",
  },
  cat: {
    label: "Neko Cat (3D + Pink Ears + Tail)",
    groups: ["core", "cat"],
    excludeIds: [],
    eyeHex: "#F59E20",
    defaultBase: "none",
  },
  grinchy_hat: {
    label: "Grinchy + Santa Hat",
    groups: ["core", "grinchy", "grinchy_hat"],
    excludeIds: ["grinchy_fur_crown"],
    eyeHex: "#B8F520",
    defaultBase: "dock",
  },
  grinchy_crown: {
    label: "Grinchy + Fur Crown",
    groups: ["core", "grinchy"],
    excludeIds: [],
    eyeHex: "#B8F520",
    defaultBase: "dock",
  },
  pup: {
    label: "Scruffy Pup + Antler",
    groups: ["core", "pup"],
    excludeIds: [],
    eyeHex: "#F59E20",
    defaultBase: "dock",
  },
  cyber: {
    label: "Cyber Telemetry",
    groups: ["core", "cyber"],
    excludeIds: [],
    eyeHex: "#30E2FF",
    defaultBase: "dock",
  },
  bare_core: {
    label: "Universal Core Only",
    groups: ["core"],
    excludeIds: [],
    eyeHex: "#30E2FF",
    defaultBase: "dock",
  },
};

export class CadViewer3D {
  constructor(containerEl, statusEl, eyeCanvasEl = null) {
    this.container = containerEl;
    this.statusEl = statusEl;
    this.eyeCanvasEl = eyeCanvasEl;
    this.screenTexture = null;
    this.manifest = null;
    this.meshes = new Map();
    this.partSpecs = new Map();

    this.activePreset = "avocado";
    this.baseMode = "none"; // "dock" | "rocker" | "none"
    this.accessories = {
      acc_sunglasses: false,
      acc_headphones: false,
      acc_top_hat: false,
      acc_party_hat: false,
      acc_diffuser: false,
    };

    this.explodeFactor = 0.0;
    this.wireframe = false;
    this.colorOverrides = { core: null, shell: null, accent: null };

    // Damped Weeble-Wobble rocking & Avocado articulated leg-kick physics
    this.rockAngle = 0;
    this.rockVel = 0;
    this.legKickPhase = 0;
    this.legKickAmp = 0;
    this.legPivots = {};
    this.lastFrameTs = performance.now();

    this._initScene();
    this._animate();
  }

  _initScene() {
    const w = this.container.clientWidth || 720;
    const h = this.container.clientHeight || 520;

    this.scene = new THREE.Scene();

    this.camera = new THREE.PerspectiveCamera(36, w / h, 1, 1500);
    this.camera.position.set(122, 82, 185);

    this.renderer = new THREE.WebGLRenderer({ antialias: true, alpha: true });
    this.renderer.setSize(w, h);
    this.renderer.setPixelRatio(Math.min(window.devicePixelRatio || 1, 2));
    this.renderer.toneMapping = THREE.ACESFilmicToneMapping;
    this.renderer.toneMappingExposure = 1.15;
    this.container.appendChild(this.renderer.domElement);

    this.controls = new OrbitControls(this.camera, this.renderer.domElement);
    this.controls.enableDamping = true;
    this.controls.dampingFactor = 0.07;
    this.controls.target.set(0, -10, 0);

    const hemi = new THREE.HemisphereLight(0xdbe8ff, 0x1b2030, 0.9);
    this.scene.add(hemi);

    const key = new THREE.DirectionalLight(0xffffff, 1.55);
    key.position.set(120, 160, 140);
    this.scene.add(key);

    const rim = new THREE.DirectionalLight(0x6ecbff, 0.75);
    rim.position.set(-140, 80, -120);
    this.scene.add(rim);

    const fill = new THREE.DirectionalLight(0xb8f520, 0.25);
    fill.position.set(0, -80, 120);
    this.scene.add(fill);

    const grid = new THREE.GridHelper(240, 24, 0x2a3650, 0x171f30);
    grid.position.y = -72;
    this.scene.add(grid);

    // Pivot group anchored at bottom contact point so Weeble-Wobble rocks naturally!
    this.rockPivot = new THREE.Group();
    this.rockPivot.position.set(0, -72, 0);
    this.scene.add(this.rockPivot);

    this.rootGroup = new THREE.Group();
    this.rootGroup.position.set(0, 72, 0);
    this.rockPivot.add(this.rootGroup);

    // Live 466x466 AMOLED CanvasTexture overlaid directly on the 3D model's screen glass!
    const screenGeo = new THREE.CircleGeometry(22.1, 64);
    if (this.eyeCanvasEl) {
      this.screenTexture = new THREE.CanvasTexture(this.eyeCanvasEl);
      this.screenTexture.colorSpace = THREE.SRGBColorSpace;
      this.screenTexture.minFilter = THREE.LinearFilter;
      this.screenTexture.magFilter = THREE.LinearFilter;
      this.screenMat = new THREE.MeshBasicMaterial({
        map: this.screenTexture,
        toneMapped: false,
      });
    } else {
      this.screenMat = new THREE.MeshStandardMaterial({
        color: 0x05070a,
        emissive: 0x18250a,
        roughness: 0.12,
        metalness: 0.1,
      });
    }
    // Positioned at Z = -1.75mm (exact physical AMOLED plane right behind the Core's 1.8mm bezel lip)
    this.screenDisc = new THREE.Mesh(screenGeo, this.screenMat);
    this.screenDisc.position.set(0, 0, -1.75);
    this.rootGroup.add(this.screenDisc);

    window.addEventListener("resize", () => this._onResize());
  }

  _onResize() {
    const w = this.container.clientWidth;
    const h = this.container.clientHeight;
    if (!w || !h) return;
    this.camera.aspect = w / h;
    this.camera.updateProjectionMatrix();
    this.renderer.setSize(w, h);
  }

  async loadFromManifest(manifestOrUrl = "../cad/exports/manifest.json") {
    this.statusEl.textContent = "Loading CAD manifest...";
    if (typeof manifestOrUrl === "string") {
      const res = await fetch(manifestOrUrl);
      if (!res.ok) throw new Error(`HTTP ${res.status} loading manifest`);
      this.manifest = await res.json();
    } else {
      this.manifest = manifestOrUrl;
    }

    const loader = new STLLoader();
    let loadedCount = 0;
    const total = this.manifest.parts.length;

    await Promise.all(
      this.manifest.parts.map(
        (spec) =>
          new Promise((resolve) => {
            this.partSpecs.set(spec.id, spec);
            const stlUrl = `../${spec.stl}`;
            loader.load(
              stlUrl,
              (geom) => {
                geom.computeVertexNormals();
                const isDiffuser = spec.group === "acc_diffuser";
                const mat = new THREE.MeshStandardMaterial({
                  color: new THREE.Color(spec.color),
                  roughness: isDiffuser ? 0.25 : 0.48,
                  metalness: 0.08,
                  transparent: isDiffuser,
                  opacity: isDiffuser ? 0.62 : 1.0,
                });
                const mesh = new THREE.Mesh(geom, mat);
                mesh.name = spec.id;
                const [rx, ry, rz] = spec.assembly_rot_deg.map(THREE.MathUtils.degToRad);
                mesh.rotation.set(rx, ry, rz);

                // Mount articulated avocado legs & waving arms inside pivot groups so they swing cleanly!
                if (spec.id === "avocado_leg_left" || spec.id === "avocado_leg_right" || spec.id === "avocado_arm_left" || spec.id === "avocado_arm_right") {
                  const pivot = new THREE.Group();
                  pivot.position.set(...spec.assembly_pos);
                  mesh.position.set(0, 0, 0);
                  pivot.add(mesh);
                  this.rootGroup.add(pivot);
                  this.legPivots[spec.id] = pivot;
                } else {
                  mesh.position.set(...spec.assembly_pos);
                  this.rootGroup.add(mesh);
                }
                this.meshes.set(spec.id, mesh);
                loadedCount++;
                this.statusEl.textContent = `Loaded ${loadedCount}/${total} watertight STLs`;
                resolve();
              },
              undefined,
              (err) => {
                console.error("Failed loading STL:", stlUrl, err);
                resolve();
              }
            );
          })
      )
    );

    this.applyState();
    this.statusEl.textContent = `Ready • ${loadedCount}/${total} STLs loaded (Drag to orbit, scroll to zoom)`;
    return this.manifest;
  }

  setPreset(presetKey) {
    if (!CONFIG_PRESETS[presetKey]) return;
    this.activePreset = presetKey;
    this.applyState();
  }

  setBaseMode(mode) {
    this.baseMode = mode; // "dock" | "rocker" | "none"
    if (mode === "rocker") this.impulseRock();
    this.applyState();
  }

  setAccessory(groupKey, enabled) {
    if (!(groupKey in this.accessories)) return;
    // Keep top-hat & party-hat mutually exclusive so they don't collide on the crown magnet!
    if (enabled && groupKey === "acc_top_hat") this.accessories.acc_party_hat = false;
    if (enabled && groupKey === "acc_party_hat") this.accessories.acc_top_hat = false;
    this.accessories[groupKey] = !!enabled;
    this.applyState();
  }

  impulseRock() {
    this.rockVel = 2.6;
  }

  impulseLegKick() {
    this.legKickAmp = 0.52;
    this.legKickPhase = 0;
  }

  setExplode(value01) {
    this.explodeFactor = Math.max(0, Math.min(1, value01));
    this.applyState();
  }

  setWireframe(flag) {
    this.wireframe = !!flag;
    this.applyState();
  }

  setFilamentColor(slot, hex) {
    this.colorOverrides[slot] = hex;
    this.applyState();
  }

  resetCamera() {
    this.camera.position.set(122, 82, 185);
    this.controls.target.set(0, -10, 0);
    this.controls.update();
  }

  applyState() {
    const preset = CONFIG_PRESETS[this.activePreset];
    if (!preset) return;

    const crownOverride = this.accessories.acc_top_hat || this.accessories.acc_party_hat;

    for (const [id, mesh] of this.meshes.entries()) {
      const spec = this.partSpecs.get(id);
      if (!spec) continue;

      let visible = false;
      if (spec.group === "dock") {
        visible = this.baseMode === "dock";
      } else if (spec.group === "rocker") {
        visible = this.baseMode === "rocker";
      } else if (spec.group in this.accessories) {
        visible = !!this.accessories[spec.group];
      } else {
        visible = preset.groups.includes(spec.group) && !preset.excludeIds.includes(id);
        // Hide preset crown/hat/antler if user puts on Mini Top Hat or Party Hat
        if (crownOverride && (spec.group === "grinchy_hat" || id === "grinchy_fur_crown" || id === "pup_antler_band")) {
          visible = false;
        }
      }
      mesh.visible = visible;

      const [ax, ay, az] = spec.assembly_pos;
      const [ex, ey, ez] = spec.explode_offset;
      if (this.legPivots[id]) {
        this.legPivots[id].visible = visible;
        this.legPivots[id].position.set(
          ax + ex * this.explodeFactor,
          ay + ey * this.explodeFactor,
          az + ez * this.explodeFactor
        );
      } else {
        mesh.position.set(
          ax + ex * this.explodeFactor,
          ay + ey * this.explodeFactor,
          az + ez * this.explodeFactor
        );
      }

      let targetHex = spec.color;
      if ((spec.group === "core" || spec.group === "dock" || spec.group === "rocker") && this.colorOverrides.core) {
        targetHex = this.colorOverrides.core;
      } else if (
        (id === "grinchy_shell" || id === "grinchy_fur_crown" || id === "pup_shell" || id.startsWith("pup_ear") || id === "cyber_telemetry_shell" || id === "avocado_shell" || id === "cat_shell" || id === "cat_tail_stand") &&
        this.colorOverrides.shell
      ) {
        targetHex = this.colorOverrides.shell;
      } else if ((id === "grinchy_hat_body" || id === "pup_antler_band" || id === "acc_headphones_band" || id === "acc_party_hat" || id === "avocado_flesh_insert" || id.startsWith("cat_ear_inlay")) && this.colorOverrides.accent) {
        targetHex = this.colorOverrides.accent;
      }

      mesh.material.color.set(targetHex);
      mesh.material.wireframe = this.wireframe;
    }
  }

  _animate() {
    requestAnimationFrame(() => this._animate());
    const now = performance.now();
    const dt = Math.min(0.05, (now - this.lastFrameTs) / 1000);
    this.lastFrameTs = now;

    // Damped spring pendulum wobble when Rocker Base is tapped
    if (Math.abs(this.rockAngle) > 0.001 || Math.abs(this.rockVel) > 0.001) {
      const k = 28.0;
      const damp = 2.6;
      const acc = -k * this.rockAngle - damp * this.rockVel;
      this.rockVel += acc * dt;
      this.rockAngle += this.rockVel * dt;
      this.rockPivot.rotation.z = this.rockAngle;
    } else {
      this.rockPivot.rotation.z = 0;
    }

    // Articulated Avocado leg kick & waving arm animation!
    if (this.legKickAmp > 0.005) {
      this.legKickPhase += dt * 11.5;
      this.legKickAmp *= Math.pow(0.28, dt);
      const swing = Math.sin(this.legKickPhase) * this.legKickAmp;
      if (this.legPivots.avocado_leg_left)  this.legPivots.avocado_leg_left.rotation.x  =  swing;
      if (this.legPivots.avocado_leg_right) this.legPivots.avocado_leg_right.rotation.x = -swing;
      if (this.legPivots.avocado_arm_left)  this.legPivots.avocado_arm_left.rotation.z  = -swing * 0.85;
      if (this.legPivots.avocado_arm_right) this.legPivots.avocado_arm_right.rotation.z =  swing * 0.85;
    } else {
      if (this.legPivots.avocado_leg_left)  this.legPivots.avocado_leg_left.rotation.x  = 0;
      if (this.legPivots.avocado_leg_right) this.legPivots.avocado_leg_right.rotation.x = 0;
      if (this.legPivots.avocado_arm_left)  this.legPivots.avocado_arm_left.rotation.z  = 0;
      if (this.legPivots.avocado_arm_right) this.legPivots.avocado_arm_right.rotation.z = 0;
    }

    if (this.screenTexture) {
      this.screenTexture.needsUpdate = true;
    }

    this.controls.update();
    this.renderer.render(this.scene, this.camera);
  }
}
