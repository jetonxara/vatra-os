#!/bin/sh
# One file with everything, for QuickJS
cd "$(dirname "$0")"
{ echo '#!/usr/bin/qjs --std'; cat <<'P'
Object.hasOwn ??= (o, k) => Object.prototype.hasOwnProperty.call(o, k);
for (const T of [Array, String]) if (!T.prototype.at) Object.defineProperty(T.prototype, 'at', { value(i) { i = Math.trunc(i) || 0; return this[i < 0 ? this.length + i : i]; } });
String.prototype.replaceAll ??= function (a, b) { return this.split(a).join(b); };
P
sed '/^if (typeof module/d' words.js fillo.js python.js; cat cli.js; } > fillo; chmod +x fillo
