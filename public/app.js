const FACES = { UP: 0, LEFT: 1, FRONT: 2, RIGHT: 3, BACK: 4, DOWN: 5 };
const FACE_COLORS = ["W", "G", "R", "B", "O", "Y"];
const ALL_MOVES = [
  "U", "U'", "U2", "D", "D'", "D2",
  "R", "R'", "R2", "L", "L'", "L2",
  "F", "F'", "F2", "B", "B'", "B2",
];

let cubeState = createSolvedState();
let scrambleHistory = [];
let solutionMoves = [];
let playbackIdx = 0;
let playTimer = null;
let showNet = false;

let rotX = -26;
let rotY = -36;
let isDragging = false;
let dragStartX = 0;
let dragStartY = 0;

const cube3d = document.getElementById("cube3d");
const scene = document.getElementById("scene");
const netWrap = document.getElementById("netWrap");
const netGrid = document.getElementById("netGrid");
const cubeStatusPill = document.getElementById("cubeStatusPill");
const depthSlider = document.getElementById("depthSlider");
const depthValue = document.getElementById("depthValue");
const scrambleDisplay = document.getElementById("scrambleDisplay");
const algoSelect = document.getElementById("algoSelect");
const solveBtn = document.getElementById("solveBtn");
const errorBanner = document.getElementById("errorBanner");
const solutionChips = document.getElementById("solutionChips");
const prevStepBtn = document.getElementById("prevStepBtn");
const playPauseBtn = document.getElementById("playPauseBtn");
const nextStepBtn = document.getElementById("nextStepBtn");
const stepLabel = document.getElementById("stepLabel");
const statTime = document.getElementById("statTime");
const statNodes = document.getElementById("statNodes");
const statMoves = document.getElementById("statMoves");
const statMemory = document.getElementById("statMemory");

function createSolvedState() {
  const arr = [];
  for (let f = 0; f < 6; f += 1) {
    for (let i = 0; i < 9; i += 1) arr.push(FACE_COLORS[f]);
  }
  return arr;
}

function isCubeSolved(state) {
  for (let f = 0; f < 6; f += 1) {
    const c = state[f * 9];
    for (let i = 1; i < 9; i += 1) {
      if (state[f * 9 + i] !== c) return false;
    }
  }
  return true;
}

function rotateFaceCW(s, faceIdx) {
  const base = faceIdx * 9;
  const t = s.slice(base, base + 9);
  s[base + 0] = t[6]; s[base + 1] = t[3]; s[base + 2] = t[0];
  s[base + 3] = t[7]; s[base + 4] = t[4]; s[base + 5] = t[1];
  s[base + 6] = t[8]; s[base + 7] = t[5]; s[base + 8] = t[2];
}

