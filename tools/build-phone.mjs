// Gets everything the iPhone and Android apps share with the web into build/phone/:
//   shaders.hpp  the web's own shaders, for the OpenGL ES side
//   node tools/build-phone.mjs          run npm run build first; it reads dist/engines.json
import { mkdirSync, writeFileSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';
import { SHADERS } from '../web/public/js/gl.js';

const root = join(dirname(fileURLToPath(import.meta.url)), '..'), out = join(root, 'build', 'phone');
mkdirSync(out, { recursive: true });
writeFileSync(join(out, 'shaders.hpp'), `// Written by tools/build-phone.mjs from web/public/js/gl.js. Do not edit.\n#pragma once\nnamespace draw::shader {\n${Object.entries(SHADERS).map(([k, v]) => `constexpr char ${k}[] = R"glsl(${v})glsl";`).join('\n')}\n}\n`);
