#pragma once
namespace pw {
constexpr auto vertexShader = R"GLSL(#version 330 core
layout(location=0) in vec3 position;
layout(location=1) in vec3 normal;
layout(location=2) in mat4 model;
layout(location=6) in vec4 color;
uniform mat4 vp;
out vec3 world;
out vec3 n;
out vec4 material;
void main() {
    world = (model * vec4(position,1)).xyz;
    n = transpose(inverse(mat3(model))) * normal;
    material = color;
    gl_Position = vp * vec4(world,1);
}
)GLSL";

constexpr auto fragmentShader = R"GLSL(#version 330 core
in vec3 world;
in vec3 n;
in vec4 material;
uniform vec3 eye;
out vec4 pixel;
void main() {
    vec3 N = normalize(n);
    vec3 V = normalize(eye-world);
    vec3 R = reflect(-V,N);
    vec3 L = normalize(vec3(-.6,.85,.5));
    float edge = pow(1.-clamp(abs(dot(N,V)),0.,1.), 3.);
    float key = max(dot(N,L),0.);
    // Two virtual strip lights and a soft sky reflection on machined metal.
    float a = abs(dot(R, normalize(vec3(.65,.07,.76))));
    float b = abs(dot(R, normalize(vec3(.85,-.2,-.53))));
    float studio = .28 + .40*smoothstep(-.34,.35,R.y)
                 + .66*exp(-a*a*40.) + .52*exp(-b*b*110.);
    vec3 lit = material.rgb*(studio + .31*key);
    lit += vec3(.58,.74,.9)*edge*.53;
    lit += vec3(1.,.9,.74)*pow(max(dot(R,L),0.),42.)*.6;
    float alpha = material.a;
    if (alpha < 1.) alpha *= mix(.38 + edge,1.,alpha*alpha);
    pixel = vec4(lit,clamp(alpha,0.,1.));
}
)GLSL";

constexpr auto screenVertex = R"GLSL(#version 330 core
out vec2 uv;
void main() {
    uv = vec2((gl_VertexID<<1)&2,gl_VertexID&2);
    gl_Position = vec4(uv*2.-1.,0.,1.);
}
)GLSL";

constexpr auto screenFragment = R"GLSL(#version 330 core
in vec2 uv;
out vec4 pixel;
void main() {
    vec2 p = uv-.5;
    float glow = exp(-5.*dot(p,p));
    vec2 grid = abs(mod(gl_FragCoord.xy,24.)-12.);
    float dotMask = 1.-step(1.,max(grid.x,grid.y));
    pixel = vec4(vec3(.065,.085,.11) + glow*vec3(.10,.13,.16)
                + dotMask*.058,1.);
}
)GLSL";
}
