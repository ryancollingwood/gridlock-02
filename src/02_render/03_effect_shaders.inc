// ---- helper, particle and post shaders ----

static const char *FS_DEPTH = R"GLSL(
in vec3 vP; in vec2 vUV; flat in int vId;
uniform sampler2DArray uAtlas;
void main(){ int id=vId&255; if(id==13){ vec2 g=vec2(vUV.x+vUV.y,vUV.x-vUV.y)/.085; vec2 f=abs(fract(g)-.5); if(.5-max(f.x,f.y)>.13) discard; }
  if(id==12){ float par=float((vId>>8)&255)/255.; vec2 dx=dFdx(vUV),dy=dFdy(vUV); if(textureGrad(uLeaf,vec3(leafUV(vUV,par),leafLayer(par,length(dFdx(vP))/max(length(dx),1e-7))),dx,dy).a<.5) discard; }
  if(id==6&&texture(uAtlas,vec3(fract(vUV.x),vUV.y,floor(vUV.x))).a<.4) discard; }
)GLSL";

static const char *VS_FULL = R"GLSL(
out vec2 q; void main(){ q=vec2((gl_VertexID<<1)&2,gl_VertexID&2); gl_Position=vec4(q*2.-1.,.99999,1.); }
)GLSL";

static const char *FS_SKY = R"GLSL(
in vec2 q; out vec4 o; uniform mat4 uIVP;
float dens(vec2 p){ vec2 w=vec2(texture(uNoise,p*.7+.31).g,texture(uNoise,p*.7+.77).g)-.5; return texture(uNoise,p+w*.05).r*.72+texture(uNoise,p*3.1+w*.12+.4).r*.28; }
void main(){ vec4 f=uIVP*vec4(q*2.-1.,1.,1.); vec3 d=normalize(f.xyz/f.w-uCam); vec3 c=skyCol(d); float s=dot(d,uSky.xyz),mu=max(s,0.),ms=max(dot(d,uMoon.xyz),0.);
  if(uSky.w>.01&&d.y>0.){ vec3 a=abs(d); vec3 k=a.x>a.y&&a.x>a.z?vec3(d.yz/a.x,sign(d.x)):a.y>a.z?vec3(d.xz/a.y,sign(d.y)*2.):vec3(d.xy/a.z,sign(d.z)*3.); vec2 g=k.xy*95.,gi=floor(g); vec2 h=h22(gi+k.z*37.); float m=h21(gi+k.z*11.); float r=length(fract(g)-.2-.6*h),w=max((fwidth(g.x)+fwidth(g.y))*.55,.03); if(w<.8) c+=vec3(.85,.92,1.)*uSky.w*step(.95,m)*pow((m-.95)*20.,3.)*smoothstep(w,0.,r)*.30*smoothstep(.06,.55,d.y)*(.75+.25*sin(uTime*(2.+m*5.)+m*90.)); }      // stars, few of them over a lit city
  if(uMoon.w>.001){ float md=smoothstep(.99990,.99994,ms); vec3 mx=normalize(cross(uMoon.xyz,vec3(0,1,0))),my=cross(mx,uMoon.xyz); vec2 mp=vec2(dot(d,mx),dot(d,my))*70.; float mr=.72+.5*(nsl(mp*.11+.2,1.)-.5)-.35*smoothstep(.5,.62,nsl(mp*.05+.6,1.)); c+=uMoon.w*(vec3(1.,.96,.88)*md*mr*1.6+vec3(.20,.24,.34)*(pow(ms,900.)*.30+pow(ms,60.)*.05)); }
  if(d.y>.004){ vec2 p=d.xz/(d.y+.11); vec2 e=normalize(uSky.xz+1e-5);
    float ci=texture(uNoise,vec2(dot(p,vec2(.8,.6))*.012,dot(p,vec2(-.6,.8))*.060)+uTime*.0002).r; c=mix(c,uPal[12].rgb*.74+uPal[14].rgb*.53*mu*mu,smoothstep(.52,.80,ci)*.34*smoothstep(.05,.3,d.y));                          // high streaks
    vec2 u=p*.046+vec2(uTime*.0006,.17); float n=dens(u)+uCloud*.32,n2=dens(u+e*.011)+uCloud*.32; float cl=smoothstep(.515,.625,n)*smoothstep(.015,.13,d.y); float lit=clamp(.5+(n-n2)*5.5,0.,1.)*mix(1.,.62,smoothstep(.60,.80,n))*(1.-.55*uCloud);       // fair-weather heaps, lit from the sun side
    vec3 cc=mix(uPal[13].rgb,uPal[12].rgb,lit)+uPal[14].rgb*pow(mu,6.)*(1.-.6*cl)*(1.-uCloud)+uMoon.w*vec3(.10,.12,.17)*pow(ms,24.)*(1.-cl*.7); c=mix(c,mix(cc,hazeCol(d),smoothstep(.22,.03,d.y)*.7),cl*.90); }
  c+=uPal[15].rgb*smoothstep(.99955,.99985,s)*(1.-uCloud); if(d.y<0.) c=mix(c,hazeCol(d),smoothstep(0.,-.03,d.y)); o=vec4(mix(c,hazeCol(d),uFog.w*exp(-max(d.y,0.)*5.)),0.); }
)GLSL";

