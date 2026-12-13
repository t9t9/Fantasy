import {readFileSync} from 'node:fs'
import assert from 'node:assert/strict'
import {engine} from './engine.mjs'
const {api,flags,flight,route,indices,vertices,ids}=await engine(readFileSync(new URL('../build/game.wasm',import.meta.url)))
console.log(vertices.length/12,'vertices', indices.length/3,'triangles',api.terrain(),'land batches')
assert.deepEqual(Array.from(route.slice(0,3)),[0,54,65])
assert.deepEqual(Array.from(route.slice(-5,-2)),[-192,48,741])
flags[4]=1
for(let j=0;j<9000&&flags[0]<12;j++){
    api.tick(0,0,0,0)
    if(j%120===0)for(let pass=0;pass<2;pass++){
        const n=api.view(j/120,1.6,1,0,0,19.5,pass)
        assert(n>0)
        for(let k=0;k<n;k++)assert(ids[k*18]+ids[k*18+1]<=indices.length)
    }
}
console.log('delivery',flight[8],Array.from(flags))
assert.equal(flags[0],12)
assert.equal(flags[2],0)
api.reset()
for(let j=0;j<120;j++)api.tick(1,1,1,0)
assert(flight[0]>0 && flight[1]>55 && flight[2]>0)
api.recover()
assert.equal(flags[2],1)
assert.equal(flight[1],55)
flags[5]=1
api.tick(1,0,0,1)
assert(flight[4]>0)
api.bell(523.25)
const pcm=new Int16Array(api.memory.buffer,api.mix(1,0),4800)
assert(pcm.some(sample=>sample>100)&&pcm.some(sample=>sample< -100))
console.log('PASS manual, recovery, free flight and native stereo synthesis')
