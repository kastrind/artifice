const selections = {
  placementMode: "shape", gridPrecision: "decimeter", reposition: false,
  shape: "rectangle", width: 0.1, height: 0.1, depth: 0.1,
  rotationX: 0, rotationY: 0, rotationZ: 0,
  side: "", front: "", back: "", top: "", bottom: "", left: "", right: "", shaft: "", cubemap: "",
  solid: true, collationHeight: 1, collationWidth: 1, collationDepth: 1,
  compoundModel: "", compoundScale: 1,
  compoundRotationX: 0, compoundRotationY: 0, compoundRotationZ: 0,
  lightType: "directional", presetLight: ""
};
let applyTimer = 0;
const pendingChanges = new Set();
const pendingModeValues = new Map();
const textureRoles = ["front", "back", "top", "bottom", "left", "right", "shaft"];
const shapeTextureRoles = {
  rectangle: ["front"], isoscelesTriangle: ["front"], equilateralTriangle: ["front"], circle: ["front"],
  cube: ["front", "back", "top", "bottom", "left", "right"],
  cuboid: ["front", "back", "top", "bottom", "left", "right"],
  pyramid: ["front", "back", "bottom", "left", "right"],
  triangularPrism: ["front", "back", "bottom", "left", "right"],
  cylinder: ["front", "back", "shaft"]
};
const shapeWheelFields = ["width", "height", "depth", "rotationX", "rotationY", "rotationZ"];
const compoundWheelFields = ["compoundScale", "compoundRotationX", "compoundRotationY", "compoundRotationZ"];
let shapeWheelOption = 0;
let compoundWheelOption = 0;
let targetId = "0";
let targetKind = "";
let targetKey = null;
let placementTextureValues = null;
let placementSolid = true;
let pendingActionId = "";
let actionSequence = 0;
let currentWorkspace = "level";
let currentDocumentPath = "";
let documentKey = null;
let focusedModelId = "";
let focusedShapeId = "";
let editorDisconnected = false;

async function loadJson(path) {
  const response = await fetch(path);
  if (!response.ok) throw new Error("Could not load " + path);
  return response.json();
}

function populateSelect(selectId, values, selectedValue) {
  const select = document.getElementById(selectId);
  select.replaceChildren();
  for (const value of values) {
    const option = document.createElement("option");
    option.value = value;
    option.textContent = value;
    select.append(option);
  }
  if (selectedValue && values.includes(selectedValue)) select.value = selectedValue;
}

async function refreshDocuments() {
  const [levels, models] = await Promise.all([loadJson("/api/levels"), loadJson("/api/model-documents")]);
  const levelSelect = document.getElementById("levelDocument");
  const modelSelect = document.getElementById("modelDocument");
  const previousLevel = levelSelect.value;
  const previousModel = modelSelect.value;
  populateSelect("levelDocument", levels, previousLevel);
  modelSelect.replaceChildren();
  for (const model of models) {
    const option = document.createElement("option");
    option.value = model.file;
    option.textContent = model.name + " (" + model.file + ")";
    option.dataset.modelId = model.id || "";
    modelSelect.append(option);
  }
  if (models.some(model => model.file === previousModel)) modelSelect.value = previousModel;
  updateDocumentControls();
}

function updateDocumentControls() {
  const busy = !!pendingActionId;
  for (const id of ["createLevel", "createModel"]) document.getElementById(id).disabled = busy;
  document.getElementById("loadLevel").disabled = busy || !document.getElementById("levelDocument").value;
  document.getElementById("loadModel").disabled = busy || !document.getElementById("modelDocument").value;
  for (const id of ["saveLevel", "saveLevelAs"]) document.getElementById(id).disabled = busy || currentWorkspace !== "level";
  for (const id of ["saveModel", "saveModelAs"]) document.getElementById(id).disabled = busy || currentWorkspace !== "model";
}

