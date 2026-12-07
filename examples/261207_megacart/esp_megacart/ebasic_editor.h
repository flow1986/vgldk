#pragma once
#include <pgmspace.h>
static const char ebasicEditorJs[] PROGMEM = R"EBASICJS(const keywords = [[128,"AND"],[148,"ABS"],[149,"ACS"],[150,"ADVAL"],[151,"ASC"],[152,"ASN"],[153,"ATN"],[154,"BGET "],[213,"BPUT "],[15,"BY "],[251,"COLOUR"],[251,"COLOR"],[214,"CALL"],[200,"CASE"],[215,"CHAIN"],[189,"CHR$"],[216,"CLEAR "],[217,"CLOSE "],[218,"CLG "],[219,"CLS "],[155,"COS"],[156,"COUNT "],[1,"CIRCLE"],[220,"DATA"],[157,"DEG"],[221,"DEF"],[129,"DIV"],[222,"DIM"],[223,"DRAW"],[225,"ENDPROC "],[206,"ENDWHILE "],[203,"ENDCASE "],[205,"ENDIF "],[224,"END "],[226,"ENVELOPE"],[139,"ELSE"],[160,"EVAL"],[158,"ERL "],[133,"ERROR"],[197,"EOF "],[130,"EOR"],[159,"ERR "],[16,"EXIT "],[161,"EXP"],[162,"EXT "],[2,"ELLIPSE"],[227,"FOR"],[163,"FALSE "],[3,"FILL"],[164,"FN"],[229,"GOTO"],[190,"GET$"],[165,"GET"],[228,"GOSUB"],[230,"GCOL"],[147,"HIMEM "],[232,"INPUT"],[231,"IF"],[191,"INKEY$"],[166,"INKEY"],[168,"INT"],[167,"INSTR("],[12,"INSTALL"],[134,"LINE"],[146,"LOMEM "],[234,"LOCAL"],[192,"LEFT$("],[169,"LEN"],[233,"LET"],[171,"LOG"],[170,"LN"],[193,"MID$("],[235,"MODE"],[131,"MOD"],[236,"MOVE"],[4,"MOUSE"],[237,"NEXT"],[172,"NOT"],[238,"ON"],[135,"OFF "],[202,"OF "],[5,"ORIGIN"],[132,"OR"],[142,"OPENIN"],[174,"OPENOUT"],[173,"OPENUP"],[255,"OSCLI"],[204,"OTHERWISE"],[241,"PRINT"],[144,"PAGE "],[143,"PTR "],[175,"PI "],[240,"PLOT"],[176,"POINT("],[242,"PROC"],[177,"POS "],[14,"PUT"],[6,"QUIT "],[248,"RETURN "],[245,"REPEAT"],[246,"REPORT "],[243,"READ"],[244,"REM"],[249,"RUN "],[178,"RAD"],[247,"RESTORE"],[194,"RIGHT$("],[179,"RND "],[7,"RECTANGLE"],[136,"STEP"],[180,"SGN"],[181,"SIN"],[182,"SQR"],[137,"SPC"],[195,"STR$"],[196,"STRING$("],[212,"SOUND"],[250,"STOP "],[198,"SUM"],[8,"SWAP"],[9,"SYS"],[183,"TAN"],[138,"TAB("],[140,"THEN"],[145,"TIME "],[10,"TINT"],[184,"TO"],[252,"TRACE"],[185,"TRUE "],[253,"UNTIL"],[186,"USR"],[239,"VDU"],[187,"VAL"],[188,"VPOS "],[199,"WHILE"],[201,"WHEN"],[11,"WAIT "],[254,"WIDTH"]];
const leftKeywords = [[207,"PTR"],[209,"TIME"],[211,"HIMEM"],[210,"LOMEM"],[208,"PAGE"]];
/* The token table is generated from the interpreter's KEYWDS table. */
const EBasic = (() => {
  const variableChar = c => /[0-9@A-Z_`a-z]/.test(c || '\r');
  const letter = c => /[A-Z_`a-z]/.test(c || '\r');
  const leftTokens = new Set([0x8c, 0x8b, 0xf5, 0x85, 0x3a]);
  const lineTokens = new Set([0xe5, 0xe4, 0xf7, 0xfc, 0x8c, 0x8b]);
  const cp437 = {'Ä':142, 'Ö':153, 'Ü':154, 'ä':132, 'ö':148, 'ü':129, 'ß':225};
  const cp437Reverse = Object.fromEntries(Object.entries(cp437).map(([k, v]) => [v, k]));

  function matchKeyword(text, pos) {
    for (const [token, entry] of keywords) {
      const needsDelimiter = entry.endsWith(' ');
      const name = needsDelimiter ? entry.slice(0, -1) : entry;
      if (text[pos] !== name[0]) continue;
      let n = 1;
      while (n < name.length && text[pos + n] === name[n]) n++;
      if (n < name.length && text[pos + n] === '.') return [token, n + 1];
      if (n === name.length && (!needsDelimiter || !variableChar(text[pos + n])))
        return [token, n];
    }
    return null;
  }

  function encodeLineNumber(number) {
    const hi = number >> 8, lo = number & 255;
    return [0x8d, (((hi & 0xc0) >> 4) | ((lo & 0xc0) >> 2)) ^ 0x54,
            (lo & 0x3f) | 0x40, (hi & 0x3f) | 0x40];
  }

  function tokenize(input) {
    let mode = 1, bytes = [];
    const upper = input.replace(/[a-z]/g, c => c.toUpperCase());
    for (let i = 0; i < input.length;) {
      let c = input[i];
      if (!(mode & 0x80) && c >= 'a' && c <= 'z') c = c.toUpperCase();
      if (c === '"') mode ^= 0x80;
      if (!variableChar(c)) mode &= ~(0x20 | 0x08);
      if (c === ' ' || c === ',') { bytes.push(c.charCodeAt(0)); i++; continue; }
      if (c >= 'G') mode &= ~0x08;
      if (mode & 0x10) {
        mode &= ~0x10;
        const digits = input.slice(i).match(/^\d+/);
        if (digits) {
          const n = Number(digits[0]);
          if (n > 65535) throw new Error('Sprungziel zu gross.');
          if (n) { bytes.push(...encodeLineNumber(n)); mode |= 0x10; }
          i += digits[0].length;
          if (n) continue;
          throw new Error('Sprungziel 0 wird nicht unterstuetzt.');
        }
      }
      let value = cp437[c] || c.charCodeAt(0), consumed = 1;
      if (value < 32 || (value > 126 && !cp437[c]))
        throw new Error('Nicht unterstuetztes Zeichen.');
      if (mode === 0 || mode === 1) {
        const wasLeft = mode === 1;
        mode &= ~1;
        const match = matchKeyword(upper, i);
        if (match) { [value, consumed] = match; }
        if (wasLeft && value >= 0x8f && value <= 0x93) value += 0x40;
        if ((wasLeft && (value === 0xdc || value === 0x2a)) || value === 0xf4) mode |= 0x40;
        if (value === 0xa4 || value === 0xf2 || letter(String.fromCharCode(value))) mode |= 0x20;
        if (value === 0x26) mode |= 0x08;
        if (lineTokens.has(value)) mode |= 0x10;
        if (leftTokens.has(value)) mode |= 1;
      }
      bytes.push(value);
      i += consumed;
      if (bytes.length > 251) throw new Error('BASIC-Zeile zu lang.');
    }
    return bytes;
  }

  function encode(source) {
    const out = [];
    let previous = 0;
    for (const line of source.replace(/\r\n?/g, '\n').split('\n')) {
      if (!line.trim()) continue;
      const match = line.match(/^\s*(\d+)\s*(.*)$/);
      if (!match) throw new Error('Jede Zeile braucht eine Zeilennummer.');
      const number = Number(match[1]);
      if (number < 1 || number > 65535 || number <= previous)
        throw new Error('Zeilennummern muessen eindeutig und aufsteigend sein (1-65535).');
      const body = tokenize(match[2]);
      if (!body.length || body.length + 4 > 255) throw new Error('Leere oder zu lange BASIC-Zeile.');
      out.push(body.length + 4, number & 255, number >> 8, ...body, 13);
      previous = number;
      if (out.length + 3 > 0x0d00) throw new Error('Programm ist zu gross.');
    }
    out.push(0, 255, 255);
    return Uint8Array.from(out);
  }

  function decode(data) {
    let pos = 0, lines = [], previous = 0;
    const names = new Map();
    for (const [token, name] of keywords) if (!names.has(token)) names.set(token, name.trimEnd());
    for (const [token, name] of leftKeywords) names.set(token, name);
    while (pos < data.length && data[pos]) {
      const length = data[pos], end = pos + length;
      if (length < 4 || end >= data.length || data[end - 1] !== 13)
        throw new Error('Ungueltige BASIC-Datei.');
      const number = data[pos + 1] | data[pos + 2] << 8;
      if (!number || number <= previous) throw new Error('Ungueltige Zeilennummern.');
      previous = number;
      let text = '', quoted = false, literal = false;
      for (let i = pos + 3; i < end - 1; i++) {
        const c = data[i];
        if (c === 34) quoted = !quoted;
        if (!quoted && !literal && c === 0x8d) {
          if (i + 3 >= end - 1) throw new Error('Ungueltiges Sprungziel.');
          const t = data[++i] ^ 0x54, lo = data[++i], hi = data[++i];
          text += String(((t & 12) << 12) | ((hi & 63) << 8) | ((t & 48) << 2) | (lo & 63));
        } else if (!quoted && !literal && names.has(c)) {
          const name = names.get(c);
          text += name;
          if (c === 0xf4 || c === 0xdc) literal = true;
          const next = data[i + 1];
          const entry = keywords.find(([token]) => token === c);
          if (entry && entry[1].endsWith(' ') &&
              (variableChar(String.fromCharCode(next)) || names.has(next))) text += ' ';
        } else {
          if (c < 32 || (c > 126 && !cp437Reverse[c]))
            throw new Error('Datei enthaelt im Editor nicht unterstuetzte Zeichen.');
          text += cp437Reverse[c] || String.fromCharCode(c);
        }
      }
      lines.push(number + ' ' + text);
      pos = end;
    }
    if (pos + 3 !== data.length || data[pos] !== 0 ||
        data[pos + 1] !== 255 || data[pos + 2] !== 255)
      throw new Error('Ungueltiges BASIC-Dateiende.');
    return lines.join('\n');
  }

  return {encode, decode};
})();

if (typeof module !== 'undefined') module.exports = EBasic;
if (typeof document !== 'undefined') {
  const editor = document.getElementById('program');
  const save = document.getElementById('save');
  const message = document.getElementById('message');
  const slot = document.getElementById('slot').value;
  save.disabled = true;
  fetch('/ebasic-slot?n=' + slot).then(async response => {
    if (response.status !== 404) {
      if (!response.ok) throw new Error(await response.text());
      editor.value = EBasic.decode(new Uint8Array(await response.arrayBuffer()));
    }
    save.disabled = false;
  }).catch(error => { message.textContent = error.message; editor.disabled = true; });
  save.addEventListener('click', async () => {
    try {
      const bytes = EBasic.encode(editor.value);
      const hex = Array.from(bytes, b => b.toString(16).padStart(2, '0')).join('').toUpperCase();
      const response = await fetch('/ebasic-edit?n=' + slot, {
        method: 'POST', headers: {'Content-Type': 'application/x-www-form-urlencoded'},
        body: 'content=' + hex
      });
      if (!response.ok) throw new Error(await response.text());
      message.textContent = 'Gespeichert.';
    } catch (error) { message.textContent = error.message; }
  });
}
)EBASICJS";