static const char *VS_PART = R"GLSL(
layout(location=0) in vec4 aPS; layout(location=1) in vec4 aCol; layout(location=2) in vec2 aQ; layout(location=3) in vec2 aK;
uniform mat4 uVP; out vec4 vC; out vec2 vQ; flat out vec2 vK; flat out float vS; out vec3 vP; out vec3 vL;
void main(){ vC=aCol; vQ=aQ; vK=aK; vS=aPS.w; vP=aPS.xyz; vL=vec3(0.); if(aK.x<7.5){ vL=uPal[17].rgb*lampGlow(vP); vec3 sp=vec3(0.); lamps(vP,vec3(0.,1.,0.),vec3(0.,1.,0.),1.,3.,vL,sp); vL/=max(1.,max(vL.r,vL.g)); } gl_Position=uVP*vec4(aPS.xyz,1.); }
)GLSL";
// kinds: 0 water drop, 1 vapour or dust, 2 spark, 3 leaf, 4 water jet (q.y = seconds in flight), 5 falling water sheet, 6 flame, 7 mark on the ground, 8
// contact shadow, 9 crumbs of glass and trim
static const char *FS_PART = R"GLSL(
in vec4 vC; in vec2 vQ; flat in vec2 vK; flat in float vS; in vec3 vP; in vec3 vL; out vec4 o; uniform sampler2DArrayShadow uShadow;
void main(){ float r=length(vQ),a,k=vK.x,sd=vK.y; vec3 c=vC.rgb;
  if(k>7.5&&k<8.5){ float R=min(min(vS,sd),.35); vec2 e=abs(vQ)-vec2(vS,sd)+R; float d=length(max(e,0.))+min(max(e.x,e.y),0.)-R; a=(1.-smoothstep(-c.r*.25,c.r,d))*vC.a*(1.-hazeAmt(vP)); if(a<.004) discard; o=vec4(0.,0.,0.,a); return; }      // 8 contact shadow: a soft box, vQ in metres from its middle, vS and sd its half sizes, c.r the width of the rim
  if(k>1.5&&k<2.5){ a=exp(-vQ.y*vQ.y*4.)*smoothstep(1.,.3,abs(vQ.x))*vC.a; o=vec4(c*10.*a*mix(uGain,1.,.4),0.); return; }
  if(k>5.5&&k<6.5){ vec2 u=vQ*vec2(.17,.13)+vec2(sd*.37,sd*.71-uTime*.42); float n=nsl(u,0.)*.62+nsl(u*2.7+vec2(0.,-uTime*.5),0.)*.38,e=(1.-r)*1.25+(n-.5)*1.5-max(vQ.y,0.)*.25; a=smoothstep(.02,.75,e)*smoothstep(1.,.75,r); vec3 h=mix(vec3(.85,.10,.01),vec3(1.,.42,.06),smoothstep(.0,.45,a)); h=mix(h,vec3(1.,.82,.45),smoothstep(.45,1.,a)); float bg=smoothstep(.45,1.1,vS); o=vec4(h*c*(a*vC.a*mix(7.,2.3,bg)*(1.-.45*uNight)),a*vC.a*mix(.35,.88,bg)); return; }      // 6 flame. Big ones hide each other, so that a fireball keeps its billows
  vec3 vd=normalize(vP-uCam); float mu=max(dot(vd,uSun),0.),sh=1.; for(int i=0;i<4;i++){ vec3 t=(uSh[i]*vec4(vP,1.)).xyz*.5+.5; if(all(greaterThan(t.xy,vec2(.01)))&&all(lessThan(t.xy,vec2(.99)))){ sh=texture(uShadow,vec4(t.xy,float(i),t.z-.001)); break; } }
  vec3 sky=uPal[8].rgb*vec3(.47,.53,.60)+vL*.8;
  if(k<.5){ a=smoothstep(1.,.45,r); float gl=smoothstep(.5,.0,length(vQ-vec2(.2,.3))); c=c*(sky*1.15+uSunCol*sh*(.13+.50*pow(mu,5.)))+(uSunCol*sh+vL)*gl*.30; }
  else if(k<1.5){ float n=nsl(vQ*.085+sd*.37-vec2(0.,uTime*.012),1.)*.62+nsl(vQ*.24+sd*.71,1.)*.38; a=clamp((1.-r*r)*1.15-smoothstep(.10,1.1,vS)*(1.-n)*1.25,0.,1.); a*=a*(3.-2.*a)*max(smoothstep(-.10,.12+vS*.3,vP.y),step(vP.y,-1.)); c*=sky*1.15+uSunCol*sh*(.16+.75*pow(mu,5.)); }
  else if(k>8.5){ vec2 g=vP.xz*31.,i=floor(g); float h=h21(i+sd),z=max(fwidth(g.x),fwidth(g.y)),t=h21(i+7.7),cv=smoothstep(1.,.1,r)*vC.a; vec2 p=(fract(g)-.5)*mat2(cos(h*40.),sin(h*40.),-sin(h*40.),cos(h*40.))*vec2(1.,1.+1.6*t); a=mix(step(1.-.55*cv,h)*step(max(abs(p.x),abs(p.y)),.16+.22*t),cv*.10,smoothstep(.25,.9,z)); c=t<.55?vec3(.42,.55,.55):t<.85?vec3(.03):c; c*=sky*1.1+uSunCol*sh*(.45+1.6*step(.93,h21(i+2.))); }      // 9 crumbs of glass, plastic and paint
  else if(k>6.5){ float e=max(abs(vQ.x),length(vQ)*step(.001,abs(vQ.y)+abs(dFdx(vQ.y))+abs(dFdy(vQ.y)))),n=nsl(vP.xz*.9+sd,0.); a=smoothstep(1.,.62,e+(n-.5)*.35)*(.72+.5*(n-.3)); c*=sky*1.1+uSunCol*sh*.5; }      // 7 tyre mark, scorch, foam
  else if(k<3.5){ float w=.62*(1.-vQ.x*vQ.x)*(.85+.3*vQ.x); a=smoothstep(w,w-.12,abs(vQ.y)); c*=(.75+.35*smoothstep(.0,.12,abs(vQ.y)))*(sky*1.1+uSunCol*sh*(.42+.5*pow(mu,3.))); }
  else { float t=vQ.y,e=k<4.5?abs(vQ.x):0.; vec2 u=k<4.5?vec2(vQ.x*.035+sd,(t-uTime)*.42):vec2(vQ.x*.16,(t*.55-uTime)*.30);      // moving water: long streaks that travel with the flow and tear apart as it falls
    float n=nsl(u*vec2(1.,.55),0.)*.55+nsl(u*vec2(3.1,1.4)+.37,0.)*.45,br=k<4.5?smoothstep(.10,vK.y<0.?.6:.8,t):smoothstep(.05,.5,t)*.75; a=smoothstep(.30+br*.30,.44+br*.36,n+(1.-br)*.22)*smoothstep(1.,.35,e+(n-.5)*.9*br);
    a*=k<4.5?.70+.45*n:mix(.60,1.,smoothstep(.02,.40,t)); float gl=smoothstep(.60,.74,n); c=c*(sky*1.05+uSunCol*sh*(.12+.55*pow(mu,5.)))*(.78+.5*n)+(uSunCol*sh+vL)*gl*.30; }
  a*=vC.a; if(a<.004) discard; o=vec4(fogged(c,vP)*a,a); }
)GLSL";

