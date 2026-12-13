#ifndef GLOAM_SHADERS_H
#define GLOAM_SHADERS_H

#define GLSL_LIGHT_COMMON \
"uniform vec3 sunDir; uniform vec3 sunCol; uniform vec3 skyCol; uniform vec3 gndCol; uniform vec3 fogCol; uniform vec3 camPos;\n" \
"uniform float fogDen; uniform float time; uniform int shadowOn; uniform sampler2D texture2;\n" \
"uniform vec4 rings[12]; uniform vec4 ringCol[12]; uniform vec4 ringExt[12]; uniform int ringN;\n" \
"float Shadow(vec4 lp, vec3 n){ if(shadowOn==0) return 1.0; vec3 p=lp.xyz/lp.w*0.5+0.5;\n" \
" if(p.x<0.0||p.x>1.0||p.y<0.0||p.y>1.0||p.z>1.0) return 1.0;\n" \
" float bias=0.00025+0.0006*(1.0-max(dot(n,sunDir),0.0)); vec2 ts=1.0/vec2(textureSize(texture2,0)); float s=0.0;\n" \
" for(int x=-1;x<=1;x++) for(int y=-1;y<=1;y++){ float d=texture(texture2,p.xy+vec2(x,y)*ts*1.2).r; s+=(p.z-bias>d)?0.0:1.0; }\n" \
" return s/9.0; }\n" \
"vec3 Decals(vec3 col, vec3 wp){ for(int i=0;i<12;i++){ if(i>=ringN) break; vec4 r=rings[i]; vec4 rc=ringCol[i]; vec4 re=ringExt[i];\n" \
"  float rad=r.z; if(re.y>0.0){ float lv=floor(wp.y/0.8+0.08); rad+=re.y*clamp(re.x-lv,0.0,6.0); }\n" \
"  float d=length(wp.xz-r.xy); float fw=fwidth(d)*1.5+0.02; float line=1.0-smoothstep(0.0,0.09+fw,abs(d-rad));\n" \
"  float fill=(r.w>0.5)?(1.0-smoothstep(rad-fw,rad,d))*0.16:0.0;\n" \
"  col=mix(col,rc.rgb,clamp(line*rc.a+fill*rc.a,0.0,1.0)); } return col; }\n" \
"vec3 Fog(vec3 col, vec3 wp){ float d=length(camPos-wp); float f=1.0-exp(-d*fogDen); return mix(col,fogCol,f*0.9); }\n"

static const char *VS_TERRAIN =
"#version 330\n"
"in vec3 vertexPosition; in vec2 vertexTexCoord; in vec2 vertexTexCoord2; in vec3 vertexNormal; in vec4 vertexColor;\n"
"uniform mat4 mvp; uniform mat4 lightVP;\n"
"out vec3 vPos; out vec3 vNrm; out vec4 vCol; out vec2 vUV; out vec2 vUV2; out vec4 vLight;\n"
"void main(){ vPos=vertexPosition; vNrm=vertexNormal; vCol=vertexColor; vUV=vertexTexCoord; vUV2=vertexTexCoord2;\n"
" vLight=lightVP*vec4(vertexPosition+vertexNormal*0.16,1.0); gl_Position=mvp*vec4(vertexPosition,1.0); }\n";