// Mirrors RubiksCubeBitboard C++ rotations 1-to-1
function applySingleTurn(s, face) {
  const { UP, LEFT, FRONT, RIGHT, BACK, DOWN } = FACES;
  if (face === "U") {
    rotateFaceCW(s, UP);
    const t = [s[FRONT * 9 + 0], s[FRONT * 9 + 1], s[FRONT * 9 + 2]];
    for (let i = 0; i < 3; i += 1) s[FRONT * 9 + i] = s[RIGHT * 9 + i];
    for (let i = 0; i < 3; i += 1) s[RIGHT * 9 + i] = s[BACK * 9 + i];
    for (let i = 0; i < 3; i += 1) s[BACK * 9 + i] = s[LEFT * 9 + i];
    for (let i = 0; i < 3; i += 1) s[LEFT * 9 + i] = t[i];
  } else if (face === "D") {
    rotateFaceCW(s, DOWN);
    const t = [s[FRONT * 9 + 6], s[FRONT * 9 + 7], s[FRONT * 9 + 8]];
    for (let i = 0; i < 3; i += 1) s[FRONT * 9 + 6 + i] = s[LEFT * 9 + 6 + i];
    for (let i = 0; i < 3; i += 1) s[LEFT * 9 + 6 + i] = s[BACK * 9 + 6 + i];
    for (let i = 0; i < 3; i += 1) s[BACK * 9 + 6 + i] = s[RIGHT * 9 + 6 + i];
    for (let i = 0; i < 3; i += 1) s[RIGHT * 9 + 6 + i] = t[i];
  } else if (face === "R") {
    rotateFaceCW(s, RIGHT);
    const t = [s[UP * 9 + 2], s[UP * 9 + 5], s[UP * 9 + 8]];
    s[UP * 9 + 2] = s[FRONT * 9 + 2]; s[UP * 9 + 5] = s[FRONT * 9 + 5]; s[UP * 9 + 8] = s[FRONT * 9 + 8];
    s[FRONT * 9 + 2] = s[DOWN * 9 + 2]; s[FRONT * 9 + 5] = s[DOWN * 9 + 5]; s[FRONT * 9 + 8] = s[DOWN * 9 + 8];
    s[DOWN * 9 + 2] = s[BACK * 9 + 6]; s[DOWN * 9 + 5] = s[BACK * 9 + 3]; s[DOWN * 9 + 8] = s[BACK * 9 + 0];
    s[BACK * 9 + 6] = t[0]; s[BACK * 9 + 3] = t[1]; s[BACK * 9 + 0] = t[2];
  } else if (face === "L") {
    rotateFaceCW(s, LEFT);
    const t = [s[UP * 9 + 0], s[UP * 9 + 3], s[UP * 9 + 6]];
    s[UP * 9 + 0] = s[BACK * 9 + 8]; s[UP * 9 + 3] = s[BACK * 9 + 5]; s[UP * 9 + 6] = s[BACK * 9 + 2];
    s[BACK * 9 + 8] = s[DOWN * 9 + 0]; s[BACK * 9 + 5] = s[DOWN * 9 + 3]; s[BACK * 9 + 2] = s[DOWN * 9 + 6];
    s[DOWN * 9 + 0] = s[FRONT * 9 + 0]; s[DOWN * 9 + 3] = s[FRONT * 9 + 3]; s[DOWN * 9 + 6] = s[FRONT * 9 + 6];
    s[FRONT * 9 + 0] = t[0]; s[FRONT * 9 + 3] = t[1]; s[FRONT * 9 + 6] = t[2];
  } else if (face === "F") {
    rotateFaceCW(s, FRONT);
    const t = [s[UP * 9 + 6], s[UP * 9 + 7], s[UP * 9 + 8]];
    s[UP * 9 + 6] = s[LEFT * 9 + 8]; s[UP * 9 + 7] = s[LEFT * 9 + 5]; s[UP * 9 + 8] = s[LEFT * 9 + 2];
    s[LEFT * 9 + 8] = s[DOWN * 9 + 2]; s[LEFT * 9 + 5] = s[DOWN * 9 + 1]; s[LEFT * 9 + 2] = s[DOWN * 9 + 0];
    s[DOWN * 9 + 2] = s[RIGHT * 9 + 0]; s[DOWN * 9 + 1] = s[RIGHT * 9 + 3]; s[DOWN * 9 + 0] = s[RIGHT * 9 + 6];
    s[RIGHT * 9 + 0] = t[0]; s[RIGHT * 9 + 3] = t[1]; s[RIGHT * 9 + 6] = t[2];
  } else if (face === "B") {
    rotateFaceCW(s, BACK);
    const t = [s[UP * 9 + 0], s[UP * 9 + 1], s[UP * 9 + 2]];
    s[UP * 9 + 0] = s[RIGHT * 9 + 2]; s[UP * 9 + 1] = s[RIGHT * 9 + 5]; s[UP * 9 + 2] = s[RIGHT * 9 + 8];
    s[RIGHT * 9 + 2] = s[DOWN * 9 + 8]; s[RIGHT * 9 + 5] = s[DOWN * 9 + 7]; s[RIGHT * 9 + 8] = s[DOWN * 9 + 6];
    s[DOWN * 9 + 8] = s[LEFT * 9 + 6]; s[DOWN * 9 + 7] = s[LEFT * 9 + 3]; s[DOWN * 9 + 6] = s[LEFT * 9 + 0];
    s[LEFT * 9 + 6] = t[0]; s[LEFT * 9 + 3] = t[1]; s[LEFT * 9 + 0] = t[2];
  }
}

function applyMove(state, move) {
  const next = state.slice();
  const face = move[0];
  const reps = move.endsWith("2") ? 2 : move.endsWith("'") ? 3 : 1;
  for (let i = 0; i < reps; i += 1) applySingleTurn(next, face);
  return next;
}

function invertMove(move) {
  if (move.endsWith("2")) return move;
  if (move.endsWith("'")) return move[0];
  return `${move[0]}'`;
}

