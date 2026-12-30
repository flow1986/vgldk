"use strict";

var Module = {
  onAbort: reason => Leader.error(`Spiel konnte nicht gestartet werden: ${reason}`),
};

const Leader = (() => {
  const screen = document.getElementById("screen");
  const context = screen.getContext("2d");
  const image = context.createImageData(240, 100);
  const status = document.getElementById("status");
  const editor = document.getElementById("document");
  const storageKey = "leaderlomania6000.document.v1";
  const encoder = new TextEncoder();
  const decoder = new TextDecoder("utf-8", {fatal: true});
  const held = new Map();
  const queue = [];
  let audioContext;
  let samples;
  let audioError = false;
  let audioEnd = 0;
  let savedText = "";
  let storageAvailable = true;
  let shift = false;
  let keyShift = false;

  function error(message) {
    status.textContent = message;
    console.error(message);
  }

  function normalise(text) {
    return text.replace(/\r\n?/g, "\n");
  }

  function loadDocument(ptr) {
    try {
      savedText = localStorage.getItem(storageKey) ?? "";
    } catch (e) {
      storageAvailable = false;
      error(`Browserspeicher nicht verfügbar; Speichern ist nicht möglich: ${e.message}`);
    }
    editor.value = normalise(savedText);
    const bytes = encoder.encode(normalise(savedText).replace(/\n/g, "\r"));
    if (bytes.length > 0x1ff8) {
      error("Das gespeicherte Textdokument ist zu groß. Bitte im Browser-Speicher sichern und kürzen.");
      return 0;
    }
    Module.HEAPU8.set(bytes, ptr + 8);
    const end = 0xc008 + bytes.length;
    Module.HEAPU8[ptr + 6] = end & 255;
    Module.HEAPU8[ptr + 7] = end >> 8;
    if (storageAvailable) status.textContent = "Bereit. Eine Taste drücken aktiviert die Sprache.";
    return 1;
  }

  function saveDocument(ptr) {
    if (!storageAvailable) {
      error("Browserspeicher nicht verfügbar: Kampagne wurde nicht gespeichert.");
      return 0;
    }
    try {
      const end = Module.HEAPU8[ptr + 6] | Module.HEAPU8[ptr + 7] << 8;
      if (end < 0xc008 || end > 0xe000) throw new Error("ungültige Dokumentlänge");
      const text = normalise(decoder.decode(Module.HEAPU8.slice(ptr + 8, ptr + end - 0xc000)));
      localStorage.setItem(storageKey, text);
      if (editor.value === normalise(savedText)) editor.value = text;
      else status.textContent = "Kampagne gespeichert. Das geänderte Textfeld wurde nicht überschrieben.";
      savedText = text;
      return 1;
    } catch (e) {
      error(`Kampagne nicht gespeichert: ${e.message}`);
      return 0;
    }
  }

  function applyEditorDocument() {
    const text = normalise(editor.value);
    if (encoder.encode(text.replace(/\n/g, "\r")).length > 0x1ff8) {
      error("Das Textdokument ist zu groß.");
      return;
    }
    if (!confirm("Text übernehmen und Spiel neu starten? Ein laufendes Gefecht geht verloren.")) return;
    try {
      localStorage.setItem(storageKey, text);
      location.reload();
    } catch (e) {
      error(`Text konnte nicht gespeichert werden: ${e.message}`);
    }
  }

  function draw(ptr) {
    for (let y = 0; y < 100; y++) {
      for (let x = 0; x < 240; x++) {
        const bit = Module.HEAPU8[ptr + y * 30 + (x >> 3)] & (0x80 >> (x & 7));
        const pixel = (y * 240 + x) * 4;
        image.data[pixel] = image.data[pixel + 1] = image.data[pixel + 2] = bit ? 0 : 255;
        image.data[pixel + 3] = 255;
      }
    }
    context.putImageData(image, 0, 0);
  }

  async function enableAudio() {
    if (audioContext || audioError) return;
    try {
      audioContext = new AudioContext();
      await audioContext.resume();
      const files = await Promise.all(Array.from({length: 19}, async (_, i) => {
        const path = `audio/${String(i).padStart(2, "0")}.wav`;
        const response = await fetch(globalThis.LEADER_AUDIO ? globalThis.LEADER_AUDIO[i] : path);
        if (!response.ok) throw new Error(`${path}: HTTP ${response.status}`);
        return audioContext.decodeAudioData(await response.arrayBuffer());
      }));
      samples = files;
      if (storageAvailable) status.textContent = "Bereit – Sprache aktiviert.";
    } catch (e) {
      audioError = true;
      error(`Sprachausgabe nicht verfügbar: ${e.message}. Die Seite über einen lokalen Webserver öffnen.`);
    }
  }

  function play(index) {
    if (audioError) return 1;
    if (!samples || !audioContext || audioContext.state !== "running") return 0;
    if (!samples[index]) {
      error(`Sprachprobe ${index} fehlt.`);
      audioError = true;
      return 1;
    }
    const source = audioContext.createBufferSource();
    source.buffer = samples[index];
    source.connect(audioContext.destination);
    source.start();
    audioEnd = audioContext.currentTime + source.buffer.duration;
    return 1;
  }

  function keyCode(e) {
    const codes = {
      ArrowUp: 1, ArrowDown: 2, ArrowLeft: 3, ArrowRight: 4,
      Enter: 5, Space: 5, Escape: 6, KeyB: 7, KeyF: 8, KeyR: 9,
      KeyT: 10, KeyZ: 11, KeyY: 11, KeyJ: 19, KeyP: 20, KeyN: 21,
      KeyW: 22, KeyS: 23, KeyA: 24, KeyD: 25, KeyV: 26, KeyE: 27,
      KeyG: 28, KeyH: 29, KeyC: 34, KeyM: 35, KeyL: 36, KeyU: 37,
      KeyX: 38, KeyO: 18, NumpadAdd: 13, NumpadSubtract: 14,
    };
    if (e.key === "+") return 13;
    if (e.key === "-") return 14;
    return codes[e.code] || 0;
  }

  document.addEventListener("keydown", e => {
    if (e.target === editor) {
      if (e.key === "Enter" && (e.ctrlKey || e.metaKey)) {
        e.preventDefault();
        applyEditorDocument();
      }
      return;
    }
    if (e.target.closest("summary, a, button, input, select")) return;
    const code = keyCode(e);
    shift = e.shiftKey;
    if (!code) return;
    e.preventDefault();
    enableAudio();
    if (!held.has(e.code)) {
      held.set(e.code, code);
      queue.push({code, shift});
    }
  });
  document.addEventListener("keyup", e => {
    shift = e.shiftKey;
    if (held.delete(e.code)) queue.push({code: 0, shift});
  });
  window.addEventListener("blur", () => {
    held.clear();
    queue.length = 0;
    shift = false;
  });

  screen.addEventListener("pointerdown", e => {
    if (!Module._web_touch_action) return;
    e.preventDefault();
    enableAudio();
    const bounds = screen.getBoundingClientRect();
    const x = Math.floor((e.clientX - bounds.left - screen.clientLeft) * 240 / screen.clientWidth);
    const y = Math.floor((e.clientY - bounds.top - screen.clientTop) * 100 / screen.clientHeight);
    Module._web_touch_action(0, Math.max(0, Math.min(239, x)), Math.max(0, Math.min(99, y)));
  });
  document.querySelectorAll("[data-touch-action]").forEach(button => {
    button.addEventListener("click", () => {
      enableAudio();
      if (Module._web_touch_action)
        Module._web_touch_action(Number(button.dataset.touchAction), 0, 0);
    });
  });
  document.getElementById("apply-document").addEventListener("click", applyEditorDocument);

  return {
    draw, error, loadDocument, saveDocument, play,
    key: () => {
      const event = queue.shift();
      keyShift = event ? event.shift : shift;
      return event ? event.code : (Array.from(held.values()).at(-1) || 0);
    },
    shift: () => keyShift,
    audioBusy: () => !!audioContext && audioContext.currentTime < audioEnd,
    powerOff: () => location.reload(),
  };
})();
