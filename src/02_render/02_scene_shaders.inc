// ---- scene shaders: sky, haze, reflections, lamps and every procedural material ----

// Shared by every stage that needs light, sky or weather. The Frame block is filled once per frame by Renderer::environment().
static const char *GLSL_COMMON = R"GLSL(
layout(std140) uniform Frame{ mat4 uSh[4]; vec4 uPal[18],uPud[16],uRip[8]; vec4 uSunT,uSunC,uSky,uMoon,uEnvA,uEnvB,uGridP,uFog,uRainP; mat4 uRainM; vec4 uLie; };
#define uSun uSunT.xyz
#define uTime uSunT.w
#define uSunCol uSunC.rgb
#define uExp uSunC.a
#define uNight uEnvA.x
#define uWet uEnvA.y
#define uRain uEnvA.z
#define uHomes uEnvA.w
#define uOffice uEnvB.x
#define uGain uEnvB.y
#define uCloud uEnvB.z
#define uNPud int(uEnvB.w)
uniform vec3 uCam; uniform vec2 uRes; uniform sampler2D uNoise,uLDat,uLying; uniform usampler2D uLIdx;
const float PI=3.14159265;
float h11(float p){p=fract(p*.1031);p*=p+33.33;p*=p+p;return fract(p);}
float h21(vec2 p){vec3 q=fract(vec3(p.xyx)*.1031);q+=dot(q,q.yzx+33.33);return fract((q.x+q.y)*q.z);}
vec2 h22(vec2 p){vec3 q=fract(vec3(p.xyx)*vec3(.1031,.1030,.0973));q+=dot(q,q.yzx+33.33);return fract((q.xx+q.yz)*q.zy);}
float nsl(vec2 p,float l){return textureLod(uNoise,p,l).r;}
// The chip finds a derivative, and with it which of the smaller copies texture() reads, by comparing the four pixels of a small block. Where only some of the four
// take a branch it is undefined: a few pixels then differ from one run to the next, and edges get dashes. So no dFdx, fwidth or texture() of something with smaller
// copies where a branch or an early return depends on the pixel. What is read there brings its derivatives along: a mat3x2 is a point and its two derivatives, and
// what scales or turns it does so to all three.
mat3x2 by(mat3x2 m,vec2 k){return mat3x2(m[0]*k,m[1]*k,m[2]*k);}
vec4 tx(sampler2D t,mat3x2 m,vec2 o){return textureGrad(t,m[0]+o,m[1],m[2]);}
float lum(vec3 c){return dot(c,vec3(.25,.66,.09));}
float toSun(vec3 d){ return dot(normalize(d.xz+1e-5),normalize(uSky.xz+1e-5))*.5+.5; }      // 1 towards the sun's side of the horizon, 0 away from it
vec3 hazeCol(vec3 d){ float az=toSun(d); return mix(uPal[7].rgb,uPal[6].rgb,az*az*az); }
vec3 skyCol(vec3 d){
  float h=clamp(d.y,0.,1.), s=max(dot(d,uSky.xyz),0.), az=toSun(d), a3=az*az*az;
  vec3 c=mix(mix(uPal[1].rgb,uPal[0].rgb,a3),mix(uPal[3].rgb,uPal[2].rgb,a3*az),smoothstep(0.,.26,h)); c=mix(c,uPal[4].rgb,smoothstep(.12,.80,h));
  return c+uPal[5].rgb*(pow(s,7.)*.42+pow(s,80.)*1.1);
}
// What a shiny surface at height y sees: sky, plus a believable street canyon near the horizon with its windows lit at night.
vec3 envAt(vec3 d,float rough,float y){
  vec3 c=skyCol(vec3(d.x,abs(d.y),d.z));
  float az=atan(d.z,d.x)*9.; float id=floor(az); float top=(.16+.34*h11(id+3.))/(1.+max(y-6.,0.)*.016);
  float w=mix(.004,.25,rough), b=1.-smoothstep(top-w,top+w,d.y);
  vec2 g=vec2(fract(az)*5.,d.y*34.); vec2 f=abs(fract(g)-.5);
  float win=smoothstep(.36+rough*.5,.30-rough*.8,max(f.x,f.y))*(1.-smoothstep(.05,.4,rough)), lit=step(1.-uHomes*.45,h21(floor(g)+id));
  vec3 bc=mix(vec3(.15,.11,.09),vec3(.22,.19,.17),h11(id))*uPal[16].w; bc=mix(bc,vec3(.07,.09,.13)*uPal[16].w,win*.7);
  bc*=.65+.75*max(dot(normalize(d.xz+1e-4),-normalize(uSky.xz+1e-5)),0.); bc+=vec3(.55,.36,.20)*uGain*mix(uHomes*.10,win*lit*.5,1.-smoothstep(.05,.4,rough));
  c=mix(c,bc,b);
  if(d.y<0.) c=mix(c,uPal[16].rgb,smoothstep(0.,-.12-rough*.3,d.y));
  return c;
}
// Aerial perspective: a light, height-dependent haze. A kilometre of street stays readable; rain and fog thicken it.
float hazeAmt(vec3 p){ vec3 v=p-uCam; float d=length(v),k=v.y/uFog.y,h=exp(-max(uCam.y,0.)/uFog.y)*(abs(k)>.001?(1.-exp(-k))/k:1.); return 1.-exp(-d*uFog.x*h-uFog.z*(1.-exp(-d/170.))*min(h,1.)); }
vec3 fogged(vec3 c,vec3 p){ return mix(c,hazeCol(p-uCam),min(hazeAmt(p),.97)); }
// ---- lamps, headlights, sirens, neon. Each cell of a map-aligned grid lists the lights that reach it, strongest first ----
void lamps(vec3 p,vec3 n,vec3 v,float rough,float wrap,inout vec3 dif,inout vec3 spe){
  if(uGridP.w<.5) return; ivec2 c=ivec2(floor((p.xz-uGridP.xy)*uGridP.z)); if(min(c.x,c.y)<0||max(c.x,c.y)>=96) return; float a=max(rough*rough,.02),a2=a*a;
  for(int k=0;k<16;k++){ uint q=texelFetch(uLIdx,ivec2(c.x*4+(k>>2),c.y),0)[k&3]; if(q==0u) return; int i=int(q)-1;
    vec4 A=texelFetch(uLDat,ivec2(0,i),0); vec3 L=A.xyz-p; float d2=dot(L,L),w=1.-d2*A.w; if(w<=0.) continue; vec4 B=texelFetch(uLDat,ivec2(1,i),0); L*=inversesqrt(d2+1e-4);
    float at=w*w/(1.+d2*A.w*7.),gz=.22,hi=24.; if(B.w>0.){ vec4 D=texelFetch(uLDat,ivec2(2,i),0); float c=clamp((-dot(L,D.xyz)-B.w)/(1.-B.w),0.,1.); at*=D.w>.5?c*c*(1.8-.8*c)*mix(1.,.16,smoothstep(-.015,.07,-L.y)):smoothstep(0.,.45,c); if(D.w>.5){ gz=.12; hi=7.; at*=min(1.,.2+d2*.02)*mix(.36,1.,abs(n.y)); } } if(at<.002) continue;      // a headlight is brightest in its middle, fades out sideways and is cut off above the lamp, so that it lights the road and not the faces
    float nl=dot(n,L); if(B.w>0.) nl=mix(nl,1.,gz*step(0.,nl)); dif+=B.rgb*(at*max((nl+wrap)/(1.+wrap),0.));
    if(rough<.8){ vec3 H=normalize(L+v); float nh=clamp(dot(n,H),0.,1.),dd=nh*nh*(a2-1.)+1.; spe+=B.rgb*(at*min(a2/(dd*dd),hi)*.25*clamp(nl,0.,1.)*(.04+.96*pow(1.-clamp(dot(v,H),0.,1.),5.))); } }
}
// The city's street lamps beyond the reach of real lights: pools along the kerbs, seen from afar as strings of orange. x: strength at p
float lampGlow(vec3 p){ float d=length(p.xz-uCam.xz),f=smoothstep(120.,175.,d); if(f<=0.||uNight<=.01) return 0.; vec2 q=p.xz; float in_=step(-478.,q.x)*step(q.x,1908.),lo=in_>0.?p.y:q.x<-1370.?p.y-40.:p.y-2.; f*=mix(.14,1.,in_); float r=(.55+.45*cos(q.x*.2417))*(.55+.45*cos(q.y*.2417)); return f*uNight*exp(-max(lo-1.,0.)*.13)*mix(.45,.35+r,exp(-d*.0018)); }
// ---- rain lying on the ground. x: damp, y: standing water, z: depth ----
vec3 pools(vec2 p){ if(uWet<.01) return vec3(0.); float n=nsl(p*.021,1.)*.55+nsl(p*.093+.31,1.)*.45; return vec3(uWet,smoothstep(.565,.625,n+uWet*.055)*smoothstep(.15,.7,uWet),clamp((n-.55)*6.,0.,1.)); }
// ---- puddles that somebody has painted: like pools, but where he wanted them, also when it is dry. w: there is water of the new kind instead
vec4 lain(vec3 p){ if(uLie.z<.5) return vec4(0.); vec2 c=p.xz-uLie.xy; if(min(c.x,c.y)<1.||c.x>uLie.z-1.||c.y>uLie.w-1.) return vec4(0.);
  vec4 t=texelFetch(uLying,ivec2(c),0); if(abs(dot(floor(t.ba*255.+.5),vec2(.01,2.56))-100.-p.y)>.9) return vec4(0.); vec2 w=textureLod(uLying,c/uLie.zw,0.).rg; float far=step(.02,w.y); if(w.x<.02) return vec4(0.,0.,0.,far);
  float k=min(w.x+(nsl(p.xz*.083,1.)-.5)*1.1+(nsl(p.xz*.31+.4,1.)-.5)*.45+uWet*.16,w.x*3.); return vec4(smoothstep(.10,.50,k),smoothstep(.46,.58,k),clamp((k-.5)*1.6,0.,1.),far); }
vec2 dropRings(vec2 p,float cell,float rate){      // slope of small rings from scattered falling drops
  vec2 g=vec2(0.); for(int k=0;k<3;k++){ vec2 q=p/cell+float(k)*7.31; vec2 gi=floor(q); float s=h21(gi+float(k)*13.),t0=uTime*rate+s*7.,t=fract(t0); vec2 dv=(fract(q)-.5-(h22(gi+floor(t0)*3.7)-.5)*.5)*cell; float r=length(dv),x=(r-t*cell*.46)/(cell*.075);
    g+=dv/(r+1e-3)*cos(x*2.4)*exp(-x*x*.55)*(1.-t)*(1.-t)*smoothstep(.02,.22,t); } return g;
}
// River surface: wind waves from three layers of a slope map. xy: mean slope over the pixel, z: how much the slopes inside it vary, w: height
uniform sampler2D uWave;
vec4 river(mat3x2 p,float amp){ vec2 w=vec2(-.79,.61)*uTime; mat3x2 p1=p,p2=mat2(0.,-1.,1.,0.)*p,p3=p; p1[0]+=w*1.7; p2[0]+=w.yx*2.6; p3[0]+=w*4.1; vec4 a=tx(uWave,p1/11.,vec2(0.)),b=tx(uWave,p2/37.,vec2(.3)),c=tx(uWave,p3/131.,vec2(.6)); vec2 bs=vec2(-b.y,b.x);
  vec2 s=a.xy*.55+bs*.60+c.xy*.45; float v=max(a.z-dot(a.xy,a.xy),0.)*.30+max(b.z-dot(b.xy,b.xy),0.)*.36+max(c.z-dot(c.xy,c.xy),0.)*.20; return vec4(s*amp,v*amp*amp,a.w*.25+b.w*.4+c.w*.35); }
)GLSL";

// Attributes 5..9 place an instance: rows of its matrix, paint colour (w: use it) and 1 + its row in the deformation texture. Static tiles leave them at their
// constant defaults.
static const char *VS_SCENE = R"GLSL(
layout(location=0) in vec3 aP; layout(location=1) in vec4 aN; layout(location=2) in vec2 aUV; layout(location=3) in vec4 aC; layout(location=4) in vec4 aM;
layout(location=5) in vec4 aI0; layout(location=6) in vec4 aI1; layout(location=7) in vec4 aI2; layout(location=8) in vec4 aTint; layout(location=9) in float aDef;
uniform mat4 uVP; uniform sampler2D uDef; uniform float uGust;
#ifdef P_DECAL
uniform vec4 uGone; uniform int uGoneId; uniform vec3 uCam;
#endif
#ifdef P_BLEND
uniform vec3 uCam; out float vMix;
#endif
#ifdef MIRROR
uniform float uPlane;
#ifdef CLIP_BY_HAND
out float vCut;
#endif
#endif
#ifdef COLOUR
out vec4 vN; out vec4 vC;
#endif
#if defined(COLOUR)||defined(CUTDEPTH)
out vec3 vP; out vec2 vUV; flat out int vId;
#endif
// Soft body: trilinear displacement by the vehicle's lattice (same as latticeAt), and the normal carried through its gradient so that creases catch the light.
float fold(float x){ x=abs(fract(x)-.5)*2.; return x*x*1.7+x*.3-1.; }
// Sheet metal does not shrink, it folds: sharp crests over round valleys that cross each other at a slant. p: undeformed point, k: how much the skin is squeezed along the car, across it, and sheared. Height in metres.
vec4 folds(vec3 p){ float s=p.z*.9+p.y*1.15,w=sin(s*1.7+p.x*2.9)*.30+sin(p.x*4.7-s*3.1+1.)*.17,u=.5+.5*sin(p.x*2.3-s*3.7+w*3.),v=1.-.75*u; return vec4(fold(p.x*1.7+s*.95+w)*(.35+.65*u),fold(p.x*2.1-s*1.4-w*.8+.3)*v,fold(p.x*4.3+s*2.7+w*2.+.1)*(1.-abs(u*2.-1.)*.6),fold(s*2.3+p.x*.5+w)*(.4+.6*v)); }
float crease(vec4 f,vec3 k){ return k.x*(.085*f.x+.075*f.y+.022*f.z)+k.y*(.085*f.w+.04*f.y)+k.z*(.03*f.x+.03*f.y); }
// The folds rise along a direction that depends on the place alone, not on the normal, so that panels that share an edge stay closed.
void bend(inout vec3 p,inout vec3 n,out vec3 sq,out float amt){ int r=int(aDef+.5)-1; vec4 h=texelFetch(uDef,ivec2(84,r),0); vec3 g=clamp((vec3(p.x,p.y-h.w,p.z)/h.xyz*.5+.5)*vec3(6.,2.,3.),vec3(0.),vec3(5.999,1.999,2.999)); ivec3 i=ivec3(g); vec3 f=g-vec3(i),o=vec3(0.),dx=o,dy=o,dz=o;
  for(int c=0;c<8;c++){ ivec3 e=ivec3(c&1,(c>>1)&1,c>>2); vec3 d=texelFetch(uDef,ivec2(((i.x+e.x)*3+i.y+e.y)*4+i.z+e.z,r),0).xyz,w=mix(1.-f,f,vec3(e)),s=vec3(e)*2.-1.; o+=d*(w.x*w.y*w.z); dx+=d*(s.x*w.y*w.z); dy+=d*(s.y*w.x*w.z); dz+=d*(s.z*w.x*w.y); }
  vec3 X=vec3(1,0,0)+dx*3./h.x,Y=vec3(0,1,0)+dy/h.y,Z=vec3(0,0,1)+dz*1.5/h.z; sq=clamp(vec3(1.-X.x,1.-Z.z,.5*(abs(X.y)+abs(X.z)+abs(Z.x)+abs(Z.y))),vec3(0.),vec3(.8,.8,.5)); vec3 q=p; p+=o+normalize(vec3(0.,.35+max(p.y-h.w,-.2*h.y),p.z))*(crease(folds(q),sq)*.55); n=n.x*cross(Y,Z)+n.y*cross(Z,X)+n.z*cross(X,Y); amt=length(o); }
