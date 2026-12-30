/**
 * EYES Three.js Interactive 3D CAD & Filament Remix Viewer
 * Dynamically loads real generated binary STLs directly from ../cad/exports/stl/
 */

import * as THREE from "three";
import { OrbitControls } from "three/addons/controls/OrbitControls.js";
import { STLLoader } from "three/addons/loaders/STLLoader.js";

export const CONFIG_PRESETS = {
  grinchy_hat: {
    label: "Grinchy + Santa Hat",
    groups: ["core", "grinchy", "grinchy_hat", "dock"],
    excludeIds: ["grinchy_fur_crown"],
    eyeHex: "#B8F520",
  },
  grinchy_crown: {
    label: "Grinchy + Fur Crown",
    groups: ["core", "grinchy", "dock"],
    excludeIds: [],
    eyeHex: "#B8F520",
  },
  pup: {
    label: "Scruffy Pup + Antler",
    groups: ["core", "pup", "dock"],
    excludeIds: [],
    eyeHex: "#F59E20",
  },
  cyber: {
    label: "Cyber Telemetry Shell",
    groups: ["core", "cyber", "dock"],
    excludeIds: [],
    eyeHex: "#30E2FF",
  },
  bare_core: {
    label: "Universal Core Only",
    groups: ["core", "dock"],
    excludeIds: [],
    eyeHex: "#30E2FF",
  },
};

export class CadViewer3D {
  constructor(containerEl, statusEl) {
    this.container = containerEl;
    this.statusEl = statusEl;
    this.manifest = null;
    this.meshes = new Map();
    this.partSpecs = new Map();

    this.activePreset = "grinchy_hat";
    this.explodeFactor = 0.0;
    this.showDock = true;
    this.wireframe = false;
    this.colorOverrides = {
      core: null,
      shell: null,
      accent: null,
    };

    this._initScene();
    this._animate();
  }

  _initScene() {
    const w = this.container.clientWidth || 720;
    const h = this.container.clientHeight || 520;

    this.scene = new THREE.Scene();

    this.camera = new THREE.PerspectiveCamera(36, w / h, 1, 1500);
    this.camera.position.set(115, 78, 175);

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

    // Crisp studio 3-point lighting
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

    // Subtle build-plate floor grid
    const grid = new THREE.GridHelper(240, 24, 0x2a3650, 0x171f30);
    grid.position.y = -60;
    this.scene.add(grid);

    // Simulated glowing AMOLED glass disc mounted inside the Universal Core!
    const screenGeo = new THREE.CircleGeometry(21.9, 64);
    this.screenMat = new THREE.MeshStandardMaterial({
      color: 0x05070a,
      emissive: 0x18250a,
      roughness: 0.12,
      metalness: 0.1,
    });
    this.screenDisc = new THREE.Mesh(screenGeo, this.screenMat);
    this.screenDisc.position.set(0, 0, -1.6);
    this.scene.add(this.screenDisc);

    // Glowing pair of eye pills right on the AMOLED face
    this.eyeGlowMat = new THREE.MeshBasicMaterial({ color: 0xb8f520 });
    this.eyeLeft = new THREE.Mesh(new THREE.CircleGeometry(5.6, 32), this.eyeGlowMat);
    this.eyeRight = new THREE.Mesh(new THREE.CircleGeometry(5.6, 32), this.eyeGlowMat);
    this.eyeLeft.position.set(-8.5, 0.5, -1.4);
    this.eyeRight.position.set(8.5, 0.5, -1.4);
    this.scene.add(this.eyeLeft, this.eyeRight);

    this.rootGroup = new THREE.Group();
    this.scene.add(this.rootGroup);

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
                const mat = new THREE.MeshStandardMaterial({
                  color: new THREE.Color(spec.color),
                  roughness: 0.48,
                  metalness: 0.08,
                });
                const mesh = new THREE.Mesh(geom, mat);
                mesh.name = spec.id;
                const [rx, ry, rz] = spec.assembly_rot_deg.map(THREE.MathUtils.degToRad);
                mesh.rotation.set(rx, ry, rz);
                mesh.position.set(...spec.assembly_pos);
                this.rootGroup.add(mesh);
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

  setExplode(value01) {
    this.explodeFactor = Math.max(0, Math.min(1, value01));
    this.applyState();
  }

  setShowDock(flag) {
    this.showDock = !!flag;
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
    this.camera.position.set(115, 78, 175);
    this.controls.target.set(0, -10, 0);
    this.controls.update();
  }

  applyState() {
    const preset = CONFIG_PRESETS[this.activePreset];
    if (!preset) return;

    this.eyeGlowMat.color.set(preset.eyeHex);

    for (const [id, mesh] of this.meshes.entries()) {
      const spec = this.partSpecs.get(id);
      if (!spec) continue;

      let visible = preset.groups.includes(spec.group) && !preset.excludeIds.includes(id);
      if (spec.group === "dock" && !this.showDock) visible = false;
      mesh.visible = visible;

      // Interpolate assembled -> exploded position
      const [ax, ay, az] = spec.assembly_pos;
      const [ex, ey, ez] = spec.explode_offset;
      mesh.position.set(
        ax + ex * this.explodeFactor,
        ay + ey * this.explodeFactor,
        az + ez * this.explodeFactor
      );

      // Apply filament color overrides cleanly by role
      let targetHex = spec.color;
      if ((spec.group === "core" || spec.group === "dock") && this.colorOverrides.core) {
        targetHex = this.colorOverrides.core;
      } else if (
        (id === "grinchy_shell" || id === "grinchy_fur_crown" || id === "pup_shell" || id.startsWith("pup_ear") || id === "cyber_telemetry_shell") &&
        this.colorOverrides.shell
      ) {
        targetHex = this.colorOverrides.shell;
      } else if ((id === "grinchy_hat_body" || id === "pup_antler_band") && this.colorOverrides.accent) {
        targetHex = this.colorOverrides.accent;
      }

      mesh.material.color.set(targetHex);
      mesh.material.wireframe = this.wireframe;
    }
  }

  _animate() {
    requestAnimationFrame(() => this._animate());
    this.controls.update();
    this.renderer.render(this.scene, this.camera);
  }
}