// Falling rain: streaks in a box that travels with the camera, placed from their number alone. They catch the light of lamps they fall past.
static const char *VS_RAIN = R"GLSL(
uniform mat4 uVP; uniform sampler2D uRoof; out vec2 vQ; out vec3 vC; 
void main(){ int i=gl_VertexID/6,c=gl_VertexID%6; vec2 q=vec2(c==1||c==2||c==4?1.:-1.,c>1&&c!=3?1.:0.); float s=float(i); vec3 h=vec3(h11(s*.717+1.),h11(s*1.313+7.),h11(s*.531+3.)); const vec3 B=vec3(30.,16.,30.); vec3 v=vec3(-1.1,-8.6-1.6*h.x,.7);
  vec3 p=uCam+mod(h*B+v*uTime-uCam,B)-B*.5; vec4 t=uRainM*vec4(p,1.); vec2 u=t.xy*.5+.5; bool dry=min(u.x,u.y)>0.&&max(u.x,u.y)<1.&&texture(uRoof,u).r<t.z*.5+.5-.0005;
  vec3 e=p-uCam; float d=length(e); vec3 dir=normalize(v),sd=normalize(cross(dir,e)); float w=max(.0018,d*1.1/uRes.y),al=min(.0018/w*2.,1.)*smoothstep(15.,8.,d)*smoothstep(.8,3.5,d); vec3 l=uPal[8].rgb*.50+uSunCol*.05,sp=vec3(0.); lamps(p,vec3(0,1,0),vec3(0,1,0),1.,3.,l,sp); vC=min(l,vec3(.8))*al; vQ=vec2(q.x,q.y);
  p+=sd*q.x*w+dir*(q.y*(.22+.16*h.x)); gl_Position=dry||h.z>uRain*1.05?vec4(0.,0.,2.,1.):uVP*vec4(p,1.); }
)GLSL";
static const char *FS_RAIN = R"GLSL(
in vec2 vQ; in vec3 vC; out vec4 o; void main(){ float a=(1.-abs(vQ.x))*smoothstep(0.,.25,vQ.y)*smoothstep(1.,.6,vQ.y)*.62; o=vec4(vC*a,a*.16); }
)GLSL";