#if defined(P_BASE)&&defined(COLOUR)
out vec3 vB; out vec3 vK;
#endif
void main(){ vec3 p=aP,n=aN.xyz,sq=vec3(0.); float amt=0.; int m=int(aM.x*255.+.5); if(aDef>.5){ bend(p,n,sq,amt); if(m==19||m==6) p+=normalize(n)*min(.16*(sq.x+sq.y+sq.z)+.02*amt,.035); } vec4 q=vec4(p,1.),w=vec4(dot(aI0,q),dot(aI1,q),dot(aI2,q),1.); if(m==12){ float g=uGust,a=.035+.03*sin(g*.43+w.x*.031+w.z*.023); w.x+=a*sin(g*1.9+w.x*.55+w.z*.37+w.y*.6)+.012*sin(g*6.3+dot(w.xyz,vec3(2.1,3.3,1.7))); w.z+=a*cos(g*1.6+w.x*.41-w.z*.52+w.y*.5); w.y+=.5*a*sin(g*2.7+w.x*.9+w.z*.7); }      // foliage stirs in the wind
  gl_Position=uVP*w;
#ifdef COLOUR
  vN=vec4(dot(aI0.xyz,n),dot(aI1.xyz,n),dot(aI2.xyz,n),amt); vec3 c=aC.rgb; if(m==17&&aTint.w>0.) c*=aTint.rgb; c=pow(c,vec3(2.2)); c*=.94-.30*pow(dot(c,vec3(.33)),1.5); vC=vec4(c,aM.y);
  if(m==19||m==6) gl_Position.z-=gl_Position.w*5e-7;                 // paint and posters win over the surface they lie on, however far away
#ifdef P_DECAL
  if(m==31){ vec3 e=uCam-w.xyz; vec4 q=uVP*vec4(w.xyz+e*min(.04/max(length(e),1e-3),.5),1.); gl_Position.z=(q.z/q.w-1.5e-6)*gl_Position.w;      // and a decal over those: as if it were 4 cm nearer, because what the city has painted on its walls stands out so far
    if(uGone.w>0.&&int(aC.a*255.+.5)==uGoneId&&distance(w.xyz,uGone.xyz)<uGone.w) gl_Position=vec4(2.,2.,2.,1.); }      // but not the one that somebody is changing
#endif
#endif
#ifdef P_BLEND
  { vec3 e=uCam-w.xyz; vec4 q=uVP*vec4(w.xyz+e*min(.02/max(length(e),1e-3),.5),1.); gl_Position.z=(q.z/q.w-1e-6)*gl_Position.w; vMix=aC.a*255./250.; }  // it lies on the ground, as if it were 2 cm nearer
#endif
#if defined(P_BASE)&&defined(COLOUR)
  vB=aP; vK=sq;
#endif
#if defined(COLOUR)||defined(CUTDEPTH)
  vP=w.xyz; vUV=aUV; vId=m|int(aM.w*255.+.5)<<8|int(aM.z*255.+.5)<<16; if(m==17&&aTint.w>0.&&fract(sin(dot(floor(aTint.rgb*63.),vec3(1.,7.,31.)))*43.7)>.42) vId|=1<<24; if(aDef>.5) vId|=1<<25;      // bit 24: this colour of car paint carries flakes; 25: the body is bent
#endif
#ifdef MIRROR
#ifdef CLIP_BY_HAND
  vCut=w.y-uPlane-.012;
#else
  gl_ClipDistance[0]=w.y-uPlane-.012;
#endif
#endif
#if defined(NO_DEPTH_CLAMP)&&!defined(COLOUR)
  gl_Position.z=max(gl_Position.z,-gl_Position.w);      // what stands between the sun and the shadow map still casts a shadow
#endif
}
)GLSL";

// Foliage picture (Renderer::makeLeaves), shared by the scene and the shadow maps. Layers: 0 a branch of small leaves, 1 a twig of big ones, 2 a closed hedge
// that tiles, 3 the crown of a whole tree, 4 leaves lying about. The parameter of M_LEAF picks one: 0 a card (one picture per unit of uv, turned over by its
// whole part; small cards get big leaves), .25 litter, .5 crown, 1 hedge.
static const char *LEAF_GLSL = R"GLSL(
uniform sampler2DArray uLeaf;
float leafLayer(float par,float metres){ return par>.75?2.:par>.4?3.:par>.15?4.:metres>1.15?0.:1.; }
vec2 leafUV(vec2 uv,float par){ if(par>.75) return uv; vec2 k=floor(uv),f=uv-k; float h=fract(sin(dot(k,vec2(12.98,78.23)))*437.5); if(h>.5) f.x=1.-f.x; if(fract(h*7.)>.5) f.y=1.-f.y; return f; }
)GLSL";

// The scene shader is compiled once per family of materials (P_BASE, P_GROUND, P_WALL, P_RICH, P_CUT, P_PANE, P_DECAL): small programs keep far more pixels in flight on
// the GPU than one that knows everything. LOW: the mirror image in puddles.
static const char *FS_SCENE = R"GLSL(
in vec3 vP; in vec4 vN; in vec2 vUV; in vec4 vC; flat in int vId;
#ifdef P_BASE
in vec3 vB; in vec3 vK;                           // cars: the point on the undamaged body, and how much the skin there is squeezed
float fold(float x){ x=abs(fract(x)-.5)*2.; return x*x*1.7+x*.3-1.; }
vec4 folds(vec3 p){ float s=p.z*.9+p.y*1.15,w=sin(s*1.7+p.x*2.9)*.30+sin(p.x*4.7-s*3.1+1.)*.17,u=.5+.5*sin(p.x*2.3-s*3.7+w*3.),v=1.-.75*u; return vec4(fold(p.x*1.7+s*.95+w)*(.35+.65*u),fold(p.x*2.1-s*1.4-w*.8+.3)*v,fold(p.x*4.3+s*2.7+w*2.+.1)*(1.-abs(u*2.-1.)*.6),fold(s*2.3+p.x*.5+w)*(.4+.6*v)); }      // the same as in the vertex shader
float crease(vec4 f,vec3 k){ return k.x*(.085*f.x+.075*f.y+.022*f.z)+k.y*(.085*f.w+.04*f.y)+k.z*(.03*f.x+.03*f.y); }
#endif
#ifdef P_BLEND
in float vMix;                                    // how much of this lies here, 0 to 1
#endif
layout(location=0) out vec4 oC;                    // alpha: how strongly wet ground here mirrors the screen, picked up by the reflection pass
uniform sampler2DArray uAtlas; uniform sampler2D uRefl,uWear,uWords; uniform sampler2DArrayShadow uShadow; uniform float uPlane;
#if defined(MIRROR)&&defined(CLIP_BY_HAND)
in float vCut;
#endif
#ifdef LOW
const bool hi=false;
#else
const bool hi=true;
#endif
#define ENV(d,r) envAt(d,r,vP.y)
vec4 out_(vec3 c,float a){ c=min(c,vec3(48.)); return vec4(fogged(c.r+c.g+c.b<150.?c:vec3(0.),vP),a); }      // what leaves the shader: neither a glint near infinity nor a sliver of a triangle with no direction may get into the smaller copies of the picture
float ns(vec2 p){return texture(uNoise,p).r;}
vec3 gPx,gPy; vec2 gUx,gUy;                       // derivatives of vP and vUV, taken by main() before any branch
mat3x2 slant(float k,float h){return mat3x2(vP.xz*k+vP.y*h,gPx.xz*k+gPx.y*h,gPy.xz*k+gPy.y*h);}
float ns(mat3x2 m,float o){return tx(uNoise,m,vec2(o)).r;}

float shadowTap(vec3 t,float c,mat2 R){
  const vec2 K[8]=vec2[8](vec2(-.32,-.94),vec2(.52,-.68),vec2(.96,-.1),vec2(.46,.52),vec2(-.15,.95),vec2(-.72,.45),vec2(-.85,-.32),vec2(.08,-.12));
  float r=0.; const float px=1./SHADOW_MAP; for(int i=0;i<8;i++) r+=texture(uShadow,vec4(t.xy+R*K[i]*px,c,t.z)); return r/8.;
}
float shadowAt(vec3 p,vec3 n){                     // four cascades, each fading into the next near its edge
  float an=h21(gl_FragCoord.xy)*6.283,r=1.,k=1.; mat2 R=mat2(cos(an),sin(an),-sin(an),cos(an));
  for(int c=0;c<4;c++){
    vec3 q=p+n*(c==0?.025:c==1?.06:c==2?.20:.80),t=(uSh[c]*vec4(q,1.)).xyz*.5+.5; vec2 e=abs(t.xy-.5); float m=max(e.x,e.y); if(m>.49||t.z>=1.) continue;
    float s=shadowTap(vec3(t.xy,t.z-(c<3?.0005:.0002)),float(c),R*(c==0?1.8:c==1?1.3:1.1)); r=k<1.?mix(s,r,k):s; if(k<1.||m<.44) return r; k=1.-smoothstep(.44,.49,m);
  }
  return r;
}
vec3 bump(vec3 n,vec2 dh,float k){                 // perturb a normal from the screen derivatives of a scalar height
  vec3 dx=gPx,dy=gPy; vec3 r1=cross(dy,n),r2=cross(n,dx); float det=dot(dx,r1);
  vec3 g=sign(det)*(dh.x*r1+dh.y*r2); return normalize((abs(det)+1e-12)*n-g*k);      // a little more than det, which is 0 where a surface is seen edge on
}
// Repeating line of half width w (in periods) that fades to its average once a period is smaller than a pixel.
float pline(float x,float w,float f){ f=max(f,1e-4); float d=abs(fract(x-.5)-.5); return mix(clamp((min(d+f*.5,w)-max(d-f*.5,-w))/f,0.,1.),min(2.*w,1.),smoothstep(.35,1.1,f)); }
float above(float e,float x,float f){ return clamp((x-e)/max(f,1e-4)+.5,0.,1.); }     // step() softened over the pixel footprint f
float inside(vec2 q,vec2 lo,vec2 hi,vec2 f){ vec2 k=clamp((min(q+f*.5,hi)-max(q-f*.5,lo))/f,0.,1.); return k.x*k.y; }      // share of the pixel that a rectangle covers
float bar(float x,float c,float w,float f){ return clamp((min(x+f*.5,c+w)-max(x-f*.5,c-w))/f,0.,1.); }
vec3 desat(vec3 c,float s){ return mix(vec3(lum(c)),c,s); }
vec3 ambient(vec3 n,float y){                      // sky above, glow from the sun side, light bounced off sunny walls. Down in a street less sky shows, and more of what arrives has been thrown from wall to wall, which makes it warmer
  vec3 sf=normalize(vec3(uSky.x,0.,uSky.z)+1e-5); vec3 a=mix(uPal[9].rgb,uPal[8].rgb,n.y*.5+.5)+uPal[10].rgb*max(dot(n,sf),0.)+uPal[11].rgb*max(-dot(n,sf),0.); float open_=smoothstep(-.5,24.,y+n.y*4.);
  return a*mix(vec3(1.),vec3(1.42,1.33,1.20),uPal[16].w)*mix(mix(vec3(.80),vec3(1.08,.96,.82),uPal[16].w),vec3(1.),open_); }

// ---- standing water ----
#if defined(P_GROUND)||defined(P_RICH)
vec3 mirror(vec2 g){                               // half-resolution mirror image, four taps to smooth its edges
  vec2 u=gl_FragCoord.xy/uRes+g,e=1./vec2(textureSize(uRefl,0)); return .25*(textureLod(uRefl,u+e*vec2(.75,.3),0.).rgb+textureLod(uRefl,u+e*vec2(-.3,.75),0.).rgb+textureLod(uRefl,u-e*vec2(.75,.3),0.).rgb+textureLod(uRefl,u-e*vec2(-.3,.75),0.).rgb);
}
vec3 puddle(vec2 p){                               // the skate block's own puddles. x: damp ground, y: water cover, z: depth
  if(max(abs(p.x)-92.,abs(p.y-20.)-62.)>0.) return vec3(0.); float L=-9.; for(int i=0;i<uNPud;i++){ vec4 q=uPud[i]; if(q.z>.1) L=max(L,1.-length((p-q.xy)/vec2(1.,q.w))/q.z); }
  if(L<-.7) return vec3(0.);
  L+=(nsl(p*.13,3.)-.5)*.75+(nsl(p*.43+.3,2.)-.5)*.34-.08;
  return vec3(smoothstep(-.42,.02,L)*(.75+.5*nsl(p*.9,2.)),smoothstep(.0,.11,L),clamp(L*2.2,0.,1.));
}
vec2 waves(vec2 p,float k0){                       // slope of a few crossing wavelets
  vec2 g=vec2(0.); float ph=nsl(p*.21,3.)*9.; for(int i=0;i<5;i++){ float f=float(i),a=f*2.4+.7,k=k0*(1.+f*.62); vec2 d=vec2(cos(a),sin(a)); g+=d*cos(dot(p,d)*k+uTime*sqrt(9.8*k)*.55+ph)/(1.+f*.35); } return g;
}
vec2 wakeRings(vec2 p){ vec2 g=vec2(0.); for(int i=0;i<8;i++){ vec4 q=uRip[i]; if(q.w<=0.) continue; vec2 dv=p-q.xy; float r=length(dv),x=(r-q.z*.95)/(.07+q.z*.05); g+=dv/(r+.02)*sin(x*3.)*exp(-x*x*.35)*q.w*q.w; } return g; }
#endif

