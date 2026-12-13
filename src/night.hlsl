// Christmas Night | linear HDR scene, reflected camera, atmospheric pass and display transform
cbuffer Frame : register(b0) {
    float4 eyeTime, forwardFocus, rightAspect, upMirror, sizeMode, hero;
    float4 modelX,modelY,modelZ;
};
Texture2D panorama : register(t0);
Texture2D facade : register(t1);
Texture2D street : register(t2);
Texture2D bazaar : register(t3);
Texture2D claus : register(t4);
Texture2D sleigh : register(t5);
Texture2D reflected : register(t6);
Texture2D scene : register(t7);
Texture2D depth : register(t8);
Texture2D blur : register(t9);
Texture2D overlay : register(t10);
Texture2D shadowMap : register(t11);
Texture2D shopfront : register(t12);
Texture2D bistro : register(t13);
float4 lightProjection(float3 p){
    float3 q=p-hero.xyz-float3(0,0,8);
    float3 toward=normalize(float3(.39,1.,-.51));
    float3 side=normalize(cross(toward,float3(0,1,0)));
    float3 up=cross(side,toward);
    return float4(dot(q,side)/19.,dot(q,up)/19.,.5-dot(q,toward)/96.,1);
}
SamplerState linearS : register(s0);
SamplerState pointS : register(s1);
#define eye eyeTime.xyz
#define time eyeTime.w
#define mirror upMirror.w
#define res sizeMode.xy
static const float3 fogColor=float3(.13,.155,.172);
static const float3 fire=float3(1,.461,.149);
float hash(float2 p){
    float3 q=frac(float3(p.xyx)*float3(.1031,.103,.0973));
    q+=dot(q,q.yzx+33.33);return frac((q.x+q.y)*q.z);
}
float noise(float2 p){
    float2 i=floor(p),f=frac(p);f=f*f*(3-2*f);
    return lerp(lerp(hash(i),hash(i+float2(1,0)),f.x),lerp(hash(i+float2(0,1)),hash(i+1),f.x),f.y);
}
float3 distantBlocks(float3 dir,float3 mist){
    float2 uv=float2(.438+.47*atan2(dir.x,dir.z),.369-.34*dir.y);
    float side=smoothstep(.478,.536,uv.x);
    float alt=.035+.32*abs(frac((uv.x-.5)*.66+.5)*2-1);
    uv.x=.012+abs(frac((uv.x-.012)/1.07+.5)*2-1)*.535;
    float3 city=panorama.SampleLevel(linearS,uv,1.2).rgb;
    city=lerp(city,panorama.SampleLevel(linearS,float2(alt,uv.y),1.2).rgb,side);
    return lerp(mist,pow(city,2.2)*float3(.62,.72,.83),.57);
}
float3 haze(float3 c, float3 wp){
    float d=length(wp-eye);
    d=lerp(d,length(wp.xz-eye.xz)*.83+abs(wp.y-eye.y)*.21,smoothstep(31,90,eye.y));
    float f=1-exp(-max(0,d-8)*(.00147+.0026*saturate(1-wp.y*.023)));
    float3 air=lerp(fogColor,float3(.268,.174,.102),saturate(1-wp.y*.056));
    f=lerp(f,1,smoothstep(690.,964.,d));
    if(d>530)air=lerp(air,distantBlocks(normalize(wp-eye),air),smoothstep(530,940,d));
    return lerp(c,air,f);
}
float4 project(float3 v){
    float z=dot(v,forwardFocus.xyz);
    return float4(dot(v,rightAspect.xyz)*forwardFocus.w/rightAspect.w,dot(v,upMirror.xyz)*forwardFocus.w,
        1.000075*z-.080006,z);
}
struct Full {float4 p:SV_POSITION; float2 uv:TEXCOORD0;};
Full vsFull(uint id:SV_VertexID){
    Full o;o.uv=float2((id<<1)&2,id&2);o.p=float4(o.uv*float2(2,-2)+float2(-1,1),0,1);return o;
}
float4 psSky(Full i):SV_TARGET{
    float2 p=i.uv*2-1;p.x*=rightAspect.w;
    if(sizeMode.z>0.5) {
        float2 v=p*float2(1./1.784,1.)/max(1.,rightAspect.w/1.784);
        v*=.98+.009*sin(.127*time);
        float3 c=panorama.SampleLevel(linearS,.5+v*.5,0).rgb;
        float shade=1-.86*(1-smoothstep(.27,.67,i.uv.x))*(.52+.48*smoothstep(.01,.45,i.uv.y));
        return float4(pow(c,2.2)*shade*.87,1);
    }
    float3 dir=normalize(forwardFocus.xyz*forwardFocus.w+rightAspect.xyz*p.x-upMirror.xyz*p.y);
    float a=atan2(dir.x,dir.z);
    float2 uv=float2(.503+.601*a,.427-asin(clamp(dir.y,-1.,1.))*1.114);
    uv.x=abs(frac(uv.x*.5+.5)*2.-1.);
    float3 c=panorama.SampleLevel(linearS,uv,0).rgb;
    float3 c2=panorama.SampleLevel(linearS,float2(.03+abs(frac((uv.x-.62)*1.31)*2-1)*.469,uv.y),0).rgb;
    c=lerp(c,c2,smoothstep(.572,.623,uv.x));
    if(uv.x<.02)c=panorama.SampleLevel(linearS,float2(abs(uv.x),uv.y),0).rgb;
    float3 sky=float3(.039,.075,.086)*(.72+.39*noise(dir.xz*8)+.18*noise(dir.xz*19));
    c=pow(c,2.2)*float3(.77,.96,1.08);
    c=lerp(sky,c,smoothstep(.001,.066,uv.y));
    float3 mist=lerp(fogColor,float3(.268,.174,.102),saturate(1-(eye.y+155*dir.y)*.056));
    c=lerp(c,mist,smoothstep(.388,.555,uv.y));
    c=lerp(c,mist,smoothstep(.215,.1+eye.y*.0015,abs(dir.x))*.15*smoothstep(.315,.421,uv.y));
    float avenue=(1-smoothstep(.01,.131,abs(dir.x)))*(1-smoothstep(-.102,.011,dir.y));
    c=lerp(c,mist,avenue);
    c=lerp(c,distantBlocks(dir,mist),smoothstep(32,83,eye.y)*smoothstep(.364,.529,uv.y));
    return float4(c+.012,1);
}
struct In {float3 p:POSITION; float3 n:NORMAL; float3 col:COLOR; float3 data:TEXCOORD;};
struct Surface {float4 p:SV_POSITION;float3 wp:POSITION;float3 n:NORMAL;float3 col:COLOR;float2 uv:TEXCOORD;nointerpolation int mat:ID;float3 local:TEXCOORD1;};
float3 modelVector(float3 v){
    return modelX.xyz*v.x+modelY.xyz*v.y+modelZ.xyz*v.z;
}
float3 turnHead(float3 v){
    float a=modelX.w,b=modelY.w;
    v.yz=float2(v.y*cos(b)-v.z*sin(b),v.y*sin(b)+v.z*cos(b));
    v.xz=float2(v.x*cos(a)+v.z*sin(a),v.z*cos(a)-v.x*sin(a));
    return v;
}
void pose(inout In i){
    if(i.data.x>=200){
        float3 pivot=float3(0,1.82,.31);
        i.p=turnHead(i.p-pivot)+pivot;
        i.n=turnHead(i.n);
        i.data.x-=100;
    }
    if(i.data.x>=100){
        i.p=hero.xyz+float3(0,1,0)+modelVector(i.p-float3(0,1,0));
        i.n=modelVector(i.n);i.data.x-=100;
    }
}
float3 clearWire(float3 p){
    float3 d=p-hero.xyz;
    float radius=length(float2(d.x,d.z*.47));
    float raised=max(p.y,hero.y+3.86);
    p.y=lerp(p.y,raised,(1-smoothstep(1.18,3.61,radius))*(1-smoothstep(0.,2.91,-d.y)));
    return p;
}
Surface vsSolid(In i){
    Surface o;o.local=i.p;
    pose(i);
    if(i.data.x==18)i.p=clearWire(i.p);
    o.p=project(i.p-eye);o.wp=i.p;o.n=i.n;o.col=i.col;o.uv=i.data.yz;o.mat=int(i.data.x+.5);return o;
}
float4 vsShadow(In i):SV_POSITION {pose(i);return lightProjection(i.p);}
float occlusion(float3 p,float3 n){
    float3 q=lightProjection(p+n*.027).xyz;
    float fringe=1-smoothstep(.81,1.,max(abs(q.x),abs(q.y)));
    float result=0;
    if(fringe<=0)return 1;
    [unroll]for(int j=-1;j<=1;++j){
        [unroll]for(int k=-1;k<=1;++k){
            float d=shadowMap.SampleLevel(pointS,.5+q.xy*float2(.5,-.5)+float2(k,j)*.00054,0).r;
            result+=step(d+.00037,q.z);
        }
    }
    return 1-result/9*fringe;
}
float3 illumination(float3 p,float3 n){
    float lambert=.5+.5*dot(n,normalize(float3(-.41,.78,.47)));
    float sky=saturate(.32+p.y*.023);
    float3 light=float3(.35,.47,.61)*(.32+.87*lambert)*sky;
    float3 q=float3(abs(p.x)-6,p.y-5.6,frac((p.z+1)/14)*14-7);
    light+=fire*(.13+.51*saturate(dot(n,-normalize(q))))*21/(1+dot(q,q));
    q=float3(abs(p.x)-9,p.y-1.74,frac((p.z-2)/14)*14-7);
    light+=fire*(.29+.56*saturate(dot(n,-normalize(q))))*7/(1+dot(q,q));
    q=p-hero.xyz;q.x=abs(q.x)-.85;q.y-=1.19;q.z+=1.45;
    light+=fire*.115/(.107+dot(q,q));
    return light;
}
float3 road(Surface i){
    float2 w=i.wp.xz;
    float puddle=noise(w*float2(2.25,.8))*.6+noise(w*5.6)*.3+noise(w*32)*.1;
    float grit=noise(w*87);
    float track=abs(frac((abs(w.x)-.38)/1.85)-.5);
    float bank=smoothstep(4.35,6.52,abs(w.x)+puddle*1.28);
    float frost=smoothstep(.58,.83,puddle+bank*.45+track*.18);
    float2 delta=float2(noise(w*6)-.5,noise(w*float2(12,83))-.5);
    float2 uv=i.p.xy/res+delta*float2(.017,.054)*(.42+grit);
    float3 spec=reflected.SampleLevel(linearS,uv,0).rgb;
    spec+=reflected.SampleLevel(linearS,uv+float2(.001,.014),0).rgb;
    spec+=reflected.SampleLevel(linearS,uv-float2(.001,.009),0).rgb;
    float3 asphalt=street.SampleLevel(linearS,float2(.333,.865)+abs(frac(w*float2(.092,.14))-.5)*float2(.217,.219),0).rgb;
    float3 albedo=lerp(float3(.031,.03,.029)+asphalt*.09,float3(.57,.61,.65),frost);
    if(abs(frac((w.y-26)/84+.5)-.5)<.021 && frac(w.x*.94)>.38)albedo+=.21;
    float3 light=illumination(i.wp,float3(0,1,0))*(.46+.54*occlusion(i.wp,float3(0,1,0)));
    float fresnel=pow(1-saturate(normalize(eye-i.wp).y),3.);
    return spec*(.064+.186*fresnel)*(1-.88*frost)+albedo*light*(.44+.83*grit);
}
float4 psSolid(Surface i):SV_TARGET{
    int id=i.mat;
    if(mirror>.5 && (id==8 || i.wp.y<.018)) discard;
    float3 p=i.wp,n=normalize(i.n),c=i.col,view=normalize(eye-p);
    float2 uv=i.uv;
    float2 plane=float2(dot(abs(n.xz),p.zx)+abs(n.y)*p.x,p.y+abs(n.y)*p.z);
    float speck=lerp(hash(floor(plane*156)),.5,smoothstep(5.,27.,length(eye-p)));
    float3 base=c*c;
    if(id==20 || id==21){
        bool glass=id==21;
        float2 grid=plane/(glass?float2(1.85,3.78):float2(2.65,3.47));
        float2 cell=floor(grid),f=abs(frac(grid)-.5);
        float2 aa=min(.24,fwidth(grid)*.53+.005);
        float2 limit=glass?float2(.46,.365):float2(.289,.304);
        float2 panes=1-smoothstep(limit-aa,limit+aa,f);
        float mask=panes.x*panes.y;
        float room=hash(float2(floor(cell.x/3),cell.y));
        float pane=hash(cell);
        float3 sky=lerp(float3(.026,.036,.054),float3(.117,.185,.236),saturate(p.y*.005));
        float3 R=reflect(-view,n);
        float2 coord=float2(.04+.42*abs(R.x),.41-.226*R.y);
        float3 reflectedCity=panorama.SampleLevel(linearS,coord,2).rgb;
        float3 glazing=(sky+reflectedCity*reflectedCity*.74)*(.26+.48*glass)*(.67+.38*pane);
        float litRoom=smoothstep(.62,.78,room*.72+pane*.28);
        float3 lamp=lerp(fire,float3(.75,.88,1),glass*.76*step(.51,hash(cell.yy)));
        float blinds=.64+.36*smoothstep(.13,.28,frac(grid.y)+.09*sin(cell.x));
        glazing+=lamp*litRoom*(.29+1.11*pane)*(.42+.58*frac(grid.y))*blinds;
        float3 wall=base*(.20+.14*n.x+.08*noise(plane*.28));
        if(!glass)wall*=.65+.35*smoothstep(.33,.43,f.x);
        float3 facadeColor=lerp(wall,glazing,mask);
        facadeColor*=1-.47*(1-smoothstep(.004,.046+aa.x,f.x));
        return float4(haze(facadeColor,p),1);
    }
    if(id==23){
        float2 streetCell=float2(abs(p.x)-6.7,frac((p.z-5)/14+.5)*14-7);
        float glow=1/(1+.16*dot(streetCell,streetCell));
        float3 wet=fire*glow*(.12+.46*noise(p.xz*float2(4,.72)));
        return float4(haze(wet+.034,p),1);
    }
    if(id==22){
        float2 q=p.xz;
        float2 joint=abs(frac(q*float2(.52,.24))-.5);
        float2 edge=max(fwidth(q)*.25,.002);
        float seam=max(smoothstep(.477-edge.x,.49+edge.x,joint.x),smoothstep(.48-edge.y,.49+edge.y,joint.y));
        float grain=noise(q*42);
        float drift=.48*noise(q*.31)+.28*noise(q*1.16)+.15*noise(q*5)+.09*grain;
        float cover=smoothstep(.34,.56,drift+.043*seam);
        float3 felt=sleigh.SampleLevel(linearS,float2(.03,.83)+abs(frac(q*.061)-.5)*float2(.59,.31),clamp(log2(length(eye-p)*.029),0,4)).rgb;
        float3 tar=(.035+felt*felt*.41)*(.85-.5*seam);
        float3 frost=float3(.46,.56,.64)*(.43+drift+.27*grain)*(1-.13*seam);
        float3 col=lerp(tar,frost,cover);
        float3 sheen=float3(.14,.205,.23)*pow(1-abs(view.y),3)*(1-cover)*(.45+grain);
        float boundary=smoothstep(0,.083,min(min(uv.x,1-uv.x),min(uv.y,1-uv.y)));
        return float4(haze((col*float3(.48,.55,.62)+sheen)*(.61+.39*boundary)*(.51+.49*occlusion(p,n)),p),1);
    }
    float3 lit=illumination(p,n);
    float3 emit=0;
    if(id==1){
        float alt=step(.5,c.b);
        float2 coord=lerp(float2(.373+.187*uv.x,lerp(.176,.228,uv.x)+uv.y*lerp(.65,.56,uv.x)),
                         float2(.04+.262*uv.x,lerp(.05,.118,uv.x)+uv.y*lerp(.802,.694,uv.x)),alt);
        float3 a=facade.SampleLevel(linearS,coord,clamp(log2(length(p-eye)*.099),0,4)).rgb;
        float2 rect=abs(uv-float2(.508,.474));
        float window=(1-smoothstep(.211,.25,rect.x))*(1-smoothstep(.296,.336,rect.y));
        float room=window*smoothstep(.17,.49,a.r);
        float3 masonry=pow(a,2.05)*float3(.9,.95,1.06)*c.g*(.64+.49*lit);
        float3 indoors=pow(a,2.4)*float3(2.21,1.74,1.2)*c.r*c.r;
        if(c.r<.3)indoors=lerp(indoors,float3(.014,.028,.041)*(.7+.5*uv.y),.68);
        float3 color=lerp(masonry*(.57+.43*occlusion(p,n)),indoors,room);
        color+=fire*(.044*c.r)/(1+dot(rect,rect)*26);
        return float4(haze(color,p),1);
    }
    if(id==2 || id==9){
        float2 b=plane*float2(3.47,8.9);
        b.x+=step(.5,frac(b.y*.5))*.5;
        float2 f=abs(frac(b)-.5);
        base*=.65+.45*hash(floor(b));
        base=lerp(base,.245,smoothstep(.437,.5,max(f.x,f.y))*.56);
        if(id==9){
            float2 g=plane/float2(2.45,3.5);
            float rnd=hash(floor(g)+floor(p.x*.04));
            float2 a=abs(frac(g)-.5);
            float2 tile=frac(plane*float2(.019,.028));
            float3 city=panorama.SampleLevel(linearS,float2(.012,.374)+tile*float2(.247,.144),1).rgb;
            base*=.7+city.r;
            emit=city*city*.53;
            if(a.x<.214 && a.y<.205){
                base*=.18;
                if(rnd>.55)emit=fire*(rnd-.48)*2.5*(a.x<.019?.16:1.)*(.17+.86*city.r)*(.61+.39*noise(plane*3));
                else emit=0;
            }
        }
    }
    if(id==32 || id==33 || id==34){
        float3 tex=id==32?shopfront.Sample(linearS,float2(.103,.437)+uv*float2(.168,.302)).rgb:
                         bistro.Sample(linearS,id==33?float2(.001,.524)+uv*float2(.114,.224):
                         float2(.014,.454)+float2(1-uv.x,uv.y)*float2(.14,.047)).rgb;
        return float4(haze(pow(tex,2.15)*c*(id==34?1.6:1.36),p),1);
    }
    if(id==35 || id==36){
        float3 ray=reflect(-view,n);
        float3 refl=panorama.SampleLevel(linearS,float2(.279+.22*ray.x,.394-.192*ray.y),2).rgb;
        float fresnel=pow(1-saturate(dot(view,n)),3);
        float3 coat=base*(lit+float3(.39,.31,.24))+(refl*refl+.032)*(id==36?.62:.13+.49*fresnel);
        coat+=fire*pow(saturate(dot(ray,normalize(float3(.37,.93,-.38)))),72);
        return float4(haze(coat,p),1);
    }
    if(id==3 || id==4){
        float3 tex=id==3?street.SampleLevel(linearS,float2(.001+.102*uv.x,.629+.219*uv.y),0).rgb:
             bazaar.SampleLevel(linearS,float2(.002+.119*uv.x,.387+.189*uv.y),0).rgb;
        return float4(haze(pow(tex,2.15)*c*1.32,p),1);
    }
    if(id==5){
        base*=.48+.46*noise(plane*3)+.23*speck;
        if(p.y>10 && abs(n.y)>.94){
            float2 grid=abs(frac(plane*float2(.9,.42))-.5);
            float wet=smoothstep(.43,.724,noise(plane*.59)*.63+noise(plane*2)*.37);
            base*=.84-wet*.41-.152*smoothstep(.48,.505,max(grid.x,grid.y));
        }
        if(p.y<.3){
            float2 cell=float2(abs(p.x)-9.32,frac((p.z-2)/14)*14-7);
            base*=(.38+.52*noise(plane*.88))*(.2+.8*smoothstep(.72,2.67,max(abs(cell.x),abs(cell.y)*.63)));
        }
    }
    if(id==6)return float4(haze(c,p),1);
    if(id==8)return float4(haze(road(i),p),1);
    if(id==10){
        clip(saturate(uv.y*3.2)+.69*noise(uv*float2(29,7))-.54);
        base*=.44+noise(plane*64)*1.66;
    }
    if(id==11)base*=.54+.48*noise(plane*float2(44,2))+.25*noise(plane*float2(164,12));
    if(id==24 || id==30 || id==31){
        // Sculpted skin, white locks and polished eyes use solid vertex pigments only.
        float3 key=normalize(float3(.51,.84,.63));
        float wrap=saturate((dot(n,key)+.32)/1.32);
        float rim=pow(1-saturate(dot(view,n)),3);
        float gloss=pow(saturate(dot(n,normalize(view+key))),id==31?93:35);
        float3 fill=float3(.47,.48,.55)+float3(.74,.56,.43)*wrap;
        if(id==24)fill+=float3(.22,.11,.085)*saturate(-n.y);
        float3 color=base*fill+gloss*(id==31?.37:.072)+rim*c*.113;
        return float4(haze(color*(.77+.23*occlusion(p,n)),p),1);
    }
    if(id==29){
        float flicker=.92+.06*sin(time*13+sin(time*17));
        float flame=exp(-23*(uv.y-.37)*(uv.y-.37));
        return float4(flicker*(float3(1.63,.57,.096)+float3(5,3,1)*flame),1);
    }
    if(id==12 || id==13 || id==14 || id==15 || id==7 || id==25 || id==26 || id==27 || id==28){
        float3 q=p-hero.xyz;
        float2 patch=i.local.xy+float2(.704,.383)*i.local.z;
        float nv=saturate(dot(n,view));
        float vel=claus.SampleLevel(linearS,float2(.68,.52)+frac(patch*.975)*float2(.041,.102),0).r;
        float leather=sleigh.SampleLevel(linearS,float2(.775,.604)+frac(patch*2)*float2(.038,.057),0).r;
        if(id==12){
            base*=.32+vel*1.71+noise(patch*216)*.247;
            emit+=c*pow(1-nv,3)*.22;
        }
        if(id==25 || id==26){
            float fiber=noise(uv*float2(id==25?24:481,id==25?5:61));
            base*=.47+.86*fiber+.26*noise(patch*337);
            emit+=c*((id==25?.131:.043)+.18*pow(1-nv,2.14));
            lit+=float3(.34,.28,.21)*max(.15,n.z);
        }
        if(id==27){
            float2 grain=float2(i.local.x+i.local.z,i.local.y+.21*i.local.z);
            float wood=noise(grain*float2(5,142)+noise(grain*6)*3);
            base*=.59+.56*wood+.18*leather;
            float3 ref=reflect(-view,n);
            float2 envUV=float2(.246+.226*ref.x,.368-.218*ref.y);
            float3 skyline=panorama.SampleLevel(linearS,envUV,2).rgb;
            emit+=skyline*skyline*(.15+.74*pow(1-nv,2));
            emit+=float3(.39,.52,.66)*pow(saturate(dot(ref,normalize(float3(.37,.89,-.33)))),44);
        }
        if(id==28)base*=.66+.42*noise(patch*136)+.1*sin(uv.x*478)*sin(uv.y*312);
        if(id==13)base*=.35+1.26*noise(patch*float2(191,53))+.45*speck;
        if(id==14)base*=.48+leather*1.53;
        if(id==14 || id==12 || id==15){
            float occl=saturate(length(float3(q.x,(q.y-1.24)*1.3,q.z+.53))-.14);
            base*=.45+.55*occl;
        }
        if(id==15){
            float2 motif=abs(frac(uv*5)-.5);
            float ink=1-smoothstep(.018,.049,abs(motif.x+motif.y-.317));
            base=lerp(base,float3(.74,.48,.18),.63*ink);
        }
        float v=saturate(dot(n,view)),rim=pow(1-v,3.3);
        float3 R=reflect(-view,n);
        float3 env=lerp(fire*.245,float3(.17,.25,.34),saturate(R.y*.93+.5));
        float3 key=normalize(float3(.52,.81,-.35));
        float high=pow(saturate(dot(R,key)),id==7?39:16);
        float3 l=float3(sign(q.x)*.85,1.19,-1.446)-q;
        float spec=pow(saturate(dot(R,normalize(l))),19.)/(.16+dot(l,l));
        if(id==7) {
            float streak=pow(abs(sin(R.x*8+R.z*11)),14);
            float3 city=panorama.SampleLevel(linearS,float2(.262+.242*R.x,.361-.238*R.y),1.5).rgb;
            emit=c*((env+fire*streak*.43)*(.28+rim)+city*city*.94+high*2.5+fire*spec);base*=.42;
        } else {
            lit+=float3(.39,.281,.206)*(.51+max(dot(n,key),0));
            emit+=(env*rim*.6+high*.09+fire*spec*.14)*(id==14||id==27?1:.42);
        }
    }
    float shadow=occlusion(p,n);
    return float4(haze(base*lit*(.885+.198*speck)*(.42+.58*shadow)+emit*(.78+.22*shadow),p),1);
}
struct Particle {float3 p:POSITION;float r:RADIUS;float3 c:COLOR;float kind:KIND;};
struct Billboard {float4 p:SV_POSITION;float2 uv:TEXCOORD;float4 col:COLOR;nointerpolation float kind:KIND;};
Billboard vsGlow(Particle s,uint id:SV_VertexID){
    Billboard o;
    float2 uv=float2(id&1,id>>1)*2-1;
    float3 p=s.p;
    if(s.kind==6){p=clearWire(p);s.kind=0;}
    if(s.kind==2){
        float seed=hash(p.xz);
        float a=frac(time*.133+seed);
        p+=float3(a*1.9,s.r*(1+a*3),.16);
        s.r*=.87+a;
        s.c*=1-a;
        uv+=float2(seed,a*2);
    }
    float d=length(p-eye);
    float fade=exp(-.0053*d);
    if(s.kind==0){
        s.r=max(s.r,d*.00265);
        fade*=saturate(d*.37);
    }
    if(s.kind==7) fade*=saturate((d-81)/77)*saturate((340-d)/88);
    if(s.kind==9){fade=exp(-.0026*d);s.r=max(s.r,d*.007);}
    if(s.kind==1){
        float defocus=saturate((4.9-d)*.245);
        s.r*=1+defocus*3;
        fade*=saturate((d-.21)*1.7)*saturate((27-d)*.12)*(.75-defocus*.55);
    }
    float2 xy=float2(id&1,id>>1)*2-1;
    float3 off=(rightAspect.xyz*xy.x+upMirror.xyz*xy.y)*s.r;
    if(s.kind==3)off=float3(xy.x*s.r,0,xy.y*s.c.y);
    if(s.kind==4)off=float3(xy.x*s.r,0,xy.y*s.r);
    o.p=project(p-eye+off);
    o.uv=uv;
    o.col=float4(s.c,fade);
    o.kind=s.kind;
    if(s.kind==2)o.col.w=hash(s.p.xz);
    return o;
}
float4 psGlow(Billboard i):SV_TARGET{
    float2 uv=i.uv;
    float3 c=i.col.rgb;
    float a=i.col.w;
    if(i.kind==2){
        float t=frac(time*.133+a);
        float2 center=uv-float2(a,2*t);
        float v=noise(uv*3.3)*.58+noise(uv*8.1)*.25+noise(uv*16)*.17;
        float alpha=saturate(1-dot(center,center))*.48*v;
        return float4(c*alpha,alpha*.64);
    }
    float r=dot(uv,uv);
    if(i.kind==8)return float4(c*exp(-r*5.5)*saturate(1-r)*a,0);
    if(i.kind==3)return float4(0,0,0,pow(saturate(1-r),2)*c.r);
    if(i.kind==4)return float4(c*saturate(1-r)*a,0);
    if(i.kind==7){
        float v=(exp(-r*19)+.18*exp(-r*3))*a;
        return float4(c*v,0);
    }
    if(i.kind==5) {
        float v=exp(-r*4)*saturate(1-r)*a;
        return float4(c*v,v*.11);
    }
    if(i.kind==1){
        float flake=saturate(1-r)*a;
        return float4(c*flake,flake*.89);
    }
    float strength=exp(-r*93)*2.67+exp(-r*14)*.216+.068*pow(saturate(1-r),2);
    return float4(c*strength*a,0);
}
float4 psBright(Full i):SV_TARGET{
    float3 c=0;
    [unroll]for(int j=0;j<4;j++){
        float2 d=(float2(j&1,j>>1)*2-1)/res;
        float3 q=scene.SampleLevel(linearS,i.uv+d,0).rgb;
        c+=min(q,8)*smoothstep(.36,1.33,max(q.r,max(q.g,q.b)));
    }
    return float4(c*.25,1);
}
float4 psBlur(Full i):SV_TARGET{
    float2 d=(sizeMode.w>0?float2(sizeMode.w,0):float2(0,-sizeMode.w))/res;
    float3 sum=blur.Sample(linearS,i.uv).rgb*.227027;
    sum+=(blur.Sample(linearS,i.uv+1.384615*d).rgb+blur.Sample(linearS,i.uv-1.384615*d).rgb)*.316216;
    sum+=(blur.Sample(linearS,i.uv+3.230769*d).rgb+blur.Sample(linearS,i.uv-3.230769*d).rgb)*.070270;
    return float4(sum,1);
}
float zView(float2 uv){return .080006/(1.000075-depth.SampleLevel(pointS,uv,0).r);}
float3 fxaa(float2 uv){
    float2 px=1./res;
    float3 c=scene.SampleLevel(linearS,uv,0).rgb;
    float3 l=float3(.299,.587,.114);
    float nw=dot(scene.SampleLevel(linearS,uv-px*.68,0).rgb,l);
    float ne=dot(scene.SampleLevel(linearS,uv+float2(.68,-.68)*px,0).rgb,l);
    float sw=dot(scene.SampleLevel(linearS,uv+float2(-.68,.68)*px,0).rgb,l);
    float se=dot(scene.SampleLevel(linearS,uv+px*.68,0).rgb,l);
    float2 d=float2(sw+se-nw-ne,nw+sw-ne-se);
    float2 steps=clamp(d/(.03125+min(abs(d.x),abs(d.y))),-4.,4.)*px;
    float3 a=.5*(scene.SampleLevel(linearS,uv+steps*.21,0).rgb+scene.SampleLevel(linearS,uv-steps*.21,0).rgb);
    return lerp(c,a,.73*saturate(length(d)*7));
}
float4 psFinish(Full i):SV_TARGET{
    float2 uv=i.uv;
    float3 c=fxaa(uv);
    if(sizeMode.z<.5){
        float z=zView(uv);
        float ao=0;
        [unroll]for(int j=0;j<8;j++){
            float a=j*2.4;
            float2 delta=float2(sin(a),cos(a))*(.0014+.004*(j%3));
            float diff=z-zView(uv+delta);
            ao+=smoothstep(.017,.12,diff)*(1-smoothstep(.13,1.24,diff));
        }
        c*=1-.048*ao;
    }
    c+=blur.SampleLevel(linearS,uv,0).rgb*.226;
    if(sizeMode.z<.5){
        c*=float3(.61,.63,.66);
        c=lerp(dot(c,float3(.212,.715,.073)),c,.89);
    }
    c*=1.02-.82*dot(uv-.5,uv-.5);
    c*=float3(.99,1.012,1.026);
    c=saturate((c*(2.51*c+.03))/(c*(2.43*c+.59)+.14));
    c=pow(c,1./2.2);
    c+=.018*(hash(i.p.xy+frac(time)*210)-.5);
    float4 ui=overlay.SampleLevel(linearS,uv,0);
    return float4(c*(1-ui.a)+ui.rgb,1);
}