static const char *FS_TERRAIN =
"#version 330\n"
"in vec3 vPos; in vec3 vNrm; in vec4 vCol; in vec2 vUV; in vec2 vUV2; in vec4 vLight;\n"
"uniform sampler2D texture0; uniform sampler2D texture1;\n"
GLSL_LIGHT_COMMON
"uniform float gridA; uniform vec2 mapSize; uniform vec4 fpRect; uniform vec4 fpCol; uniform float HUv; uniform int dbg;\n"
"out vec4 finalColor;\n"
"float th(vec2 p){ return fract(sin(dot(p,vec2(127.1,311.7)))*43758.5453); }\n"
"float tn(vec2 p){ vec2 i=floor(p); vec2 f=fract(p); f=f*f*(3.0-2.0*f); return mix(mix(th(i),th(i+vec2(1,0)),f.x),mix(th(i+vec2(0,1)),th(i+vec2(1,1)),f.x),f.y); }\n"
"void main(){ vec3 n=normalize(vNrm); vec3 base=vCol.rgb; float emis=1.0-vCol.a;\n"
" if(emis<0.01){ float d=tn(vPos.xz*1.9)*0.55+tn(vPos.xz*6.1)*0.30+tn(vPos.xz*0.45)*0.15; base*=0.90+0.20*d;\n"
"  float rim=smoothstep(0.995,0.95,n.y)*smoothstep(0.60,0.88,n.y); base*=1.0+rim*0.22;\n"
"  float cliff=1.0-smoothstep(0.45,0.85,n.y); base*=1.0-cliff*0.08*tn(vec2(vPos.x+vPos.z,vPos.y*3.0)*2.5); }\n"
" float sh=Shadow(vLight,n); float ndl=max(dot(n,sunDir),0.0);\n"
" vec3 amb=mix(gndCol,skyCol,n.y*0.5+0.5);\n"
" vec3 col=base*(amb+sunCol*ndl*sh);\n"
" if(emis>0.01){ col=base*(amb*0.6+sunCol*ndl*sh*0.5)+base*emis*1.8; }\n"
" if(n.y>0.965&&emis<0.01){\n"
"  vec2 cell=floor(vPos.xz); float mk=texture(texture1,(cell+0.5)/mapSize).r*255.0;\n"
"  if(mk>0.5){ float tgt=mk-1.0; float cur=floor(vPos.y/HUv+0.05);\n"
"   if(abs(tgt-cur)>0.5){ vec3 mc=tgt>cur?vec3(0.35,1.0,0.75):vec3(1.0,0.55,0.25);\n"
"    float st=0.5+0.5*sin((vPos.x+vPos.z)*4.0-time*4.0); vec2 g=abs(fract(vPos.xz)-0.5);\n"
"    float edge=smoothstep(0.38,0.48,max(g.x,g.y)); col=mix(col,mc,0.25+0.12*st+edge*0.45); } }\n"
"  if(gridA>0.0){ vec2 d=abs(fract(vPos.xz+0.5)-0.5); vec2 w=fwidth(vPos.xz); vec2 l=1.0-smoothstep(w*0.6,w*1.6,d);\n"
"   float line=max(l.x,l.y); float fade=1.0-smoothstep(35.0,110.0,length(camPos-vPos)); col=mix(col,col*1.30+0.02,line*gridA*fade); }\n"
"  if(fpRect.z>fpRect.x){ if(vPos.x>=fpRect.x&&vPos.x<=fpRect.z&&vPos.z>=fpRect.y&&vPos.z<=fpRect.w){\n"
"    vec2 dd=min(vPos.xz-fpRect.xy,fpRect.zw-vPos.xz); float ed=min(dd.x,dd.y); float ln=1.0-smoothstep(0.03,0.09,ed);\n"
"    col=mix(col,fpCol.rgb,fpCol.a*0.30+ln*0.6); } }\n"
" }\n"
" col=Decals(col,vPos); col=Fog(col,vPos); finalColor=vec4(col,1.0); if(dbg==1) finalColor=vec4(vec3(sh),1.0); }\n";

