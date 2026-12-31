import assert from "node:assert/strict";
import {
  initializeSimulation,
  Sd,
  at,
  Nt,
  Pe,
  st,
} from "../src/systems/simulation.js";

initializeSimulation();

assert.equal(at.length, 3, "the simulation keeps three player slots");
assert.equal(Nt.length, 91, "the hexagonal tile map is unchanged");
assert.equal(Sd.players, at, "the public namespace exposes the owned player array");
assert.equal(Sd.world, Pe, "the public namespace exposes the owned world state");
assert.equal(st.mode, "rondas");

Sd.setSeed(12345);
const first = [Sd.rnd(), Sd.rnd(), Sd.rnd()];
Sd.setSeed(12345);
const second = [Sd.rnd(), Sd.rnd(), Sd.rnd()];
assert.deepEqual(second, first, "the same seed produces the same sequence");

Sd.configure(
  { mode: "tiempo", goal: 2, respawn: true },
  { ropes: false, wind: 1, rocks: 1 },
);
assert.equal(st.mode, "tiempo");
assert.equal(st.goal, 2);
assert.equal(st.respawn, true);
assert.equal(st.ropes, false);
assert.equal(st.wind, 1);
assert.equal(st.rocks, 1);

Sd.resetMatch();
Sd.resetRound();
assert.equal(Pe.active, false, "resetMatch leaves the world inactive until a round starts");

console.log(JSON.stringify({
  ok: true,
  players: at.length,
  tiles: Nt.length,
  deterministic: true,
  namespaceGetters: Object.keys(Sd).length,
}));
