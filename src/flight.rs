//! Simulation, route authoring and the terrain sampler shared with the mesh builder.
//! All positions are in metres. The C ABI passes only plain fixed-layout records.
#![no_std]
use core::f32::consts::{PI, TAU};
extern "C" {
    fn sinf(a: f32) -> f32;
    fn cosf(a: f32) -> f32;
    fn atan2f(a: f32, b: f32) -> f32;
    fn sqrtf(a: f32) -> f32;
    fn floorf(a: f32) -> f32;
}
fn sin(a:f32)->f32 { unsafe {sinf(a)} }
fn cos(a:f32)->f32 { unsafe {cosf(a)} }
fn atan(a:f32,b:f32)->f32 {unsafe {atan2f(a,b)}}
fn sqrt(a:f32)->f32 { unsafe {sqrtf(a)} }
fn floor(a:f32)->f32 { unsafe {floorf(a)} }
fn angle(mut r:f32)->f32 {
    while r>PI { r-=TAU; }
    while r< -PI { r+=TAU; }
    r
}
fn limit(x:f32,lo:f32,hi:f32)->f32 {if x<lo {lo} else if x>hi {hi} else {x}}
fn fade(x:f32)->f32 {x*x*(3.-2.*x)}
fn mix(a:f32,b:f32,t:f32)->f32 { a+(b-a)*t }
#[repr(C)]
#[derive(Copy,Clone,Default)]
pub struct Vec3 {x:f32,y:f32,z:f32}
impl Vec3 {
    fn len(self)->f32 { sqrt(self.x*self.x+self.y*self.y+self.z*self.z) }
    fn delta(self,b:Self)->Self { v(self.x-b.x,self.y-b.y,self.z-b.z) }
}
const fn v(x:f32,y:f32,z:f32)->Vec3 {Vec3{x,y,z}}
const ROUTE:[Vec3;12]=[
    v(0.,54.,65.),v(1.,49.,143.),v(-22.,58.,222.),v(-14.,72.,299.),
    v(31.,66.,375.),v(96.,46.,444.),v(126.,26.,519.),v(105.,12.,598.),
    v(51.,13.,662.),v(-26.,19.,715.),v(-109.,32.,744.),v(-192.,48.,741.)
];
#[repr(C)]
#[derive(Copy,Clone,Default)]
pub struct Gate {pos:Vec3, yaw:f32, radius:f32}
fn gate(i:usize)->Gate {
    let p=ROUTE[if i<12 {i} else {11}];
    let prev=if i==0 {v(0.,55.,0.)} else {ROUTE[if i<12 {i-1} else {11}]};
    let next=if i<11 { ROUTE[i+1] } else {p};
    Gate{pos:p,yaw:atan(next.x-prev.x,next.z-prev.z),radius:if i==11 {9.} else {7.5}}
}
#[no_mangle]
pub extern "C" fn postal_gate(i:u32)->Gate {gate(i as usize)}