static const char *FS_LINZ = R"GLSL(
out vec4 o; uniform sampler2DMS uDepth; uniform mat4 uP; void main(){ o=vec4(uP[3][2]/(texelFetch(uDepth,ivec2(gl_FragCoord.xy)*2,0).r*2.-1.+uP[2][2])); }        // half-size view depth
)GLSL";
// Reflections on wet streets and water: follows the mirrored ray through the picture itself, half size. What it cannot find there comes from the sky and the
// stand-in canyon.
static const char *FS_SSR = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uTex,uZ; uniform mat4 uVP; uniform vec3 uRight,uUp,uFwd;
vec3 at(vec2 u,float z){ return uCam+(uFwd+uRight*(u.x*2.-1.)+uUp*(u.y*2.-1.))*z; }
void main(){ float m=textureLod(uTex,q,0.).a; if(m<.004){ o=vec4(0.); return; } float z=texelFetch(uZ,ivec2(gl_FragCoord.xy),0).r; vec3 p=at(q,z),V=normalize(uCam-p); float d=length(uCam-p); ivec2 t4=ivec2(gl_FragCoord.xy)&3; int b4=(t4.x^t4.y)&1,c4=t4.y&1,d4=((t4.x^t4.y)>>1)&1,e4=t4.y>>1; vec2 r=(vec2(b4*8+c4*4+d4*2+e4,e4*8+d4*4+c4*2+b4)+h21(gl_FragCoord.xy+7.))/16.;      // sixteen directions in every 4 x 4 pixels, which the pass that adds the reflections averages
  vec3 n; float rg; vec3 D=p-uCam,Dx=uRight*2.*z/uRes.x,Dy=uUp*2.*z/uRes.y; float Dh=D.y+(D.y<0.?-1e-3:1e-3); mat3x2 P3=mat3x2(p.xz,Dx.xz-D.xz*(Dx.y/Dh),Dy.xz-D.xz*(Dy.y/Dh));      // how far a pixel reaches on level ground: by reckoning, for here, after the return, a derivative would be undefined
  vec4 lie=lain(p); if(p.y<-1.2||lie.w>.5){ vec4 w=river(P3,.55+.25*uRain); n=normalize(vec3(-w.x,1.,-w.y)); rg=sqrt(w.z)*.8; }      // open water
  else { vec3 k=max(pools(p.xz),lie.xyz); float g=nsl(p.xz*1.7,0.); vec2 b=(vec2(tx(uNoise,P3*2.3,vec2(0.)).b,tx(uNoise,mat2(0.,1.,1.,0.)*P3*2.3,vec2(.4)).b)-.5)*.16*(1.-k.y)/(1.+d*.05); if(uRain>.02) b+=dropRings(p.xz,.42,1.7)*.07*uRain*k.y/(1.+d*.12); n=normalize(vec3(b.x,1.,b.y)); rg=mix(mix(.20,.10+.05*g,min(k.x*1.6,1.)),.006,k.y); }
  vec3 f=normalize(vec3(-V.x,0.,-V.z)+1e-5); n=normalize(n+f*(r.x-.5)*rg*1.2+cross(f,vec3(0,1,0))*(r.y-.5)*rg*.22);                   // roughness smears along the line of sight, which is what draws lamps out into long streaks
  vec3 R=reflect(-V,n); if(R.y<.01) R=normalize(vec3(R.x,.01,R.z)); vec3 c=envAt(R,.12,p.y+1.); float t=.12+z*.012,s0=0.,L=0.; bool hit=false,hid=false; float grow=1.24+.06*r.x;
  for(int i=0;i<26;i++){ vec3 w=p+R*t; vec4 h=uVP*vec4(w,1.); if(h.w<.1) break; vec2 u=h.xy/h.w*.5+.5; if(min(u.x,u.y)<0.||max(u.x,u.y)>1.) break; float zz=textureLod(uZ,u,0.).r,dz=h.w-zz; if(dz>0.&&dz<.6+(t-s0)*1.5){ hit=true; L=t; break; } hid=hid||dz>0.; s0=t; t=t*grow+.10; if(t>900.) break; }
  if(hit){ float a=s0,b=L; for(int i=0;i<5;i++){ float mt=(a+b)*.5; vec4 h=uVP*vec4(p+R*mt,1.); vec2 u=h.xy/h.w*.5+.5; if(h.w>textureLod(uZ,u,0.).r) b=mt; else a=mt; } vec4 h=uVP*vec4(p+R*b,1.); vec2 u=h.xy/h.w*.5+.5; vec2 e=smoothstep(vec2(0.),vec2(.06,.10),min(u,1.-u)); float sp=rg*b/(z+b*.6)*uRes.y*1.5; float ml=clamp(log2(max(sp,1.)),0.,5.); vec3 k=textureLod(uTex,u+(r.yx-.5)*exp2(ml)*.6/uRes,ml).rgb; float l=lum(k)*uExp; k*=min(1.+uNight*4.5*smoothstep(.06,.5,l),mix(6.,1.5,smoothstep(.01,.10,rg))/max(l,1e-3)); c=mix(c,k,e.x*e.y); }        // signs are far brighter than a picture can show: their reflections say so
  else if(hid) c*=mix(.85,.40,uNight);           // lost behind something close: most likely a dark wall, not open sky
  o=vec4(c*m,m); }
)GLSL";
static const char *FS_SSRMIX = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uTex,uSsr,uZ; void main(){ float m=textureLod(uTex,q,0.).a; if(m<.004) discard; vec2 e=1./vec2(textureSize(uSsr,0)); float z=texture(uZ,q).r; vec4 s=vec4(0.); float w=1e-4; for(int y=0;y<4;y++)for(int x=0;x<4;x++){ vec2 u=q+(vec2(x,y)-1.5)*1.25*e; vec4 t=texture(uSsr,u); float k=step(.004,t.a)/((1.+abs(texture(uZ,u).r-z)*.6)*(1.+lum(t.rgb)*uExp*.35)); s+=t*k; w+=k; } o=vec4(s.rgb/max(s.a,1e-4)*m,0.); }
)GLSL";
// Light scattered by the air between the eye and what it sees, half size: halos around lamps and the beams of headlights. uL: place and beam (cosine of its
// half angle, 0 all round), colour, direction of each of the strongest lights in view.
static const char *FS_AIR = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uZ; uniform vec3 uRight,uUp,uFwd; uniform vec4 uL[45]; uniform int uN; uniform float uDens;
void main(){ float z=min(texelFetch(uZ,ivec2(gl_FragCoord.xy),0).r,900.); vec3 d=uFwd+uRight*(q.x*2.-1.)+uUp*(q.y*2.-1.); float k=length(d),D=z*k; d/=k; vec3 s=vec3(0.);
  for(int i=0;i<uN;i++){ vec4 A=uL[i*3]; vec3 B=uL[i*3+1].rgb,l=A.xyz-uCam; float b=dot(l,d),h=sqrt(max(dot(l,l)-b*b,0.)+.06),g=(atan((D-b)/h)+atan(b/h))/h; if(A.w>0.){ vec3 e=d*clamp(b,0.,D)-l; float c=dot(e,uL[i*3+2].xyz)/(length(e)+1e-3); g*=smoothstep(A.w-.05,1.,c)*1.6+.05; } s+=B*max(g-.02,0.); }
  o=vec4(min(s*uDens,vec3(6.)),1.); }
)GLSL";
static const char *FS_COPY = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uTex; void main(){ o=vec4(texture(uTex,q).rgb,0.); }
)GLSL";
// The eye's own exposure: brightness of the picture, weighted to its middle and the ground, smoothed over time in a single pixel. uRate 1 takes the new value
// at once.
static const char *FS_METER = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uTex,uZ; uniform float uRate; void main(){ float s=0.,w=0.; for(int y=0;y<11;y++)for(int x=0;x<17;x++){ vec2 u=(vec2(x,y)+.5)/vec2(17.,11.),c=u-vec2(.5,.42); float k=exp(-dot(c,c)*5.)*(texture(uZ,u).r>3000.?.25:1.); s+=k*log2(clamp(lum(textureLod(uTex,u,0.).rgb)*uExp,.006,2.5)); w+=k; }
  float want=exp2(clamp((log2(mix(.185,.074,uNight))-s/w)*mix(.42,.30,uNight),-.55,mix(.55,.70,uNight))); if(!(want>.05&&want<20.)) want=1.; float m=s/w; if(!(abs(m)<50.)) m=0.; o=vec4(want,m,0.,clamp(uRate,0.,1.)); }
)GLSL";
static const char *FS_AO = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uZ; uniform mat4 uP;
vec3 pos(vec2 u){ u=floor(u*uRes); float z=texture(uZ,(u+.5)/uRes).r; u=(u+.25)/uRes; return vec3((u*2.-1.)*z/vec2(uP[0][0],uP[1][1]),-z); }      // rebuilt where the depth was taken, else flat ground shades itself in bands
void main(){ vec3 p=pos(q); if(-p.z>120.){ o=vec4(1); return; } vec2 e=1./uRes; vec3 a=pos(q+vec2(e.x,0))-p,b=p-pos(q-vec2(e.x,0)),c=pos(q+vec2(0,e.y))-p,d=p-pos(q-vec2(0,e.y)); vec3 dx=abs(a.z)<abs(b.z)?a:b,dy=abs(c.z)<abs(d.z)?c:d; vec3 n=normalize(cross(dx,dy));
  float R=.80, occ=0.; vec2 g=mod(gl_FragCoord.xy,4.); float ph=(g.x+g.y*4.)*.3927+mod(g.x*7.+g.y*3.,5.); float sr=min(R*uP[1][1]*.5/max(-p.z,.3),.16);
  for(int i=0;i<12;i++){ float t=(float(i)+.5)/12.; float an=ph+float(i)*2.39996; vec2 u=q+vec2(cos(an)*uRes.y/uRes.x,sin(an))*sr*sqrt(t); vec3 v=pos(u)-p; float l=length(v); occ+=max(dot(n,v)/(l+1e-4)-.09,0.)*smoothstep(R*1.6,R*.2,l); }
  float ao=clamp(1.-occ/12.*2.2,0.,1.); o=vec4(mix(ao,1.,smoothstep(50.,110.,-p.z)),-p.z/120.,0.,1.); }
)GLSL";
static const char *FS_BLUR = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uTex,uZ; uniform vec3 uSunS;
float rays(vec2 u){ vec2 d=uSunS.xy-u; float g=0.,jt=h21(gl_FragCoord.xy); for(int i=0;i<16;i++){ vec2 v=u+d*(float(i)+jt)/16.*.85; if(v.x<0.||v.y<0.||v.x>=1.||v.y>=1.) break; g+=step(3000.,texture(uZ,v).r)*(1.-float(i)/21.); } vec2 a=d*vec2(uRes.x/uRes.y,1.); return g/16.*exp(-dot(a,a)*2.2); }      // open sky between this pixel and the sun
void main(){ vec2 e=1./uRes; float z=texture(uTex,q).g,s=0.,w=1e-4; for(int y=-2;y<2;y++)for(int x=-2;x<2;x++){ vec2 t=texture(uTex,q+(vec2(x,y)+.5)*e).rg; float k=.02+max(0.,1.-abs(t.g-z)/(.004+z*.06)); s+=t.r*k; w+=k; } o=vec4(s/w,uSunS.z>0.?rays(q):0.,0.,1.); }
)GLSL";
static const char *FS_DOWN = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uTex; uniform float uFirst; void main(){ vec2 e=1./vec2(textureSize(uTex,0)); vec3 c=vec3(0); float w=0.; for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++){ vec3 t=min(textureLod(uTex,q+vec2(x,y)*e*mix(1.5,1.9,uFirst),0.).rgb,vec3(40.)); float k=uFirst>.5?1./(1.+max(t.r,max(t.g,t.b))):1.; c+=t*k; w+=k; } c/=w; if(uFirst>.5){ float l=max(c.r,max(c.g,c.b))*uExp/.94; c*=smoothstep(1.5,3.6,l); } o=vec4(c,1.); }
)GLSL";
static const char *FS_UP = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uTex; void main(){ vec2 e=1./vec2(textureSize(uTex,0)); vec3 c=texture(uTex,q).rgb*4.; c+=(texture(uTex,q+vec2(e.x,0)).rgb+texture(uTex,q-vec2(e.x,0)).rgb+texture(uTex,q+vec2(0,e.y)).rgb+texture(uTex,q-vec2(0,e.y)).rgb)*2.; c+=texture(uTex,q+e).rgb+texture(uTex,q-e).rgb+texture(uTex,q+vec2(e.x,-e.y)).rgb+texture(uTex,q+vec2(-e.x,e.y)).rgb; o=vec4(c/16.,1.); }
)GLSL";
static const char *FS_POST = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uTex,uBloom,uAO,uZ,uMeter; uniform sampler2DMS uDepth; uniform vec3 uSunS; uniform float uVhs,uDof,uFocus,uFade,uSat,uNear,uFar;
float lin(vec2 u){ ivec2 sz=textureSize(uDepth); float z=texelFetch(uDepth,clamp(ivec2(u*vec2(sz)),ivec2(0),sz-1),0).r*2.-1.; return 2.*uNear*uFar/(uFar+uNear-z*(uFar-uNear)); }
vec3 scene(vec2 u){ vec3 c=textureLod(uTex,u,0.).rgb; return c*mix(1.,texture(uAO,u).r,.90-.55*smoothstep(.35,1.4,lum(c)*uExp)); }        // occlusion mostly dims ambient light
vec3 aces(vec3 x){ return clamp((x*(2.51*x+.03))/(x*(2.43*x+.59)+.14),0.,1.); }
void main(){ vec2 u=q; float t=uTime;
  if(uVhs>.01){ vec2 c=u-.5; float r2=dot(c*vec2(uRes.x/uRes.y,1.),c*vec2(uRes.x/uRes.y,1.)); u=.5+c*(1.-.15*uVhs+.13*uVhs*r2); float ln=floor(u.y*240.); u.x+=(h21(vec2(ln,floor(t*30.)))-.5)*.0012*uVhs; float tr=smoothstep(.03,.0,abs(fract(u.y*.4+t*.09)-.5)); u.x+=tr*(h21(vec2(ln,floor(t*24.)))-.35)*.0035*uVhs; }
  vec3 c;
  if(uDof>.01){ float z=lin(u),coc=clamp((z-uFocus)/z*uDof,-1.,1.); float mr=.012; vec3 s=vec3(0); float w=0.; float ph=h21(gl_FragCoord.xy)*6.28; for(int i=0;i<36;i++){ float r=sqrt((float(i)+.5)/36.),a=float(i)*2.39996+ph; vec2 v=u+vec2(cos(a)*uRes.y/uRes.x,sin(a))*r*mr; float zz=texture(uZ,v).r; float cc=clamp((zz-uFocus)/zz*uDof,-1.,1.); if(zz>z+.3) cc=min(abs(cc),abs(coc)); float k=smoothstep(r-.15,r+.15,abs(cc))+.004; s+=min(scene(v),vec3(12.))*k; w+=k; } c=s/w; c=mix(scene(u),c,smoothstep(.02,.10,max(abs(coc),.0)+.02)); }
  else c=scene(u);
  if(uVhs>.01){ vec2 e=vec2(.0015*uVhs,0.); c.r=mix(c.r,scene(u+e).r,.8); c.b=mix(c.b,scene(u-e).b,.8); }
  c+=texture(uBloom,u).rgb*.065*(1.+.7*uVhs)*mix(1.,1.5,uNight);
  c+=min(uSunCol*vec3(.35,.34,.31),vec3(1.))*texture(uAO,u).g*.24*uSunS.z;
  c=aces(c*uExp*texelFetch(uMeter,ivec2(0),0).r*(1.+.16*uVhs)); c=pow(c,vec3(1./2.2));
  float l=dot(c,vec3(.299,.587,.114)); c=mix(vec3(l),c,uSat*mix(1.,.45+.55*smoothstep(.02,.32,l),uNight)); c=mix(c,c*c*(3.-2.*c),.24*(1.-.45*uNight)); c*=mix(mix(vec3(1.005,1.,.995),vec3(.97,1.,1.05),uNight),vec3(1.035,1.0,.945),smoothstep(.12,.80,l)); c+=vec3(.012,.008,.004)*(1.-l)*(1.-uNight);
  vec2 vq=q-.5; c*=1.-dot(vq,vq)*(.50+.22*uVhs); 
  if(uVhs>.01){ float ln=.5+.5*sin(q.y*uRes.y*PI*.5); c*=1.-.05*uVhs*ln; c=mix(c,c*vec3(1.03,1.,.95)+vec3(.012,.010,.022),uVhs); c+=(h21(gl_FragCoord.xy+floor(t*30.)*7.)-.5)*.045*uVhs; }
  c+=(h21(gl_FragCoord.xy+fract(t)*91.)-.5)*.012; o=vec4(c*uFade,1.); }
)GLSL";

static const char *VS_UI = R"GLSL(
layout(location=0) in vec2 aP; layout(location=1) in vec2 aUV; layout(location=2) in vec4 aC; uniform vec2 uScr; out vec2 vU; out vec4 vC; void main(){ vU=aUV; vC=aC; gl_Position=vec4(aP.x/uScr.x*2.-1.,1.-aP.y/uScr.y*2.,0.,1.); }
)GLSL";
static const char *FS_UI = R"GLSL(
in vec2 vU; in vec4 vC; out vec4 o; uniform sampler2D uFont; void main(){ float a=vU.x<0.?1.:texture(uFont,vU).r; o=vec4(vC.rgb,vC.a*a); }
)GLSL";

