import {build} from 'esbuild'
import {mkdirSync,readFileSync,writeFileSync} from 'node:fs'
import {fileURLToPath} from 'node:url'
process.chdir(fileURLToPath(new URL('..',import.meta.url)))
const {default:shaders}=await import('./shaders.mjs')
const read=p=>readFileSync(p,'utf8')
const {outputFiles}=await build({
    absWorkingDir:process.cwd(),
    entryPoints:['web/main.js'],write:false,bundle:true,minify:true,format:'iife',
    target:'es2022',legalComments:'none',
    define:{GLSL_SOURCES:JSON.stringify(shaders),WASM_BYTES:JSON.stringify(readFileSync('build/game.wasm').toString('base64'))}
})
mkdirSync('dist',{recursive:true})
const html=read('web/index.html').replace('/*STYLE*/',()=>read('web/style.css'))
    .replace('/*GAME*/',()=>outputFiles[0].text.replace(/<\/script/gi,'<\\/script'))
writeFileSync('dist/Aurelia.html',html+'\n<!-- Three.js\n'+read('web/node_modules/three/LICENSE')+'-->\n')
console.log('Aurelia.html',Buffer.byteLength(html),'bytes')