async function loadEditor() {
  document.getElementById("connection").textContent = "Port " + location.port;
  document.title = "Editor WebUI :" + location.port;
  const textures = await loadJson("/api/textures");
  const presets = await loadJson("/api/presets");
  await refreshDocuments();

  for (const role of textureRoles) {
    populateSelect(role + "Select", textures, "");
  }
  populateSelect("presetLight", presets, "");

  const saved = await loadJson("/api/selections");
  if (saved.placementMode) {
    for (const key of Object.keys(selections)) {
      if (saved[key] !== undefined) selections[key] = saved[key];
    }
  } else {
    for (const role of textureRoles) selections[role] = textures[0] || "";
    selections.compoundModel = document.getElementById("modelDocument").value.replace(/\.cmdl$/, "");
  }
  for (const role of textureRoles) {
    if (!textures.includes(selections[role])) selections[role] = textures[0] || "";
  }

  applySavedControls();
  bindControls();
  document.getElementById("status").textContent = "Connected";
  await refreshWheelState(true);
  updateTextureVisibility();
  if (targetId === "0") {
    for (const role of shapeTextureRoles[document.getElementById("shape").value] || []) pendingChanges.add(role);
    scheduleApply();
  }
  setInterval(() => refreshWheelState().catch(() => {
    editorDisconnected = true;
    pendingActionId = "";
    updateDocumentControls();
    document.getElementById("status").textContent = "Disconnected";
  }), 300);
  startTerminal();
}

// Terminal: polls /api/console for engine output.
let consoleCursor = 0;
let terminalClearing = false;
async function pollConsole() {
  const response = await fetch("/api/console?after=" + consoleCursor);
  if (!response.ok) throw new Error("console fetch failed");
  const data = await response.json();
  const output = document.getElementById("terminalOutput");
  if (terminalClearing) {
    output.textContent = "";
    terminalClearing = false;
  }
  if (data.lines.length) {
    const fragment = document.createDocumentFragment();
    for (const line of data.lines) {
      const div = document.createElement("div");
      div.className = "terminal-line";
      div.textContent = line;
      fragment.appendChild(div);
    }
    output.appendChild(fragment);
    while (output.childElementCount > 2000) output.removeChild(output.firstChild);
    if (document.getElementById("terminalFollow").checked) output.scrollTop = output.scrollHeight;
  }
  consoleCursor = data.next;
}
function startTerminal() {
  document.getElementById("terminalClear").addEventListener("click", () => {
    terminalClearing = true;
    consoleCursor = 0;
    document.getElementById("terminalOutput").textContent = "";
  });
  const poll = () => pollConsole().catch(() => {});
  poll();
  setInterval(poll, 500);
}

function setRange(id, value) {
  const input = document.getElementById(id);
  if (Number(value) < Number(input.min)) input.min = value;
  if (Number(value) > Number(input.max)) input.max = value;
  input.value = value;
  const output = document.getElementById(id + "Value");
  if (output) output.textContent = String(Number(Number(value).toFixed(2)));
}