static const char *VS_FLUID =
"#version 330\n"
"in vec3 vertexPosition;\n"
"uniform mat4 mvp; uniform mat4 lightVP; uniform sampler2D texture0; uniform sampler2D texture1; uniform sampler2D texture3;\n"
"uniform vec2 chunkOff; uniform vec2 mapN; uniform float sgn; uniform float HUv; uniform float RES;\n"
"out vec3 vPos; out float vTh; out vec4 vLight; out float vSide; out vec3 vNrm;\n"
"const float EPS=0.012;\n"
"float Hc(ivec2 c){ c=clamp(c,ivec2(0),ivec2(mapN)-1); return texelFetch(texture0,c,0).r; }\n"
"float Fc(ivec2 c){ c=clamp(c,ivec2(0),ivec2(mapN)-1); return texelFetch(texture1,c,0).r*sgn; }\n"
"float Surf(vec2 p){ vec2 c=p-0.5; vec2 fb=floor(c); ivec2 b=ivec2(fb); vec2 f=c-fb;\n"
" float h0=Hc(b); float h1=Hc(b+ivec2(1,0)); float h2=Hc(b+ivec2(0,1)); float h3=Hc(b+ivec2(1,1));\n"
" float d0=Fc(b); float d1=Fc(b+ivec2(1,0)); float d2=Fc(b+ivec2(0,1)); float d3=Fc(b+ivec2(1,1));\n"
" float wm=-1000.0; if(d0>EPS) wm=max(wm,h0+d0); if(d1>EPS) wm=max(wm,h1+d1); if(d2>EPS) wm=max(wm,h2+d2); if(d3>EPS) wm=max(wm,h3+d3);\n"
" if(wm<-500.0) return -1000.0;\n"
" float v0=(d0>EPS)?h0+d0:min(h0,wm)-0.6; float v1=(d1>EPS)?h1+d1:min(h1,wm)-0.6;\n"
" float v2=(d2>EPS)?h2+d2:min(h2,wm)-0.6; float v3=(d3>EPS)?h3+d3:min(h3,wm)-0.6;\n"
" return mix(mix(v0,v1,f.x),mix(v2,v3,f.x),f.y); }\n"
"void main(){\n"
" int i=int(vertexPosition.x+0.5); int kind=int(vertexPosition.y+0.5); int j=int(vertexPosition.z+0.5);\n"
" ivec2 L=ivec2(i,j)+ivec2(chunkOff*RES+0.5); ivec2 LN=ivec2(mapN*RES+0.5); vec4 CULL=vec4(2.0,2.0,2.0,1.0);\n"
" vSide=0.0; vPos=vec3(0.0); vTh=-1.0; vLight=vec4(0.0); vNrm=vec3(0.0,1.0,0.0);\n"
" if(L.x>LN.x||L.y>LN.y){ gl_Position=CULL; return; }\n"
" vec2 p=vec2(L)/RES; float T=texelFetch(texture3,L,0).r; float S=Surf(p); if(S<-500.0) S=T-1.0;\n"
" float thv=S-T; float y=S;\n"
" float o=0.45; float sx1=Surf(p+vec2(o,0.0)); float sx0=Surf(p-vec2(o,0.0)); float sz1=Surf(p+vec2(0.0,o)); float sz0=Surf(p-vec2(0.0,o));\n"
" if(sx1<-500.0) sx1=S; if(sx0<-500.0) sx0=S; if(sz1<-500.0) sz1=S; if(sz0<-500.0) sz0=S;\n"
" vNrm=normalize(vec3(-(sx1-sx0)*HUv/(2.0*o),1.0,-(sz1-sz0)*HUv/(2.0*o)));\n"
" if(kind>0){ int side=(kind-1)-((kind-1)/4)*4; bool top=kind<=4;\n"
"  bool ob=(side==0&&L.y==0)||(side==1&&L.x==LN.x)||(side==2&&L.y==LN.y)||(side==3&&L.x==0);\n"
"  if(!ob){ gl_Position=CULL; return; } y=top?S:T-0.05; vSide=1.0;\n"
"  vNrm=(side==0)?vec3(0.0,0.0,-1.0):((side==1)?vec3(1.0,0.0,0.0):((side==2)?vec3(0.0,0.0,1.0):vec3(-1.0,0.0,0.0))); }\n"
" vTh=thv; vec3 wp=vec3(p.x,y*HUv,p.y); vPos=wp; vLight=lightVP*vec4(wp+vec3(0.0,0.08,0.0),1.0);\n"
" gl_Position=mvp*vec4(wp,1.0); gl_Position.z-=2.0e-6*gl_Position.w; }\n";