function buildNetDom() {
  const layout = [
    [FACES.UP, 2, 1],
    [FACES.LEFT, 1, 2],
    [FACES.FRONT, 2, 2],
    [FACES.RIGHT, 3, 2],
    [FACES.BACK, 4, 2],
    [FACES.DOWN, 2, 3],
  ];
  netGrid.innerHTML = "";
  for (const [faceIdx, col, row] of layout) {
    const faceEl = document.createElement("div");
    faceEl.className = "net-face";
    faceEl.dataset.netFace = String(faceIdx);
    faceEl.style.gridColumn = String(col);
    faceEl.style.gridRow = String(row);
    for (let i = 0; i < 9; i += 1) {
      const st = document.createElement("div");
      st.className = "sticker";
      faceEl.appendChild(st);
    }
    netGrid.appendChild(faceEl);
  }
}

function init3DFaces() {
  cube3d.querySelectorAll(".face").forEach((faceEl) => {
    faceEl.innerHTML = "";
    for (let i = 0; i < 9; i += 1) {
      const st = document.createElement("div");
      st.className = "sticker";
      faceEl.appendChild(st);
    }
  });
}

function renderCube() {
  cube3d.style.transform = `rotateX(${rotX}deg) rotateY(${rotY}deg)`;

  cube3d.querySelectorAll(".face").forEach((faceEl) => {
    const f = Number(faceEl.dataset.face);
    const stickers = faceEl.children;
    for (let i = 0; i < 9; i += 1) {
      stickers[i].className = `sticker sticker-${cubeState[f * 9 + i]}`;
    }
  });

  netGrid.querySelectorAll(".net-face").forEach((faceEl) => {
    const f = Number(faceEl.dataset.netFace);
    const stickers = faceEl.children;
    for (let i = 0; i < 9; i += 1) {
      stickers[i].className = `sticker sticker-${cubeState[f * 9 + i]}`;
    }
  });

  const solved = isCubeSolved(cubeState);
  cubeStatusPill.textContent = solved ? "Solved" : "Scrambled";
  cubeStatusPill.classList.toggle("scrambled", !solved);
  scrambleDisplay.textContent = scrambleHistory.length ? scrambleHistory.join(" ") : "(none)";
}

function renderSolutionPlayback() {
  const total = solutionMoves.length;
  stepLabel.textContent = `Step ${playbackIdx} / ${total}`;
  prevStepBtn.disabled = total === 0 || playbackIdx === 0;
  nextStepBtn.disabled = total === 0 || playbackIdx >= total;
  playPauseBtn.disabled = total === 0;
  playPauseBtn.textContent = playTimer ? "Pause" : playbackIdx >= total && total > 0 ? "Replay" : "Play Solution";

  if (!total) {
    solutionChips.textContent = "Run Solve to compute optimal moves from the C++ binary.";
    return;
  }

  solutionChips.innerHTML = "";
  solutionMoves.forEach((move, idx) => {
    const chip = document.createElement("span");
    chip.className = "sol-chip";
    if (idx < playbackIdx) chip.classList.add("done");
    else if (idx === playbackIdx) chip.classList.add("active");
    chip.textContent = move;
    solutionChips.appendChild(chip);
  });
}

function stopPlayback() {
  if (playTimer) {
    clearInterval(playTimer);
    playTimer = null;
  }
  renderSolutionPlayback();
}

function clearSolution() {
  stopPlayback();
  solutionMoves = [];
  playbackIdx = 0;
  renderSolutionPlayback();
}

function doManualMove(move) {
  stopPlayback();
  if (solutionMoves.length) clearSolution();
  cubeState = applyMove(cubeState, move);
  scrambleHistory.push(move);
  if (isCubeSolved(cubeState)) {
    scrambleHistory = [];
  }
  renderCube();
}

function buildKeypad() {
  const pad = document.getElementById("moveKeypad");
  for (const m of ALL_MOVES) {
    const btn = document.createElement("button");
    btn.type = "button";
    btn.className = "move-btn";
    btn.textContent = m;
    btn.onclick = () => doManualMove(m);
    pad.appendChild(btn);
  }
}

depthSlider.addEventListener("input", () => {
  depthValue.textContent = depthSlider.value;
});

document.getElementById("scrambleBtn").addEventListener("click", async () => {
  stopPlayback();
  clearSolution();
  errorBanner.classList.add("hidden");

  const depth = Number(depthSlider.value);
  const res = await fetch("/api/scramble", {
    method: "POST",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify({ depth }),
  });
  const data = await res.json();
  cubeState = createSolvedState();
  scrambleHistory = data.scramble_moves || [];
  for (const m of scrambleHistory) {
    cubeState = applyMove(cubeState, m);
  }
  renderCube();
});

