#pragma once
// Cabin interior prototype, 2026-12-24. AI-assisted draft.
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cstdio>
#include <vector>
namespace cabin {
using glm::vec3;
GLuint program,fire,vao;
float angle=0;
bool open=false;
struct Box { vec3 center, size, color; bool solid; };
std::vector<Box> room;
const vec3 wood(.43,.23,.11), dark(.22,.11,.06), cream(.94,.82,.62), red(.56,.16,.11);

// Register a cuboid with full dimensions in metres.
void box(vec3 center, vec3 size, vec3 color, bool solid=false){
    room.push_back({center,size,color,solid});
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
    box({3.6,.82,3.35},{2.45,.25,2.65},cream);
    box({3.6,1,2.95},{2.48,.16,1.9},{.18,.38,.38});
    for(float x:{3.f,4.2f}) box({x,1.08,4.15},{1,.26,.55},cream);
    box({-2,1.45,4.2},{2.6,2.9,1.1},dark,true);
    for(float x:{-2.62f,-1.38f}) box({x,1.45,3.62},{1.2,2.7,.1},wood);
    for(float x:{-2.15f,-1.85f}) box({x,1.4,3.5},{.1,.1,.14},cream);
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
        for(int i=0;i<9;i++){
            float height=3.4f+.05f*cos(i*2.f);
            float fold=.82f+.17f*cos(i*2.4f);
            box({side*(2.55f+.115f*i),4.04f-height*.5f,-4.31f+.08f*cos(i*2.4f)},
                {.12,height,.12},vec3(.18,.39,.37)*fold);
        }
        box({side*3,1.84,-4.18},{1.08,.13,.21},{.82,.51,.19});
    }
    box({0,2.8,-4.83},{6,.075,.11},wood);
    box({0,4.12,-4.36},{7.6,.09,.09},dark);
    // Window seat, cushions, woven runner.
    box({0,.31,-3.98},{4.6,.62,1.05},dark,true);
    box({0,.68,-3.95},{4.65,.17,1.08},cream);
    for(float x:{-1.5f,0.f,1.5f}){
        box({x,.34,-3.44},{1.4,.44,.05},wood);
        box({x,.38,-3.38},{.2,.045,.07},{.88,.58,.24});
    }
    for(float x:{-1.8f,1.8f}){
        box({x,1.04,-4.1},{.74,.6,.31},red);
        box({x,1.04,-3.93},{.48,.12,.02},cream);
    }
    for(int i=0;i<4;i++) box({1.15,.83f+i*.1f,-3.91},{.64f-.04f*i,.095,.42},i%2?red:dark);
    // Reading shelves and brass lantern.
    box({4.15,1.42,-4.23},{1.35,2.84,.65},dark,true);
    for(int row=0;row<4;row++){
        float y=.18f+row*.65f;
        box({4.15,y,-3.87},{1.33,.08,.14},wood);
        for(int i=0;i<8;i++){
            float height=.32f+.045f*((i+row*3)%6);
            vec3 cover[]={{.28,.47,.43},red,cream,{.67,.38,.12}};
            box({3.64f+i*.145f,y+.04f+height/2,-3.86},{.127,height,.21},cover[(i+row)%4]);
        }
    }
    box({-3.96,.46,-4},{1.15,.92,1},wood,true);
    box({-3.96,1.32,-4},{.38,.64,.38},{1.7,1.24,.58});
    for(float y:{1.f,1.68f}) box({-3.96,y,-4},{.53,.1,.53},dark);
    for(float x:{-4.17f,-3.75f}) box({x,1.34,-3.8},{.04,.64,.04},dark);
    // Full-depth jambs, stepped casing on both sides and a raised lintel.
    for(float z:{-1.1f,1.1f}){
        box({-5.99,1.45,z},{.42,2.9,.2},dark,true);
        for(float x:{-5.75f,-6.23f}){
            box({x,1.46,z},{.12,2.92,.23},wood,true);
            box({x, .19,z},{.22,.38,.3},dark,true);
            box({x,2.73,z},{.22,.16,.32},dark);
            box({x,1.52,z},{.16,2.22,.075},cream);
        }
    }
    box({-6,2.95,0},{.63,.3,2.67},dark);
    box({-6,3.14,0},{.78,.11,2.83},wood);
    box({-6,2.85,0},{.68,.06,2.48},cream);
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
out vec3 world,n;
void main(){
    int axis=gl_VertexID/12;
    vec3 a=mat3(1)[axis], b=mat3(1)[(axis+1)%3], c=mat3(1)[(axis+2)%3];
    vec2 uv[6]=vec2[6](vec2(-1,-1),vec2(1,-1),vec2(1,1),vec2(-1,-1),vec2(1,1),vec2(-1,1));
    vec2 t=uv[gl_VertexID%6];
    a*=gl_VertexID%12<6?1.0:-1.0;
    world=(model*vec4((a+b*t.x+c*t.y)*.5,1)).xyz;
    n=normalize(mat3(model)*a);
    gl_Position=vp*vec4(world,1);
})"));
    glAttachShader(program,compile(GL_FRAGMENT_SHADER,R"(#version 330 core
in vec3 world,n;
uniform vec3 color;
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
    vec3 albedo=color;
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
    float glow=1.5*max(dot(n,normalize(lamp)),0.)/(1.+dot(lamp,lamp));
    vec3 pane=p+vec3(.42,.68,-1.)*(p.z+4.85);
    float sun=(1.-smoothstep(2.85,3.,abs(pane.x)))*(1.-smoothstep(1.26,1.38,abs(pane.y-2.45)));
    sun*=smoothstep(.02,.075,abs(mod(pane.x+.75,1.5)-.75))*smoothstep(.02,.08,abs(pane.y-2.8));
    float ao=.64+.36*smoothstep(0.,.6,min(5.-abs(p.z),6.-abs(p.x)));
    if(abs(n.y)<.5) ao*=.65+.35*smoothstep(0.,.5,p.y);
    vec3 ambient=vec3(.76,.79,.85)*(.84+.18*n.y+.15*n.x)*ao;
    vec3 lit=albedo*(ambient+vec3(1,.8,.5)*(sun*1.45*max(dot(n,normalize(vec3(.42,.68,-1))),0.)+glow+warmth));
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
    float id=float(gl_InstanceID);
    spark=gl_InstanceID>=95?1:0;
    float t=time*(.78+.68*random(id))+random(id+231.);
    age=fract(t);
    float seed=id+floor(t)*97.;
    vec3 pos=vec3(4.84+.42*(random(seed)-.5),.49,(random(seed+9.)-.5)*1.65);
    pos.y+=age*(spark==1?1.43:.72+.54*random(seed+7.));
    pos.z+=age*(.13*sin(time*6.+seed)+.07*sin(time*4.));
    vec2 size=spark==1?vec2(.014,.034):vec2(.21,.39)*(1.-age*.65);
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
}

void updateDoor(vec3 eye,float dt){
    float next=std::max(0.f,std::min(1.5707963f,angle+(open?2.f:-2.f)*dt));
    // Let the door open while the player is near it. When closing, keep it
    // open if the player is in the sweep so the animation cannot trap them.
    if(open || !nearDoor(eye,next,.35f)) angle=next;
}

void drawRoom(const glm::mat4& vp,float now){
    glBindVertexArray(vao);
        glUseProgram(program);
        glUniformMatrix4fv(glGetUniformLocation(program,"vp"),1,GL_FALSE,&vp[0][0]);
        glUniform1f(glGetUniformLocation(program,"time"),now);
        auto draw=[&](Box b, glm::mat4 parent){
            auto model=glm::scale(glm::translate(parent,b.center),b.size);
            glUniformMatrix4fv(glGetUniformLocation(program,"model"),1,GL_FALSE,&model[0][0]);
            glUniform3fv(glGetUniformLocation(program,"color"),1,&b.color[0]);
            glDrawArrays(GL_TRIANGLES,0,36);
        };
        for(auto& b:room) draw(b,glm::mat4(1));
        auto hinge=glm::rotate(glm::translate(glm::mat4(1),vec3(-5.9,0,-1)),angle,vec3(0,1,0));
        draw({{0,1.4,1},{.14,2.8,2},dark},hinge);
        for(float z:{.2f,1.8f}) draw({{0,1.4,z},{.23,2.72,.16},wood},hinge);
        for(float y:{.2f,1.15f,2.6f}) draw({{0,y,1},{.22,.16,1.55},wood},hinge);
        draw({{0,1.2,1.75},{.36,.13,.13},cream},hinge);
        glUseProgram(fire);
        glUniformMatrix4fv(glGetUniformLocation(fire,"vp"),1,GL_FALSE,&vp[0][0]);
        glUniform1f(glGetUniformLocation(fire,"time"),now);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA,GL_ONE);
        glDepthMask(GL_FALSE);
        glDrawArraysInstanced(GL_TRIANGLES,0,6,135);
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    glBindVertexArray(0);
}
} // namespace cabin
