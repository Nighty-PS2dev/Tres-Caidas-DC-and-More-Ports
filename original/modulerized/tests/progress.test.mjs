import assert from "node:assert/strict";
import { execFileSync } from "node:child_process";
import fs from "node:fs";
import vm from "node:vm";
import { fileURLToPath } from "node:url";

import { __bindings, initializeProgress } from "../src/systems/progress.js";

const root = fileURLToPath(new URL("../", import.meta.url));
const catalog = JSON.parse(fs.readFileSync(new URL("../src/data/catalog.json", import.meta.url), "utf8"));
const dependencies = { Fr: catalog.suits, Or: catalog.celebrations };

function makeStorage() {
  const values = new Map();
  return {
    getItem(key) { return values.has(key) ? values.get(key) : null; },
    setItem(key, value) { values.set(key, String(value)); },
    removeItem(key) { values.delete(key); },
    dump() { return Object.fromEntries(values); },
  };
}

function operations(bindings) {
  return {
    purchase: bindings.Ry([["t", "dona"]], 150),
    equip: bindings.Cm(0, "t", "dona"),
    reward: bindings.Cy(0, 2, 7),
  };
}

// Compare against the preserved phase-1 adapter, not against a rewritten
// model of the game. The commit remains in local Git history.
const original = execFileSync("git", ["show", "946cc51:src/runtime/legacy.js"], {
  cwd: root,
  encoding: "utf8",
});
const start = original.indexOf('var Ey="tres-caidas-perfil"');
const endMarker = "/* =====================================================================\n   BATTLE PASS ENGINE";
const end = original.indexOf(endMarker, start);
assert.ok(start >= 0 && end > start, "the preserved progress block must be found");
const originalBlock = original.slice(start, end);

function runOriginal() {
  const localStorage = makeStorage();
  const events = [];
  const context = vm.createContext({
    localStorage,
    ...dependencies,
    bpBumpQ(...args) { events.push(["bump", ...args]); },
    bpOnMatch(...args) { events.push(["match", ...args]); },
  });
  vm.runInContext(originalBlock, context, { filename: "phase-1-progress.js" });
  const result = operations(context);
  return JSON.parse(JSON.stringify({
    result,
    profile: context.nt,
    storage: localStorage.dump(),
    events,
  }));
}

const expected = runOriginal();
const localStorage = makeStorage();
globalThis.localStorage = localStorage;
const events = [];
const injected = {
  ...dependencies,
  bpBumpQ(...args) { events.push(["bump", ...args]); },
  bpOnMatch(...args) { events.push(["match", ...args]); },
};
initializeProgress(injected);
const result = operations(__bindings);
const actual = JSON.parse(JSON.stringify({
  result,
  profile: __bindings.nt,
  storage: localStorage.dump(),
  events,
}));
assert.deepEqual(actual, expected, "extracted progress must match the preserved adapter");

// Re-initialization reads the same persisted profile, just as a browser reload
// creates a fresh module instance and runs the original initialization block.
initializeProgress(injected);
assert.equal(__bindings.nt.coins, 110);
assert.equal(__bindings.nt.wear.t[0], "dona");
assert.ok(__bindings.nt.own.t.includes("dona"));
assert.ok(localStorage.getItem("tres-caidas-perfil"));

console.log(JSON.stringify({
  ok: true,
  equivalentToPhase1: true,
  purchase: result.purchase,
  equip: result.equip,
  reward: result.reward,
  persistedCoins: __bindings.nt.coins,
  persistedSuit: __bindings.nt.wear.t[0],
}));