static const char *FS_FLUID =
"#version 330\n"
"in vec3 vPos; in float vTh; in vec4 vLight; in float vSide; in vec3 vNrm;\n"
GLSL_LIGHT_COMMON
"uniform float sgn;\n"
"out vec4 finalColor;\n"
"float hash(vec2 p){ return fract(sin(dot(p,vec2(127.1,311.7)))*43758.5453); }\n"
"float noise(vec2 p){ vec2 i=floor(p); vec2 f=fract(p); f=f*f*(3.0-2.0*f); float a=hash(i); float b=hash(i+vec2(1.0,0.0)); float c=hash(i+vec2(0.0,1.0)); float d=hash(i+vec2(1.0,1.0));\n"
" return mix(mix(a,b,f.x),mix(c,d,f.x),f.y); }\n"
"void main(){ if(vTh<0.025) discard; float t=time;\n"
" vec3 n=normalize(vNrm);\n"
" float w1=sin(dot(vPos.xz,vec2(0.83,0.55))*2.1+t*1.3); float w2=sin(dot(vPos.xz,vec2(-0.47,0.88))*2.7-t*1.1); float w3=sin(dot(vPos.xz,vec2(0.21,-0.98))*1.5+t*0.8);\n"
" float rip=0.5+0.18*(w1+w2+w3); float n1=noise(vPos.xz*0.21+vec2(t*0.03,-t*0.02));\n"
" n=normalize(n+vec3(w1*0.045+w3*0.035,0.0,w2*0.045-w3*0.03));\n"
" float depth=clamp(vTh,0.0,8.0); float edge=1.0-smoothstep(0.025,0.30,vTh); vec3 col; vec3 glow;\n"
" if(sgn>0.0){ vec3 deep=vec3(0.05,0.03,0.13); vec3 mid=vec3(0.16,0.07,0.34); vec3 thin=vec3(0.24,0.10,0.46);\n"
"  col=mix(thin,mid,smoothstep(0.0,0.6,depth)); col=mix(col,deep,smoothstep(0.6,5.0,depth));\n"
"  float veins=smoothstep(0.62,0.80,n1*0.75+rip*0.25);\n"
"  glow=vec3(0.55,0.20,0.95)*(veins*0.08+edge*0.11)+vec3(0.08,0.025,0.16)*rip;\n"
" } else { vec3 deep=vec3(0.92,0.58,0.18); vec3 thin=vec3(1.0,0.90,0.62);\n"
"  col=mix(thin,deep,smoothstep(0.0,2.5,depth)); glow=vec3(1.0,0.72,0.32)*(0.26+0.14*rip+edge*0.25); }\n"
" float sh=Shadow(vLight,n); float ndl=max(dot(n,sunDir),0.0);\n"
" vec3 v=normalize(camPos-vPos); vec3 h=normalize(v+sunDir);\n"
" float spec=pow(max(dot(n,h),0.0),70.0)*(sgn>0.0?0.30:0.18)+pow(max(dot(n,h),0.0),10.0)*0.03; float fres=pow(1.0-max(dot(n,v),0.0),4.0);\n"
" vec3 c=col*(skyCol*0.6+sunCol*ndl*sh*0.55)+glow+sunCol*spec*sh+skyCol*fres*0.30;\n"
" c=Decals(c,vPos); c=Fog(c,vPos); finalColor=vec4(c,1.0); }\n";

static const char *VS_UNIT =
"#version 330\n"
"in vec3 vertexPosition; in vec3 vertexNormal;\n"
"uniform mat4 mvp; uniform mat4 matModel; uniform mat4 matNormal; uniform mat4 lightVP;\n"
"out vec3 vPos; out vec3 vNrm; out vec4 vLight; out vec3 vLocal;\n"
"void main(){ vec4 wp=matModel*vec4(vertexPosition,1.0); vPos=wp.xyz; vNrm=normalize((matNormal*vec4(vertexNormal,0.0)).xyz);\n"
" vLocal=vertexPosition; vLight=lightVP*vec4(wp.xyz+vNrm*0.07,1.0); gl_Position=mvp*vec4(vertexPosition,1.0); }\n";

static const char *FS_UNIT =
"#version 330\n"
"in vec3 vPos; in vec3 vNrm; in vec4 vLight; in vec3 vLocal;\n"
GLSL_LIGHT_COMMON
"uniform vec4 colDiffuse; uniform vec3 emis; uniform int mode; uniform float flash; uniform float baseY; uniform float topY; uniform float frac;\n"
"out vec4 finalColor;\n"
"void main(){ vec3 n=normalize(vNrm); if(!gl_FrontFacing) n=-n;\n"
" if(mode==1){ float hy=mix(baseY,topY,frac); float scan=0.5+0.5*sin(vPos.y*14.0-time*6.0);\n"
"  vec3 hc=vec3(0.25,0.75,1.0); float edge=pow(1.0-abs(dot(n,normalize(camPos-vPos))),2.0);\n"
"  if(vPos.y<hy){ finalColor=vec4(hc*(0.35+0.25*scan)+hc*edge*0.6,1.0); } else { finalColor=vec4(hc*(0.08+0.10*scan)+hc*edge*0.35,1.0); } return; }\n"
" if(mode==2){ vec3 gc=colDiffuse.rgb; float edge=pow(1.0-abs(dot(n,normalize(camPos-vPos))),2.0); finalColor=vec4(gc*(0.25+edge*0.8),1.0); return; }\n"
" float sh=Shadow(vLight,n); float ndl=max(dot(n,sunDir),0.0); vec3 amb=mix(gndCol,skyCol,n.y*0.5+0.5);\n"
" vec3 v=normalize(camPos-vPos); vec3 h=normalize(v+sunDir); float spec=pow(max(dot(n,h),0.0),40.0)*0.35;\n"
" float rim=pow(1.0-max(dot(n,v),0.0),3.0)*0.18;\n"
" vec3 base=colDiffuse.rgb; vec3 col=base*(amb*1.05+sunCol*ndl*sh)+sunCol*spec*sh+skyCol*rim+emis;\n"
" col=mix(col,vec3(1.0,0.35,0.3),flash*0.6);\n"
" col=Fog(col,vPos); finalColor=vec4(col,1.0); }\n";

