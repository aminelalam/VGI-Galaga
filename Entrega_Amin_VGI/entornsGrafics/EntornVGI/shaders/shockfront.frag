#version 330 core
uniform vec3 eye;
uniform vec3 center;
uniform vec4 wave;
uniform vec2 latitudes;
in vec3 surfaceDir;
in vec3 worldPos;
in float latitude;
out vec4 outColor;

// Ruido continuo en coordenadas de la esfera: los pliegues cruzan la costura y los polos.
float hash(vec3 p) {
    p=fract(p*.1031); p+=dot(p,p.yzx+33.33);
    return fract((p.x+p.y)*p.z);
}
float foldNoise(vec3 p) {
    vec3 i=floor(p), u=fract(p);
    u=u*u*(3.0-2.0*u);
    return mix(mix(mix(hash(i),hash(i+vec3(1,0,0)),u.x),
                   mix(hash(i+vec3(0,1,0)),hash(i+vec3(1,1,0)),u.x),u.y),
               mix(mix(hash(i+vec3(0,0,1)),hash(i+vec3(1,0,1)),u.x),
                   mix(hash(i+vec3(0,1,1)),hash(i+vec3(1)),u.x),u.y),u.z);
}
float filament(float d,float width) {
    float pixel=max(.0004,fwidth(d));
    float sigma=sqrt(width*width+.18*pixel*pixel);
    return width/sigma * exp2(-d*d/(sigma*sigma));
}
void main() {
    vec3 n = normalize(surfaceDir);
    float az = atan(n.y,n.x);
    float t = wave.y;
    float weave = sin(3.0*az + .43*t + .75*sin(5.0*az - .32*t));
    float detail = sin(11.0*az - .56*t + 1.2*sin(2.0*az + t*.18));
    bool polar = wave.w > .5;
    float angularDepth = polar ? abs(latitude) - min(abs(latitudes.x), abs(latitudes.y)) : latitude;
    float offset = angularDepth - (polar ? .14 : 0.0) - .045*weave - .024*detail;
    vec3 flow=n*12.0 + vec3(.12*t,-.09*t,.08*t);
    float eddy=foldNoise(flow);
    float grain=foldNoise(flow*3.1+2.3*eddy);
    offset += .039*(eddy-.5) + .019*(grain-.5);
    float facing=dot(n,normalize(eye-center));
    float nearSide=smoothstep(-.85,.88,facing);
    float mainFold=filament(offset,.004+.005*eddy);
    float split=.078*sin(3.0*az + .36*t + 1.8*eddy) + .024*detail;
    float wisps=filament(offset+split,.004)*(.25+.75*grain)
               +filament(offset+split*.52-.029*weave,.0025)*.58;
    float skim=pow(1.0-abs(dot(n,normalize(eye-worldPos))),3.5);
    float margin=polar ? angularDepth : min(latitude-latitudes.x,latitudes.y-latitude);
    float softEdge=smoothstep(0.0,.07,margin);
    float glow=exp(-abs(offset)*34.0);
    float haze=(.017+.12*exp(-abs(offset+split*.5)*13.0)+.16*skim)*(.22+.78*eddy);
    float energy=(1.34*mainFold+.66*wisps+.39*glow)*(.30+.64*eddy+.28*grain);
    float alpha=min(.96,(haze+energy)*(.20+.80*nearSide)*softEdge*wave.z);
    vec3 veil=polar ? vec3(.52,.25,.97) : vec3(.98,.46,.12);
    vec3 hot=polar ? vec3(.93,.82,1.0) : vec3(1.0,.88,.62);
    outColor=vec4(mix(veil,hot,min(1.0,mainFold+.43*wisps+.18*skim)),alpha);
}
