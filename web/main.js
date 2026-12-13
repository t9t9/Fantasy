import {engine} from './engine.mjs'
import {renderer} from './renderer.js'

const $=id=>document.getElementById(id)
const canvas=$('world')
const clamp=(x,a,b)=>Math.max(a,Math.min(b,x))
const timeText=t=>[Math.floor(t/60),Math.floor(t)%60,Math.floor(t*100)%100]
    .map((v,i)=>(i===1?':':i===2?'.':'')+String(v).padStart(2,'0')).join('')
function fail(error){
    $('loading').hidden=false
    $('status').textContent='화면을 준비하지 못했습니다. 브라우저의 그래픽 가속을 확인한 뒤 새로고침해 주세요.\n'+error.message
    console.error(error)
}
canvas.addEventListener('webglcontextlost',()=>fail(Error('WebGL context lost')))

function sound(api){
    let ctx,next=0,muted=false,paused=false
    function pump(){
        if(!ctx||ctx.state!=='running'||document.hidden)return
        next=Math.max(next,ctx.currentTime)
        while(next<ctx.currentTime+.14){
            const ptr=api.mix(!muted,paused)
            const samples=new Int16Array(api.memory.buffer,ptr,4800)
            const buffer=ctx.createBuffer(2,2400,48000)
            for(let ch=0;ch<2;ch++){
                const data=buffer.getChannelData(ch)
                for(let i=0;i<data.length;i++)data[i]=samples[2*i+ch]/32768
            }
            const source=ctx.createBufferSource()
            source.buffer=buffer
            source.connect(ctx.destination)
            source.start(next)
            next+=buffer.duration
        }
    }
    function unlock(){
        if(!window.AudioContext)return
        if(!ctx){ctx=new AudioContext();setInterval(pump,35)}
        if(ctx.state==='suspended')ctx.resume().catch(()=>{})
    }
    function label(){$('mute').innerHTML='<kbd>M</kbd>'+(muted?'소리 켜기':'음소거')}
    label()
    $('mute').onclick=()=>{unlock();muted=!muted;label()}
    return {unlock,setPaused:v=>paused=v}
}
async function start(){
    const game=await engine(Uint8Array.from(atob(WASM_BYTES),c=>c.charCodeAt(0)))
    const {api,flags,flight:f,route}=game
    const gpu=renderer(canvas,game),audio=sound(api)
    const keys=new Set(),touches=new Map()
    let mode='cover',clock=0,acc=0,last=0,orbit=0,pitch=0,zoom=19.5,drag=null
    let cockpit=false,clean=false,info=false,photo=false,dirty=true
    let notify='',until=0,guide=0,best=0,frames=0,fpsStart=0
    try{best=Number(localStorage.getItem('aurelia.best'))||0}catch{}
    for(let i=0;i<12;i++)$('stamps').appendChild(document.createElement('span'))
    const stamps=Array.from($('stamps').children)
    let displayedGate=-1,displayedAssist=-1
    function toast(text){notify=text;until=clock+1.7}
    function clear(){
        keys.clear();touches.clear();drag=null
    }
    function screen(next){
        mode=next;dirty=true;clear()
        $('cover').hidden=next!=='cover'
        $('hud').hidden=next!=='play'||clean
        $('settings').hidden=next==='play'
        $('modal').hidden=!['pause','done'].includes(next)
        $('controls').hidden=next!=='pause'
        $('stats').hidden=next!=='done'
        $('heading').textContent=next==='pause'?'비행 일시정지':'편지 배달 완료'
        $('resume').textContent=next==='pause'?'비행 계속하기':'자유 비행'
        audio.setPaused(next==='pause')
        document.activeElement?.blur()
    }
    function launch(next,free=false,assist=false){
        api.reset()
        flags[4]=Number(assist);flags[5]=Number(free||next==='cover')
        cockpit=clean=false;orbit=pitch=until=0;zoom=19.5;guide=9
        if(next==='play'){audio.unlock();api.bell(523.25)}
        screen(next)
    }
    function finish(){
        if(!flags[6]&&(!best||f[8]<best)){
            best=f[8]
            try{localStorage.setItem('aurelia.best',String(best))}catch{}
        }
        const medals=flags[1]>=9&&!flags[2]?3:flags[1]>=5?2:1
        $('stats').innerHTML='◆　'.repeat(medals).trim()+'<br>비행 시간　'+timeText(f[8])+
            '<br>중심 통과　'+flags[1]+' / 12　　 복귀　'+flags[2]+'회<br>'+
            (flags[6]?'자동 항해 포함':'수동 최고 기록　'+timeText(best))
        cockpit=clean=false
        screen('done')
    }
    function auto(){
        if(!flags[5]){flags[4]^=1;toast(flags[4]?'자동 항해 시작':'수동 조종')}
    }
    $('start').onclick=()=>launch('play')
    $('auto').onclick=()=>launch('play',false,true)
    $('free').onclick=()=>launch('play',true)
    $('pause').onclick=()=>screen('pause')
    $('autoToggle').onclick=()=>{auto();$('autoToggle').blur()}
    $('home').onclick=()=>launch('cover')
    $('restart').onclick=()=>launch('play',!!flags[5])
    $('resume').onclick=()=>{
        if(mode==='done'){flags[5]=1;flags[3]=0;guide=6}
        screen('play')
    }
    $('expand').onclick=async()=>{
        try{
            if(document.fullscreenElement)await document.exitFullscreen()
            else await document.documentElement.requestFullscreen()
        }catch{$('expand').hidden=true}
    }
    if(!document.fullscreenEnabled)$('expand').hidden=true
    function quality(q){
        if(q!==gpu.quality)gpu.resize(q)
        const name=['성능','균형','울트라'][q]
        $('quality').innerHTML='<kbd>1–3</kbd>'+name
        dirty=true
        if(mode==='play')toast('화질　·　'+name)
    }
    $('quality').onclick=()=>quality((gpu.quality+1)%3)
    quality(gpu.quality)
    window.addEventListener('resize',()=>{gpu.resize();dirty=true})
    window.addEventListener('blur',()=>{clear();if(mode==='play')screen('pause')})
    document.addEventListener('visibilitychange',()=>{last=0;if(document.hidden&&mode==='play')screen('pause')})
    window.addEventListener('keydown',e=>{
        const k=e.code
        if(e.metaKey||e.altKey)return
        if((k==='Enter'||k==='Space')&&e.target.matches('button'))return
        if(['Space','ArrowUp','ArrowDown','ArrowLeft','ArrowRight','F3'].includes(k))e.preventDefault()
        if(e.repeat)return
        if(k==='KeyM')return $('mute').click()
        if(k==='F3'){info=!info;$('fps').textContent='';return}
        if(/^Digit[123]$/.test(k))return quality(Number(k.at(-1))-1)
        if(mode==='cover'){
            if(['Enter','KeyW','KeyF','KeyE','Space'].includes(k)){
                launch('play',k==='KeyE',k==='KeyF')
                if(k==='KeyW')keys.add(k)
            }
            return
        }
        if(mode!=='play'){
            if(k==='Enter')$('restart').click()
            if(k==='KeyQ'||(mode==='done'&&k==='Escape'))$('home').click()
            if(mode==='pause'&&['Escape','KeyP'].includes(k)||mode==='done'&&k==='KeyE')$('resume').click()
            return
        }
        keys.add(k)
        if(k==='Escape'||k==='KeyP')screen('pause')
        if(k==='KeyC'){cockpit=!cockpit;orbit=pitch=0}
        if(k==='KeyH'){$('hud').hidden=clean=!clean}
        if(k==='KeyK')photo=true
        if(k==='KeyF')auto()
        if(k==='KeyR'){
            if(flags[5])launch('play',true)
            else {api.recover();api.bell(116.54)}
            orbit=pitch=0
        }
    })
    window.addEventListener('keyup',e=>keys.delete(e.code))
    canvas.oncontextmenu=e=>e.preventDefault()
    canvas.onpointerdown=e=>{
        if(mode==='play'){drag=e;canvas.setPointerCapture(e.pointerId)}
    }
    canvas.onpointermove=e=>{
        if(drag?.pointerId!==e.pointerId)return
        orbit-=(e.clientX-drag.clientX)*.006
        pitch=clamp(pitch+(e.clientY-drag.clientY)*.004,-.56,.87)
        drag=e
    }
    canvas.onwheel=e=>{if(mode==='play')zoom=clamp(zoom+Math.sign(e.deltaY)*1.55,10,36)}
    for(const button of document.querySelectorAll('[data-key]')){
        button.onpointerdown=e=>{
            button.setPointerCapture(e.pointerId)
            touches.set(e.pointerId,button.dataset.key)
        }
    }
    function release(e){
        if(drag?.pointerId===e.pointerId)drag=null
        touches.delete(e.pointerId)
    }
    window.onpointerup=window.onpointercancel=release
    const held=(...codes)=>Number(codes.some(k=>keys.has(k)||[...touches.values()].includes(k)))
    function tick(){
        clock+=1/120
        if(mode!=='play'){f[13]+=(mode==='cover'?5:2.8)/120;return}
        if(!drag){orbit*=.958;pitch*=.958}
        if(flags[3])guide-=1/120
        const gate=flags[0],crashes=flags[2]
        api.tick(held('KeyW','ArrowUp')-held('KeyS','ArrowDown'),
            held('KeyD','ArrowRight')-held('KeyA','ArrowLeft'),
            held('Space','KeyE')-held('ShiftLeft','ShiftRight','KeyQ'),
            held('KeyB'))
        if(flags[2]!==crashes)api.bell(116.54)
        if(flags[0]!==gate){
            api.ding()
            if(flags[0]===12)finish()
        }
    }
    function instruments(){
        const [n,,,,assist,free]=flags
        $('section').textContent=free?'자유 비행':['바람꽃 정원','물안개 해협','시계탑 항구'][Math.floor(n/4)]
        $('speed').textContent=Math.round(f[4]*3.6)
        $('alt').textContent=Math.round(f[1])
        $('notice').textContent=clock<until?notify:f[11]>0?'항로 복귀　+3초':f[10]>0?(f[12]>0?'중심 통과　·　가속':'하늘문 통과'):''
        $('guide').hidden=guide<=0
        for(const id of ['route','dial','autoToggle','target','change'])$(id).hidden=!!free
        if(free)return
        $('timer').textContent=timeText(f[8])
        $('pilot').textContent=assist?'자동 항해':''
        $('count').textContent=n+' / 12'
        if(displayedAssist!==assist){
            $('autoToggle').innerHTML='<kbd>F</kbd>'+(assist?'수동 조종':'자동 항해')
            displayedAssist=assist
        }
        if(displayedGate!==n){
            stamps.forEach((el,i)=>el.className=i<n?'passed':i===n?'current':'')
            displayedGate=n
        }
        const [x,y,z,,radius]=route.subarray(n*5,n*5+5)
        const dy=Math.round(y-f[1]),d=Math.hypot(x-f[0],y-f[1],z-f[2])
        $('change').textContent=assist||Math.abs(dy)<3?'':(dy>0?'상승 ':'하강 ')+Math.abs(dy)+' m'
        let [a,b,depth]=gpu.project(x,y,z)
        const on=depth>0&&Math.abs(a)<.92&&Math.abs(b)<.84
        const el=$('target')
        el.classList.toggle('off',!on)
        el.textContent=Math.round(d)+' m'
        if(on){
            const top=(1-b)*innerHeight/2-radius*innerHeight/(2*game.camera[12]*depth)-30
            el.hidden=d<15||top<innerHeight*.13||($('notice').textContent&&top<innerHeight*.29&&Math.abs(a)<.24)
            el.style.left=(1+a)*50+'%';el.style.top=top+'px'
        }else{
            if(depth<0){a=a<0?-1:1;b=0}
            const mag=Math.max(.001,Math.abs(a),Math.abs(b))
            el.style.left=50+40*a/mag+'%'
            el.style.top=50-31*b/mag+'%'
            el.style.setProperty('--angle',Math.atan2(-b,a*innerWidth/innerHeight)+'rad')
        }
    }
    function frame(now){
        try{
            const delta=last?clamp((now-last)/1000,0,.25):0
            last=now
            if(mode!=='pause'){
                acc+=delta
                while(acc>=1/120){tick();acc-=1/120}
            }
            if(mode!=='pause'||dirty){
                gpu.render(clock,mode==='cover'?0:cockpit?2:1,orbit,pitch,zoom,mode==='pause'?.63:mode==='done'?.45:0)
                dirty=false
                if(mode==='play'&&!clean)instruments()
                if(photo){
                    photo=false
                    canvas.toBlob(blob=>{
                        if(!blob)return
                        const a=document.createElement('a')
                        a.download='Aurelia-'+Date.now()+'.png'
                        a.href=URL.createObjectURL(blob);a.click()
                        setTimeout(()=>URL.revokeObjectURL(a.href),3000)
                    })
                }
                frames++
            }
            if(now-fpsStart>=750){
                if(info)$('fps').textContent=Math.round(frames*1000/(now-fpsStart))+' FPS'
                fpsStart=now;frames=0
            }
            $('loading').hidden=true
            requestAnimationFrame(frame)
        }catch(e){fail(e)}
    }
    launch('cover')
    requestAnimationFrame(frame)
}
start().catch(fail)