// ---- rooms behind glass ----
#if defined(P_WALL)||defined(P_RICH)
vec3 pack(float h){                                // printed packaging: a handful of ink colours rather than a rainbow
  const vec3 K[10]=vec3[10](vec3(.52,.07,.05),vec3(.62,.44,.09),vec3(.60,.57,.50),vec3(.07,.14,.36),vec3(.09,.27,.12),vec3(.58,.24,.06),vec3(.25,.15,.08),vec3(.55,.48,.36),vec3(.10,.30,.34),vec3(.44,.10,.16)); return desat(K[int(fract(h)*9.99)],.88);
}
// Light of a lit room by its hash: mostly warm bulbs, some tubes, a few televisions.
vec3 bulb(float r,float office){ vec3 c=mix(mix(vec3(1.0,.62,.31),vec3(1.0,.80,.54),h11(r*31.)),vec3(.80,.94,.98),step(1.-.22-.45*office,h11(r*53.))); float tv=step(.955,h11(r*71.))*(1.-office); return mix(c,vec3(.34,.50,.95)*(.65+.35*h11(floor(uTime*3.+r*90.)+r)),tv); }
// A box room seen from its window at p (x, y across the opening, z into the building) along d. r: its hash, lit: 0 dark, 1 lights on.
vec3 roomAt(vec3 p,vec3 d,vec3 room,float r,float lit,float office){
  vec3 inv=1./(max(abs(d),vec3(1e-4))*(step(vec3(0.),d)*2.-1.)),t=max(-p*inv,(room-p)*inv); t.z=(room.z-p.z)*inv.z; float k=min(t.x,min(t.y,t.z)); vec3 h=p+d*k,c=mix(vec3(.52,.44,.34),vec3(.36,.42,.42),h11(r*91.)); c=mix(c,vec3(.58,.58,.55),office); float gl=0.;
  if(k==t.z){ c*=.85; vec2 f=abs(h.xy-vec2(room.x*(.3+.4*h11(r*7.)),1.7)); if(f.x<.42&&f.y<.30&&office<.5) c=mix(vec3(.30,.13,.09),vec3(.10,.17,.24),h11(r*13.)); c*=1.-.6*step(h.y,.82)*step(abs(h.x-room.x*.5),.9); if(office>.5) c*=1.-.45*step(h.y,1.35)*step(.3,fract(h.x*.62+r)); }
  else if(k==t.y){ if(h.y>1.6){ c=vec3(.66,.62,.54); if(office>.5){ vec2 g=abs(fract(vec2(h.x/1.6,h.z/1.9))-.5); gl=step(g.x,.36)*step(g.y,.07); } else gl=smoothstep(.20,.13,length(h.xz-room.xz*.5)); } else c=vec3(.20,.13,.08); }
  else c*=1.-.5*step(h.y,.75+.9*h11(r*3.))*step(abs(h.z-room.z*.55),.7);
  vec3 b=bulb(r,office); return c*(b*uGain*lit*(.30+.62*smoothstep(.3,3.2,h.y))*exp(-h.z*.10)+vec3(.10,.12,.16)*uPal[16].w*exp(-h.z*.22)*(1.-h.z*.12))+b*gl*lit*uGain*1.5;
}
#endif
#ifdef P_WALL
float under(vec2 p,float hw,float top,float rise,float f,int a){ float k=p.x/hw,s=1.-k*k; if(a==2) s=sqrt(max(s,0.)); else if(a==3){ float j=1.+abs(k); s=sqrt(max(4.-j*j,0.))*.57735; } return clamp((top-rise+rise*s-p.y)/max(f,1e-4)+.5,0.,1.); }      // 1 below an arch: 1 flat, 2 round, 3 pointed; as archOf in 13b_upper_fronts.inc
float glint(){ return 1.+1.5*uNight*smoothstep(150.,1100.,distance(vP,uCam)); }      // lit windows read brighter against the dark from afar, as they do to the eye
// The glass of one window: q runs over the opening from lo to up (metres), id its hash, V3 the view in wall space (z inwards). Rooms up close, a flat average far away.
vec3 windowCol(vec2 q,vec2 lo,vec2 up,float r,vec3 d,vec3 N,vec3 V,float sh,float fw,float lit,float office,float far){
  vec2 cq=clamp((q-lo)/(up-lo),0.,1.); float near=1.-smoothstep(.03,.09,fw); vec3 b=bulb(r,office)*glint(),in_=mix(vec3(.028,.032,.042)*uPal[16].w,b*uGain*.36,lit);
  if(near>0.&&hi) in_=mix(in_,roomAt(vec3(q.x+1.6,q.y,0.),d,vec3(3.2,3.35,office>.5?7.:4.),r,lit,office),near);
  float bl=h11(r*37.),ty=h11(r*61.),m; vec3 day=ambient(N,vP.y)*.36+uSunCol*max(dot(N,uSun),0.)*sh*.42,bc; vec3 back=b*uGain*lit*(office>.5?.20:.30);
  if(office>.5){ m=above(1.-bl*bl*.95,cq.y,fw)*step(.25,ty); bc=vec3(.60,.60,.56)*mix(.55+.45*smoothstep(0.,.4,abs(fract(q.y/.055)-.5)*2.),.80,smoothstep(.012,.035,fw)); }      // venetian blinds, down by different amounts
  else if(ty>.55){ m=step(.34,bl)*above(.24+.05*bl,abs(cq.x-.5),fw); bc=mix(vec3(.60,.56,.47),mix(vec3(.42,.47,.48),vec3(.36,.20,.15),step(.7,h11(r*17.))),h11(r*5.))*(.72+.28*sin(q.x*70.+sin(q.y*2.)*.6)*(1.-smoothstep(.01,.04,fw))); }      // curtains
  else { m=step(.22,bl)*above(.92-bl*.62,cq.y,fw); bc=mix(vec3(.62,.58,.48),vec3(.50,.52,.50),h11(r*5.)); }                                                                       // roller shades
  in_=mix(in_,bc*(day+back),m);
  vec3 mean=mix(mix(vec3(.030,.034,.044)*uPal[16].w,b*uGain*.33,lit),vec3(.5,.48,.42)*(day+back),.33); return mix(in_,mean,far);
}
#endif
#ifdef P_RICH
// A shelf bay seen face on: groups of repeated products, shelf boards with a price strip, dark gaps.
vec3 shelves(vec2 q,float rh,float seed,float f,float gaudy){
  float row=floor(q.y/rh), y=fract(q.y/rh), fy=f/rh, gx=q.x/.42+row*.37; float gi=floor(gx); vec2 id=vec2(gi+seed*17.,row); float hh=h21(id),h2=h21(id+41.3),u=mix(.055,.14,h2),x=fract(q.x/u);
  vec3 c=mix(vec3(.46,.40,.31)*(.6+.6*h2),pack(mix(h11(floor(hh*3.)+seed*37.),hh,step(.72,h2))),step(h21(id+7.),.45+.5*gaudy));      // most goods in a shop share three colours of its own
  float near=1.-smoothstep(.03,.10,f), top=mix(.52,.86,h21(id+3.1));
  float item=(1.-above(top,y,fy))*mix(1.,.72+.28*smoothstep(.0,.18,min(x,1.-x)),near)*step(.06,h2); c*=1.-.35*near*above(.35*top,y,fy)*(1.-above(.62*top,y,fy))*step(.5,h21(id+19.));
  vec3 b=mix(vec3(.030,.026,.022),c*(.55+.45*y/top),item); return mix(b,mix(vec3(.62,.60,.54),vec3(.45,.10,.06),step(.8,h21(id+5.))),(1.-above(.075,y,fy))*.8*mix(.6,1.,near));
}
// A dressed shop behind its window; the trade follows from the position along the street.
vec3 rail_(vec2 q,float seed,float f,vec3 wall){      // clothes on a rail, folded things on the board above
  float g=q.x/.085,id=floor(g),lo=.52+.34*h11(floor(id*.13)+seed); vec3 c=pack(h11(floor(id*.34)+seed*9.))*(.50+.60*mix(fract(g+.18*sin(q.y*7.+id)),.5,smoothstep(.02,.07,f)));
  c=mix(wall,c,step(lo,q.y)*step(q.y,1.52)*step(.10,h11(id+seed))); c=mix(c,vec3(.55),(1.-smoothstep(.0,.012+f,abs(q.y-1.60)))); return q.y>1.78&&q.y<2.3?shelves(q-vec2(0.,1.78),.26,seed+5.,f,.5):c;
}
vec3 interior(vec3 N,vec3 V,vec2 uv,float dist,float fw,float sh){
  vec3 R=normalize(cross(vec3(0,1,0),N)+vec3(1e-5,0.,0.)),d=vec3(dot(-V,R),-V.y,max(dot(V,N),.03)); vec3 sl=vec3(dot(uSun,R),uSun.y,-dot(uSun,N));
  float si=floor(uv.x/25.2),i=mod(si,14.); vec3 p=vec3(uv.x-si*25.2,uv.y,0.); float sd=h11(si+4.7),D=5.4+1.8*sd;
  vec3 tone=mix(vec3(1.0,.90,.74),vec3(.84,.96,1.0),step(.45,h11(si*3.+.2))); bool cool=i==3.||i==7.; float vr=i==4.||i==10.||i==11.||i==2.||i==8.?mod(floor(si/14.),4.):0.; if(cool) tone=vec3(.74,.90,1.05);
  bool records=i==1.,food=i==2.||i==8.,net=i==3.,skate=i==5.,wash=i==7.,cuts=i==12.,desk=i==6.||i==9.||i==13.; float gaudy=i==11.?1.:i==10.?.25:.6;
  vec3 wall=mix(vec3(.46,.42,.35),.30+.22*cos(6.28*(h11(si*7.7)*.35+vec3(0.,.12,.25))),.55); if(net) wall=vec3(.07,.08,.15); if(cuts) wall=vec3(.50,.52,.52);
  float tb=D/d.z,ty=d.y>0.?(3.0-p.y)/d.y:-p.y/min(d.y,-1e-4),tx=d.x<0.&&p.x>2.6?(2.6-p.x)/min(d.x,-1e-4):1e4; float k=min(tb,min(ty,tx)); vec3 h=p+d*k,c; float glow=0.;
  float f=fw*(dist+k)/dist;
  if(k==tb){ vec2 q=h.xy; c=wall;                  // back wall, dressed for the trade
    if(records){ vec2 g=q/.36; vec2 id=floor(g); vec2 e=abs(fract(g)-.5); vec3 s=pack(h21(id+si))*mix(.35,1.2,h21(id+9.)); s=mix(s,pack(h21(id+27.)),step(length(fract(g)-.5),.2)); c=mix(wall,s,(1.-above(.43,max(e.x,e.y),f/.36))*step(1.0,q.y)*(1.-above(2.52,q.y,f))); if(q.y<1.) c=shelves(q,.33,sd,f,.9); }
    else if(skate){ float g=q.x/.27; vec2 e=vec2(abs(fract(g)-.5)*.27,abs(q.y-1.75)); float dk=length(max(vec2(e.x,e.y-.30),0.))-.095; vec3 s=pack(h11(floor(g)*1.7+si)); s=mix(s,pack(h11(floor(g)*3.1+4.)),step(abs(q.y-1.75),.14)); c=mix(wall,s,smoothstep(f,0.,dk)); if(q.y<1.05) c=shelves(q,.35,sd,f,.4); }
    else if(food&&vr==1.){ vec2 g=vec2(q.x/1.15,q.y); vec2 id=vec2(floor(g.x),3.),e=abs(vec2((fract(g.x)-.5)*1.15,q.y-1.72)); float fr=max(e.x-.20-.12*h21(id+si),e.y-.27); c=mix(pack(h11(si*8.7)),vec3(.48,.34,.22),.55)*.85; c=mix(c,mix(pack(h21(id+sd))*(.4+.7*fract(q.x*1.3+q.y)),vec3(.52,.40,.20),step(-.045,fr)),step(fr,0.));      // a dining room: panelling and pictures
      if(q.y<1.) c=vec3(.19,.105,.055)*(1.-.4*step(.93,fract(q.x/.45))*(1.-smoothstep(.02,.05,f)))*(q.y>.93?1.7:1.); }
    else if(food&&vr==3.){ float x=q.x/.115,b=floor(x),r=floor(q.y/.40),y=fract(q.y/.40),a=h21(vec2(b+si*3.,r)),bw=y<.42+.12*a?.34:.12; c=vec3(.17,.09,.05); if(q.y>1.2&&q.y<2.4){ c=vec3(.95,.52,.20)*(.45+.55*y); glow=.55; float s=step(y,.62+.18*a)*step(.12,a)*mix(step(abs(fract(x)-.5),bw),.55,smoothstep(.03,.08,f)); c=mix(c,mix(vec3(.05,.10,.04),vec3(.22,.07,.02),h21(vec2(b,r+9.)))*(.6+a),s); glow*=1.-s; if(y<.07){ c=vec3(.10,.055,.03); glow=0.; } } }      // a bar: bottles in front of a lit wall
    else if(food){ if(q.y>1.75&&q.y<2.5){ vec2 g=vec2(fract(q.x/1.3),(q.y-1.75)/.75); glow=step(.03,g.x)*step(g.x,.97); c=mix(mix(vec3(.75,.70,.58),vec3(.12,.11,.10),step(.5,h11(si*2.3))),pack(h11(si*5.1)),step(.8,g.y)); float tx1=step(.45,h21(vec2(floor(q.x/.05),floor(g.y*9.))))*step(.3,fract(g.y*9.))*step(g.y,.78); c=mix(c,vec3(.90,.86,.74)-c*.98,.75*mix(tx1,.35,smoothstep(.02,.06,f))); } else if(q.y<1.75){ vec3 tile=sd<.3?vec3(.42,.42,.40):mix(pack(h11(si*8.7)),vec3(.50,.47,.40),.35); c=mix(tile*(1.-.3*max(step(.92,fract(q.x/.2)),step(.92,fract(q.y/.2)))*(1.-smoothstep(.01,.03,f))),vec3(.10,.10,.10),step(abs(fract(q.x/1.7)-.5),.32)*step(.7,q.y)*step(q.y,1.5)); if(abs(fract(q.x/1.7)-.5)<.25&&q.y>.95&&q.y<1.1) { c=vec3(1.0,.42,.10); glow=.8; } } }
    else if(net){ c=wall*(.7+.6*q.y/3.); vec2 g=vec2(fract(q.x/2.4)-.5,q.y-2.); glow=step(length(g*vec2(2.4,1.)),.34)*step(.27,length(g*vec2(2.4,1.))); c=mix(c,vec3(.15,.75,.85),glow); }
    else if(wash){ vec2 g=vec2(fract(q.x/.74)-.5,q.y-(q.y>1.05?1.55:.52)); vec2 e=abs(g)*vec2(.74,1.); float r=length(g*vec2(.74,1.)); c=q.y<2.1?mix(vec3(.55,.57,.58),vec3(.60),step(r,.24)):wall; c=mix(c,vec3(.035,.05,.06),step(r,.19)); c*=1.-.6*step(.345,e.x); }
    else if(cuts){ vec2 e=abs(vec2(fract(q.x/1.8)-.5,(q.y-1.65)/1.8))*1.8; c=mix(wall,vec3(.20,.24,.27)+.12*step(.3,fract((q.x+q.y)*.9)),step(e.x,.55)*step(e.y,.55)); if(q.y<.95&&q.y>.8) c=vec3(.10,.08,.07); }
    else if(i==0.){ if(q.y<2.15){ float g=fract(q.x/.78); c=shelves(q,.36,sd,f,1.)*vec3(1.1,1.25,1.4); glow=.45; c=mix(c,vec3(.10,.10,.11),step(abs(g-.5),.5)*step(.455,abs(g-.5))); } else if(q.y<2.45){ c=vec3(.55,.05,.05); glow=.5; } }
    else if(desk&&i!=9.){ vec2 g=q/vec2(.24,.30); vec2 id=floor(g),e=abs(fract(g)-.5); c=mix(wall*.8,pack(h21(id+si)),step(max(e.x*1.2,e.y),.34)*step(1.,q.y)*step(q.y,2.4)*step(.2,h21(id+2.))); }
    else if(vr==1.) c=rail_(q,sd,f,wall);
    else if(vr==2.){ vec2 g=q/vec2(.72,.62)+vec2(0.,.12); vec2 id=floor(g),e=abs(fract(g)-.5)*vec2(.72,.62); float fr=max(e.x-.16-.12*h21(id+si),e.y-.20); c=mix(wall,mix(pack(h21(id+sd))*(.5+.7*fract(q.x*1.3+q.y)),vec3(.62,.56,.42),step(-.035,fr)),step(fr,0.)*step(1.,q.y)*step(q.y,2.6)); if(q.y<.95) c=shelves(q,.31,sd,f,gaudy); }
    else c=q.y<2.3?shelves(q,.36,sd,f,gaudy):wall;
    c*=mix(1.,.45,smoothstep(1.6,3.,abs(fract(q.x/6.3+sd)-.5)*6.3)*.6); }
  else if(k==ty){ if(d.y>0.){ c=vec3(.34,.33,.30); vec2 g=vec2(fract(h.x/1.9)-.5,fract(h.z/1.7)-.5); float s=smoothstep(.42+f,.40,abs(g.x))*(1.-smoothstep(.045,.05+f,abs(g.y))); glow=s*2.6; c=mix(c,vec3(1.),s); }
    else { vec2 g=floor(h.xz/.4); c=mix(vec3(.24,.21,.17),vec3(.33,.30,.26),mod(g.x+g.y,2.)*step(f,.2)*step(.35,sd)); } }
  else c=h.y<2.2&&!net&&!cuts&&!food?(vr==1.?rail_(h.zy,sd+3.,f,wall*.8):shelves(h.zy,.36,sd+3.,f,gaudy)):wall*.8;
  // an island or counter part way in gives the parallax that sells the depth
  float zc=desk||food?2.1:2.5,hc=food||desk?1.08:net?1.2:records?.98:wash?.55:cuts?1.15:1.38, tc=zc/d.z; vec3 q=p+d*tc; float px=net?1.15:cuts?1.8:desk||food?30.:3.1, gx=fract(q.x/px), gw=net||cuts?.62:desk||food?1.:.72; bool dine=food&&vr==1.,bar_=food&&vr==3.; if(dine){ px=1.75; gx=fract(q.x/px); }
  if(tc<k&&q.y<hc&&gx<gw){ float ff=fw*(dist+tc)/dist,gl=0.; vec2 u=vec2(gx*px,q.y); vec3 ci=vec3(.03); bool on=true;
    if(net){ vec2 e=abs(vec2(u.x-.36,q.y-.98)); if(q.y>.74){ on=max(e.x-.21,e.y-.18)<0.; ci=vec3(.42,.40,.35); if(e.x<.165&&e.y<.13){ ci=mix(vec3(.10,.30,.75),vec3(.35,.70,.90),h21(vec2(floor(q.x/px),floor(uTime*.4)))); gl=1.4; } } else if(q.y>.70) ci=vec3(.34,.24,.15); }
    else if(cuts){ float e=abs(u.x-.5); on=q.y>.45?e<.24:e<.09; ci=q.y>.45?vec3(.30,.03,.025):vec3(.45); }
    else if(records) ci=q.y>.70?mix(pack(h11(floor(q.x/.05)+si)),vec3(.32,.24,.17),smoothstep(.02,.06,ff)):vec3(.20,.13,.075)*(q.y<.12?.3:1.);
    else if(dine){ float tx_=abs(u.x-.54),cx=abs(u.x-1.40); bool tb_=tx_<.52&&q.y<.78&&(q.y>.50||tx_<.05); on=tb_||(cx<.19&&q.y<.95&&(q.y>.42||cx>.155)); ci=!tb_?vec3(.17,.09,.05)*(.75+.5*step(.12,fract(u.y/.11))):q.y>.50?mix(vec3(.60,.56,.48),pack(h11(si*3.9)),.55*step(.5,fract(q.x/.13))*step(ff,.08))*(q.y>.74?1.15:.8):vec3(.05); }
    else if(bar_) ci=q.y>1.02?vec3(.42,.24,.12):vec3(.20,.11,.06)*(1.-.45*step(.94,fract(q.x/.6)))*(q.y<.12?.4:1.);
    else if(food||desk){ ci=q.y>1.02?vec3(.50,.48,.44):mix(pack(h11(si*3.9)),vec3(.42,.40,.36),desk?.8:step(.6,sd)); if(q.y>.55&&q.y<1.&&food){ ci=mix(vec3(.10,.09,.08),vec3(.62,.40,.16),step(h21(vec2(floor(q.x/.28),1.)),.75)*step(abs(fract(q.x/.28)-.5),.4)*step(q.y,.78)); gl=.4; } ci*=q.y<.1?.3:1.; }
    else if(wash) ci=vec3(.52,.24,.05)*(q.y>.42?1.:.12);
    else if(vr==1.){ ci=rail_(vec2(q.x,q.y+.22),sd+1.,ff,vec3(.03)); on=q.y>.3; } else ci=shelves(vec2(q.x,q.y+.02),.34,sd+1.,ff,gaudy);
    if(on){ c=ci; glow=gl; h=q; k=tc; } }
  if(dine&&tc<k&&q.y>1.9&&q.y<3.&&abs(gx*px-.54)<(q.y>2.12?.012:.09+.55*(2.12-q.y))){ c=q.y>2.12?vec3(.04):vec3(1.,.66,.30); glow=q.y>2.12?0.:1.5; h=q; k=tc; }      // a lamp over every table
  // goods in the window itself, standing on the sill in daylight
  if(!net&&!wash&&!cuts&&!dine&&!bar_){ float tw=.42/d.z; vec3 w=p+d*tw; float g=w.x/.62; vec2 id=vec2(floor(g),si); float a=h21(id),bw=mix(.10,.24,h21(id+3.)),bh=.62+mix(.12,.50,h21(id+5.)); if(tw<k&&a>.42&&w.y<bh&&abs(fract(g)-.5)*.62<bw){ vec2 e=vec2(abs(fract(g)-.5)*.62/bw,(w.y-.6)/(bh-.6)); c=pack(h21(id+8.)); c=mix(c,pack(h21(id+13.)),step(.42,e.y)*step(e.y,.74)*step(e.x,.78)); c*=.75+.25*e.y; h=w; k=tw; glow=0.; } }
  float sy=h.y+uSun.y*h.z/max(-sl.z,.05); float beam=sl.z<0.&&h.z>.05?step(.62,sy)*step(sy,2.7)*sh:0.; if(h.z<.05) beam=0.;
  vec3 light=tone*uGain*(.34+.50*smoothstep(-.2,3.,h.y))*mix(1.,.66,h.z/D)+vec3(.24,.26,.30)*uPal[16].w*exp(-h.z*.9)+uSunCol*beam*.42; return c*(light+tone*uGain*glow*.80);
}
// ---- moving pictures on the big screens. u: 0..1 each way, a: width over height ----
vec2 gQx,gQy;                                      // derivatives of what word() is given
float word(vec2 q,float k,float w){ q=q/vec2(w,w*.25)+.5; if(min(q.x,q.y)<0.||max(q.x,q.y)>1.) return 0.; vec2 d=vec2(.25,-.5)/w; return textureGrad(uWords,vec2((mod(k,4.)+q.x)*.25,.25+(floor(k*.25)+1.-q.y)*.125),gQx*d,gQy*d).r; }       // printed word k centred on the origin, w wide and a quarter as high
float ticker(float x,float y,float row,float sp,vec2 k){ k/=vec2(32.,-16.); return y<0.||y>1.?0.:textureGrad(uWords,vec2(fract(x/32.+uTime*sp),(row+1.-y)/16.),gUx*k,gUy*k).r; }    // x in letter heights; k: how much x and y grow with uv
float blob(vec2 p,vec2 c,vec2 r){ return length((p-c)/r)-1.; }
float seg(vec2 p,vec2 a,vec2 b,float w){ vec2 e=b-a; return length(p-a-e*clamp(dot(p-a,e)/dot(e,e),0.,1.))-w; }
float dancer(vec2 p,float b){                    // distance to a figure dancing on the spot; b: the beat
  float s=sin(b),k=abs(sin(b*.5)),z=.05*s; vec2 h=vec2(z,-.06+.03*k),sl=h+vec2(-.085-z,.20),sr=h+vec2(.085-z,.20),el=sl+vec2(-.13,.05+.10*s),er=sr+vec2(.13,.05-.10*s),kl=h+vec2(-.12-.04*s,-.16+.05*k),kr=h+vec2(.12-.05*s,-.17),fl=vec2(-.15,-.40+.06*max(s,0.)),fr=vec2(.14,-.40+.06*max(-s,0.));
  float d=min(blob(p,h+vec2(-z*.6,.33),vec2(.070,.085))*.07,seg(p,h+vec2(0.,.02),h+vec2(-z*.8,.17),.090)); d=min(d,min(seg(p,h,kl,.066),seg(p,h,kr,.066))); d=min(d,min(seg(p,kl,fl,.048),seg(p,kr,fr,.048))); d=min(d,min(seg(p,fl,fl+vec2(-.05,-.005),.034),seg(p,fr,fr+vec2(.05,-.005),.034)));
  d=min(d,min(seg(p,sl,el,.038),seg(p,sr,er,.038))); return min(d,min(seg(p,el,el+vec2(.02+.05*s,.15),.030),seg(p,er,er+vec2(-.02+.05*s,.14),.030)));
}
vec3 screenCol(int ch,vec2 u,float a,float seed){
  vec2 p=(u-.5)*vec2(a,1.); float t=uTime,m=min(a,1.); vec3 c=vec3(0.); p/=m; gQx=gUx*vec2(a,1.)/m; gQy=gUy*vec2(a,1.)/m;
  if(ch==0){ vec2 q=vec2(u.x*a,fract(u.y*3.)); float r=floor(u.y*3.); float s=ticker(q.x*3.*1.3,(q.y-.16)*1.45,r,.010+.004*r,vec2(a*3.9,4.35)); vec3 k=r<.5?vec3(1.,.55,.06):r<1.5?vec3(.95,.16,.10):vec3(.25,.95,.35); c=vec3(.012)+k*s; }
  else if(ch==1){ float b=floor(u.x*7.); c=vec3(step(b,1.)+step(4.,b)*step(b,5.),step(b,3.),1.-mod(b,2.)); c=u.y<.25?vec3(.03+.9*step(.4,u.x)*step(u.x,.6)):c*.75; c=mix(c,vec3(1.),smoothstep(.02,.0,abs(u.y-fract(t*.21)))*.5); }
  else if(ch==2){ float g=.5+.5*sin(t*.8); c=mix(vec3(.55,.02,.02),vec3(.95,.12,.03),u.y+.25*sin(p.x*3.+t)); vec2 q=p*mat2(cos(.12*sin(t)),sin(.12*sin(t)),-sin(.12*sin(t)),cos(.12*sin(t))); float w=.115-.055*smoothstep(.02,.20,q.y)+.02*smoothstep(-.10,-.25,q.y); float b=max(abs(q.x)-w,abs(q.y+.02)-.36); float sh=.35+.65*smoothstep(-w,w,q.x)*smoothstep(w,.2*w,q.x)*1.4; vec3 gl=vec3(.20,.06,.02)*sh+vec3(.7,.5,.4)*smoothstep(.012,.0,abs(q.x+w*.55)); gl=mix(gl,vec3(.95,.93,.88)*sh,step(abs(q.y+.08),.075)); c=mix(c,gl,step(b,0.)); vec2 bb=fract(vec2(p.x*7.,p.y*7.-t*.7))-.5; c+=.25*step(length(bb),.09)*step(.7,h21(floor(vec2(p.x*7.,p.y*7.-t*.7)))); c=mix(c,vec3(1.,.95,.85),word(p-vec2(0.,.40+.01*g),0.,.80)); }
  else if(ch==3){ float A=max(a,1.),nb=floor(A/.72+.5),bw=A/nb,i=floor((p.x+A*.5)/bw),b=t*7.5+i*2.1,k=clamp(1./a,1.,1.55),n=mod(floor(t*.4)+i,3.); vec3 bg=n<.5?vec3(.90,.36,.12):n<1.5?vec3(.10,.52,.56):vec3(.80,.62,.14); p.x-=(i+.5)*bw-A*.5; p/=k; gQx/=k; gQy/=k; c=bg*(1.05-.45*length(p))*(1.+.16*step(.5,fract(length(p-vec2(0.,.06))*4.5-t*.9))); c=mix(c,bg*.42,smoothstep(-.405,-.41,p.y));      // a dancer in each band of colour, over spreading rings, with two echoes of the step before
    c=mix(c,c*.72,step(dancer(p-vec2(-.17,0.),b-1.1),0.)); c=mix(c,c*.72,step(dancer(p-vec2(.17,0.),b-1.1),0.)); c=mix(c,vec3(.012,.010,.016),step(dancer(p,b),0.)); vec2 h=vec2(.02*sin(b),.27+.03*abs(sin(b*.5))); c=mix(c,vec3(1.,.93,.80),step(abs(blob(p,h,vec2(.085,.098)))-.09,0.)*step(h.y,p.y)); c=mix(c,vec3(1.,.93,.80),step(min(blob(p,h+vec2(-.078,-.008),vec2(.020,.034)),blob(p,h+vec2(.078,-.008),vec2(.020,.034))),0.)); c=mix(c,vec3(1.),word(p-vec2(0.,-.46),1.,.42)); }
  else if(ch==4){ c=vec3(.01,.02,.05)+vec3(.02,.06,.12)*max(pline(u.x*12.,.03,.02),pline(u.y*7.,.03,.02)); float x=u.x+t*.03,y=.30+.42*nsl(vec2(x*.11,.37+seed),1.)+.10*nsl(vec2(x*.7,.7),0.); vec3 k=mix(vec3(.95,.15,.10),vec3(.2,.95,.35),step(.5,nsl(vec2(floor(x*8.)/8.*.11+.1,.37+seed),1.))); c+=k*(smoothstep(.02,.004,abs(u.y-y))+.22*step(u.y,y)*step(.17,u.y)); if(u.y<.15) c=vec3(.5,.04,.03)+ticker(u.x*a*7.,(u.y-.02)*8.5,3.,.012,vec2(a*7.,8.5)); }
  else if(ch==5){ c=mix(vec3(.90,.40,.02),vec3(.95,.70,.05),u.y); c=mix(c,vec3(1.,.9,.3),.45*step(.5,fract((p.x+p.y*.5)*3.-t*.4))); vec2 q=p-vec2(.03*sin(t*2.),.02+.05*abs(sin(t*2.))); float so=max(abs(q.x)-.36,abs(q.y+.13)-.030),up_=max(max(q.y-.10+.55*max(q.x+.02,0.),-q.y-.10),abs(q.x)-.34); up_=min(up_,max(abs(q.x+.24)-.10,abs(q.y-.04)-.13)); c=mix(c,vec3(.10,.14,.55),step(up_,0.)); c=mix(c,vec3(.98),step(so,0.)); float sw=abs(q.y+.02-.35*(q.x+.05)*(q.x+.05)-.02)-.022*(1.-smoothstep(-.2,.3,q.x)); c=mix(c,vec3(.95,.2,.1),step(max(sw,abs(q.x)-.22),0.)*step(up_,0.)); c=mix(c,vec3(.10,.08,.12),word(p-vec2(0.,-.36),2.,.85)); }
  else if(ch==6){ c=mix(vec3(.02,.10,.35),vec3(.10,.45,.75),u.y)+.10*sin(length(p-vec2(-.2,0.))*30.-t*4.); vec2 q=p-vec2(-.18,-.02); float bd=min(max(abs(q.x)-.11,abs(q.y+.14)-.15),max(abs(q.x)-.11,abs(q.y-.17)-.15)); c=mix(c,vec3(.72,.75,.80)*(.8+.3*q.y),step(bd,0.)); c=mix(c,mix(vec3(.15,.75,.35),vec3(.95,.8,.2),step(.5,fract(t*.5+q.y*3.))),step(max(abs(q.x)-.08,abs(q.y-.18)-.10),0.)); vec2 kp=abs(fract((q-vec2(-.09,-.27))/vec2(.06,.052))-.5); c=mix(c,vec3(.10,.12,.2),step(max(kp.x,kp.y),.34)*step(max(abs(q.x)-.09,abs(q.y+.16)-.11),0.)); c=mix(c,vec3(1.),word(p-vec2(.22,.10),3.,.42)+word(p-vec2(.22,.0),4.,.42)); }
  else if(ch==7){ c=mix(vec3(.02,.06,.20),vec3(.06,.18,.42),u.y)*(.8+.4*step(.5,fract(p.x*3.+t*.05))); float hd=blob(p,vec2(-.05+.006*sin(t*2.3),.12),vec2(.105,.135)); float bd=max(blob(p,vec2(-.05,-.34),vec2(.30,.32)),0.); c=mix(c,vec3(.08,.08,.12),step(bd,0.)); c=mix(c,vec3(.9),step(max(abs(p.x+.05)-.05,abs(p.y+.09)-.07),0.)); c=mix(c,vec3(.7,.1,.08),step(max(abs(p.x+.05)-.018,abs(p.y+.11)-.09),0.)); c=mix(c,vec3(.80,.55,.42),step(hd,0.)); c=mix(c,vec3(.16,.09,.05),step(hd,0.)*step(.175,p.y)); c=mix(c,vec3(.35,.08,.07),step(blob(p,vec2(-.05,.055),vec2(.032,.006+.012*abs(sin(t*9.)*sin(t*3.1)))),0.)); gQx*=m; gQy*=m; if(u.y<.24){ c=u.y>.13?vec3(.75,.05,.05):vec3(.93); c=mix(c,u.y>.13?vec3(1.):vec3(.05),u.y>.13?word(vec2(u.x*a-.30,u.y-.185),5.,.55):ticker(u.x*a*10.,(u.y-.015)*9.5,1.,.010,vec2(a*10.,9.5))); } }
  else if(ch==8){ float n=22.,i=floor(u.x*n),e=.18+.70*nsl(vec2(i*.071,t*.35),0.)*(.6+.5*abs(sin(t*4.+i*.4))); vec3 k=.5+.5*cos(6.28*(u.y*.6+t*.1+vec3(0.,.33,.67))); c=k*step(u.y,e)*step(.14,fract(u.x*n))*step(.2,fract(u.y*26.)); c+=k.zxy*.12; }
  else if(ch==9){ if(abs(u.y-.5)<.36){ float n=nsl(p*.22+vec2(t*.012,-t*.02),1.),f=nsl(p*.5+n*.3-vec2(0.,t*.05),0.); c=mix(vec3(.02,.01,.03),vec3(1.0,.42,.08),smoothstep(.35,.75,f+.25-length(p)*.6))+vec3(1.,.9,.6)*pow(max(1.-length(p*vec2(1.,1.6))*1.6,0.),3.)*(.7+.3*sin(t*13.)); c=mix(c,vec3(1.),word(p,6.+step(.5,fract(t*.2)),.90)*smoothstep(0.,.2,abs(fract(t*.2+.5)-.5))); } }
  else if(ch==10){ float hr=floor(uPal[17].w),mi=floor(fract(uPal[17].w)*60.); vec2 q=p*vec2(5.2,3.1)+vec2(2.6,.0); float i=floor(q.x); if(i>=0.&&i<5.&&abs(q.y)<.75){ float dg=i<.5?floor(hr/10.):i<1.5?mod(hr,10.):i<2.5?-1.:i<3.5?floor(mi/10.):mod(mi,10.); vec2 g=vec2(fract(q.x)-.5,q.y); if(dg<-.5) c=vec3(1.,.25,.05)*step(length(vec2(g.x,abs(g.y)-.25)),.09); else { int s=int[10](0x77,0x12,0x5D,0x5B,0x3A,0x6B,0x6F,0x52,0x7F,0x7B)[int(dg)]; float w=.075,o=0.; vec2 e=abs(g); 
        o=max(o,float((s>>6)&1)*step(abs(g.y-.6),w)*step(e.x,.26)); o=max(o,float((s>>5)&1)*step(abs(g.x+.33),w)*step(abs(g.y-.3),.24)); o=max(o,float((s>>4)&1)*step(abs(g.x-.33),w)*step(abs(g.y-.3),.24)); o=max(o,float((s>>3)&1)*step(abs(g.y),w)*step(e.x,.26)); o=max(o,float((s>>2)&1)*step(abs(g.x+.33),w)*step(abs(g.y+.3),.24)); o=max(o,float((s>>1)&1)*step(abs(g.x-.33),w)*step(abs(g.y+.3),.24)); o=max(o,float(s&1)*step(abs(g.y+.6),w)*step(e.x,.26)); c=vec3(1.,.25,.05)*o; } } c+=vec3(.03,.01,.01); }
  else if(ch==11){ float hz=.06; c=u.y>.5+hz?mix(vec3(1.,.45,.15),vec3(.15,.12,.45),(u.y-.5)*2.):vec3(.05); if(u.y>.5+hz) c=mix(c,vec3(1.,.85,.4),smoothstep(.16,.15,length(p-vec2(0.,.16)))); if(u.y<.5+hz){ float z=.12/(.5+hz-u.y+.01),x=p.x*z; c=mix(vec3(.05,.05,.06),vec3(.9,.8,.3),step(abs(x),.03)*step(.5,fract(z*1.5+t*3.))); c=mix(c,vec3(.12,.05,.14),step(.55,abs(x))); } vec2 q=p-vec2(.03*sin(t*.9),-.20+.004*sin(t*21.)); float b=min(max(abs(q.x)-.25,abs(q.y)-.055),max(abs(q.x)-.17+max(q.y-.06,0.)*.7,abs(q.y-.10)-.055)); c=mix(c,vec3(.80,.05,.03),step(b,0.)); c=mix(c,vec3(1.,.1,.05)*1.5,step(max(abs(abs(q.x)-.18)-.05,abs(q.y-.01)-.017),0.)); c=mix(c,vec3(.02),step(max(abs(abs(q.x)-.17)-.05,abs(q.y+.075)-.03),0.)); c=mix(c,vec3(1.),word(p-vec2(0.,.40),8.,.75)); }
  else if(ch==12){ c=mix(vec3(.03,.02,.05),vec3(.45,.22,.30),smoothstep(.0,1.,u.x+.3*sin(u.y*3.+t*.4))); float f=blob(p,vec2(.14,.06),vec2(.20,.29)); f=min(f,seg(p,vec2(.16,-.2),vec2(.22,-.5),.09)); f=min(f,max(blob(p,vec2(-.055,.05),vec2(.045,.05)),0.)); c=mix(c,vec3(.02,.01,.02),step(f,0.)*.95); c=mix(c,vec3(.95,.70,.35),step(max(abs(p.x+.22)-.055,abs(p.y+.17)-.09),0.)*(.6+.5*smoothstep(-.28,-.17,p.x))); c=mix(c,vec3(.95,.85,.7),word(p-vec2(0.,-.40),9.,.6)); }
  else if(ch==13){ c=mix(vec3(.95,.70,.05),vec3(.90,.35,.02),length(p)*1.4); c=mix(c,vec3(1.,.85,.2),.4*step(.5,fract(atan(p.y,p.x)*1.91+t*.08))); vec2 q=p-vec2(0.,-.02); float o=.03*abs(sin(t*2.2)); 
    c=mix(c,vec3(.72,.38,.12),step(max(blob(q,vec2(0.,.06+o*2.),vec2(.30,.20)),-(q.y-.06-o*2.)),0.)); c=mix(c,vec3(.25,.65,.12),step(abs(q.y-.035-o*1.4-.012*sin(q.x*40.))-.018,0.)*step(abs(q.x),.32)); c=mix(c,vec3(.98,.75,.05),step(max(abs(q.y+.005-o)-.016,abs(q.x)-.30),0.)); c=mix(c,vec3(.28,.12,.05),step(max(abs(q.y+.055-o*.5)-.035,abs(q.x)-.29),0.)); c=mix(c,vec3(.75,.42,.15),step(max(abs(q.y+.14)-.045,abs(q.x)-.28),0.)); c=mix(c,vec3(.75,.05,.03),word(p-vec2(0.,.38),10.,.85)); }
  else if(ch==14){ float n=nsl(p*.12+vec2(t*.01,0.),2.),k=sin(p.x*5.+n*14.+t)+sin(p.y*6.-n*11.+t*.7); c=.5+.5*cos(k*1.5+vec3(0.,1.6,3.2)+t*.3); c*=c; c=mix(c,vec3(1.),word(p,11.,.80)*smoothstep(.1,.3,fract(t*.1))); }
  else { vec2 q=floor(p*56.); c=vec3(.01,.01,.04)+.5*step(.992,h21(q+floor(t*.5))); vec2 g=q-vec2(floor(sin(t*.6)*8.),4.); vec2 k=floor(g/vec2(12.,10.)); vec2 e=mod(g,vec2(12.,10.)); if(abs(k.x+.5)<2.&&k.y>=0.&&k.y<2.){ float x=abs(e.x-5.),y=e.y,fr=step(.5,fract(t*1.5)); bool on=(y==3.||y==4.)&&x<6.||y==5.&&x<5.&&x!=2.||y==6.&&x<4.||y==7.&&x==3.||y==2.&&(fr>.5?x==2.:x==4.)||y==1.&&(fr>.5?x==4.:x==1.); if(on) c=k.y<.5?vec3(.3,1.,.4):vec3(1.,.4,.9); } float sx=floor(sin(t*1.1)*16.); if(q.y>-22.&&q.y<-18.&&abs(q.x-sx)<(q.y<-20.?5.:1.5)) c=vec3(.3,.8,1.); if(q.x==sx&&mod(q.y+22.-floor(t*40.),44.)<3.&&q.y>-18.) c=vec3(1.,1.,.4); c=mix(c,vec3(1.,.9,.3),word(p-vec2(0.,.42),12.,.5)); }
  return c;
}
#endif