static const char *VS_DEPTH =
"#version 330\n"
"in vec3 vertexPosition; uniform mat4 mvp;\n"
"void main(){ gl_Position=mvp*vec4(vertexPosition,1.0); }\n";
static const char *FS_DEPTH =
"#version 330\n"
"out vec4 finalColor; void main(){ finalColor=vec4(1.0); }\n";

static const char *VS_SKY =
"#version 330\n"
"in vec3 vertexPosition; uniform mat4 mvp; out vec3 vDir;\n"
"void main(){ vDir=vertexPosition; gl_Position=mvp*vec4(vertexPosition,1.0); }\n";

static const char *FS_SKY =
"#version 330\n"
"in vec3 vDir; uniform vec3 sunDir; uniform vec3 sunCol; uniform float time; uniform vec3 tint; uniform vec3 planetDir; uniform vec3 planetCol;\n"
"out vec4 finalColor;\n"
"float h3(vec3 p){ p=fract(p*0.3183099+0.1); p*=17.0; return fract(p.x*p.y*p.z*(p.x+p.y+p.z)); }\n"
"float n3(vec3 x){ vec3 i=floor(x); vec3 f=fract(x); f=f*f*(3.0-2.0*f);\n"
" return mix(mix(mix(h3(i),h3(i+vec3(1,0,0)),f.x),mix(h3(i+vec3(0,1,0)),h3(i+vec3(1,1,0)),f.x),f.y),\n"
"  mix(mix(h3(i+vec3(0,0,1)),h3(i+vec3(1,0,1)),f.x),mix(h3(i+vec3(0,1,1)),h3(i+vec3(1,1,1)),f.x),f.y),f.z); }\n"
"float fbm(vec3 p){ float s=0.0; float a=0.5; for(int i=0;i<5;i++){ s+=n3(p)*a; p*=2.07; a*=0.5; } return s; }\n"
"void main(){ vec3 d=normalize(vDir);\n"
" vec3 sky=mix(vec3(0.004,0.006,0.016),vec3(0.020,0.028,0.060),smoothstep(-0.25,0.7,d.y));\n"
" float n=fbm(d*2.2+vec3(1.7,0.3,4.1)); float n2=fbm(d*4.5+vec3(3.1,7.7,1.3));\n"
" vec3 neb=mix(vec3(0.30,0.07,0.36),vec3(0.04,0.24,0.42),n2)*tint; float nm=smoothstep(0.42,0.80,n);\n"
" sky+=neb*nm*0.75; sky+=vec3(0.5,0.3,0.7)*tint*pow(nm,3.0)*0.25;\n"
" vec3 sp=d*220.0; vec3 c=floor(sp); vec3 f=fract(sp)-0.5; float hs=h3(c); vec3 jit=vec3(h3(c+1.3),h3(c+2.7),h3(c+5.1))-0.5;\n"
" float st=smoothstep(0.10,0.0,length(f-jit*0.6))*step(0.982,hs); float tw=0.65+0.35*sin(time*2.0+hs*90.0);\n"
" sky+=vec3(0.85,0.9,1.0)*st*tw*(0.6+hs*0.6)*smoothstep(-0.1,0.2,d.y);\n"
" float sd=max(dot(d,sunDir),0.0); sky+=sunCol*(pow(sd,900.0)*3.0+pow(sd,30.0)*0.08+pow(sd,6.0)*0.03);\n"
" vec3 C=normalize(planetDir); float R=0.16; float b=dot(d,C); float cc=1.0-R*R; float disc=b*b-cc;\n"
" if(disc>0.0&&b>0.0){ float tt=b-sqrt(disc); vec3 hp=d*tt; vec3 pn=normalize(hp-C);\n"
"  float l=max(dot(pn,sunDir),0.0); float band=n3(vec3(pn.y*9.0,pn.x*2.0,pn.z*2.0))*0.5+0.5;\n"
"  vec3 pc=planetCol*(0.35+0.65*band)*(l*1.1+0.04); float rimA=pow(1.0-max(dot(pn,-d),0.0),3.0);\n"
"  sky=mix(sky,pc,smoothstep(0.0,0.0025,disc))+planetCol*rimA*0.25*l; }\n"
" else { float near=max(0.0,b); float halo=smoothstep(cos(R+0.06),cos(R),dot(d,C)); sky+=planetCol*halo*0.08; }\n"
" finalColor=vec4(sky,1.0); }\n";