async function refreshWheelState(initializeShape = false) {
  const state = await loadJson("/api/wheel-state");
  if (editorDisconnected) {
    await refreshDocuments();
    editorDisconnected = false;
    focusedModelId = "";
    documentKey = null;
    document.getElementById("status").textContent = "Connected";
  }
  const nextId = String(state.targetToken || "0");
  const nextKind = nextId === "0" ? "" : state.targetKind;
  const nextKey = nextKind + ":" + nextId;
  const targetChanged = nextKey !== targetKey;
  if (targetChanged) {
    clearTimeout(applyTimer);
    pendingChanges.clear();
    if (!targetKind && nextKind) {
      placementTextureValues = Object.fromEntries(textureRoles.map(role => [role, document.getElementById(role + "Select").value]));
      placementSolid = document.getElementById("solid").checked;
    } else if (targetKind && !nextKind && placementTextureValues) {
      for (const role of textureRoles) {
        const select = document.getElementById(role + "Select");
        select.querySelector("[data-current-texture]")?.remove();
        select.value = placementTextureValues[role];
      }
      document.getElementById("solid").checked = placementSolid;
    }
    targetKey = nextKey;
    targetId = nextId;
    targetKind = nextKind;
    document.getElementById("targetStatus").textContent = targetKind ? "Editing " + targetKind + " #" + state.targetId : "Placement";
    document.getElementById("shape").disabled = !!targetKind;
    for (const id of [...shapeWheelFields, "solid", "collationHeight", "collationWidth", "collationDepth", ...textureRoles.map(role => role + "Select"), "lightType", "presetLight"]) {
      document.getElementById(id).disabled = targetKind === "model";
    }
    for (const id of compoundWheelFields) document.getElementById(id).disabled = targetKind === "shape";
  }
  const nextFocusedShapeId = String(state.focusedShapeId || "0");
  const focusedShapeChanged = nextFocusedShapeId !== focusedShapeId;
  focusedShapeId = nextFocusedShapeId;
  if ((targetChanged && targetKind) || (focusedShapeChanged && nextFocusedShapeId !== "0")) {
    if (!pendingChanges.has("solid")) document.getElementById("solid").checked = state.solid;
    textureRoles.forEach((role, index) => {
      if (pendingChanges.has(role)) return;
      const select = document.getElementById(role + "Select");
      select.querySelector("[data-current-texture]")?.remove();
      const name = state.textures[index] || "";
      const option = [...select.options].find(item => item.value.replace(/\.[^/.]+$/, "") === name);
      if (option) select.value = option.value;
      else {
        const current = document.createElement("option");
        current.value = "";
        current.textContent = name ? "Current: " + name : "Current texture";
        current.dataset.currentTexture = "";
        select.prepend(current);
        select.value = "";
      }
    });
  }
  if (pendingActionId && state.actionRequestId === pendingActionId) {
    document.getElementById("status").textContent = state.actionMessage;
    pendingActionId = "";
    if (state.actionSucceeded) {
      await refreshDocuments();
    }
  }
  currentWorkspace = state.workspace || "level";
  currentDocumentPath = state.documentPath || "";
  const nextDocumentKey = currentWorkspace + ":" + currentDocumentPath;
  if (documentKey !== nextDocumentKey) {
    documentKey = nextDocumentKey;
    if (currentWorkspace === "level") {
      document.getElementById("levelName").value = currentDocumentPath.replace(/\.lvl$/, "");
      if (currentDocumentPath) document.getElementById("levelDocument").value = currentDocumentPath;
    } else {
      document.getElementById("modelName").value = state.documentName || "";
      if (currentDocumentPath) document.getElementById("modelDocument").value = currentDocumentPath;
    }
  }
  document.getElementById("documentStatus").textContent = (currentWorkspace === "model" ? "Model: " : "Level: ") + (state.documentName || currentDocumentPath || "Untitled");
  document.getElementById("exitModel").hidden = currentWorkspace !== "model";
  document.querySelector('#placementMode option[value="model"]').disabled = currentWorkspace === "model";
  const nextFocusedModelId = state.mode === "model" ? String(state.focusedCompoundModelId || "0") : "0";
  if (nextFocusedModelId !== focusedModelId) {
    focusedModelId = nextFocusedModelId;
    const modelSelect = document.getElementById("modelDocument");
    let option = [...modelSelect.options].find(item => item.dataset.modelId === nextFocusedModelId);
    if (!option && nextFocusedModelId !== "0") {
      await refreshDocuments();
      option = [...modelSelect.options].find(item => item.dataset.modelId === nextFocusedModelId);
    }
    if (option && !pendingChanges.has("compoundModel")) {
      modelSelect.value = option.value;
      scheduleApply("compoundModel");
    }
  }
  updateDocumentControls();
  if (!targetKind) {
    document.getElementById("targetStatus").textContent = state.mouseCaptured === false ? "No object focused; editing placement settings" : "Placement";
  }
  for (const [id, value] of [["placementMode", state.mode], ["gridPrecision", state.gridPrecision]]) {
    if (!value) continue;
    const pending = pendingModeValues.get(id);
    if (pending && pending.value !== value && Date.now() < pending.expires) continue;
    if (pendingChanges.has(id)) continue;
    pendingModeValues.delete(id);
    document.getElementById(id).value = value;
    selections[id] = value;
  }
  if ((initializeShape || targetChanged || focusedShapeChanged) && state.shape && !pendingChanges.has("shape")) {
    document.getElementById("shape").value = state.shape;
    selections.shape = state.shape;
    updateTextureVisibility();
  }
  else if (targetChanged || focusedShapeChanged) updateTextureVisibility();
  if (!pendingChanges.has("shapeWheelOption")) shapeWheelOption = state.shapeOption;
  if (!pendingChanges.has("compoundWheelOption")) compoundWheelOption = state.compoundOption;
  for (const id of [...shapeWheelFields, ...compoundWheelFields]) {
    document.getElementById(id).closest("label").classList.toggle("wheel-selected",
      (state.mode === "shape" && id === shapeWheelFields[state.shapeOption]) ||
      (state.mode === "model" && id === compoundWheelFields[state.compoundOption]));
  }
  const values = {
    width: state.width, height: state.height, depth: state.depth,
    rotationX: state.shapeRotationX, rotationY: state.shapeRotationY, rotationZ: state.shapeRotationZ,
    compoundScale: state.scale, compoundRotationX: state.rotationX,
    compoundRotationY: state.rotationY, compoundRotationZ: state.rotationZ
  };
  for (const [id, value] of Object.entries(values)) {
    const input = document.getElementById(id);
    if (!pendingChanges.has(id) && !(document.hasFocus() && document.activeElement === input)) {
      setRange(id, value);
    }
  }
}