void main(){
#if defined(MIRROR)&&defined(CLIP_BY_HAND)
  if(vCut<0.) discard;
#endif
  gPx=dFdx(vP); gPy=dFdy(vP); gUx=dFdx(vUV); gUy=dFdy(vUV); mat3x2 P3=mat3x2(vP.xz,gPx.xz,gPy.xz),U3=mat3x2(vUV,gUx,gUy);
  vec3 Ng=normalize(cross(gPx,gPy)); vec3 V=uCam-vP; float dist=length(V); V/=dist; if(dot(Ng,V)<0.) Ng=-Ng;
  vec3 N=normalize(vN.xyz); if(dot(N,Ng)<0.) N=-N;
  int id=vId&255; float par=float((vId>>8)&255)/255.; vec3 alb=vC.rgb; float rough=vC.a, metal=0., em=float((vId>>16)&255)/255.*8.*uGain, alpha=1., spec=.04, clear=0., wrap=0.; vec3 emi=alb*em; vec2 uv=vUV; vec3 wet=vec3(0.),film=vec3(0.);
  float bh=0.,bk=0.;                               // relief of the material: height, and how strong. bump() follows after all branches
  vec2 f2=max(abs(gUx),abs(gUy))+1e-6, fp=max(abs(gPx.xz),abs(gPy.xz)); float fw=max(f2.x,f2.y), fg=max(fp.x,fp.y);     // pixel footprint in uv and on the ground
  float close=1.-smoothstep(.008,.05,fw);
#ifdef P_BLEND
  { int code=(vId>>16)&255; float w=clamp(vMix,0.,1.),grow=length(vec2(dFdx(vMix),dFdy(vMix))); em=0.; emi=vec3(0.);
    // see melBlends: 1 it fades, 2 and 3 patches, for the one and the other side of the same edge, 4 a line, 5 a row of stone along it
    if(code==1) alpha=w*w*(3.-2.*w);
    else if(code==5) alpha=1.-smoothstep(.14-fg*.7,.14+fg*.7,abs(w-.5)/max(grow,1e-5)*fg);
    else { if(code==3) w=1.-w; float n=.5; if(code!=4) n=clamp((ns(vP.xz*.23)*.40+ns(vP.zx*.81+.3)*.35+texture(uNoise,vP.xz*2.7).b*.25-.5)*2.4+.5,0.,1.);
      float s=clamp(max(grow*.7,.03),.001,.5); alpha=smoothstep(-s,s,w-mix(s,1.-s,n)); if(w<=0.) alpha=0.; if(w>=1.) alpha=1.; if(code==3) alpha=1.-alpha; }
    if(alpha<.004) discard; }
#endif

#ifdef P_WALL
  bool lid=(id==29||id==28)&&abs(N.y)>.7,fac=id==29&&!lid,cur=id==28&&!lid,brick=id==1,stone=id==14; float open=0.,pane=0.,sh=-1.; vec3 glass=vec3(0.); int skin=MELB&&stone?int(abs(par*255.-3.)<.5)+3*int(abs(par*255.-4.)<.5):0;      // see WallSkin
  if(fac||cur){                                    // a whole wall of windows on one quad
    vec3 R3=normalize(cross(vec3(0,1,0),N)+vec3(1e-4,0,0)); vec3 d=vec3(dot(-V,R3),-V.y,max(dot(V,N),.05)),sl=vec3(dot(uSun,R3),uSun.y,-dot(uSun,N)); sh=dot(N,uSun)>0.?shadowAt(vP,Ng):0.; float bh=h11(floor(uv.x/64.)*1.7+3.),day=uPal[16].w; int st=int(par*8.+.5),win=0; if(MELB&&fac){ int n=int(par*255.+.5); st=n/32; win=n/4%8; skin=n%4; }      // see facadeParam
    if(fac){
      const vec4 WR[8]=vec4[8](vec4(.62,.90,2.75,.15),vec4(.74,.85,2.85,.24),vec4(1.34,.95,2.45,.07),vec4(.72,.72,2.92,.34),vec4(1.34,.62,3.04,.50),vec4(1.46,.98,3.18,.06),vec4(1.30,.72,3.02,.20),vec4(.70,.90,2.80,.20));      // half width, sill, head, depth of the reveal
      const vec2 P=vec2(3.2,3.4); vec4 w=WR[st]; vec2 id2=floor(uv/P),q=uv-id2*P-vec2(1.6,0.);
      int kind=MELB?win:int((fract(par*8.+.5)-.5)*8.+.5),ar=kind==1?1:kind==4||kind==5?2:kind==6?3:0; bool house=st==0||st==7,hood=kind==2&&house; float ax=abs(q.x),sx=q.x<0.?-1.:1.,wide=step(1.,w.x),many=1.,rise=kind==1?min(.34,w.x*.5):0.;      // see UpperWin: 1 arched, 2 hoods or threes, 3 pairs, 4 round, 5 round in pairs, 6 pointed
      if(kind==3||kind==5){ float c=mix(.72,.78,wide); q.x=(ax-c)*sx; w.x=mix(.46,.62,wide); many=2.; }
      else if(kind==2&&!house){ float c=mix(.90,1.12,wide),a=mix(.50,.66,wide),b=mix(.24,.32,wide),in_=ax>(a+c-b)*.5?1.:0.; if(in_>.5) q.x=(ax-c)*sx; w.x=mix(a,b,in_); many=(a+2.*b)/w.x; }
      if(kind==4) w.x=min(w.x,.95); if(kind==6) w.x=.56; if(ar>1) rise=w.x*(ar==2?1.:1.35);
      vec2 lo=vec2(-w.x,w.y),up=vec2(w.x,w.z); float r=h21(id2*1.37+7.3),far=smoothstep(.40,1.0,max(f2.x/P.x,f2.y/P.y)),near=1.-smoothstep(.05,.14,fw),mean=many*(up.x-lo.x)*(up.y-lo.y)/(P.x*P.y);
      vec2 g=q+d.xy/d.z*w.w*near; open=inside(q,lo,up,f2); if(rise>0.) open*=under(q,w.x,w.z,rise,f2.y,ar); pane=open*inside(g,lo,up,f2); if(rise>0.) pane*=under(g,w.x,w.z,rise,f2.y,ar); open=mix(open,mean,far); pane=mix(pane,mean*.93,far);
      bool off=st>=3&&st<=5; float lv=max(log2(fw*2.2),0.),cs=exp2(floor(lv)); vec2 lc=floor(id2/cs); float share=off?uOffice*mix(.25,1.5,h21(vec2(floor(id2.y),floor(uv.x/64.)*3.1))):uHomes; share=clamp(share,0.,.96); float lit=mix(step(1.-share,h21(lc*2.13+.7)),share,1.-1./(cs*mix(1.,2.,fract(lv))));
      if(pane>.004){
        float shg=sh; if(near>0.&&sh>0.&&sl.z<0.){ vec2 s3=g+sl.xy/max(-sl.z,.04)*w.w; shg*=mix(1.,inside(s3,lo,up,vec2(.03)),near); }
        glass=windowCol(g,lo,up,r,d,N,V,shg,fw,lit,off?1.:0.,far);
        vec2 e=g; float fr=1.-inside(e,lo+.05,up-.05,f2)*(rise>0.?under(e,w.x,w.z-.05,rise,f2.y,ar):1.),mid=(lo.y+up.y)*.5; vec3 fc=vec3(.42,.40,.36);
        if(st<=1||st==3||st==7){ fr=max(fr,bar(e.y,mid,.025,f2.y)); if(st==1) fr=max(fr,bar(e.x,0.,.018,f2.x)); fc=mix(vec3(.10,.09,.08),vec3(.50,.47,.40),step(.45,h11(bh*17.))); if(st==7) fc=vec3(.07,.10,.08); }
        else if(st==2){ fr=max(fr,w.x<1.?bar(e.y,1.45,.025,f2.y):max(bar(abs(e.x),.50,.03,f2.x),bar(e.y,1.45,.025,f2.y)*step(.50,abs(e.x)))); fc=vec3(.45,.46,.46); }
        else if(st==6){ vec2 mt=(e-lo)/vec2(.433,.46); fr=max(fr,max(pline(mt.x,.035,f2.x/.433),pline(mt.y,.035,f2.y/.46))); fc=vec3(.075,.095,.09); }
        else { fr=max(fr,max(bar(e.x,0.,.03,f2.x),st==4?bar(e.y,2.35,.03,f2.y):0.)); fc=vec3(.20,.20,.20); }
        fr=mix(fr,.16,far); vec2 tl=(h22(id2+bh*9.)-.5)*(.012+.02*step(3.,float(st)))*(1.-far); float wob=(nsl(g*vec2(.055,.04)+r,3.)-.5)*.03*near; vec3 n2=normalize(N+R3*(tl.x+wob)+vec3(0,1,0)*(tl.y+wob*.6)),R=reflect(-V,n2); float F=.05+.95*pow(1.-clamp(dot(N,V),0.,1.),5.); F=mix(F,1.,off?.20:.11);
        glass=mix(glass*mix(1.,.80,float(off)),ENV(R,mix(.14,.40,smoothstep(.03,.25,fw))),F)+uSunCol*pow(max(dot(R,uSun),0.),mix(900.,120.,far))*shg*mix(7.,1.2,far);
        glass=mix(glass,fc*(ambient(N,vP.y)*.8+uSunCol*max(dot(N,uSun),0.)*shg),fr);
        if(!MELB&&(st==0||st==2||st==7)&&fract(r*13.7)<.17&&near>0.){ float ac=inside(q,vec2(-.33,lo.y-.02),vec2(.33,lo.y+.40),f2)*near; vec3 k=vec3(.42,.41,.37)*(.75+.25*smoothstep(.2,.5,abs(fract(q.y/.05)-.5)))*(ambient(N,vP.y)+uSunCol*max(dot(N,uSun),0.)*sh); glass=mix(glass,k,ac); }      // a window air conditioner
      }
      float jam=clamp(open-pane,0.,1.),dress=0.; brick=(st==0||st==2||st==6||st==7)&&skin!=1&&skin!=3; stone=!brick; vec3 trim=mix(vec3(.50,.46,.38),vec3(.32,.20,.15),step(.6,h11(bh*7.)));
      if(st==2) alb=mix(alb,vec3(.50),.25);
      if(skin>0) trim=skin==3?min(alb*1.25+.04,vec3(.8)):vec3(.60,.52,.37);
      if(skin==2){ float c=bar(q.y,.42,.075,f2.y)+bar(q.y,1.42,.075,f2.y)+bar(q.y,2.26,.075,f2.y)+bar(q.y,3.12,.075,f2.y); alb=mix(alb,vec3(.60,.52,.37),mix(min(c,1.),.18,smoothstep(.6,1.6,f2.y))); }      // courses of cream brick, as bandsOf
      if(st==0||st==1||st==7||st==6){ float sill=inside(q,vec2(lo.x-.10,lo.y-.14),vec2(up.x+.10,lo.y),f2),lin=st==1?0.:inside(q,vec2(lo.x-.13,up.y),vec2(up.x+.13,up.y+.22),f2);
        if(rise>0.) lin=inside(q,vec2(lo.x-.12,up.y-rise-.04),vec2(up.x+.12,up.y+.24),f2)*under(q,w.x+.12,w.z+.2,rise,f2.y,ar)*(1.-open);
        if(ar>1){ float g=1.+.15/w.x; lin=inside(q,vec2(lo.x*g,up.y-rise),vec2(up.x*g,up.y+rise*g),f2)*under(q,w.x*g,w.z-rise+rise*g,rise*g,f2.y,ar)*(1.-open); }
        if(hood){ float hx=w.x+.24; alb*=1.-.45*inside(q,vec2(-hx,up.y),vec2(hx,up.y+.08),f2)*(1.-far); lin=inside(q,vec2(-hx,up.y+.08),vec2(hx,up.y+.24),f2); if(st==7) lin=max(lin,inside(q,vec2(-hx,up.y+.2),vec2(hx,up.y+.5),f2)*clamp((up.y+.24+.24*(1.-abs(q.x)/hx)-q.y)/max(f2.y,1e-4)+.5,0.,1.)); }
        dress=max(sill,lin); if(st==7) dress=max(dress,(inside(q,vec2(lo.x-.14,lo.y),vec2(up.x+.14,ar>1?up.y-rise:up.y),f2)-min(open,step(q.y,ar>1?up.y-rise:9.)))); if(st==1) trim=alb*1.08; if(st==6) trim=vec3(.34,.32,.29); dress=mix(dress,.07,far); }
      if(st==7||st==1){ float bd=pline((uv.y+.35)/(3.4*4.),.018,f2.y/13.6); dress=max(dress,bd); }
      if(st==3){ float rib=inside(vec2(abs(q.x),0.),vec2(1.12,-1.),vec2(1.7,1.),vec2(f2.x,.1)),sp=(1.-step(1.12,abs(q.x))); alb*=mix(mix(1.,.62,sp*(1.-far)),.85,far); N=normalize(N+R3*(.5*bar(q.x,-1.12,.05,f2.x)-.5*bar(q.x,1.12,.05,f2.x))*(1.-far)); dress=0.; }
      if(st==4){ float jt=max(pline(uv.x/3.2,.004,f2.x/3.2),pline(uv.y/3.4,.004,f2.y/3.4)); alb*=1.-.4*jt; }
      if(st==5){ float jt=max(pline(uv.x/1.6,.008,f2.x/1.6),max(bar(q.y,.86,.02,f2.y),bar(q.y,3.30,.02,f2.y))); alb*=1.-.55*mix(jt,.05,far); stone=false; rough=.35; metal=.15; }
      if(!off||st==4){ float str=ns(vec2(q.x*.9+r*3.,uv.y*.05)); alb*=1.-.20*smoothstep(.45,.75,str)*step(abs(q.x),w.x+.1)*smoothstep(lo.y,lo.y-.7,q.y)*step(q.y,lo.y)*(1.-far); }      // rain streaks under the sills
      alb=mix(alb,trim,dress); if(dress>.5) brick=stone=false,alb*=.8+.35*ns(U3*.23,0.);
      if(jam>.01){ vec3 jn=g.x>up.x?-R3:g.x<lo.x?R3:g.y>lo.y?vec3(0,-1,0):vec3(0,1,0); alb=mix(alb,(g.y<lo.y?trim:alb*.85),jam/max(1.-pane,.02)); N=normalize(mix(N,jn,jam)); brick=stone=false; }
    } else {                                       // curtain wall: mullions every 1.6 m, a spandrel band at every 3.9 m floor
      const vec3 TN[6]=vec3[6](vec3(.10,.22,.22),vec3(.20,.13,.07),vec3(.22,.24,.25),vec3(.035,.038,.045),vec3(.07,.20,.13),vec3(.09,.17,.30)); vec3 tn=TN[clamp(st,0,5)]; const vec2 P=vec2(1.6,3.9); vec2 id2=floor(uv/P),q=uv-id2*P; float far=smoothstep(.40,1.0,max(f2.x/P.x,f2.y/P.y)),near=1.-smoothstep(.05,.14,fw),ofw=smoothstep(.35,.9,f2.y/P.y);
      float sp=mix(1.-above(.98,q.y,f2.y),.25,ofw),mu=max(pline(uv.x/P.x,.026,f2.x/P.x),max(bar(q.y,.98,.035,f2.y),bar(q.y,.03,.03,f2.y)+bar(q.y,3.9,.03,f2.y))); if(ofw>0.) mu=mix(mu,.08,ofw);
      float fh=h21(vec2(id2.y,floor(uv.x/64.)*7.7)),lv=max(log2(fw*3.4),0.),cs=exp2(floor(lv)); vec2 room=vec2(floor(id2.x/3.),id2.y),lc=floor(room/cs); float share=clamp(uOffice*mix(.15,1.7,fh),0.,.97),lit=mix(step(1.-share,h21(lc*2.13+4.1)),share,1.-1./(cs*mix(1.,2.,fract(lv)))),r=h21(room+bh*31.); vec3 b=mix(vec3(1.,.90,.72),vec3(.84,.96,1.),step(.5,fract(r*7.+bh)));
      vec3 in_=mix(vec3(.030,.034,.040)*day,b*uGain*.40*glint(),lit); if(near>0.&&hi){ vec3 rc=roomAt(vec3(uv.x-room.x*4.8,q.y,0.),d,vec3(4.8,3.25,9.),r,lit,1.); float bl=step(.45,fract(r*17.)),bd=bl*above(3.6-2.2*fract(r*41.),q.y,fw); in_=mix(in_,rc,near); in_=mix(in_,vec3(.55)*(ambient(N,vP.y)*.3+b*lit*uGain*.2),bd*near); }
      in_*=mix(vec3(.9),tn*3.2,.6); in_=mix(in_,tn*(ambient(N,vP.y)+uSunCol*max(dot(N,uSun),0.)*sh)*.55,sp);
      vec2 tl=(h22(id2+bh*5.)-.5)*.016*(1.-far); vec2 pq=(q/P-.5)*vec2(1.,.6); vec3 n2=normalize(N+R3*(tl.x+pq.x*.010*(1.-far))+vec3(0,1,0)*(tl.y+pq.y*.010*(1.-far))),R=reflect(-V,n2); float F=.05+.95*pow(1.-clamp(dot(N,V),0.,1.),5.); F=mix(F,1.,st==2?.42:st==3?.16:.30); vec3 rt=mix(vec3(1.),tn/max(max(tn.r,tn.g),tn.b),.45);
      glass=mix(in_,ENV(R,mix(.10,.35,smoothstep(.03,.25,fw)))*rt,F)+uSunCol*rt*pow(max(dot(R,uSun),0.),mix(1200.,160.,far))*sh*mix(9.,1.6,far); pane=1.-clamp(mu,0.,1.); alb=st==1?vec3(.17,.12,.07):st==3?vec3(.05):vec3(.36,.37,.38); metal=.5; rough=.4; open=1.;
    }
  }
  if(lid){ float g=tx(uNoise,P3*.9,vec2(0.)).b,l=ns(P3*.031,0.); alb=mix(vec3(.17,.155,.14),vec3(.26,.245,.22),h21(floor(vP.xz/30.)))*(.6+.5*l)*(.8+.4*g); rough=.95; }      // the flat top of a box whose walls are one of these
  if(pane<.996&&brick){                            // running bond, sooty and uneven
    vec2 sz=vec2(.215,.075), b=uv/sz, fb=f2/sz; float rowf=floor(b.y); b.x+=.5*mod(rowf,2.); vec2 c=vec2(floor(b.x),rowf); float far=smoothstep(.25,.9,fb.y);
    float m=max(pline(b.y,.075,fb.y),pline(b.x,.028,fb.x)); float v=mix(h21(c),.5,far),v2=mix(h21(c+9.),.5,far);
    alb=desat(alb,.80); vec3 bc=alb*(.70+.52*v)*mix(vec3(1.06,.96,.92),vec3(.92,1.02,1.06),v2); bc*=mix(1.,.55,step(.95,v2)*(1.-far)); vec3 mort=mix(vec3(.21,.195,.18),alb,.25);
    alb=mix(bc,mort,m); float soot=ns(by(U3,vec2(.35,.035)),0.), blot=ns(U3*.09,0.); alb*=.80+.40*blot; alb*=mix(1.,.80,smoothstep(.48,.78,soot)); alb=mix(alb,alb*vec3(1.12,1.08,1.04)+.012,smoothstep(.62,.8,ns(by(U3,vec2(.22,.11)),.4))*.6);
    rough=.92; if(hi&&fb.y<.8) bh=v*.25*(1.-m)-m,bk=.0032*(1.-far);
  } else if(pane<.996&&stone&&skin==1){            // bluestone: small blocks with a rough face, no two the same grey
    vec2 bs=vec2(.92,.42),b=uv/bs; float rw=floor(b.y); b.x+=.5*mod(rw,2.)+.23*h11(rw); vec2 c=floor(b); float fs=smoothstep(.4,1.2,fw/bs.y),h=mix(h21(c),.5,fs),j=max(pline(b.x,.014/bs.x,f2.x/bs.x),pline(b.y,.014/bs.y,f2.y/bs.y)),g=tx(uNoise,U3*1.7,vec2(0.)).b,g2=tx(uNoise,U3*.6,vec2(h)).b;
    alb*=(.62+.62*h)*(.66+.42*g+.22*g2)*mix(vec3(1.05,1.,.93),vec3(.94,1.,1.07),mix(h21(c+5.),.5,fs)); alb=mix(alb,vec3(.20,.195,.18),.6*j); alb*=mix(1.,.85,smoothstep(.5,.8,ns(by(U3,vec2(.5,.05)),.2))); rough=.9; if(hi) bh=(g*.8+g2*.7)*close-1.4*j,bk=.007;
  } else if(pane<.996&&stone&&skin==3){            // painted render: ruled into blocks, stained under ledges
    float g=tx(uNoise,U3*.9,vec2(0.)).b,l=ns(U3*.17,0.),j=max(pline(uv.x/1.6+.5*mod(floor(uv.y/.68),2.),.003,f2.x/1.6),pline(uv.y/.68,.008,f2.y/.68)); alb*=(.86+.16*l+.08*g)*(1.-.16*j*close); alb*=mix(vec3(1.),vec3(.80,.78,.74),smoothstep(.52,.82,ns(by(U3,vec2(.8,.06)),.7))); rough=.8; if(hi) bh=g*.12*close-.5*j,bk=.002;
  } else if(pane<.996&&stone){                     // cut stone; param = block size
    vec2 bs=fac?vec2(1.6,.85):mix(vec2(.9,.45),vec2(2.4,1.0),par); vec2 b=uv/bs; b.x+=.5*mod(floor(b.y),2.); float fs=smoothstep(.4,1.2,fw/bs.y),j=max(pline(b.x,.007/bs.x,f2.x/bs.x),pline(b.y,.007/bs.y,f2.y/bs.y)); float g=tx(uNoise,U3*1.1,vec2(0.)).b,l=ns(U3*.13,0.); alb*=(.74+.20*mix(h21(floor(b)),.5,fs))*(.72+.35*l+.18*g); alb*=1.-.45*j; alb*=mix(1.,.83,smoothstep(.5,.8,ns(by(U3,vec2(.5,.05)),.2))); rough=.85; if(hi) bh=g*.3*close-j,bk=.003;
  } else if(id==4){                                // apartment glass with a room behind it, set in a modelled frame
    vec2 cid=floor(uv/vec2(3.1,3.3)),lq=vec2(uv.x-cid.x*3.1-1.55,uv.y-cid.y*3.3); float r=h21(cid*1.7+floor(vP.xz*.05)); vec3 R3=normalize(cross(vec3(0,1,0),N)+vec3(1e-4,0,0)); sh=shadowAt(vP,N); float share=mix(uHomes,uOffice*.6,step(.8,h21(floor(vP.xz*.02)))),far=smoothstep(.5,1.6,fw),lit=mix(step(1.-share,fract(r*7.13)),share,far);
    vec3 inn=windowCol(vec2(lq.x*1.05,lq.y),vec2(-.72,.9),vec2(.72,2.7),r,vec3(dot(-V,R3),-V.y,max(dot(V,N),.05)),N,V,sh,fw,lit,0.,far);
    float wob=(nsl(uv*vec2(.055,.04),3.)-.5)*.05*(1.-smoothstep(.05,.3,fw)); vec3 n2=normalize(N+vec3(wob,wob*.6,-wob)),R=reflect(-V,n2); float F=.05+.95*pow(1.-clamp(dot(N,V),0.,1.),5.); F=mix(F,1.,.14);
    vec3 c=inn*.90*(1.-F)+ENV(R,mix(.05,.4,smoothstep(.03,.25,fw)))*F; c=mix(c,vec3(.30,.27,.22)*(ambient(N,vP.y)*.4+uSunCol*sh*.2),ns(uv*vec2(.21,.33))*.025)+uSunCol*pow(max(dot(R,uSun),0.),900.)*sh*6.; vec3 dl=vec3(0.),sl=dl; lamps(vP,N,V,.25,0.,dl,sl); oC=vec4(fogged(c+dl*.04+sl*.5,vP),0.); return;
  }
#endif

#ifdef P_GROUND
  if(id==2||id==19){                               // asphalt, and paint worn into it
    vec2 p=vP.xz; float g=texture(uNoise,p*1.7).b, l=ns(p*.045), q=ns(p*.23+.4); vec4 w1=texture(uWear,p/12.); vec3 a; float ck=0.,seal=0.,oil=0.; bool block=!MELB&&abs(p.x)<88.&&abs(p.y)<6.&&vP.y<3.;
    if(block){                                     // the skate block keeps its own well-worn street
      vec4 w2=tx(uWear,mat2(.8,.6,-.6,.8)*P3/17.,vec2(.37)); a=vec3(.097,.095,.092)*(.72+.38*l+.24*q)*(.72+.56*g); a+=.05*smoothstep(.80,.95,g)*close;                     // aggregate showing through
      float ln=abs(abs(p.y)-2.); a*=1.+.10*smoothstep(.45,.15,abs(ln-.78)); a*=1.-.24*smoothstep(.55,.05,ln+(q-.5)*.5)*smoothstep(.25,.7,tx(uNoise,by(P3,vec2(.05,0.)),vec2(0.,3.7)).r); a*=1.-.42*smoothstep(4.9,6.,abs(p.y)+(q-.5)*.8);      // wheel tracks, drip line, gutter grime
      vec2 cs=vec2(11.,5.2),pc=floor((p+vec2(3.,.8))/cs),pf=(fract((p+vec2(3.,.8))/cs)-.5)*cs; float hp=h21(pc); if(hp>.60){ vec2 hs=vec2(.6+4.*h21(pc+3.),.45+1.6*h21(pc+5.)); vec2 e=abs(pf-(h22(pc+8.)-.5)*(cs-hs*2.)*.9)-hs; float bd=max(e.x,e.y)+(q-.5)*.05; float in_=smoothstep(.012+fg,-.012,bd); a=mix(a,mix(vec3(.066,.066,.068),vec3(.150,.144,.135),step(.86,hp))*(.7+.35*l+.6*(g-.5)),in_*.9); seal=smoothstep(.034+fg,.02,abs(bd)); w1*=1.-in_; w2*=1.-in_*.8; }  // utility cuts
      float al=w1.b*smoothstep(.60,.72,ns(P3*.052,.23)); ck=max(max(w1.r*smoothstep(.36,.50,l),w2.r*smoothstep(.56,.68,ns(P3*.031,.6))),al); seal=max(seal,max(w1.g*smoothstep(.40,.46,ns(P3*.027,.1)),smoothstep(.030+fg,.012,abs(p.y+.10*(ns(P3*.05,0.)-.5)-.42)))); a*=1.-.30*smoothstep(.62,.72,ns(P3*.052,.23)); oil=max(smoothstep(.70,.82,ns(P3*.13,.7)),w2.a);
    } else {                                       // the rest of the city: lanes worn along the grid, blocks resurfaced at different times, the odd trench
      bool isl=!MELB&&p.x>-478.&&p.x<1908.&&vP.y<2.; float ax=mod(p.x+528.,176.)-88.,sz=mod(p.y+38.,76.)-38.; bool av=isl&&abs(ax)<13.; float s=av?p.y:p.x,t=av?ax:sz,e=isl?(av?abs(ax)-8.:abs(sz)-6.):-9.; if(isl&&e>4.) t=p.x*.96-p.y*.19,s=p.y,e=-9.; vec2 blk=isl?floor(vec2((p.x+(av?528.:440.))/176.,(p.y+38.)/(av?152.:76.))):floor(p/90.); float age=h21(blk+(av?31.:0.)),big=ns(P3*.0063,.2),mid=ns(P3*.017,.7);
      a=mix(vec3(.040,.041,.044),vec3(.063,.062,.061),age*.7+.3*big)*(.82+.24*mid+.14*l+.10*q)*(.76+.48*g); a+=.028*smoothstep(.80,.95,g)*close*age;
      float ln=!MELB&&(isl||vP.y>3.)?(av?abs(fract(t/3.5+.5)-.5)*3.5:abs(abs(t)-1.8)):9.; a*=1.+.09*smoothstep(.50,.10,abs(ln-.78)); a*=1.-.20*smoothstep(.60,.05,ln+(q-.5)*.6)*smoothstep(.30,.75,ns(mat3x2(s*.031,floor(t/3.5+.5)*.13+.3,av?gPx.z*.031:gPx.x*.031,0.,av?gPy.z*.031:gPy.x*.031,0.),0.));      // polished wheel tracks, a darker drip line between them
      a*=1.-.38*smoothstep(-1.3,.1,e+(q-.5)*1.2)*step(e,3.);
      vec2 cs=vec2(37.,3.3),k=vec2(s+11.*h11(floor(t/cs.y)+3.),t)/cs,pc=floor(k),pf=(k-pc-.5)*cs; float hp=h21(pc+blk*3.); if(hp>.80&&isl){ vec2 hs=vec2(1.2+15.*h21(pc+3.)*h21(pc+4.),.30+1.0*h21(pc+5.)); vec2 e2=abs(pf-(h22(pc+8.)-.5)*(cs-hs*2.)*.9)-hs; float bd=max(e2.x,e2.y)+(q-.5)*.10+(l-.5)*.2,in_=smoothstep(.03+fg,-.03,bd),nw=h21(pc+9.); a=mix(a,mix(vec3(.052,.053,.056),vec3(.104,.102,.098),nw)*(.75+.35*l+.5*(g-.5)),in_*.75); seal=.6*smoothstep(.05+fg,.02,abs(bd))*(1.-smoothstep(.05,.3,fg)); w1*=1.-in_; }
      float m1=smoothstep(.54,.70,ns(P3*.0137,.4))*age; ck=max(w1.r*m1,w1.b*smoothstep(.70,.78,ns(P3*.0191,.23))*step(.4,age)*.8); seal=max(seal,w1.g*smoothstep(.55,.62,ns(P3*.0113,.1))*.8);
      if(isl&&h21(floor(p/7.)+3.)>.9875){ vec2 mc=fract(p/7.)*7.-3.5-2.*(h22(floor(p/7.))-.5),mk=abs(fract(mc/.075)-.5); float mr=length(mc),st=mix(smoothstep(.34,.24,max(mk.x,mk.y)),.4,smoothstep(.015,.05,fg)); a=mix(a,mix(vec3(.026,.025,.024),vec3(.085,.080,.074),mr>.345?smoothstep(.006+fg,.0,abs(mr-.352))*-.8+.8:st),smoothstep(.41+fg,.40,mr)); }      // cast iron covers: a waffle of studs in a ring
      mat3x2 r2=mat2(.8,.6,-.6,.8)*P3; oil=max(smoothstep(.60,.74,ns(r2*.057,.7)*.55+ns(P3*.0127,.2)*.45),tx(uWear,r2/23.,vec2(.2)).a*smoothstep(.55,.70,ns(P3*.0091,.5)))*.7;
    }
    a*=1.-.80*ck; a=mix(a,vec3(.020,.020,.022),seal*.88); a*=1.-.36*oil; rough=.94-.20*oil-.14*seal;
    if(id==19){ float w=smoothstep(.26,.50,texture(uNoise,p*.9+.3).r*.6+ns(p*.17)*.55); w*=1.-.85*ck; a=mix(a,desat(alb,.82)*(.55+.30*q+.16*g),mix(w*.90,.72,smoothstep(.05,.3,fg))); rough=.75; }
    alb=a; if(vP.y<3.&&p.y>-7.) wet=puddle(p); film=pools(p); if(hi&&fg<.05) bh=g*.55*close*(1.-seal)+l*.3,bk=.0042*(1.-smoothstep(.01,.05,fg));
  } else if(id==3){                                // sidewalk flags with joints, gum, stains and the odd hairline crack
    vec2 p=vP.xz; vec2 c=p/1.52; float j=max(pline(c.x,.0065,fp.x/1.52),pline(c.y,.0065,fp.y/1.52)),ff=smoothstep(.4,1.1,fg/1.52); vec2 ci=floor(c); float t=mix(h21(ci),.5,ff);
    float g=texture(uNoise,p*1.3).b,l=ns(p*.07),q=ns(p*.31); alb*=(.60+.20*t)*(.68+.36*l+.24*q)*(.84+.32*g)*mix(vec3(1.02,1.,.96),vec3(.96,1.,1.04),mix(h21(ci+2.),.5,ff));
    vec2 gc=p*2.3; vec2 gi=floor(gc); vec2 go=h22(gi); float gz=h21(gi+4.),gum=smoothstep(.30,.75,ns(p*.043+.6))*step(.74,gz)*smoothstep(.02+fg*2.,-.01,length((fract(gc)-.15-.7*go)*vec2(1.,.8+.5*go.x))-.045-.3*(gz-.74)); alb=mix(alb,vec3(.055),gum*.7);
    float ck=texture(uWear,p/9.+h22(ci)).r*step(.78,h21(ci+6.))*(1.-ff); alb*=1.-.7*ck; alb*=1.-.60*j; alb*=1.-.30*smoothstep(.58,.78,ns(p*.11+.3)); alb*=1.-.45*texture(uWear,p/10.).a;
    wet=puddle(p); film=pools(p)*vec3(1.,.55,1.); rough=.90; if(hi&&fg<.05) bh=g*.4*close-j,bk=.0035*(1.-smoothstep(.01,.05,fg));
  } else if(id==15){                               // hexagonal plaza pavers
    vec2 p=vP.xz/.32; const vec2 s=vec2(1.,1.7320508); vec4 hc=floor(vec4(p,p-vec2(.5,1.))/s.xyxy)+.5; vec4 h=vec4(p-hc.xy*s,p-(hc.zw+.5)*s); vec4 z=dot(h.xy,h.xy)<dot(h.zw,h.zw)?vec4(h.xy,hc.xy):vec4(h.zw,hc.zw+.5);
    vec2 a=abs(z.xy); float d=.5-max(dot(a,s*.5),a.x); float k=fg/.32; float j=mix(clamp((.034-d)/max(k,.02)+.5,0.,1.),.13,smoothstep(.12,.45,k)); float fd=1.-smoothstep(.2,.7,k),l=ns(vP.xz*.06),g=texture(uNoise,vP.xz*1.4).b,q=ns(vP.xz*.27+.1),t=mix(.5,h21(z.zw),fd);
    alb*=(.70+.30*t)*(.66+.42*l+.16*q)*(.84+.32*g)*mix(vec3(1.05,.98,.93),vec3(.95,1.,1.05),mix(.5,h21(z.zw+7.),fd)); alb*=1.-.52*j; alb*=1.-.35*smoothstep(.60,.78,ns(vP.xz*.10+.5)); alb*=1.-.4*texture(uWear,vP.xz/11.).a; wet=puddle(vP.xz); rough=.88; if(hi&&k<.5) bh=g*.35*close-j,bk=.0045*fd;
    film=pools(vP.xz)*vec3(1.,.55,1.);
  }
#endif

#ifdef P_RICH
  if(id==5){                                       // shop glass with a dressed interior behind it
    float lit,sh=shadowAt(vP,N); vec3 inn=interior(N,V,uv,dist,fw,sh);
    float wob=(nsl(uv*vec2(.055,.04),3.)-.5)*.05; vec3 n2=normalize(N+vec3(wob,wob*.6,-wob)); vec3 R=reflect(-V,n2); float F=.05+.95*pow(1.-clamp(dot(N,V),0.,1.),5.); F=mix(F,1.,.10);
    vec3 e=ENV(R,.10); float s=pow(max(dot(R,uSun),0.),900.)*sh; float dirt=ns(uv*vec2(.21,.33))*.25+smoothstep(1.0,.55,uv.y)*.5; vec3 dl=vec3(0.),sl=dl; lamps(vP,N,V,.2,0.,dl,sl);
    vec3 c=mix(inn*.90*(1.-F)+e*F,vec3(.30,.27,.22)*(ambient(N,vP.y)*.4+uSunCol*sh*.2),dirt*.10)+uSunCol*s*6.+sl*.6+dl*.05; oC=out_(c,0.); return;
  } else if(id==30){                               // video billboard: LED dots up close
    if(dot(vN.xyz,V)<0.){ oC=out_(vec3(.045,.047,.050)*(.7+.6*ns(vP.xz*.7+vP.y*1.3))*(ambient(N,vP.y)+uSunCol*max(dot(N,uSun),0.)*shadowAt(vP,N)),0.); return; }
    vec3 Px=dFdx(vP),Py=dFdy(vP); vec2 ux=dFdx(uv),uy=dFdy(uv); float det=ux.x*uy.y-uy.x*ux.y; det=abs(det)<1e-12?1e-12:det; float su=length(Px*uy.y-Py*ux.y),sv=length(Py*ux.x-Px*uy.x),a=clamp(su/max(sv,1e-9),.1,10.); a=exp2(floor(log2(a)*4.+.5)*.25); float W=su/abs(det);
    int ch=int(par*16.+.5)&15; vec2 cell=clamp(vec2(W,W/a)/.055,vec2(1.),vec2(4e3)),u=uv; float px=max(f2.x*cell.x,f2.y*cell.y),led=1.-smoothstep(.25,.6,px); u=mix(u,(floor(u*cell)+.5)/cell,led); vec3 c=pow(max(screenCol(ch,clamp(u,0.,1.),a,h21(floor(vP.xz*.1))),0.),vec3(1.6)); vec2 e=fract(uv*cell)-.5; c*=mix(1.,smoothstep(.55,.25,length(e))*1.9,led*.85);
    vec3 R=reflect(-V,N); float sh=shadowAt(vP,N); c=c*max(em,1.2*uGain)*mix(.34,.52,uNight)+vec3(.008)*(ambient(N,vP.y)+uSunCol*max(dot(N,uSun),0.)*sh)+ENV(R,.5)*.012; oC=out_(c,0.); return;
  } else if(id==10){                               // fountain water over a tiled floor
    vec2 p=vP.xz,c0=p-uPud[0].xy; float r=length(c0),sh=shadowAt(vP,vec3(0,1,0)); bool pool=par<.5; vec2 g=waves(p,9.)*.016; float turb=0.;
    if(pool){ float a=atan(c0.y,c0.x),sg=PI*.2,ai=(a-sg*floor(a/sg+.5)); vec2 dv=vec2(r*cos(ai)-1.8,r*sin(ai)); float rr=length(dv); vec2 er=c0/max(r,.01),et=vec2(-er.y,er.x); vec2 dd=(er*dv.x+et*dv.y)/(rr+.02);          // rings where the ten rim jets and the overflow land
      g+=dd*sin(rr*34.-uTime*11.)*exp(-rr*1.9)*.13; float r2=r-1.42; g+=er*sign(r2)*sin(abs(r2)*30.-uTime*9.)*exp(-abs(r2)*2.4)*.10; turb=smoothstep(.34,.05,rr)+smoothstep(.22,.02,abs(r2)); g+=dropRings(p,.55,1.6)*.10*smoothstep(3.2,1.8,r); }
    else { g+=c0/max(r,.01)*sin(r*26.-uTime*8.)*.09*exp(-r*.8); turb=smoothstep(.36,.10,r); }
    g*=1.-.75*smoothstep(.012,.09,fg); g+=(vec2(nsl(p*1.3+uTime*.11,1.),nsl(p*1.3-uTime*.13+.4,1.))-.5)*turb*.35; N=normalize(vec3(-g.x,1.,-g.y));
    vec3 R=reflect(-V,N); R.y=abs(R.y); float nv=max(dot(N,V),0.),F=.02+.98*pow(1.-nv,5.); bool mir=hi&&pool&&abs(vP.y-uPlane)<.12; vec3 rf=mir?mirror(g*vec2(.55,.35)):ENV(R,.05);
    float dep=pool?.30:.12; vec3 T=refract(-V,N,.75); vec2 b=p+T.xz/max(-T.y,.2)*dep; vec2 bw=b-uPud[0].xy; float bf=fg*1.3/.22; float tl=max(pline(b.x/.22,.035,bf),pline(b.y/.22,.035,bf)); float tv=h21(floor(b/.22));
    vec3 bed=mix(vec3(.20,.33,.34),vec3(.26,.40,.39),mix(tv,.5,smoothstep(.3,1.,bf)))*(1.-.35*tl); if(!pool) bed=vec3(.24,.29,.27); bed*=.72+.4*ns(b*.3);
    vec2 cu=b*2.1+vec2(uTime*.10,-uTime*.07); float c1=1.-abs(nsl(cu*.13,2.)*2.-1.),c2=1.-abs(nsl(cu*.17+.3-uTime*.013,2.)*2.-1.); float cau=pow(clamp(c1*c2*1.12,0.,1.),7.)*2.6;
    vec3 deep=bed*(vec3(.16,.21,.27)*uPal[16].w+uSunCol*sh*.52*(.62+cau))*mix(vec3(1.),vec3(.66,.90,.92),clamp(dep*2.4/max(nv,.3),0.,1.)); vec3 dl=vec3(0.),sl=dl; lamps(vP,N,V,.12,0.,dl,sl); deep+=bed*dl; vec3 H=normalize(V+uSun); float s=pow(max(dot(N,H),0.),700.)*sh;
    float foam=turb*smoothstep(.42,.70,nsl(p*1.1+vec2(uTime*.23,-uTime*.19),.5)); vec3 c=deep*(1.-F)+rf*F+uSunCol*s*8.+sl; c=mix(c,vec3(.80,.84,.86)*(uPal[8].rgb*.52+uSunCol*sh*.42),foam*.72); oC=out_(c,0.); return;
  } else if(id==27){                               // big water: wind waves, a sun path, foam along the shore; colour = its body, param = how rough
    vec2 p=vP.xz; float amp=.35+1.1*par+.25*uRain,sh=shadowAt(vP,vec3(0,1,0)); vec4 wv=river(P3,amp); float shore=min(min(abs(p.x+478.),abs(p.x+1270.)),abs(p.x-1908.)); if(min(shore,0.)<0.) shore=0.; if(MELB) shore=60.; vec2 g=wv.xy; if(uRain>.05&&fg<.12) g+=dropRings(p,.9,1.1)*.10*uRain;
    if(abs(vN.y)<.6){                              // a fall: streaks that run down, white where it breaks up and at its foot. uv: along the edge, height over the foot
      float a=nsl(vec2(uv.x*.11,uv.y*.012+uTime*.055),0.),b=nsl(vec2(uv.x*.29+.3,uv.y*.025+uTime*.10),0.),d=nsl(vec2(uv.x*.71+.6,uv.y*.05+uTime*.17),0.),w=smoothstep(.42,.60,a*.45+b*.35+d*.20); w=max(w*.75,smoothstep(1.1,.0,uv.y+(b-.5)*1.2)*.85); vec3 dl=vec3(0.),sl=dl; lamps(vP,N,V,.6,.4,dl,sl);
      vec3 li=uPal[8].rgb*.50+uSunCol*sh*.30+dl*.4; vec3 c=mix(alb*(uPal[8].rgb*.5+uSunCol*sh*.2+dl*.3)*(.75+.5*b)+ENV(reflect(-V,normalize(N+vec3((a-.5)*.8,0.,(d-.5)*.8))),.5)*.10,vec3(.66,.72,.74)*li,w); oC=out_(c+sl*.1,0.); return; }
    N=normalize(vec3(-g.x,1.,-g.y)); float nv=max(dot(N,V),.001),flat_=max(V.y,.001),F=.02+.98*pow(1.-max(nv,.06),5.); F*=1./(1.+wv.z*9.); vec3 R=reflect(-V,N); R.y=abs(R.y)+.02+wv.z*.6; R=normalize(R);
    vec3 body=alb*(uPal[8].rgb*.42+uSunCol*sh*.16*max(uSun.y,0.))*mix(.75,1.35,wv.w); vec3 c=body*(1.-F)+ENV(R,clamp(.12+wv.z*2.,0.,.6))*F;
    vec3 H=normalize(V+uSun); float a2=clamp(.0009+wv.z*1.1,.0009,.25); float ch=max(dot(N,H),1e-3),tn=(1.-ch*ch)/(ch*ch),D=exp(-tn/a2)/(PI*a2*ch*ch*ch*ch); c+=uSunCol*sh*min(D*.06,14.)*(.02+.98*pow(1.-max(dot(V,H),0.),5.))*max(uSun.y*2.,.12)/max(nv,.08);      // slopes inside the pixel widen the highlight, so the glitter path never sparkles
    float fn=nsl(p*.11+uTime*vec2(.011,-.007),0.)*.6+nsl(p*.031-uTime*vec2(.004,.006),0.)*.4,lace=1.-5.*abs(nsl(p*.19+(fn-.5)*.35+uTime*vec2(.004,-.003),0.)-.5),edge=smoothstep(7.,.2,shore+(fn-.5)*7.+sin(uTime*.6+p.y*.07)*.8),fo=edge*mix(smoothstep(.35,.95,lace),.8,smoothstep(.9,.1,shore+sin(uTime*.9+p.y*.21)*.4))*smoothstep(.02,.35,lace+edge*.5); fo=max(fo,smoothstep(.70,.80,wv.w+.12*(fn-.5))*.5*par*(1.-smoothstep(.2,1.2,fg))); if(em>0.) fo=max(fo,smoothstep(1.,.0,uv.y)*smoothstep(.36,.60,nsl(p*.23+uTime*vec2(.031,-.023),0.)*.6+nsl(p*.61-uTime*vec2(.05,.07),0.)*.4+.22*(1.-uv.y))); c=mix(c,vec3(.62,.66,.68)*(uPal[8].rgb*.55+uSunCol*sh*.35),fo*.75);
    vec3 dl=vec3(0.),sl=dl; lamps(vP,N,V,clamp(.12+wv.z*2.,0.,.7),0.,dl,sl); c+=sl*.5+dl*alb*.3; oC=out_(c,F*(1.-fo)*(1.-hazeAmt(vP))*step(.5,float(hi))); return;
  } else if(id==25){                               // grass: clumps, blades close by, worn paths and fallen leaves
    vec2 p=vP.xz; float l=ns(p*.021),q=ns(p*.13+.3),g=texture(uNoise,p*1.9).b,b=ns(p*vec2(2.7,2.1)); float bl=1.-smoothstep(.006,.03,fg); alb=desat(alb,.50)*vec3(1.04,1.,.90)*(.50+.36*l+.26*q)*(.72+.56*g)*mix(vec3(.94,1.,.88),vec3(1.20,1.02,.78),smoothstep(.30,.72,ns(p*.037+.6))); alb*=mix(1.,.62+.75*b,bl); float dry=smoothstep(.62,.80,ns(p*.05+.13)+.18*(q-.5)); alb=mix(alb,vec3(.170,.135,.085)*(.7+.6*q),dry*.60);
    vec2 lp=p*3.1,li=floor(lp),lo=h22(li+5.),lv=(fract(lp)-.25-.5*lo)*mat2(cos(lo.x*6.),sin(lo.x*6.),-sin(lo.x*6.),cos(lo.x*6.)); float lf=step(.72,h21(li+1.)+.30*(ns(p*.06)-.5))*smoothstep(.17+fg*3.,.14,length(lv*vec2(1.,1.8)))*(1.-smoothstep(.05,.2,fg)); alb=mix(alb,mix(vec3(.36,.20,.03),vec3(.30,.09,.02),h21(li+9.)),lf*.9); rough=.92; wrap=.25; if(hi) bh=(b+g)*bl*.5+q*.5,bk=.02*bl+.004; alb*=mix(1.,mix(.72,.88,uNight),uWet)*(1.+.8*uNight);
  } else if(id==26){                               // rock: weathered beds that tilt a little, broken by joints, with stains running down and lichen on the ledges
    vec3 an=pow(abs(N),vec3(6.)); an/=an.x+an.y+an.z; vec2 h=vec2(ns(vP.xz*.013),ns(vP.zy*.017+.4))-.5; float bed=vP.y+dot(vP.xz,vec2(.07,-.05))+h.x*3.5+h.y*1.5,along=vP.x*.75-vP.z*.66,b1=floor(bed/1.35+.35*h.y),s1=h11(b1*1.7+3.),fy=fract(bed/1.35+.35*h.y);
    float g=an.x*texture(uNoise,vP.zy*.75).b+an.y*texture(uNoise,vP.xz*.75).b+an.z*texture(uNoise,vP.xy*.75).b,m=an.x*ns(vP.zy*vec2(.11,.17))+an.y*ns(vP.xz*.12)+an.z*ns(vP.xy*vec2(.11,.17)),f=an.x*ns(vP.zy*vec2(.62,.85)+.3)+an.y*ns(vP.xz*.66+.3)+an.z*ns(vP.xy*vec2(.62,.85)+.3); float wd=2.2+3.*h11(b1+9.),jx=along/wd+s1*7.+(m-.5)*.5,jt=smoothstep(.030+fg*.3,.0,abs(fract(jx)-.5)*step(.35,h21(vec2(floor(jx+.5),b1)))+.0)*(1.-an.y),lb=smoothstep(.10,.0,min(fy,1.-fy)*1.35)*(1.-an.y),blk=h21(vec2(floor(jx+.5),b1+5.));
    alb=desat(alb,.75)*(.62+.42*m+.34*f)*(.78+.44*g)*mix(.86,1.12,blk*.7+.3*s1)*mix(vec3(1.04,.99,.94),vec3(.96,1.,1.04),s1); alb*=1.-.50*jt; alb*=1.-.22*lb; float run=ns(vec2(along*.42,vP.y*.021)); alb*=mix(1.,.66,smoothstep(.52,.78,run)*(1.-an.y)); alb=mix(alb,vec3(.17,.17,.115)*(.6+.8*g),smoothstep(.50,.74,f*.45+m*.35+.32*(N.y-.25))*.55); alb=mix(alb,vec3(.16,.135,.095)*(.6+.8*f),smoothstep(.70,.95,N.y)*.55); alb*=mix(1.,.6,uWet); rough=mix(.90,.45,uWet*.8);
    if(hi) bh=(m*1.3+f*.9+g*.25+blk*.5)*(1.-smoothstep(.12,.9,fg))-jt*.5-lb*.45,bk=.085*(1.-smoothstep(.15,1.2,fg));
  }
#endif

#ifdef P_CUT
  if(id==6){                                       // printed signage
    vec4 t=texture(uAtlas,vec3(fract(uv.x),uv.y,floor(uv.x))); alpha=t.a; if(alpha<.35) discard; alb=desat(t.rgb,.90)*vC.rgb*.90; emi=alb*em; alb*=.80+.3*ns(slant(.4,.3),0.); if(par>.5) alpha=1.; if(rough<.68&&dot(vN.xyz,V)<0.){ alb=vec3(.115,.118,.122)*(.7+.6*ns(slant(.9,1.7),0.)); emi=vec3(0.); } rough=.55;      // from behind: plain sheet metal; cloth (rough) shows through
  } else if(id==12){                               // foliage: cards cut out by a picture of twigs, lit as one soft crown
    vec2 dx=dFdx(uv),dy=dFdy(uv); float lay=leafLayer(par,length(dFdx(vP))/max(length(dx),1e-7)); vec4 t=textureGrad(uLeaf,vec3(leafUV(uv,par),lay),dx,dy); alpha=clamp((t.a-.5)/max(fwidth(t.a),.02)+.5,0.,1.); if(alpha<.02) discard;
    float sh=t.r*1.35+.10,hue=t.g-.5; alb=desat(alb,.86)*mix(vec3(1.),vec3(1.22,.96,.62),hue)*sh*(.60+.62*t.b); N=normalize(vN.xyz+vec3(0,.25,0)+V*.6*max(1.-length(vN.xyz),0.)); wrap=.45; rough=.72; spec=.03; alb*=mix(1.,.8,uWet);
    float back=max(dot(-N,uSun),0.)*.55+pow(max(dot(-V,uSun),0.),4.)*.8; if(uSunCol.g>.002) emi+=alb*vec3(1.05,1.,.55)*uSunCol*back*shadowAt(vP+uSun*.35,uSun)*.62;      // the sun shining through
  } else {                                         // chain link
    vec2 g=vec2(uv.x+uv.y,uv.x-uv.y)/.085; vec2 f=abs(fract(g)-.5); float d=.5-max(f.x,f.y); float k=fw/.085; alpha=mix(1.-smoothstep(.10,.10+k*1.4,d),.36,smoothstep(.5,1.4,k)); if(alpha<.06) discard; metal=.7; rough=.45;
  }
#endif
#ifdef P_PANE
  { vec3 R=reflect(-V,N); float F=.06+.94*pow(1.-clamp(dot(N,V),0.,1.),5.); vec3 c=mix(alb*.25*uPal[16].w,ENV(R,.05),F),dl=vec3(0.),sl=dl; lamps(vP,N,V,.15,0.,dl,sl); c+=uSunCol*pow(max(dot(R,uSun),0.),700.)*5.*shadowAt(vP,N)+sl*.6; oC=out_(c,clamp(F+.16+par,0.,1.)); return; }      // clear panes, blended
#endif

#ifdef P_DECAL
  {                                                // stuck to a surface: letters, paint, paper or a stain. rough: how much of it is there, em: how worn it is, par: see DF_LETTER in 46i_decals.inc
    int fl=int(par*255.+.5),how=fl&3; float share=rough,wear=float((vId>>16)&255)/255.; vec4 t=texture(uAtlas,vec3(fract(uv.x),uv.y,floor(uv.x))); emi=vec3(0.); alpha=t.a;
    if((fl&4)!=0){ float s=pow(t.r,.4545),big=1.-smoothstep(.4,1.,fw*2048.); vec2 k=vec2(t.a,s); k=mix(k,clamp((k-.5)/max(fwidth(k),vec2(.02))+.5,0.,1.),big);      // letters stay sharp when somebody stands right before them
      if((fl&8)!=0){ alpha=k.x; alb=(fl&16)!=0?vec3(.62,.61,.58):vec3(.012,.011,.016); } else { alpha=k.x*k.y; alb=vC.rgb; } }
    else alb=desat(t.rgb,.92)*vC.rgb;
    vec3 R3=normalize(cross(vec3(0,1,0),N)+vec3(1e-4,0.,0.)); vec2 q=abs(N.y)>.7?vP.xz:vec2(dot(vP,R3),vP.y); float n1=ns(q*.31+.17),n2=ns(q*1.7),n3=texture(uNoise,q*3.1).b,n=n1*.40+n2*.38+n3*.22;
    float cutAt=wear*.55, soft=.03+fwidth(n);
    if(how==2){ float keep=smoothstep(cutAt+.10-soft,cutAt+.10+soft,n*.85+.16*n1+.12*(1.-wear)); if(wear<.01) keep=1.;      // paper: torn away in pieces, with a white edge, and the rest has yellowed
      float fibre=1.-smoothstep(0.,.055,n*.85+.16*n1+.12*(1.-wear)-cutAt-.10); alb=mix(alb,vec3(.55,.53,.48),fibre*step(.01,wear)); alb=mix(alb,desat(alb,.35)*vec3(.95,.88,.70)+.03,wear*.65); alb*=1.-.22*wear*smoothstep(.45,.75,ns(q*vec2(.9,.07))); alpha*=keep; rough=.62; }
    else if(how==1){ float keep=smoothstep(cutAt-soft,cutAt+soft,n+.10*(1.-wear)); if(wear<.01) keep=1.; alb=mix(alb,desat(alb,.55)*.8+.05,wear*.6); alpha*=keep*mix(.97,.80,wear); rough=.70; }      // paint: flakes off, and the sun takes its colour
    else { alpha*=1.-wear*(.55+.5*smoothstep(.62,.38,n)); alpha*=.80+.35*n2; rough=.92; }
    alb*=.84+.24*ns(vP.xz*.4+vP.y*.3); alpha=clamp(alpha,0.,1.)*share; if(alpha<.004) discard;
    if(Ng.y>.6){ film=pools(vP.xz); alpha*=1.-.65*film.y*film.z; }      // under a puddle it is hard to see
  }
#endif

#ifdef P_BASE
  if(id==7){                                // metal; param = bare metal amount
    metal=par; float s=ns(uv*vec2(.7,3.)); rough=clamp(rough*(.75+.5*s),.05,1.); alb*=.82+.3*s; float rust=smoothstep(.60,.86,ns(uv*vec2(.37,.21)+vP.zx*.043)*.65+ns(uv*vec2(1.9,.55))*.45)*(1.-par); alb=mix(desat(alb,.82)*mix(.92,1.,par),vec3(.16,.075,.035),rust*.40); clear=(1.-par)*.35*(1.-rust);
  } else if(id==8||id==9){                         // planks / skate-lite plywood
    if(id==8&&par>.5){ float br=ns(uv*vec2(1.7,.30)); alb*=.45+1.0*br; rough=.95; if(hi) bh=br*close,bk=.010; }      // bark: furrows running up the trunk
    else { float w=id==8?.14:1.22; float k=floor(uv.y/w); float f=fract(uv.y/w); vec2 q=vec2(uv.x*.35+h11(k)*7.,uv.y*(id==8?3.5:1.2)); float gr=ns(q)*.7+ns(q*vec2(3.,4.))*.3;
    alb=desat(alb,.86)*(.62+.55*gr)*(id==8?.82+.3*h11(k+2.):1.); float j=pline(uv.y/w,.004/w,f2.y/w); alb*=1.-.65*j; rough=id==8?.75:.55; if(hi) bh=gr*close-j,bk=.0016;
    if(id==9){ float sc=smoothstep(.56,.72,texture(uNoise,uv*vec2(.12,1.9)).r); alb=mix(alb,alb*.58,sc*.5); alb*=1.-.35*smoothstep(.55,.8,ns(uv*.17+.2)); } }
  } else if(id==11){ float w=ns(uv*2.3); alb=desat(alb,.94)*(.88+.10*w+.08*ns(uv*7.1)); wrap=.30; rough=.95; spec=.03;           // cloth
  } else if(id==16){ emi=alb*(em+1.5*uGain);             // neon, lamps
  } else if(id==17){                               // car paint under clear coat. Some colours carry flakes, all carry dust near the sills and streaks where the rain ran down
    vec3 b=vB; float sat_=max(alb.r,max(alb.g,alb.b)),fl=(vId>>24&1)!=0?step(sat_,.62):0.; clear=1.; rough=max(rough,.42); alb=desat(alb,.94)*(.80+.08*ns(b.xz*.5+b.y*vec2(.13,.21)));      // from the place on the car: the pattern drives along with it
    float dust=smoothstep(.85,.22,b.y)*(.45+.55*ns(b.xy*vec2(.7,1.3)+b.z)),run=smoothstep(.50,.95,ns(vec2(b.x*2.1+b.z*1.7,b.y*.16+.3)))*smoothstep(.55,.25,abs(N.y)); dust=max(dust,run*.30)*mix(.45,1.,smoothstep(.02,.22,lum(alb))); alb=mix(alb,vec3(.13,.115,.10),dust*.42); clear=1.-dust*.62;
    if(hi&&fl>0.){ alb*=mix(.74,1.22,pow(clamp(dot(N,V),0.,1.),1.4)); metal=.38; rough=.38; float c0=smoothstep(.0035,.0012,length(fwidth(b))); if(c0>0.) alb*=1.+c0*(1.1*step(.955,h21(floor(b.xy*620.)+floor(b.z*620.)*7.))-.05); }
    if((vId>>25&1)!=0){                      // bent: the folds again, sharp to the pixel, scuffs where something rubbed, and a little bare metal where a fold is sharp enough to crack the paint
      vec4 f=folds(b); vec3 k=max(vK-.015,0.); float bent=smoothstep(.01,.06,vN.w),dm=min(k.x+k.y+k.z,1.); if(hi) bh=crease(f,k)*bent,bk=.8;
      float n=ns(b.xy*.42+b.z*.31),m=ns(b.zy*1.3+b.x*.9),near=smoothstep(.10,.42,vN.w),rub=near*smoothstep(.55,.72,n*.5+m*.5+dm*.10),lines=ns(vec2(b.x*.55+b.z*.5,b.y*4.6)); rub*=smoothstep(.40,.64,lines)*.9+.1;
      vec4 e4=smoothstep(vec4(.80),vec4(.985),abs(f))*vec4(k.x+k.z*.5,k.x+k.z*.5,k.x*.6,k.y); float crack=max(max(e4.x,e4.y),max(e4.z,e4.w)); crack=smoothstep(.16,.46,crack*(.35+1.3*m)*smoothstep(.42,.60,n+dm*.12));
      vec3 mark=mix(vec3(.115,.11,.105),vec3(.05,.047,.044),smoothstep(.03,.30,lum(alb))); alb=mix(alb*mix(1.,.80,smoothstep(.05,.7,dm)),mark,rub*.62); alb=mix(alb,vec3(.20,.195,.19),crack*.75); metal=max(metal,crack*.55); clear*=1.-.80*max(rub,crack); rough=mix(rough,mix(.66,.42,crack),max(rub,crack)); }
  } else if(id==18){ wrap=.25; rough=.6; alb=desat(alb,1.12)*.86;            // skin
  } else if(id==20){ float g=texture(uNoise,uv*.9).b,l=ns(uv*.07); alb*=(.6+.6*l)*(.8+.4*g); rough=.95;
  } else if(id==21){ float f=fract(uv.y/.09),k=smoothstep(.045,.012,f2.y); f=sqrt(max(4.*f*(1.-f),0.)); alb*=mix(.92,.52+.48*f,k); if(hi) bh=f*k,bk=.004; metal=.35; rough=.5;
  } else if(id==23){ rough=.9; alb*=.8+.4*texture(uNoise,uv*2.).b;
  } else if(id==24){ float g=texture(uNoise,uv*9.).b; alb*=.6+.9*g; rough=.95; }
#endif

  if(hi) N=bump(N,vec2(dFdx(bh),dFdy(bh)),bk);     // for every pixel: in an if(bk>0.) the compiler would move the derivatives back into a branch. Strength 0 leaves N as it is

  // ---- lighting
#if defined(P_GROUND)||defined(P_RICH)
  float lies=0.; if(uLie.z>.5&&Ng.y>.6){ vec3 q=lain(vP).xyz; film=max(film,q); lies=q.x; }
#endif
  float damp=max(min(wet.x,1.),film.x), mw=0.;
  if(damp>0.){ alb*=mix(1.,.46,damp); alb=desat(alb,1.+.25*damp); rough=mix(rough,mix(.38,.27,film.x),damp*.85); spec=mix(spec,.05,damp); N=normalize(mix(N,vec3(0.,1.,0.),damp*.6+.35*film.y)); }
#if defined(P_BASE)||defined(P_WALL)
  if(uWet>0.){ float k=uWet*smoothstep(.1,.7,Ng.y+.12); alb*=1.-.35*k; rough=mix(rough,min(rough,.42),k); }
#endif
  float ndl=dot(N,uSun),sn=ndl>-wrap&&uSunCol.g>.002?shadowAt(vP,Ng):0.,dif=max((ndl+wrap)/(1.+wrap),0.)*sn; vec3 ld=uPal[17].rgb*(lampGlow(vP)*(.6+.4*N.y)),ls=vec3(0.); lamps(vP,N,V,rough,wrap,ld,ls); vec3 amb=ambient(N,vP.y);
  vec3 F0=mix(vec3(spec),alb,metal); vec3 dcol=alb*(1.-metal);
  vec3 H=normalize(V+uSun); float a=max(rough*rough,.012),nh=max(dot(N,H),0.),vh=clamp(dot(V,H),0.,1.),nv=clamp(dot(N,V),.03,1.); float dd=nh*nh*(a*a-1.)+1.; float D=a*a/(PI*dd*dd); float k=(rough+1.)*(rough+1.)/8.; float nl=max(ndl,0.); float G=1./((nv*(1.-k)+k)*(nl*(1.-k)+k)); vec3 F=F0+(1.-F0)*pow(1.-vh,5.);
  vec3 c=dcol*(uSunCol*dif+amb+ld)+uSunCol*F*min(D*G*.25,16.)*nl*sn+ls*mix(vec3(1.),alb*14.,metal);
  vec3 R=reflect(-V,N); vec3 Fe=F0+(max(vec3(1.-rough),F0)-F0)*pow(1.-nv,5.);
#ifdef P_GROUND
  if(film.x>0.&&Ng.y>.6){ mw=(.04+.96*pow(1.-clamp(dot(normalize(mix(N,vec3(0,1,0),film.y)),V),0.,1.),mix(3.6,5.,film.y)))*mix(film.x*.95,1.,film.y)*(1.-wet.y); c*=1.-.35*film.y*film.z; } else if(hi&&uNight>.01&&Ng.y>.6) mw=uNight*(id==2||id==19?.62:.20)*pow(1.-max(V.y,0.),3.)*(1.-wet.y)*(.55+.9*ns(P3*.05,0.));      // the reflection itself is added by the screen-space pass
  if(!hi||mw==0.||film.x<=0.||(uLie.z>.5&&uRainP.y<.5&&uWet<.02))
#elif defined(P_RICH)
  if(lies>0.){ mw=(.04+.96*pow(1.-clamp(dot(normalize(mix(N,vec3(0,1,0),film.y)),V),0.,1.),mix(3.6,5.,film.y)))*mix(film.x*.95,1.,film.y); c*=1.-.35*film.y*film.z; }
  if(!(hi&&mw>0.&&uRainP.y>.5))
#endif
  if(rough<.86||metal>.3) c+=ENV(R,rough)*Fe*mix(.55,1.,metal)*(1.-rough*.55);
#ifdef P_BASE
  if(clear>0.){ float Fc=.04+.96*pow(1.-nv,5.); vec3 dl=vec3(0.),sl=dl; if(uGridP.w>.5) lamps(vP,N,V,.12,0.,dl,sl); c=mix(c,ENV(R,id==17?.21:mix(.05,.20,uNight)),Fc*clear); c+=(uSunCol*pow(max(dot(R,uSun),0.),420.)*5.*sn+sl)*clear; }
  if(id==18) c+=vec3(.5,.13,.06)*dcol*uSunCol*smoothstep(-.35,.15,ndl)*smoothstep(.45,.05,ndl)*sn*.5;
  if((id==18||id==11)&&uNight>.01) c+=dcol*vec3(.70,.82,1.)*uNight*(.055+.24*pow(1.-nv,2.5)*max(.35+N.y,0.))*smoothstep(16.,6.,distance(vP,uCam));      // people close by never sink into the dark altogether
#endif
  if(uRainP.x>0.){ float L=distance(vP,uCam); c+=dcol*vec3(1.,.93,.82)*uRainP.x*max(dot(N,V),0.)/(1.+.07*L*L); }      // the lamp on the video camera, in replays of tricks after dark
#ifdef P_GROUND
  if(wet.y>.004&&Ng.y>.6){                         // the block's puddles: a clean mirror of the scene, disturbed by drops and wheels
    vec2 p=vP.xz; vec2 g=waves(p,13.)*.0022; vec2 jp=p-uPud[1].xy+vec2(.5,.75); float jet=uNPud>1?smoothstep(2.2,.2,length(jp)):0.; if(jet>.01) g+=dropRings(p,.34,1.9)*.085*jet+waves(p*1.7,16.)*.012*jet; g+=dropRings(p,1.7,.35)*.012; if(uRain>.02) g+=dropRings(p,.5,1.6)*.05*uRain; g+=wakeRings(p)*.075; g*=1.-.8*smoothstep(.01,.08,fg);
    vec3 wn=normalize(vec3(-g.x,1.,-g.y)); float Fw=.05+.95*pow(1.-clamp(dot(wn,V),0.,1.),3.4); bool mir=hi&&abs(vP.y-uPlane)<.2;
    vec3 rf=mir?mirror(g*vec2(.75,.55)):ENV(reflect(-V,wn),.05); float s=pow(max(dot(wn,H),0.),900.)*sn; c=mix(c,c*mix(.85,.50,wet.z)*(1.-Fw)+rf*Fw+uSunCol*s*6.,wet.y);
    if(jet>.3){ float fo=smoothstep(.45,1.,jet)*smoothstep(.40,.86,nsl(p*.9+vec2(-uTime*.05,uTime*.21),.5)*.6+nsl(p*2.3-vec2(uTime*.11,uTime*.33),0.)*.4); c=mix(c,vec3(.80,.84,.86)*(uPal[8].rgb*.52+ld*.28+uSunCol*sn*.42),fo*.75*wet.y); }      // churned white where the hydrant lands
  }
#endif
#ifdef P_WALL
  c=mix(c,glass+ls*.5,pane);
#endif
  c+=emi;
#if defined(P_CUT)||defined(P_DECAL)||defined(P_BLEND)
  oC=out_(c,alpha);
#else
  oC=out_(c,mw*(1.-hazeAmt(vP)));
#endif
}
)GLSL";
