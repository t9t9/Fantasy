export async function engine(bytes){
    const unsupported=()=>52 // WASI ENOSYS, no filesystem needed
    const {instance}=await WebAssembly.instantiate(bytes,{wasi_snapshot_preview1:{
        fd_close:unsupported,fd_write:unsupported,fd_seek:unsupported
    }})
    const api=instance.exports
    api._initialize()
    const ptr=api.boot(), memory=api.memory.buffer
    const [v,n,i,count,f,g,noise,cam,list,ship,shipCount]=new Uint32Array(memory,ptr,12)
    return {
        api,ship,shipCount,
        vertices:new Float32Array(memory,v,n*12),indices:new Uint32Array(memory,i,count),
        field:new Uint8Array(memory,noise,64**3),route:new Float32Array(memory,g,60),
        camera:new Float32Array(memory,cam,14),flight:new Float32Array(memory,f,14),
        flags:new Uint32Array(memory,f+56,7),ids:new Uint32Array(memory,list,4096*18),
        transforms:new Float32Array(memory,list,4096*18)
    }
}
