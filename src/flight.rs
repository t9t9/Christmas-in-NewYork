// Simulation is the authoritative owner of flight, route and scoring. World units are metres.
#![no_std]

#[repr(C)]
#[derive(Default, Clone, Copy)]
pub struct Position { x:f32, y:f32, z:f32 }
#[repr(C)]
#[derive(Default)]
pub struct Flight {
    pos:Position, velocity:Position, target:Position, launch:Position,
    time:f32, remaining:f32, distance:f32, gift:f32, feedback:f32, missed:f32,
    delivered:i32, score:i32, streak:i32, state:i32, in_range:i32, free:i32, last:i32,
    boost:i32,
}
const STOPS: [Position; 9] = [
    Position{x:-12.1,y:19.7,z:46.0},
    Position{x:12.1,y:9.2,z:112.0},
    Position{x:8.4,y:2.3,z:177.0},
    Position{x:-12.1,y:12.7,z:234.0},
    Position{x:12.1,y:23.2,z:302.0},
    Position{x:-12.1,y:16.2,z:372.0},
    Position{x:-8.4,y:2.3,z:429.0},
    Position{x:12.1,y:12.7,z:506.0},
    Position{x:-12.1,y:26.7,z:578.0}
];
#[no_mangle]
pub extern "C" fn night_init(s:&mut Flight, free:i32)->usize {
    *s=Flight {pos:Position{x:0.,y:23.,z:0.},velocity:Position{x:0.,y:0.,z:8.},
                remaining:180.,target:STOPS[0],free,..Flight::default()};
    range(s);
    core::mem::size_of::<Flight>()
}
fn range(s:&mut Flight) {
    let dx=s.pos.x-s.target.x;
    let dy=s.pos.y+0.7-s.target.y;
    let dz=s.pos.z-s.target.z;
    let r=dx*dx+dy*dy+dz*dz;
    s.distance=unsafe {sqrtf(r)};
    s.in_range=(s.free==0 && r<11.5*11.5 && dy.abs()<5.0 && s.gift<=0.) as i32;
}
extern "C" { fn sqrtf(x:f32)->f32; }
fn axis(k:i32,positive:i32,negative:i32)->f32{
    ((k&positive!=0) as i32 - (k&negative!=0) as i32) as f32
}
fn integrate(p:&mut f32,v:&mut f32,goal:f32,response:f32,dt:f32,lo:f32,hi:f32) {
    *v+=(goal-*v)*response*dt;
    *p+=*v*dt;
    if *p<lo || *p>hi { *p=p.max(lo).min(hi); *v=0.; }
}
// Caller supplies fixed 120 Hz ticks. A throw is edge triggered, including on a long frame.
#[no_mangle]
pub extern "C" fn night_tick(s:&mut Flight,keys:i32,throw:bool) {
    if s.state!=0 { return; }
    let dt=1./120.;
    s.time+=dt;
    if s.free==0 {s.remaining=(s.remaining-dt).max(0.);}
    s.feedback=(s.feedback-dt).max(0.);
    s.missed=(s.missed-dt).max(0.);
    let forward=axis(keys,4,8);
    let climb=axis(keys,16,32);
    let steer=axis(keys,2,1);
    let dz=s.target.z-s.pos.z;
    // Brake into a hover at the active address. Manual throttle always takes priority.
    let mut cruise=if s.free==1 || s.gift>0. { 9. } else { ((dz-2.)*0.88).clamp(-7.,10.) };
    s.boost=(keys&64!=0 && keys&(128|8)==0) as i32;
    if forward!=0. { cruise=if forward>0. {17.} else {-10.}; }
    if s.boost!=0 {cruise=52.;}
    if keys&128!=0 {cruise=0.;}
    let p=&mut s.pos;
    let v=&mut s.velocity;
    integrate(&mut p.x,&mut v.x,steer*7.5,5.4,dt,-9.4,9.4);
    integrate(&mut p.y,&mut v.y,climb*7.8,5.8,dt,1.05,120.);
    // Stall roofs and trees occupy the verges, leaving a pedestrian flight lane.
    if p.y<8. {
        let side=if p.y<2.0 {2.92} else { (2.92+(p.y-2.)*1.75).min(5.0+(p.y-1.)*0.64) };
        p.x=p.x.max(-side).min(side);
    }
    integrate(&mut p.z,&mut v.z,cruise,3.8,dt,-16.,632.);
    if s.free==1 {
        if p.z>=631. {p.z=-15.;}
        return;
    }
    range(s);
    if s.gift>0. {
        s.gift-=dt;
        if s.gift<=0. {
            s.delivered+=1;
            s.score+=s.last;
            s.feedback=1.75;
            if let Some(next)=STOPS.get(s.delivered as usize) { s.target=*next; range(s); }
            else { s.state=1; s.score+=s.remaining as i32*5; }
        }
    } else if throw {
        if s.in_range==1 {
            s.launch=s.pos;
            s.launch.y+=1.6;
            s.gift=1.;
            s.in_range=0;
            s.streak+=1;
            s.last=100+((12.-s.distance)*20.) as i32 + 25*(s.streak-1);
            s.missed=0.;
        } else {
            s.missed=1.3; s.streak=0;
        }
    }
    if s.remaining<=0. && s.state==0 && s.gift<=0. {s.state=2;}
}

// Per-instance vertex data consumed directly by D3D. Keep the snow world-locked when turning.
#[repr(C)]
pub struct Sprite { p:Position, radius:f32, color:Position, kind:f32 }
fn random(seed:&mut u32)->f32 {
    *seed=seed.wrapping_mul(1664525).wrapping_add(1013904223);
    (*seed>>8) as f32 / 16777216.
}
fn wrap(x:f32,span:f32)->f32 {
    let q=x/span;
    (q - (q as i32) as f32 + if q<0.{0.5}else{-0.5})*span
}
/// # Safety
/// 'out' is a contiguous C++ allocation for count instances.
#[no_mangle]
pub unsafe extern "C" fn night_snow(out:*mut Sprite,count:usize,eye:Position,t:f32) {
    let mut seed=77777;
    for i in 0..count {
        let big=i%7==0;
        let span=if big { 24. } else { 58. };
        let drift=random(&mut seed);
        let wind=t*(0.36+drift*0.75);
        let speed=0.68+random(&mut seed)*1.15;
        let x=eye.x+wrap(random(&mut seed)*span-eye.x+wind,span);
        let y=eye.y+wrap(random(&mut seed)*span-eye.y-t*speed,span);
        let z=eye.z+wrap(random(&mut seed)*span-eye.z-t*0.16,span);
        let r=random(&mut seed);
        let b=0.34+r*0.84;
        *out.add(i)=Sprite{p:Position{x,y,z},radius:0.009+0.026*r,
             color:Position{x:b,y:b,z:b*0.98},kind:1.};
    }
}