function applySavedControls() {
  const map = [
    ["placementMode", "placementMode"], ["gridPrecision", "gridPrecision"],
    ["shape", "shape"], ...textureRoles.map(role => [role, role + "Select"]),
    ["lightType", "lightType"], ["presetLight", "presetLight"]
  ];
  for (const [key, id] of map) {
    const element = document.getElementById(id);
    if (element && selections[key] !== undefined) element.value = selections[key];
  }
  if (selections.compoundModel && [...document.getElementById("modelDocument").options].some(option => option.value === selections.compoundModel + ".cmdl")) {
    document.getElementById("modelDocument").value = selections.compoundModel + ".cmdl";
  }
  setRange("width", selections.width);
  setRange("height", selections.height);
  setRange("depth", selections.depth);
  setRange("rotationX", selections.rotationX);
  setRange("rotationY", selections.rotationY);
  setRange("rotationZ", selections.rotationZ);
  setRange("compoundScale", selections.compoundScale);
  setRange("compoundRotationX", selections.compoundRotationX);
  setRange("compoundRotationY", selections.compoundRotationY);
  setRange("compoundRotationZ", selections.compoundRotationZ);
  document.getElementById("solid").checked = selections.solid;
  document.getElementById("reposition").checked = selections.reposition;
  document.getElementById("collationHeight").value = selections.collationHeight;
  document.getElementById("collationWidth").value = selections.collationWidth;
  document.getElementById("collationDepth").value = selections.collationDepth;
  updatePreview();
}

function readControls() {
  selections.placementMode = document.getElementById("placementMode").value;
  selections.gridPrecision = document.getElementById("gridPrecision").value;
  selections.reposition = document.getElementById("reposition").checked;
  selections.shape = document.getElementById("shape").value;
  selections.width = Number(document.getElementById("width").value);
  selections.height = Number(document.getElementById("height").value);
  selections.depth = Number(document.getElementById("depth").value);
  selections.rotationX = Number(document.getElementById("rotationX").value);
  selections.rotationY = Number(document.getElementById("rotationY").value);
  selections.rotationZ = Number(document.getElementById("rotationZ").value);
  for (const role of textureRoles) selections[role] = document.getElementById(role + "Select").value;
  selections.solid = document.getElementById("solid").checked;
  selections.collationHeight = Number(document.getElementById("collationHeight").value);
  selections.collationWidth = Number(document.getElementById("collationWidth").value);
  selections.collationDepth = Number(document.getElementById("collationDepth").value);
  selections.compoundModel = document.getElementById("modelDocument").value.replace(/\.cmdl$/, "");
  selections.compoundScale = Number(document.getElementById("compoundScale").value);
  selections.compoundRotationX = Number(document.getElementById("compoundRotationX").value);
  selections.compoundRotationY = Number(document.getElementById("compoundRotationY").value);
  selections.compoundRotationZ = Number(document.getElementById("compoundRotationZ").value);
  selections.lightType = document.getElementById("lightType").value;
  selections.presetLight = document.getElementById("presetLight").value;
}

function updatePreview() {
  const preview = document.getElementById("texturePreview");
  preview.replaceChildren();
  for (const role of visibleTextureRoles()) {
    const texture = selections[role];
    if (!texture) continue;
    const card = document.createElement("div");
    card.className = "preview-item";
    const image = document.createElement("img");
    image.src = "/assets/textures/" + encodeURIComponent(texture);
    const label = document.createElement("span");
    label.textContent = role + ": " + texture;
    card.append(image, label);
    preview.append(card);
  }
}

function visibleTextureRoles() {
  return shapeTextureRoles[document.getElementById("shape").value] || [];
}

function updateTextureVisibility() {
  const visible = visibleTextureRoles();
  for (const label of document.querySelectorAll("[data-texture-role]")) {
    label.hidden = !visible.includes(label.dataset.textureRole);
  }
  readControls();
  updatePreview();
}

