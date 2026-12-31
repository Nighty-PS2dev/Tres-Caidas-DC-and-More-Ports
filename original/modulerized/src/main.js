import { AssetManager } from "./core/AssetManager.js";

const manifestUrl = new URL("./data/art-manifest.json", import.meta.url);
const battlePassUrl = new URL("./data/battle-pass.json", import.meta.url);
const catalogUrl = new URL("./data/catalog.json", import.meta.url);

async function fetchJson(url) {
  const response = await fetch(url);
  if (!response.ok) throw new Error(`${url}: HTTP ${response.status}`);
  return response.json();
}

async function boot() {
  const [manifest, battlePass, catalog] = await Promise.all([
    fetchJson(manifestUrl),
    fetchJson(battlePassUrl),
    fetchJson(catalogUrl),
  ]);

  const assets = new AssetManager(manifest, manifestUrl);
  // These are explicit adapter boundaries, not hidden global game state. The
  // legacy module receives immutable data/URLs before it is evaluated.
  globalThis.__TRES_CAIDAS_ASSETS__ = assets;
  globalThis.__TRES_CAIDAS_ART__ = assets.art;
  globalThis.__TRES_CAIDAS_DATA__ = { battlePass, catalog };
  globalThis.__TRES_CAIDAS_PHASE__ = "2-simulation-audio-progress-input-modes-battle-pass-vendor-geometry-scenarios-characters-animation-particles-presentation-ui-roster-draw-runtime-photos-portraits-loop-battle-pass-view-renderer-app";

  await import("./runtime/legacy.js");
  document.documentElement.dataset.tresCaidas = "v3-phase-2";
}

boot().catch((error) => {
  globalThis.__TRES_CAIDAS_BOOT_ERROR__ = String(error?.stack || error);
  console.error("Tres Caídas V3 could not start:", error);
  const loading = document.getElementById("load");
  if (loading) loading.textContent = "No se pudieron cargar los recursos de Tres Caídas.";
});
