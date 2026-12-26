// The fillo command of Vatra OS. Runs in QuickJS:
//   fillo              write line by line
//   fillo file.fillo   run a program
//   fillo python FILE  show the same program in Python
const EN = scriptArgs.includes('--en'), args = scriptArgs.slice(1).filter(a => a !== '--en'), lang = EN ? 'en' : 'sq', say = (sq, en) => EN ? en : sq;
const colour = std.getenv('TERM') && os.isatty(1), paint = (n, s) => colour ? `\x1b[${n}m${s}\x1b[0m` : s;
const DRAW = ['ec', 'kthehu', 'lapsi', 'ngjyra', 'rreth', 'pastro'];
const write = s => { std.out.puts(s); std.out.flush(); };
const host = new Proxy({ printo: t => write(t + '\n') }, { get: (o, k) => o[k] ?? (() => { if (!host.told) { host.told = true; write(paint(2, say('(vizatimet shihen në faqen e Fillo-s)', '(drawings are shown on the Fillo website)')) + '\n'); } }) });
function trouble(e) { if (!(e instanceof Fillo.FilloError)) throw e; write(paint('31', say(`Rreshti ${e.line}: `, `Line ${e.line}: `)) + e.say(lang) + '\n'); }
function drive(m) {
  for (;;) {
    const r = m.run();
    if (r.state === 'done') return true;
    if (r.state === 'wait') os.sleep(Math.min(6e4, r.seconds * 1000));
    if (r.state === 'ask') { write(r.question + ' '); const a = std.in.getline(); if (a === null) return false; m.answer(a); }
  }
}
function file(name) { const t = std.loadFile(name); if (t === null) { std.err.puts(say(`Skedari ${name} nuk u gjet.\n`, `The file ${name} was not found.\n`)); std.exit(1); } return t; }
function talk() {
  write(paint('1', 'Fillo') + say('. Shkruaj një rresht dhe shtyp Enter. Dil me Ctrl+D.\n', '. Write a line and press Enter. Leave with Ctrl+D.\n') + paint(2, say('Provo:  për i në rangu(3): printo("Tung", i)', 'Try:  për i në rangu(3): printo("Tung", i)')) + '\n');
  // The whole conversation is one growing program. Old instructions keep their place, so functions made earlier still work
  let all = '', globals = null, from = 0;
  for (;;) {
    write(paint('33;1', '> ')); let line = std.in.getline(); if (line === null) return write('\n');
    if (/:\s*(#.*)?$/.test(line)) for (;;) { write(paint('33', '. ')); const more = std.in.getline(); if (more === null || !more.trim()) break; line += '\n' + more; }
    if (!line.trim()) continue;
    const bare = /^\s*[\p{L}_][\p{L}\p{N}_]*\s*$/u.test(line) || /^[\s\d(."'\[-][^=]*$/.test(line);
    for (const attempt of bare ? [`printo(${line.trim()})`, line] : [line]) {
      const next = all + attempt + '\n'; let m;
      try { m = new Fillo.Machine(next, host); } catch (e) { if (attempt !== line) continue; if (e.line) e.line -= all.split('\n').length - 1; trouble(e); break; }
      if (globals) { m.globals = globals; m.frames = [{ vars: globals, back: -1 }]; m.at = from; }
      try { drive(m); all = next; globals = m.globals; from = m.code.findIndex(c => c.op === 'finish'); } catch (e) { if (e.line) e.line -= all.split('\n').length - 1; trouble(e); }
      break;
    }
  }
}
if (args[0] === 'python') { try { write(ToPython.convert(file(args[1] ?? '')) + '\n'); } catch (e) { trouble(e); std.exit(1); } }
else if (args[0]) { try { drive(new Fillo.Machine(file(args[0]), host)); } catch (e) { trouble(e); std.exit(1); } }
else talk();