async function applyControls(action, value = "") {
  readControls();
  updatePreview();
  const status = document.getElementById("status");
  status.textContent = "Applying...";
  const body = { ...selections, targetId, shapeWheelOption, compoundWheelOption, changed: [...pendingChanges].join(",") };
  pendingChanges.clear();
  if (action) {
    body.action = action;
    body.value = value;
    pendingActionId = String(Date.now()) + String(++actionSequence % 1000).padStart(3, "0");
    body.requestId = pendingActionId;
    status.textContent = "Working...";
    updateDocumentControls();
  }
  try {
    const response = await fetch("/api/selections", {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify(body)
    });
    if (!response.ok) {
      pendingActionId = "";
      updateDocumentControls();
      status.textContent = "Apply failed";
    } else if (!action && !pendingActionId) status.textContent = "Sent";
  } catch (error) {
    pendingActionId = "";
    updateDocumentControls();
    status.textContent = "Connection failed";
  }
}

function scheduleApply(field, action) {
  if (field) pendingChanges.add(field);
  clearTimeout(applyTimer);
  applyTimer = setTimeout(() => applyControls(action), 150);
}

function bindControls() {
  for (const element of document.querySelectorAll("select, input[type=checkbox], input[type=number]")) {
    element.addEventListener("change", () => {
      if (element.id === "levelDocument" || element.id === "modelDocument") {
        updateDocumentControls();
        if (element.id === "modelDocument" && currentWorkspace === "level") scheduleApply("compoundModel");
        return;
      }
      if (["placementMode", "gridPrecision"].includes(element.id)) {
        pendingModeValues.set(element.id, { value: element.value, expires: Date.now() + 3000 });
      }
      if (element.id === "shape") {
        updateTextureVisibility();
        for (const role of shapeTextureRoles[element.value] || []) pendingChanges.add(role);
      }
      scheduleApply(element.id.replace(/Select$/, ""));
    });
  }
  for (const element of document.querySelectorAll("input[type=range]")) {
    element.addEventListener("focus", () => {
      const shapeIndex = shapeWheelFields.indexOf(element.id);
      const compoundIndex = compoundWheelFields.indexOf(element.id);
      if (shapeIndex >= 0) {
        shapeWheelOption = shapeIndex;
        scheduleApply("shapeWheelOption");
      } else if (compoundIndex >= 0) {
        compoundWheelOption = compoundIndex;
        scheduleApply("compoundWheelOption");
      }
    });
    element.addEventListener("input", () => {
      const output = document.getElementById(element.id + "Value");
      if (output) output.textContent = element.value;
      scheduleApply(element.id);
    });
  }
  const command = (name, value, replaceWorkspace = false) => {
    if (pendingActionId) return;
    if (replaceWorkspace && !window.confirm("Replace the current workspace? Unsaved model changes may be lost.")) return;
    clearTimeout(applyTimer);
    applyControls(name, value);
  };
  const infoTexts = {
    placement: "Placement chooses what a left mouse click creates: a shape (cube, pyramid, ...), a compound model (.cmdl file), or a light. Keyboard shortcut: P cycles modes.",
    collation: "Collation repeats the placed shape in a 3D grid: height × width × depth copies are placed in one click. Height and width tile the face you are looking at; depth layers copies along your view direction. 1 × 1 × 1 places a single shape."
  };
  document.querySelectorAll(".info-icon[data-info]").forEach(icon => {
    icon.addEventListener("click", () => window.alert(infoTexts[icon.dataset.info] || "No description available."));
  });
  document.getElementById("createLevel").addEventListener("click", () => command("create-level", "", true));
  document.getElementById("loadLevel").addEventListener("click", () => command("load-level", document.getElementById("levelDocument").value, true));
  document.getElementById("saveLevel").addEventListener("click", () => command("save-level", document.getElementById("levelName").value));
  document.getElementById("saveLevelAs").addEventListener("click", () => command("save-level-as", document.getElementById("levelName").value));
  document.getElementById("createModel").addEventListener("click", () => command("create-model", "", true));
  document.getElementById("loadModel").addEventListener("click", () => command("load-model", document.getElementById("modelDocument").value, true));
  document.getElementById("saveModel").addEventListener("click", () => command("save-model", document.getElementById("modelName").value));
  document.getElementById("saveModelAs").addEventListener("click", () => command("save-model-as", document.getElementById("modelName").value));
  document.getElementById("exitModel").addEventListener("click", () => command("exit-model", ""));
}

loadEditor().catch(error => {
  document.getElementById("status").textContent = error.message;
});