static const char *FS_BRIGHT =
"#version 330\n"
"in vec2 fragTexCoord; uniform sampler2D texture0; uniform float threshold; out vec4 finalColor;\n"
"void main(){ vec3 c=texture(texture0,fragTexCoord).rgb; float l=max(c.r,max(c.g,c.b)); float w=smoothstep(threshold,threshold+0.3,l);\n"
" finalColor=vec4(c*w,1.0); }\n";

static const char *FS_BLUR =
"#version 330\n"
"in vec2 fragTexCoord; uniform sampler2D texture0; uniform vec2 dir; out vec4 finalColor;\n"
"void main(){ vec3 s=texture(texture0,fragTexCoord).rgb*0.2270270;\n"
" s+=texture(texture0,fragTexCoord+dir*1.3846153).rgb*0.3162162; s+=texture(texture0,fragTexCoord-dir*1.3846153).rgb*0.3162162;\n"
" s+=texture(texture0,fragTexCoord+dir*3.2307692).rgb*0.0702702; s+=texture(texture0,fragTexCoord-dir*3.2307692).rgb*0.0702702;\n"
" finalColor=vec4(s,1.0); }\n";

static const char *FS_COMPOSITE =
"#version 330\n"
"in vec2 fragTexCoord; uniform sampler2D texture0; uniform sampler2D texture1; uniform vec2 rcp; uniform float bloomK; uniform int useFxaa;\n"
"out vec4 finalColor;\n"
"vec3 fxaa(vec2 uv){ vec3 nw=texture(texture0,uv+vec2(-1.0,-1.0)*rcp).rgb; vec3 ne=texture(texture0,uv+vec2(1.0,-1.0)*rcp).rgb;\n"
" vec3 sw=texture(texture0,uv+vec2(-1.0,1.0)*rcp).rgb; vec3 se=texture(texture0,uv+vec2(1.0,1.0)*rcp).rgb; vec3 m=texture(texture0,uv).rgb;\n"
" vec3 L=vec3(0.299,0.587,0.114); float lnw=dot(nw,L); float lne=dot(ne,L); float lsw=dot(sw,L); float lse=dot(se,L); float lm=dot(m,L);\n"
" float lmin=min(lm,min(min(lnw,lne),min(lsw,lse))); float lmax=max(lm,max(max(lnw,lne),max(lsw,lse)));\n"
" vec2 dir=vec2(-((lnw+lne)-(lsw+lse)),((lnw+lsw)-(lne+lse)));\n"
" float red=max((lnw+lne+lsw+lse)*(0.25*0.125),1.0/128.0); float rmin=1.0/(min(abs(dir.x),abs(dir.y))+red);\n"
" dir=clamp(dir*rmin,vec2(-8.0),vec2(8.0))*rcp;\n"
" vec3 a=0.5*(texture(texture0,uv+dir*(1.0/3.0-0.5)).rgb+texture(texture0,uv+dir*(2.0/3.0-0.5)).rgb);\n"
" vec3 b=a*0.5+0.25*(texture(texture0,uv+dir*-0.5).rgb+texture(texture0,uv+dir*0.5).rgb); float lb=dot(b,L);\n"
" return (lb<lmin||lb>lmax)?a:b; }\n"
"void main(){ vec2 uv=fragTexCoord; vec3 c=(useFxaa==1)?fxaa(uv):texture(texture0,uv).rgb; vec3 bl=texture(texture1,uv).rgb;\n"
" c+=bl*bloomK; c=c/(1.0+c*0.12)*1.06; float l=dot(c,vec3(0.299,0.587,0.114)); c=mix(vec3(l),c,1.08);\n"
" vec2 q=uv-0.5; float vig=1.0-dot(q,q)*0.55; c*=vig; finalColor=vec4(c,1.0); }\n";

#endif