solveBtn.addEventListener("click", async () => {
  stopPlayback();
  errorBanner.classList.add("hidden");

  if (!scrambleHistory.length || isCubeSolved(cubeState)) {
    solutionMoves = [];
    playbackIdx = 0;
    statTime.textContent = "0.00 ms";
    statNodes.textContent = "1";
    statMoves.textContent = "0";
    renderSolutionPlayback();
    return;
  }

  solveBtn.disabled = true;
  solveBtn.textContent = "Solving...";

  try {
    const res = await fetch("/api/solve", {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({
        algorithm: algoSelect.value,
        scramble: scrambleHistory,
      }),
    });
    const data = await res.json();

    if (!res.ok || !data.solved) {
      errorBanner.textContent = data.error || "Could not solve within depth limits.";
      errorBanner.classList.remove("hidden");
      return;
    }

    if (data.scrambled_state && data.scrambled_state.length === 54) {
      cubeState = data.scrambled_state.split("");
    }
    solutionMoves = data.solution_moves || [];
    playbackIdx = 0;

    statTime.textContent = `${Number(data.elapsed_ms).toFixed(2)} ms`;
    statNodes.textContent = Number(data.nodes_explored).toLocaleString();
    statMoves.textContent = String(data.move_count);
    statMemory.textContent = `${data.bitboard_bytes} B vs ${data.array_bytes} B`;

    renderCube();
    renderSolutionPlayback();
  } catch (err) {
    errorBanner.textContent = err.message || "Request failed.";
    errorBanner.classList.remove("hidden");
  } finally {
    solveBtn.disabled = false;
    solveBtn.textContent = "Solve Cube";
  }
});

nextStepBtn.addEventListener("click", () => {
  stopPlayback();
  if (playbackIdx < solutionMoves.length) {
    cubeState = applyMove(cubeState, solutionMoves[playbackIdx]);
    playbackIdx += 1;
    renderCube();
    renderSolutionPlayback();
  }
});

prevStepBtn.addEventListener("click", () => {
  stopPlayback();
  if (playbackIdx > 0) {
    playbackIdx -= 1;
    cubeState = applyMove(cubeState, invertMove(solutionMoves[playbackIdx]));
    renderCube();
    renderSolutionPlayback();
  }
});

playPauseBtn.addEventListener("click", () => {
  if (playTimer) {
    stopPlayback();
    return;
  }
  if (playbackIdx >= solutionMoves.length) {
    // Replay from scrambled state
    while (playbackIdx > 0) {
      playbackIdx -= 1;
      cubeState = applyMove(cubeState, invertMove(solutionMoves[playbackIdx]));
    }
    renderCube();
    renderSolutionPlayback();
  }

  playTimer = setInterval(() => {
    if (playbackIdx >= solutionMoves.length) {
      stopPlayback();
      return;
    }
    cubeState = applyMove(cubeState, solutionMoves[playbackIdx]);
    playbackIdx += 1;
    renderCube();
    renderSolutionPlayback();
  }, 420);
  renderSolutionPlayback();
});

document.getElementById("resetCubeBtn").addEventListener("click", () => {
  clearSolution();
  scrambleHistory = [];
  cubeState = createSolvedState();
  errorBanner.classList.add("hidden");
  renderCube();
});

document.getElementById("resetViewBtn").addEventListener("click", () => {
  rotX = -26;
  rotY = -36;
  renderCube();
});

document.getElementById("toggleViewBtn").addEventListener("click", (e) => {
  showNet = !showNet;
  scene.classList.toggle("hidden", showNet);
  netWrap.classList.toggle("hidden", !showNet);
  e.target.textContent = showNet ? "Show 3D Cube" : "Show 2D Net";
});

// 3D Orbit Pointer Drag
scene.addEventListener("pointerdown", (e) => {
  isDragging = true;
  dragStartX = e.clientX;
  dragStartY = e.clientY;
});

window.addEventListener("pointermove", (e) => {
  if (!isDragging) return;
  const dx = e.clientX - dragStartX;
  const dy = e.clientY - dragStartY;
  dragStartX = e.clientX;
  dragStartY = e.clientY;
  rotY += dx * 0.6;
  rotX = Math.max(-85, Math.min(85, rotX - dy * 0.6));
  cube3d.style.transform = `rotateX(${rotX}deg) rotateY(${rotY}deg)`;
});

window.addEventListener("pointerup", () => {
  isDragging = false;
});

init3DFaces();
buildNetDom();
buildKeypad();
renderCube();
renderSolutionPlayback();
