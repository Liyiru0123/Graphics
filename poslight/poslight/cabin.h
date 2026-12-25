#pragma once
// Cabin interior prototype, 2026-12-24. AI-assisted draft.
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cstdio>
#include <vector>
#include <random>
namespace cabin {
using glm::vec3;
GLuint program,fire,vao;
float angle=0,press=0;
GLuint shadowMap,shadowBuffer;
bool open=false;
bool ceilingOn=true,windowOpen=false;
float sashAngle=0;

// Both middle leaves swing outward, away from the reading bench.
glm::mat4 sash(float side){
    auto pivot=glm::translate(glm::mat4(1),vec3(side*1.5f,2.45,-4.9));
    return glm::rotate(pivot,-side*sashAngle,vec3(0,1,0));
}
struct Box { vec3 center, size, color; bool solid; int fabric=0; };
std::vector<Box> room;
const vec3 wood(.43,.23,.11), dark(.22,.11,.06), cream(.94,.82,.62), red(.56,.16,.11);

// Register a cuboid with full dimensions in metres.
void box(vec3 center, vec3 size, vec3 color, bool solid=false,int fabric=0){
    room.push_back({center,size,color,solid,fabric});
}

// Build walls in segments around real openings.
void buildRoom(){
    for(int i=0;i<20;i++)
        box({0,-.095,-4.75f+i*.5f},{12,.2,.498},wood*(1.f+.05f*(i%3)));
    box({0,4.9,0},{12,.2,10},dark);
    for(float x:{-4.5f,4.5f}) box({x,2.4,-4.9},{3,4.8,.2},wood,true);
    box({0,.55,-4.9},{6,1.1,.2},wood,true);
    box({0,4.3,-4.9},{6,1,.2},wood);
    for(float x:{-3.f,0.f,3.f}) box({x,2.45,-4.78},{.14,2.7,.18},dark);
    for(float y:{1.1f,3.8f}) box({0,y,-4.7},{6.4,.16,.45},dark);
    box({0,2.4,4.9},{12,4.8,.2},wood,true);
    box({5.9,2.4,0},{.2,4.8,10},wood,true);
    for(float z:{-3.f,3.f}) box({-5.9,2.4,z},{.2,4.8,4},wood,true);
    box({-5.9,3.8,0},{.2,2,2},wood);
    for(float z:{-4.f,-2.f,0.f,2.f,4.f}) box({0,4.62,z},{11.6,.36,.24},dark);
    box({0,.015,0},{5,.03,3.6},red);
    for(float z:{-1.6f,1.6f}) box({0,.034,z},{4.8,.01,.07},cream);
    // Bed and wardrobe placeholders for the two imported meshes.
    box({3.6,.35,3.35},{2.5,.7,2.7},dark,true);
    // Rounded mattress, quilt and two lofted pillows.
    box({3.6,.84,3.35},{2.51,.35,2.71},cream,false,1);
    box({3.6,1.018,2.96},{2.56,.28,2.01},{.14,.38,.36},false,2);
    for(float x:{3.f,4.2f}) box({x,1.14,4.19},{1.17,.43,.77},cream,false,3);
    // Painted blue-grey panels, raised rails and brass pulls.
    const vec3 walnutFrame(.21,.092,.042), oakPanel(.655,.396,.206), brass(.96,.63,.21);
    box({-2,1.45,4.2},{2.6,2.9,1.1},walnutFrame,true);
    for(float y:{.12f,2.87f}) box({-2,y,4.16},{2.76,.16,1.29},walnutFrame);
    for(float x:{-2.62f,-1.38f}){
        box({x,1.45,3.62},{1.2,2.7,.1},walnutFrame);
        for(float y:{.65f,1.95f}) box({x,y,3.56},{.96,y<1?.72f:1.58f,.04},oakPanel,false,-1);
        box({x< -2?-2.15f:-1.85f,1.4,3.49},{.048,.36,.1},brass);
    }
    // Suspended lantern with a frosted diffuser and metal rails.
    const vec3 iron(.095,.078,.065);
    box({0,4.44,0},{.053,.75,.053},iron);
    box({0,3.84,0},{.72,.48,.72},{.98,.82,.55},false,-2);
    for(float y:{3.58f,4.1f}) box({0,y,0},{.82,.065,.82},iron);
    for(float x:{-.365f,.365f}) for(float z:{-.365f,.365f})
        box({x,3.84,z},{.043,.53,.043},iron);
    // Masonry stack above the hearth, with an open flue and a stone cap.
    for(int row=0;row<15;row++){
        float y=5.104f+.21f*row;
        for(float side:{-1.f,1.f}){
            box({5.2f+side*.45f,y,0},{.2,.201,1.12},vec3(.48,.235,.145)*(row%2?.92f:1.f));
            box({5.2,y,side*.46f},{.7,.201,.2},{.45,.205,.126});
        }
    }
    box({5.2,8.07,0},{.7,.02,.71},iron);
    for(float side:{-1.f,1.f}){
        box({5.2f+side*.52f,8.25,0},{.32,.16,1.36},iron);
        box({5.2,8.25,side*.52f},{.72,.16,.32},iron);
        float z=side*1.76f;
        box({-6.14,1.94,z},{.095,.67,.24},iron);
        box({-6.34,1.84,z},{.42,.09,.1},iron);
        box({-6.52,2.03,z},{.1,.59,.1},wood);
        box({-6.52,2.29,z},{.23,.16,.23},iron);
        box({-6.52,2.38,z},{.18,.06,.18},brass);
    }
    // Open hearth facing the room.
    box({5.1,.12,0},{1.8,.24,3.4},dark,true);
    box({5.68,1,0},{.2,2,3},{.09,.06,.04});
    for(int i=0;i<6;i++)
        for(float z:{-1.25f,1.25f})
            box({5, .38f+i*.3f,z},{1.45,.29,.54},vec3(.46,.37,.31)*(1.f+.08f*(i%2)));
    box({5,2.12,0},{1.7,.28,3.3},dark);
    box({5.2,3.5,0},{1.15,2.5,2.5},{.4,.33,.28});
    for(float z:{-.55f,0.f,.55f}) box({5,.38,z},{1,.25,.23},wood);
    // Recessed wall trim and window joinery.
    for(float side:{-1.f,1.f}){
        for(float y:{.17f,4.44f}){
            box({0,y,side*4.75f},{11.7,.25,.13},dark);
            box({side*5.76f,y,0},{.12,.25,9.6},dark);
        }
        box({side*3.12f,2.4,-4.66},{.24,3.1,.28},dark);
        box({side*1.5f,2.45,-4.85},{.065,2.7,.09},wood);
        box({side*4.85f,2.4,-4.7},{.24,4.8,.24},dark);
        // Each panel is a continuous rippled satin surface.
        box({side*3.03f,2.34,-4.32},{1.1,3.4,.08},{.09,.34,.36},false,5);
    }
    for(float side:{-1.f,1.f})
        box({side*2.25f,2.8,-4.83},{1.5,.075,.11},wood);
    box({0,4.12,-4.36},{7.6,.09,.09},dark);
    // Window seat, cushions, woven runner.
    box({0,.31,-3.98},{4.6,.62,1.05},dark,true);
    box({0,.68,-3.95},{4.65,.26,1.08},cream,false,1);
    for(float x:{-1.5f,0.f,1.5f}){
        box({x,.34,-3.44},{1.4,.44,.05},wood);
        box({x,.38,-3.38},{.2,.045,.07},{.88,.58,.24});
    }
    for(float x:{-1.8f,1.8f})
        box({x,1.17,-4.1},{.88,.81,.42},red,false,3);
    for(int i=0;i<4;i++){
        float w=.64f-.04f*i, y=.858f+i*.1f;
        box({1.15,y,-3.91},{w-.028f,.067,.396},cream);
        for(float dy:{-.041f,.041f}) box({1.15,y+dy,-3.91},{w,.015,.42},i%2?red:dark);
        box({1.15,y,-3.704},{w,.088,.022},i%2?red:dark);
        for(float side:{-1.f,1.f}) box({1.15f+side*w*.36f,y,-3.69},{.016,.082,.009},brass);
    }
    // Reading shelves and brass lantern.
    box({4.15,1.42,-4.23},{1.35,2.84,.65},dark,true);
    for(int row=0;row<4;row++){
        float y=.18f+row*.65f;
        box({4.15,y,-3.87},{1.33,.08,.14},wood);
        for(int i=0;i<8;i++){
            float height=.32f+.045f*((i+row*3)%6);
            vec3 cover[]={{.28,.47,.43},red,cream,{.67,.38,.12}};
            float x=3.64f+i*.145f, bottom=y+.04f;
            vec3 binding=cover[(i+row)%4];
            box({x,bottom+height/2,-3.86},{.127,height,.21},binding);
            for(float band:{.12f,.83f,.9f})
                box({x,bottom+height*band,-3.751},{.126,.012,.011},brass);
            box({x,bottom+height*.6f,-3.75},{.094,.091,.013},dark);
            for(float line:{-.018f,.018f})
                box({x,bottom+height*.6f+line,-3.741},{.064,.009,.006},cream);
            box({x,bottom+height+.002f,-3.87},{.096,.005,.168},cream);
        }
    }
    box({-3.96,.46,-4},{1.15,.92,1},wood,true);
    box({-3.96,1.32,-4},{.38,.64,.38},{1.7,1.24,.58});
    for(float y:{1.f,1.68f}) box({-3.96,y,-4},{.53,.1,.53},dark);
    for(float x:{-4.17f,-3.75f}) box({x,1.34,-3.8},{.04,.64,.04},dark);
    // Dark walnut surround, flush on both faces.
    const vec3 walnut(.243,.113,.054);
    for(float z:{-1.1f,1.1f})
        box({-6,1.4,z},{.46,2.8,.2},walnut,true,-1);
    box({-6,2.91,0},{.46,.22,2.4},walnut,false,-1);
    // Potted plant on the sill.
    box({-2.1,1.4,-4.64},{.43,.45,.38},red);
    for(int i=-2;i<=2;i++) box({-2.1f+i*.12f,1.76,-4.62},{.11,.65f-.12f*abs(i),.16},{.23,.48,.19});
}

// Transform a point into door-local space for collision.
bool nearDoor(vec3 p,float angle,float radius){
    vec3 local=glm::rotate(glm::mat4(1),-angle,vec3(0,1,0))*glm::vec4(p-vec3(-5.9,0,-1),1);
    return std::abs(local.x)<radius+.08 && local.z>-radius && local.z<2+radius;
}

// Test horizontal player clearance.
bool blocked(vec3 p,float angle){
    for(auto& b:room)
        if(b.solid && std::abs(p.x-b.center.x)<b.size.x*.5+.22 && std::abs(p.z-b.center.z)<b.size.z*.5+.22) return true;
    // The door itself is the only moving collision. Once it has swung open,
    // the doorway must become traversable so the cabin connects to the meadow.
    const bool doorOpen = angle > 0.65f;
    return !doorOpen && nearDoor(p,angle,.22f);
}

// Compile a shader and print driver diagnostics.
GLuint compile(GLenum type,const char* source){
    GLuint shader=glCreateShader(type);
    glShaderSource(shader,1,&source,nullptr);
    glCompileShader(shader);
    char log[2048]={};
    glGetShaderInfoLog(shader,sizeof log,nullptr,log);
    if(*log) puts(log);
    return shader;
}

// Generate each cube face from its normal and two tangent axes.
GLuint makeProgram(){
    GLuint program=glCreateProgram();
    glAttachShader(program,compile(GL_VERTEX_SHADER,R"(#version 330 core
uniform mat4 vp,model;
uniform int fabric;
out vec3 localPos;
out vec3 world,n;
void main(){
    int axis=gl_VertexID/(fabric<=0?12:3888);
    vec3 a=mat3(1)[axis], b=mat3(1)[(axis+1)%3], c=mat3(1)[(axis+2)%3];
    vec2 uv[6]=vec2[6](vec2(-1,-1),vec2(1,-1),vec2(1,1),vec2(-1,-1),vec2(1,1),vec2(-1,1));
    int cell=(gl_VertexID/6)%324;
    vec2 t=uv[gl_VertexID%6];
    if(fabric>0) t=(vec2(cell%18,cell/18)*2.+t+1.)/18.-1.;
    a*=(gl_VertexID/(fabric<=0?6:1944))%2==0?1.0:-1.0;
    vec3 q=a+b*t.x+c*t.y;
    vec3 normal=a;
    if(fabric==-4){
        // Narrow both gable end walls towards the ridge.
        q.z*=.5*(1.-q.y);
        if(a.z!=0.) normal=normalize(vec3(0,.5,a.z));
    } else if(fabric==5){
        float u=q.x*9.425;
        float drape=.93-.07*q.y;

        q.z+=2.7*sin(u)*drape;
        normal=vec3(-25.45*cos(u)*drape,0,1);
        if(a.z<0.) normal=-normal;
        if(a.z==0.) normal=a;
    } else if(fabric==6){
        // Taper ear geometry to an outward pointing tip.
        q.x=q.x*(.535-.465*q.y)+.18*q.y;
        q.z*=.65-.35*q.y;
        normal=normalize(vec3(a.x,a.y+.5*abs(a.x),a.z));
    } else if(fabric>0){
        // A superellipsoid has a convex centre and continuous curved edges.
        float k=fabric==4?2.25:fabric==3?3.1:(fabric==2?6.:9.);
        vec3 powers=pow(abs(q),vec3(k));
        q/=pow(dot(powers,vec3(1)),1./k);
        normal=sign(q)*pow(abs(q),vec3(k-1.));
    }
    localPos=q;
    world=(model*vec4(q*.5,1)).xyz;
    n=normalize(transpose(inverse(mat3(model)))*normal);
    gl_Position=vp*vec4(world,1);
})"));
    glAttachShader(program,compile(GL_FRAGMENT_SHADER,R"(#version 330 core
in vec3 world,n,localPos;
uniform int fabric;
uniform mat4 lightVP;
uniform sampler2DShadow depthTex;
uniform bool depthPass;
uniform vec3 color,eyePos;
uniform float lampPower;
#define ceilingOn (lampPower>0.5)
uniform int weather;
uniform float sashAngle;
uniform float time;
out vec4 pixel;
float hash(vec2 p){return fract(sin(dot(p,vec2(41.7,289.1)))*43758.54);}
float noise(vec2 p){
    vec2 i=floor(p), f=fract(p);
    f=f*f*(3.-2.*f);
    return mix(mix(hash(i),hash(i+vec2(1,0)),f.x),
               mix(hash(i+vec2(0,1)),hash(i+1.),f.x),f.y);
}
void main(){
    vec3 p=world;
    vec2 uv=abs(n.y)>.5?p.xz:vec2(abs(n.x)>.5?p.z:p.x,p.y);
    if(depthPass){pixel=vec4(1);return;}
    // Two-sided glass: edge tint, grazing reflections and a soft lamp highlight.
    if(fabric==-3){
        vec3 view=normalize(eyePos-p);
        float fresnel=pow(1.-abs(dot(n,view)),4.);
        vec2 edge=min(vec2(.75,1.35)-abs(vec2(mod(p.x,1.5)-.75,p.y-2.45)),
                      vec2(3.-abs(p.x),abs(p.y-2.8)));
        float rim=1.-smoothstep(.025,.12,min(edge.x,edge.y));
        float streak=abs(fract((p.x-.47*p.y+view.x*.9)*.66667)-.5);
        float shine=.075*(1.-smoothstep(.035,.15,streak));
        vec3 reflection=reflect(-view,n);
        vec3 source=eyePos.z>p.z?vec3(0,3.84,0):vec3(4,7,-14);
        float spec=pow(max(dot(reflection,normalize(source-p)),0.),350.);
        if(eyePos.z>p.z && !ceilingOn) spec=0.;
        if(eyePos.z>p.z && ceilingOn)
            spec+=.7*pow(max(dot(reflection,normalize(vec3(-3.96,1.32,-4)-p)),0.),90.);
        vec3 tint=mix(vec3(.52,.76,.84),vec3(1,.87,.61),spec);
        if(weather==2) tint=mix(vec3(.12,.18,.31),vec3(1,.81,.53),spec);
        pixel=vec4(tint,.094+.38*fresnel+.18*rim+shine+.46*spec);
        return;
    }
    vec3 albedo=color;
    if(fabric==-2){
        // Unlit frosted glass has a cool, dim surface with no emission.
        pixel=vec4(ceilingOn?vec3(1.,.91,.64):vec3(.136,.149,.166),1.);
        return;
    }
    if(fabric==5){
        albedo*=.82+.18*cos(localPos.x*9.425)+.04*noise(p.xy*135.);
    } else if(fabric==-1){
        vec2 grainUV=abs(n.x)>.5?p.yz:p.yx;
        if(p.y>2.8) grainUV=p.zy;
        albedo*=.74+.52*noise(grainUV*vec2(2.,87.)+noise(grainUV*4.)*1.6);
    } else if(fabric==4 || fabric==6){
        albedo*=.98+.05*noise(p.xy*110.);
    } else if(fabric>0){
        vec2 cloth=abs(n.y)>.55?p.xz:vec2(abs(n.x)>.55?p.z:p.x,p.y);
        vec2 thread=cloth*560.;
        vec2 weave=sin(thread)*exp(-fwidth(thread)*.36);
        albedo*=.96+.085*(weave.x+weave.y)+.12*noise(cloth*115.);
        vec3 edge=abs(localPos);
        float seam=fabric==3?min(edge.y,edge.z):edge.y;
        if(fabric==3 && abs(n.z)>.6) seam=abs(max(edge.x,edge.y)-.76);
        albedo*=.76+.24*smoothstep(.01,.048,seam);
        if(fabric==2){
            vec2 stitch=abs(fract(cloth*3.5)-.5);
            albedo*=.8+.2*smoothstep(.0,.085,min(stitch.x,stitch.y));
        }
    } else
    if(color.r>color.g*1.55 && color.g>color.b*1.65 && color.r<.55){
        float row=floor(uv.y*2.);
        vec2 q=vec2(uv.x+hash(vec2(row,1))*6.,uv.y);
        vec2 edge=abs(fract(q*vec2(.24,2.))-.5);
        float seam=smoothstep(.48,.5,edge.y)+smoothstep(.497,.5,edge.x);
        float grain=noise(q*vec2(1.6,31.)+noise(q*2.)*.8);
        albedo*=.81+.28*hash(floor(q*vec2(.24,2.)))+.27*grain-.4*seam;
        albedo+=vec3(.087,.055,.032);
    } else if(abs(p.y-.03)<.001 && n.y>.9){
        vec2 r=abs(p.xz);
        float diamond=abs(fract((r.x+r.y)*2.)-.5)+abs(fract((r.x-r.y)*2.)-.5);
        if(abs(diamond-.52)<.065 || abs(max(r.x-2.2,r.y-1.5))<.045) albedo=vec3(.91,.63,.34);
        albedo*=.86+.2*hash(floor(uv*135.));
    } else albedo*=.93+.1*noise(uv*42.);
    vec3 light=vec3(4,1.2,0)-p;
    float warmth=(2.4+.16*sin(time*9.))*max(dot(n,normalize(light)),0.)/(1.+.3*dot(light,light));
    vec3 lamp=vec3(-3.96,1.4,-3.55)-p;
    float glow=(ceilingOn?1.5:0.)*max(dot(n,normalize(lamp)),0.)/(1.+dot(lamp,lamp));
    vec3 pane=p+vec3(.42,.68,-1.)*(p.z+4.85);
    float sun=(1.-smoothstep(2.85,3.,abs(pane.x)))*(1.-smoothstep(1.26,1.38,abs(pane.y-2.45)));
    float frame=abs(mod(pane.x+.75,1.5)-.75);
    if(abs(pane.x)<1.5) frame=min(1.5-abs(pane.x),abs(pane.x)-.04);
    sun*=smoothstep(.01,.06,frame)*smoothstep(.02,.08,abs(pane.y-2.8));
    float ao=.64+.36*smoothstep(0.,.6,min(5.-abs(p.z),6.-abs(p.x)));
    if(abs(n.y)<.5) ao*=.65+.35*smoothstep(0.,.5,p.y);
    // Sample a directional depth map for moving and stationary occluders.
    vec3 coord=(lightVP*vec4(p,1)).xyz*.5+.5;
    float visibility=0.;
    for(int i=-1;i<=1;i++) for(int j=-1;j<=1;j++)
        visibility+=texture(depthTex,coord+vec3(vec2(i,j)/1536.,-.0013))/9.;
    ao*=mix(.60,1.,visibility);
    sun*=visibility;
    // The sky illuminates exterior faces. Walls and roof attenuate the sky indoors.
    bool inside=abs(p.x)<5.99 && abs(p.z)<4.99 && p.y<4.94;
    float daylight=weather==2?0.:(weather==1?.32:1.);
    vec3 skyLight=weather==2?vec3(.065,.099,.19):vec3(.63,.72,.84);
    vec3 ambient=skyLight*(.83+.17*n.y)*ao;
    vec3 direction=normalize(vec3(.42,.68,-1.));
    vec3 illumination;
    if(inside){
        float windowLight=1.-smoothstep(1.,7.,length(vec3(p.x*.7,p.y-2.4,p.z+4.8)));
        ambient*=.22+.46*windowLight;
        illumination=ambient+vec3(1,.91,.75)*sun*daylight*max(dot(n,direction),0.);
        // Warm indirect bounce reaches the walls even at grazing angles.
        {
            vec3 delta=vec3(0,3.84,0)-p;
            float diffuse=max(dot(n,normalize(delta)),0.);
            illumination+=lampPower*vec3(1,.76,.47)*(.46+1.58*diffuse)/(1.+.082*dot(delta,delta));
        }
        illumination+=vec3(1,.51,.21)*warmth+vec3(1,.78,.39)*glow;
    } else {
        // The interior-only shadow map has no exterior roof or walls.
        illumination=skyLight*(.69+.18*n.y)+vec3(1,.91,.76)*daylight*.64*max(dot(n,direction),0.);
        if(p.x< -5.98){
            vec3 torch=vec3(-6.88,2.61,sign(p.z)*1.76)-p;
            illumination+=vec3(1,.46,.16)*(3.3+.16*sin(time*12.))*max(dot(n,normalize(torch)),0.)/(1.+2.*dot(torch,torch));
        }
    }
    vec3 lit=albedo*illumination;
    if(fabric==5){
        vec3 viewDir=normalize(eyePos-p);
        vec3 halfDir=normalize(viewDir+normalize(vec3(.65,.8,1.)));
        float sheen=pow(max(dot(n,halfDir),0.),16.);
        lit+=(.12+.5*daylight+(ceilingOn?.38:0.))*vec3(.53,.78,.76)*(.62*sheen+.21*pow(1.-abs(dot(n,viewDir)),3.));
    }
    pixel=vec4(pow(max(lit,vec3(0)),vec3(.83)),1);
}
)"));
    glLinkProgram(program);
    return program;
}

// Camera-facing flame sprites, followed by a layer of drifting embers.
GLuint makeFire(){
    GLuint fire=glCreateProgram();
    glAttachShader(fire,compile(GL_VERTEX_SHADER,R"(#version 330 core
uniform mat4 vp;
uniform float time;
out vec2 uv;
out float age;
flat out int spark;
float random(float k){return fract(sin(k*73.23+2.)*3123.7);}
void main(){
    vec2 corners[6]=vec2[6](vec2(-1,-1),vec2(1,-1),vec2(1,1),vec2(-1,-1),vec2(1,1),vec2(-1,1));
    uv=corners[gl_VertexID%6];
    int source=gl_InstanceID/135;
    float id=float(gl_InstanceID);
    spark=gl_InstanceID%135>=95?1:0;
    float t=time*(.78+.68*random(id))+random(id+231.);
    age=fract(t);
    float seed=id+floor(t)*97.;
    vec3 pos=vec3(4.84+.42*(random(seed)-.5),.49,(random(seed+9.)-.5)*1.65);
    pos.y+=age*(spark==1?1.43:.72+.54*random(seed+7.));
    pos.z+=age*(.13*sin(time*6.+seed)+.07*sin(time*4.));
    vec2 size=spark==1?vec2(.014,.034):vec2(.21,.39)*(1.-age*.65);
    if(source>0){
        pos=vec3(-6.52,2.4,source==1?-1.76:1.76)+(pos-vec3(4.84,.49,0))*vec3(.31,.48,.143);
        size*=.57;
    }
    vec3 right=vec3(vp[0][0],vp[1][0],vp[2][0]);
    pos+=normalize(right)*uv.x*size.x;
    pos.y+=uv.y*size.y;
    gl_Position=vp*vec4(pos,1);
})"));
    glAttachShader(fire,compile(GL_FRAGMENT_SHADER,R"(#version 330 core
in vec2 uv;
in float age;
flat in int spark;
out vec4 pixel;
void main(){
    float r=length(vec2(uv.x*(1.+.48*uv.y),uv.y));
    float alpha=(1.-smoothstep(.1,1.,r))*(1.-age)*smoothstep(0.,.12,age);
    vec3 tint=mix(vec3(1.,.54,.085),vec3(1.,.085,.003),smoothstep(.1,.7,age));
    pixel=vec4(tint,alpha*(spark==1?1.6:.52));
})"));
    glLinkProgram(fire);
    return fire;
}

void init(){
    glGenVertexArrays(1,&vao);
    program=makeProgram();
    fire=makeFire();
    buildRoom();
    glGenTextures(1,&shadowMap);
    glBindTexture(GL_TEXTURE_2D,shadowMap);
    glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT24,1536,1536,0,GL_DEPTH_COMPONENT,GL_FLOAT,nullptr);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_MODE,GL_COMPARE_REF_TO_TEXTURE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D,0);
    glGenFramebuffers(1,&shadowBuffer);
    glBindFramebuffer(GL_FRAMEBUFFER,shadowBuffer);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,shadowMap,0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    glBindFramebuffer(GL_FRAMEBUFFER,0);
}

void updateDoor(vec3 eye,float dt){
    float target=windowOpen?1.38f:0.f;
    sashAngle+=glm::clamp(target-sashAngle,-1.7f*dt,1.7f*dt);
    // Depress the lever before moving the leaf, then release it at the stop.
    bool turning=open ? angle<1.5707963f : angle>0.f;
    press=glm::clamp(press+(turning?6.f:-5.f)*dt,0.f,1.f);
    if(press<1.f) return;
    float next=std::max(0.f,std::min(1.5707963f,angle+(open?2.f:-2.f)*dt));
    // Let the door open while the player is near it. When closing, keep it
    // open if the player is in the sweep so the animation cannot trap them.
    if(open || !nearDoor(eye,next,.35f)) angle=next;
}

// Select a safe adjacent waypoint or detour onto the foot of the bed.
// Advance only once per timestamp so camera and shadow passes share the pose.
struct CatMotion {
    enum Activity { Watch, Sit, Walk, JumpUp, Sleep, JumpDown };
    Activity activity=Watch;
    int index=0, target=0;
    float start=0, duration=2, yaw=0, previousYaw=0;
    std::mt19937 rng{std::random_device{}()};
    const vec3 stops[7]={{.6,0,-2.67},{3.2,0,-1.95},{3.29,0,.66},
        {1.48,0,1.94},{-1.6,0,1.3},{-1.8,0,-2.4},{3.3,1.16,2.72}};

    void advance(){
        start+=duration;
        index=target;
        previousYaw=yaw;
        if(activity==JumpUp){
            activity=Sleep;
            duration=9.f+rng()%7;
        } else if(activity==Walk || activity==JumpDown){
            activity=rng()%2?Watch:Sit;
            duration=2.f+rng()%4;
        } else {
            if(index==6){
                activity=JumpDown;
                target=3;
            } else if(index==3 && rng()%4!=0){
                activity=JumpUp;
                target=6;
            } else {
                activity=Walk;
                target=(index+(rng()%5?1:5))%6;
            }
            vec3 direction=stops[target]-stops[index];
            yaw=std::atan2(direction.x,direction.z);
            duration=activity==Walk?glm::length(direction)/.88f+.6f:1.35f;
        }
    }
};

template<class Draw>
void drawCat(float now, Draw& draw){
    using glm::mat4;
    static CatMotion cat;
    while(now>=cat.start+cat.duration) cat.advance();
    float t=now-cat.start;
    float u=t/cat.duration;
    float rest=glm::smoothstep(0.f,.52f,std::min(t,cat.duration-t));
    float sit=cat.activity==CatMotion::Sit?rest:0.f;
    float sleep=cat.activity==CatMotion::Sleep?rest:0.f;
    bool jump=cat.activity==CatMotion::JumpUp || cat.activity==CatMotion::JumpDown;
    float walk=glm::clamp((t-.55f)/(cat.duration-.55f),0.f,1.f);
    float moving=cat.activity==CatMotion::Walk?glm::smoothstep(0.f,.1f,std::min(walk,1-walk)):0.f;
    float turn=glm::smoothstep(0.f,.55f,t);
    float diff=cat.yaw-cat.previousYaw;
    float yaw=cat.previousYaw+std::atan2(std::sin(diff),std::cos(diff))*turn;
    vec3 position=glm::mix(cat.stops[cat.index],cat.stops[cat.target],walk);
    if(jump) position.y+=1.12f*std::sin(walk*3.14159265f);
    if(std::abs(position.x)<2.5f && std::abs(position.z)<1.8f) position.y+=.035f;
    mat4 base=glm::rotate(glm::translate(mat4(1),position),yaw,vec3(0,1,0));
    const vec3 ivory(.96,.82,.63), seal(.146,.083,.067), ink(.027,.017,.014);
    float phase=walk*glm::length(cat.stops[cat.target]-cat.stops[cat.index])*12.f;
    float bob=.015f*moving*std::abs(std::sin(phase))+.007f*sleep*std::sin(now*3.f);
    mat4 body=glm::translate(base,vec3(0,bob,0));
    auto torso=glm::rotate(glm::translate(body,vec3(0,.31f-.055f*sit-.169f*sleep,0)),-.56f*sit,vec3(1,0,0));
    draw({{0,0,0},{.365,.331,.612},ivory,false,4},torso);
    for(float side:{-1.f,1.f}){
        for(float end:{-1.f,1.f}){
            float fold=end<0?sit:0.f;
            auto leg=glm::translate(body,vec3(side*.104f,.24f-.18f*fold-.18f*sleep,end*.18f));
            leg=glm::rotate(leg,side*end*.47f*moving*std::sin(phase),vec3(1,0,0));
            float length=.20f*(1-fold)*(1-sleep);
            if(length>.002f) draw({{0,-length/2,0},{.095,length,.1},ivory,false,4},leg);
            draw({{0,-length-.007f,.02},{.124,.087,.143},seal,false,4},leg);
        }
    }
    // Round cheeks, a short muzzle and a dark seal-point mask.
    auto head=glm::translate(body,vec3(0,.49f+.035f*sit-.298f*sleep,.258f-.05f*sit));
    head=glm::rotate(head,.4f*(1-moving)*(1-sleep)*std::sin(now*2.f),vec3(0,1,0));
    head=glm::rotate(head,-.21f*(1-sleep),vec3(1,0,0));
    draw({{0,0,0},{.438,.378,.37},ivory,false,4},head);
    draw({{0,-.016,.067},{.409,.332,.277},{.225,.133,.101},false,4},head);
    draw({{0,-.123,.158},{.16,.082,.082},ivory,false,4},head);
    for(float side:{-1.f,1.f}){
        auto ear=glm::translate(head,vec3(side*.139f,.188,0));
        ear=glm::scale(ear,vec3(side,1,1));
        draw({{0,0,0},{.167,.205,.103},seal,false,6},ear);
        draw({{0,-.016,.035},{.095,.122,.055},{.71,.391,.332},false,6},ear);
        auto eye=glm::translate(head,vec3(side*.088f,.012,.19));
        eye=glm::rotate(eye,side*.28f,vec3(0,1,0));
        if(sleep>.75f){
            draw({{0,0,0},{.087,.011,.009},ink,false,4},eye);
        } else {
            draw({{0,0,0},{.099,.106,.043},ink,false,4},eye);
            draw({{0,0,.008},{.085,.092,.041},{.18,.67,.94},false,4},eye);
            draw({{0,.001,.021},{.049,.079,.024},ink,false,4},eye);
            draw({{-.014,.022,.034},{.019,.021,.008},{1.6,1.6,1.6},false,4},eye);
        }
        draw({{side*.044f,-.076,.188},{.114,.085,.066},{.54,.375,.285},false,4},head);
        for(float slope:{-.16f,.11f}){
            auto whisker=glm::rotate(glm::translate(head,vec3(side*.088f,-.074,.214)),side*slope,vec3(0,0,1));
            draw({{side*.079f,0,0},{.16,.004,.004},ivory},whisker);
        }
    }
    draw({{0,-.047,.222},{.048,.031,.023},ink,false,4},head);
    auto tail=glm::translate(body,vec3(0,.33f-.22f*sit-.23f*sleep,-.258));
    tail=glm::rotate(tail,-.71f*(sit+sleep),vec3(1,0,0));

    for(int i=0;i<8;i++){
        tail=glm::rotate(tail,.13f*std::sin(now*3.f+i*.32f),vec3(0,0,1));
        tail=glm::rotate(tail,i==0?-.86f:.195f*(1-sit-sleep),vec3(1,0,0));
        draw({{0,.036,0},{.081,.102,.081},seal,false,4},tail);
        tail=glm::translate(tail,vec3(0,.072,0));
    }
}

void drawFurniture(const glm::mat4& vp,float now,bool depth){
    glBindVertexArray(vao);
        glUseProgram(program);
        glUniformMatrix4fv(glGetUniformLocation(program,"vp"),1,GL_FALSE,&vp[0][0]);
        glUniform1f(glGetUniformLocation(program,"sashAngle"),sashAngle);
        glUniform1f(glGetUniformLocation(program,"lampPower"),ceilingOn?1.f:0.f);
        glUniform1f(glGetUniformLocation(program,"time"),now);
        auto draw=[&](Box b, glm::mat4 parent){
            auto model=glm::scale(glm::translate(parent,b.center),b.size);
            glUniformMatrix4fv(glGetUniformLocation(program,"model"),1,GL_FALSE,&model[0][0]);
            glUniform3fv(glGetUniformLocation(program,"color"),1,&b.color[0]);
            glUniform1i(glGetUniformLocation(program,"fabric"),b.fabric);
            glDrawArrays(GL_TRIANGLES,0,b.fabric>0?36*18*18:36);
        };
        for(auto& b:room){
            // The shadow camera is inside the shell. Exclude the roof and walls.
            if(depth && (b.center.y>4.4f || b.size.y>=4.8f || b.center.z<-4.79f)) continue;
            if(b.fabric==-2 && !ceilingOn){
                // Swap the emitting panel for an unlit opaque mesh in both passes.
                draw({b.center,b.size,{.11,.124,.14}},glm::mat4(1));
                continue;
            }
            draw(b,glm::mat4(1));
        }
        for(float side:{-1.f,1.f}){
            auto leaf=sash(side);
            for(float y:{-1.305f,.35f,1.305f})
                draw({{-side*.75f,y,0},{1.49,.078,.096},wood},leaf);
            draw({{-side*1.46f,0,0},{.074,2.68,.1},dark},leaf);
            draw({{-side*1.396f,-.19,.08},{.04,.21,.064},{.85,.51,.17}},leaf);
        }
        if(!depth){
            const vec3 tile(.157,.195,.2);
            for(float side:{-1.f,1.f}){
                draw({{side*5.91f,6.1,0},{.18,2.2,10},wood,false,-4},glm::mat4(1));
                auto slope=glm::rotate(glm::translate(glm::mat4(1),vec3(0,7.2,0)),
                    side*.41451f,vec3(1,0,0));
                draw({{0,0,side*3.17f},{13.5,.2,6.36},tile},slope);
                draw({{0,0,side*6.34f},{13.61,.32,.16},dark},slope);
                for(float x:{-6.62f,6.62f})
                    draw({{x,0,side*3.19f},{.23,.34,6.42},dark},slope);
                for(int i=-6;i<=6;i++)
                    draw({{float(i),-.156,side*5.85f},{.14,.18,1.25},wood},slope);
                for(int i=1;i<13;i++)
                    draw({{0,.102,side*i*.49f},{13.36,.037,.049},tile*.69f},slope);
            }
            draw({{0,7.29,0},{13.65,.21,.35},dark},glm::mat4(1));
        }
        drawCat(now,draw);
        auto hinge=glm::rotate(glm::translate(glm::mat4(1),vec3(-5.9,0,-1)),angle,vec3(0,1,0));
        draw({{0,1.4,1},{.14,2.8,2},dark},hinge);
        for(float z:{.2f,1.8f}) draw({{0,1.4,z},{.23,2.72,.16},wood},hinge);
        for(float y:{.2f,1.15f,2.6f}) draw({{0,y,1},{.22,.16,1.55},wood},hinge);
        const vec3 brass(.95,.62,.24);
        for(float side:{-1.f,1.f}){
            draw({{side*.086f,1.18,1.74},{.04,.29,.12},dark},hinge);
            draw({{side*.14f,1.23,1.74},{.14,.066,.066},brass},hinge);
            auto pivot=glm::translate(hinge,vec3(side*.21f,1.23,1.74));
            auto lever=glm::rotate(pivot,-.57f*press,vec3(1,0,0));
            draw({{0,0,-.145},{.07,.062,.34},brass},lever);
        }
}

// Render the same pose into the shadow texture and then the shared scene.
void drawRoom(const glm::mat4& vp,float now,vec3 eyePos=vec3(0,1.65,0),unsigned weather=0){
        GLint viewport[4];
        glGetIntegerv(GL_VIEWPORT,viewport);
        auto lightVP=glm::ortho(-9.f,9.f,-9.f,9.f,.1f,35.f)*
            glm::lookAt(vec3(6.3,10.2,-15),vec3(0),vec3(0,1,0));
        glUseProgram(program);
        glUniform1i(glGetUniformLocation(program,"weather"),weather);
        glUniform3fv(glGetUniformLocation(program,"eyePos"),1,&eyePos[0]);
        glUniformMatrix4fv(glGetUniformLocation(program,"lightVP"),1,GL_FALSE,&lightVP[0][0]);
        glUniform1i(glGetUniformLocation(program,"depthTex"),3);
        glActiveTexture(GL_TEXTURE3);
        glBindTexture(GL_TEXTURE_2D,0);
        glBindFramebuffer(GL_FRAMEBUFFER,shadowBuffer);
        glViewport(0,0,1536,1536);
        glClear(GL_DEPTH_BUFFER_BIT);
        glUniform1i(glGetUniformLocation(program,"depthPass"),1);
        drawFurniture(lightVP,now,true);
        glBindFramebuffer(GL_FRAMEBUFFER,0);
        glViewport(viewport[0],viewport[1],viewport[2],viewport[3]);
        glBindTexture(GL_TEXTURE_2D,shadowMap);
        glUniform1i(glGetUniformLocation(program,"depthPass"),0);
        drawFurniture(vp,now,false);
        glBindTexture(GL_TEXTURE_2D,0);
        glActiveTexture(GL_TEXTURE0);
        glUseProgram(fire);
        glUniformMatrix4fv(glGetUniformLocation(fire,"vp"),1,GL_FALSE,&vp[0][0]);
        glUniform1f(glGetUniformLocation(fire,"time"),now);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA,GL_ONE);
        glDepthMask(GL_FALSE);
        glDrawArraysInstanced(GL_TRIANGLES,0,6,405);
        // Use one face of the procedural box to avoid blending the glass twice.
        glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        glUseProgram(program);
        glUniform1i(glGetUniformLocation(program,"fabric"),-3);
        for(float side:{-1.f,1.f}){
            for(bool moving:{false,true}){
                auto panel=moving?sash(side):glm::translate(glm::mat4(1),vec3(side*1.5f,2.45,-4.9));
                auto glass=glm::scale(glm::translate(panel,vec3((moving?-.75f:.75f)*side,0,-.015)),vec3(1.5,2.7,.03));
                glUniformMatrix4fv(glGetUniformLocation(program,"model"),1,GL_FALSE,&glass[0][0]);
                glDrawArrays(GL_TRIANGLES,24,6);
            }
        }
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    glBindVertexArray(0);
}
} // namespace cabin
