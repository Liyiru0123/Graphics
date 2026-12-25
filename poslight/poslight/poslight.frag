// Minimal fragment shader
// Iain Martin 2018

#version 420 core

in vec4 fcolour;
in float fogfactor;
in vec2 ftexcoord;
out vec4 outputColor;
uniform uint fogmode;
uniform vec3 fogcolor;
in vec3 worldRay;
uniform uint texturemode;
uniform float sceneTime;
uniform sampler2D terrainTexture;

// Hash the same lattice corner identically from all neighbouring cells.
float corner(vec2 cell){
    vec3 h=fract(cell.xyx*vec3(.1031,.103,.0973));
    h+=dot(h,h.yzx+33.33);
    return fract((h.x+h.y)*h.z);
}

float cloudNoise(vec2 p){
    vec2 f=fract(p),i=floor(p);
    f=f*f*(3.-2.*f);
    return mix(mix(corner(i),corner(i+vec2(1,0)),f.x),
               mix(corner(i+vec2(0,1)),corner(i+vec2(1,1)),f.x),f.y);
}

vec3 sky(vec3 ray){
    vec3 horizon=vec3(.98,.924,.79);
    vec3 blue=mix(horizon,vec3(.22,.57,.93),smoothstep(-.035,.54,ray.y));
    // Project onto a subtly curved cloud layer to avoid stretching near the horizon.
    vec2 uv=ray.xz*2.8/(sqrt(max(ray.y,0.)+.095)+.06)+vec2(.009*sceneTime,0);
    uv+=.24*vec2(cloudNoise(uv*1.7),cloudNoise(uv*1.7+8.));
    float clouds=.47*cloudNoise(uv)+.28*cloudNoise(uv*2.6)+.15*cloudNoise(uv*6.)+.1*cloudNoise(uv*14.);
    blue=mix(blue,vec3(1,.985,.944),smoothstep(.51,.76,clouds)*smoothstep(0.,.19,ray.y));
    float sun=max(dot(ray,normalize(vec3(.42,.68,-1.))),0.);
    blue+=vec3(1,.87,.61)*(.32*pow(sun,24.)+pow(sun,820.));
    if(fogmode==2u){
        vec3 dusk=mix(vec3(.16,.226,.35),vec3(.019,.036,.103),smoothstep(0.,.72,ray.y));
        vec3 moonDir=normalize(vec3(-.32,.39,-1.));
        float moon=max(dot(ray,moonDir),0.);
        float stars=0.;
        // Project stars onto the faces of a unit cube, including the zenith.
        vec3 axis=abs(ray);
        vec2 starUV=axis.y>max(axis.x,axis.z)?ray.xz/axis.y:
            (axis.x>axis.z?ray.yz/axis.x:ray.xy/axis.z);
        vec2 grid=starUV*87.;
        float seed=corner(floor(grid));
        if(seed>.957) stars=(1.-smoothstep(.02,.17,length(fract(grid)-.5)))*smoothstep(.04,.25,ray.y);
        dusk+=vec3(.82,.89,1.)*(stars*.88+.22*pow(moon,96.)+smoothstep(.99939,.99949,moon));
        return mix(dusk,vec3(.105,.147,.234),smoothstep(.5,.78,clouds)*.8);
    }
    return fogmode==1u?mix(blue,fogcolor,.68):blue;
}

void main(){
    vec3 ray=normalize(worldRay);
    if(texturemode==3u){outputColor=vec4(sky(ray),1);return;}
    vec3 rgb=fcolour.rgb;
    if(texturemode==2u){
        float edge=abs(ftexcoord.x*2.-1.);
        vec2 q=ftexcoord*vec2(7.,11.);
        vec2 drift=vec2(0.,sceneTime*.78);
        float flow=cloudNoise(q*.54+drift)+.47*cloudNoise(q*1.4-drift);
        q+=vec2(1.9,4.3)*flow;
        float a=sin(q.y*2.+q.x+sceneTime*1.3+sin(q.x*3.));
        float b=sin(q.y*3.7-q.x*4.-sceneTime*1.25+a);
        float ripples=texture(terrainTexture,ftexcoord*vec2(2.,1.)+.027*vec2(a,b)).g;
        vec3 normal=normalize(vec3(.07*a,1.,.09*b));
        vec3 reflected=reflect(ray,normal);
        float fresnel=pow(1.-abs(dot(ray,normal)),3.);
        vec3 water=mix(vec3(.035,.315,.4),vec3(.32,.74,.67),smoothstep(.35,.95,edge));
        rgb=mix(water,sky(reflected),.17+.49*fresnel)+.059*(a+b)*ripples;
        float foam=smoothstep(.75,1.,edge+.075*a+.04*b)*smoothstep(.6,.98,flow);
        rgb+=vec3(.63,.78,.8)*(.48*foam+.32*smoothstep(1.83,2.,a+b));
    }
    float haze=smoothstep(14.,110.,length(worldRay))*.48;
    if(fogmode==2u){
        rgb*=texturemode==2u?vec3(.33,.47,.66):vec3(.115,.19,.35);
        outputColor=vec4(mix(rgb,vec3(.119,.168,.251),haze*1.6),1);
    }
    else if(fogmode==1u) outputColor=vec4(mix(fogcolor,rgb,fogfactor),1);
    else outputColor=vec4(mix(rgb,vec3(.78,.86,.92),haze),1);
}
