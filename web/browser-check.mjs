// QA-only variant. Exercise real inputs, render selected frames of the Windows replay.
import {readFileSync,writeFileSync} from 'node:fs'
import {fileURLToPath} from 'node:url'
import {build} from 'esbuild'
process.chdir(fileURLToPath(new URL('..',import.meta.url)))
const text=p=>readFileSync(p,'utf8')
const {default:shaders}=await import('./shaders.mjs')
function test(){
    const check=(value,msg)=>{if(!value)throw Error(msg)}
    const key=(code,down=true)=>document.body.dispatchEvent(new KeyboardEvent(down?'keydown':'keyup',{bubbles:true,code}))
    const tap=code=>{key(code);key(code,false)}
    const advance=n=>{for(let i=0;i<n;i++)tick()}
    tap('Enter');key('KeyW');advance(100);key('KeyW',false)
    check(f[2]>0,'departure')
    tap('KeyP');check(mode==='pause','pause');tap('Escape')
    tap('KeyC');tap('KeyH');check(clean&&cockpit,'camera')
    tap('KeyR');check(flags[2]===1,'recovery')
    tap('KeyP');tap('Enter');check(!flags[2]&&!cockpit,'restart')
    tap('Escape');tap('KeyQ');tap('KeyE');check(flags[5]&&mode==='play','free')
    tap('Escape');tap('KeyQ');check(mode==='cover','menu')
    tap('Digit1');gpu.render(0,0,0,0,19.5,0)
    tap('Digit3')
    clock=0
    advance(83*4)
    tap('KeyF')
    const still=Number(location.hash.slice(1)||1644)
    advance((still+1-83)*4)
    if(still>=1974)check(mode==='done'&&flags[0]===12&&!flags[2],'delivery')
    if(still===200)tap('KeyC')
    if(still===357)tap('KeyP')
    requestAnimationFrame(()=>{
        try{
            frame(1000)
            check($('loading').hidden,'renderer error')
            const gl=canvas.getContext('webgl2'),pixel=new Uint8Array(4)
            gl.readPixels(200,200,1,1,gl.RGBA,gl.UNSIGNED_BYTE,pixel)
            check(gl.getError()===0,'WebGL error')
            check(pixel[3]===255,'Transparent render '+pixel)
            check(pixel[0]+pixel[1]+pixel[2]>0,'Black frame')
            console.warn('PASS',still,mode,flags[0],flags[2],f[8])
        }catch(e){fail(e)}
    })
}
const entry=text('web/main.js').replaceAll('\r','')
    .replace('    launch(\'cover\')\n    requestAnimationFrame(frame)',()=>`    launch('cover')\n    requestAnimationFrame(()=>{try{(${test.toString()})()}catch(e){fail(e)}})`)
    .replace('requestAnimationFrame(frame)','requestAnimationFrame(()=>frame(1000))')
const result=await build({stdin:{contents:entry,resolveDir:fileURLToPath(new URL('.',import.meta.url))},
    bundle:true,write:false,format:'iife',target:'es2022',
    define:{GLSL_SOURCES:JSON.stringify(shaders),WASM_BYTES:JSON.stringify(readFileSync('build/game.wasm').toString('base64'))}})
writeFileSync('build/check.html',text('web/index.html').replace('/*STYLE*/',()=>text('web/style.css'))
    .replace('/*GAME*/',()=>result.outputFiles[0].text.replace(/<\/script/gi,'<\\/script')))
