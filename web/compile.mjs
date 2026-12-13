import {readFileSync as read, writeFileSync as write,mkdirSync} from 'node:fs'
import {execFileSync} from 'node:child_process'
import {fileURLToPath} from 'node:url'
process.chdir(fileURLToPath(new URL('..',import.meta.url)))
mkdirSync('build',{recursive:true})
// Share the platform-independent draw list and camera with the D3D renderer.
const renderer=read('src/renderer.hpp','utf8').replaceAll('\r','')
const body=renderer.slice(renderer.indexOf('        model();\n        for(auto& r:w.land)'),renderer.indexOf('        ctx->OMSetBlendState(nullptr',renderer.indexOf('    void view(')))
if(!body.includes('draw(w.cloud)'))throw Error('Renderer layout changed')
write('build/view.inc',body.replace(/quad\(skyPS[^]*?noWrite.Get\(\),0\);/,'current.alpha=1;'))
const photo=read('src/photo.hpp','utf8')
write('build/follow.inc',photo.slice(photo.indexOf('inline Camera follow')))
const audio=read('src/audio.hpp','utf8')
write('build/sound.inc',[
    audio.slice(audio.indexOf('    Rand random'),audio.indexOf('    void init')),
    audio.slice(audio.indexOf('    void bell'),audio.indexOf('    void pump')),
    audio.slice(audio.indexOf('    void mix'),audio.indexOf('    ~Sound'))
].join('\n'))
const run=(program,args)=>execFileSync(program,args.split(' '),{stdio:'inherit'})
run(process.env.RUSTC||'.tools/rust/bin/rustc.exe','src/flight.rs --edition 2021 --crate-type lib --target wasm32-unknown-unknown -C opt-level=3 -C panic=abort --emit=obj -o build/flight-web.o')
run(process.env.WASI_CXX||'.tools/wasi/bin/clang++.exe','-Ibuild -mexec-model=reactor -O3 -std=c++20 -fno-exceptions -Wno-return-type-c-linkage -Wl,--strip-all -Wl,-z,stack-size=1048576 build/flight-web.o web/game.cpp -o build/game.wasm')
const module=new WebAssembly.Module(read('build/game.wasm'))
console.log(WebAssembly.Module.imports(module))