#[repr(C)]
#[derive(Copy,Clone,Default)]
pub struct Flight {
    pos:Vec3,yaw:f32,speed:f32,vy:f32,bank:f32,turn:f32,elapsed:f32,burst:f32,
    flash:f32,impact:f32,combo:f32,propeller:f32,
    next:u32,perfect:u32,crashes:u32,running:u32,assist:u32,free:u32,assisted:u32
}
#[repr(C)]
pub struct Input { throttle:f32,steer:f32,lift:f32,boost:u32 }
#[repr(C)]
pub struct Obstacle {p:Vec3,radius:f32,low:f32,high:f32}
fn checkpoint(s:&mut Flight) {
    let last=if s.next==0 {v(0.,55.,0.)} else {gate((s.next-1) as usize).pos};
    s.pos=last;
    let d=gate(s.next as usize).pos.delta(last);
    s.yaw=atan(d.x,d.z);
    s.speed=0.;s.turn=0.;s.bank=0.;s.vy=0.;s.burst=0.;s.combo=0.;
}
#[no_mangle]
pub extern "C" fn postal_reset(s:&mut Flight){
    *s=Flight::default();
    checkpoint(s);
}
#[no_mangle]
pub extern "C" fn postal_recover(s:&mut Flight){
    checkpoint(s);
    if s.running!=0 && s.free==0 && s.next<12 {s.elapsed+=3.;s.crashes+=1;}
    s.impact=1.2;
}
#[no_mangle]
pub unsafe extern "C" fn postal_tick(s:&mut Flight, input:&Input, obstacles:*const Obstacle,count:u32, dt:f32) {
    let h=limit(dt,0.,0.025);
    s.propeller+=h*(4.+s.speed*2.4);
    s.flash=limit(s.flash-h,0.,2.);
    s.impact=limit(s.impact-h,0.,2.);
    s.burst=limit(s.burst-h,0.,4.);
    if s.free==0 && s.next>=12 {return;}
    if input.throttle>0. || input.lift!=0. || input.steer!=0. || input.boost!=0 || s.assist!=0 { s.running=1; }
    if s.running==0 {return;}
    if s.free==0 {s.elapsed+=h;}
    let g=gate(s.next as usize);
    let d=g.pos.delta(s.pos);
    let dist=sqrt(d.x*d.x+d.z*d.z);
    let diff=angle(atan(d.x,d.z)-s.yaw);
    let mut steer=input.steer;
    let mut lift=input.lift;
    let mut target=if input.throttle<0. {0.} else if input.boost!=0 {24.} else if input.throttle>0. {17.} else {9.};
    if s.free==0 && s.assist!=0 {
        s.assisted=1;
        target=if diff.abs()>0.8 {2.} else if input.boost!=0 {22.} else {15.};
        if input.throttle<0. {target=0.;}
        if steer==0. {steer=limit(diff*2.8,-1.,1.);}
        if lift==0. {lift=limit(d.y*target/((dist+0.5)*9.),-1.,1.);}
    } else if s.free==0 && dist<34. && diff.abs()<0.34 {
        // Mild magnetic capture for a near miss. Manual input always wins.
        if steer==0. {steer=diff*1.65;}
        if lift==0. && d.y.abs()<7. {lift=limit(d.y*0.14,-1.,1.);}
    }
    if s.burst>0. && target>=9. {target+=3.2;}
    s.turn=mix(s.turn,steer*1.24,h*7.);
    s.yaw=angle(s.yaw+s.turn*h);
    s.bank=mix(s.bank,-s.turn*0.35,h*5.);
    s.speed=mix(s.speed,target,h*if target>0. {1.65} else {4.});
    s.vy=mix(s.vy,lift*9.,h*5.);
    let old=s.pos;
    s.pos.x+=sin(s.yaw)*s.speed*h;
    s.pos.z+=cos(s.yaw)*s.speed*h;
    s.pos.y=limit(s.pos.y+s.vy*h,4.8,156.);
    if s.impact<=0. && count>0 {
        for ob in core::slice::from_raw_parts(obstacles,count as usize) {
            let q=s.pos.delta(ob.p);
            if q.y>ob.low-1.5 && q.y<ob.high+2. && q.x*q.x+q.z*q.z<(ob.radius+1.25)*(ob.radius+1.25) {
                if s.free==0 {postal_recover(s);}
                else {s.pos=old;s.speed=0.;s.vy=0.;}
                return;
            }
        }
    }
    if s.free!=0 {return;}
    let after=g.pos.delta(s.pos);
    let plane=|a:Vec3| a.x*sin(g.yaw)+a.z*cos(g.yaw);
    if (plane(d)*plane(after)<=0. || plane(after).abs()<0.22) && after.len()<g.radius {
        s.next+=1;s.flash=1.65;
        if after.len()<3.35 {s.perfect+=1;s.burst=2.1;s.combo+=1.;}
        else {s.combo=0.;}
        if s.next==12 {s.speed=0.;s.bank=0.;s.vy=0.;s.assist=0;}
    } else if after.len()>210. {postal_recover(s);}
}

// Reproducible trilinear noise for density fields and tiled GPU textures.
fn hash(mut n:u32)->u32 {
    n^=n>>16;n=n.wrapping_mul(0x7feb352d);
    n^=n>>15;n=n.wrapping_mul(0x846ca68b);n^(n>>16)
}
fn lattice(x:i32,y:i32,z:i32)->f32 {
    let n=(x as u32).wrapping_mul(1234577)^(y as u32).wrapping_mul(1899337)^(z as u32).wrapping_mul(76963);
    ((hash(n)>>8) as f32)/16777216.
}
fn noise(x:f32,y:f32,z:f32)->f32 {
    let (a,b,c)=(floor(x),floor(y),floor(z));
    let (u,w,t)=(fade(x-a),fade(y-b),fade(z-c));
    let (i,j,k)=(a as i32,b as i32,c as i32);
    let layer=|k| {
        let line=|j| mix(lattice(i,j,k),lattice(i+1,j,k),u);
        mix(line(j),line(j+1),w)
    };
    mix(layer(k),layer(k+1),t)
}
#[no_mangle]
pub extern "C" fn postal_rock(seed:f32,x:f32,y:f32,z:f32)->f32 {
    let mut f=1.65;let mut amp=0.39;let mut sum=0.;
    for _ in 0..6 {
        sum+=(noise(seed*3.+x*f,seed+y*f*0.83,z*f)-0.5)*amp;
        f*=2.14; amp*=0.53;
    }
    sum
}
#[no_mangle]
pub unsafe extern "C" fn postal_volume(out:*mut u8, size:u32) {
    for i in 0..size { *out.add(i as usize)=(hash(i.wrapping_add(197))>>24) as u8; }
}
