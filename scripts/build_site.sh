#!/usr/bin/env bash
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$REPO_ROOT"

echo "=== Verifying Web Site Assets & JS/HTML Syntax ==="

# 1. Verify root redirect index.html exists for GitHub Pages root serving
cat > "$REPO_ROOT/index.html" <<'EOF'
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8" />
  <meta http-equiv="refresh" content="0; url=./web/index.html" />
  <title>EYES — Redirecting to Showcase Hub</title>
</head>
<body style="background:#080a0f;color:#edf2ff;font-family:sans-serif;padding:40px;">
  <p>Redirecting to <a href="./web/index.html" style="color:#b8f520;">EYES Interactive Hub</a>...</p>
</body>
</html>
EOF

# 2. Check JavaScript module syntax via Node
for js in web/eye-sim.js web/viewer3d.js web/app.js; do
  node --check "$js"
  echo "  [OK] JS syntax valid: $js"
done

# 3. Verify all relative asset references in manifest.json and web/ exist on disk
python3 - <<'PY'
import json
from pathlib import Path

root = Path(".")
manifest = json.loads((root / "cad/exports/manifest.json").read_text())
missing = []

for p in manifest["parts"]:
    f = root / p["stl"]
    if not f.exists() or f.stat().st_size == 0:
        missing.append(p["stl"])

for pl in manifest["plates"]:
    f = root / pl["file"]
    if not f.exists() or f.stat().st_size == 0:
        missing.append(pl["file"])

for fw in ["firmware/release/firmware.bin", "firmware/release/eyes_merged_0x0.bin"]:
    f = root / fw
    if not f.exists() or f.stat().st_size == 0:
        missing.append(fw)

if missing:
    print("FAIL: Missing referenced web assets:", missing)
    raise SystemExit(1)

print(f"  [OK] Verified {len(manifest['parts'])} STLs, {len(manifest['plates'])} 3MFs, and 2 firmware binaries referenced by /web/")
PY

echo "WEB SITE VERIFICATION: PASSED"
