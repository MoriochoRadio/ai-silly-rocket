// data/pilot.bin -> data/pilot.js
const fs = require('fs'), path = require('path'), f = path.join(__dirname, '..', 'data', 'pilot'); const b = fs.readFileSync(f + '.bin');
fs.writeFileSync(f + '.js', '// 미리 연습한 조종사의 두뇌(float32 ' + b.length / 4 + '개). native/pretrain.c 로 훈련했습니다.\n(globalThis.SR = globalThis.SR || {}).pilot = "' + b.toString('base64') + '";\n'); console.log(b.length / 4, '개');
