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
    float studio = .18 + .36*smoothstep(-.18,.38,R.y)
                 + .85*exp(-a*a*76.) + .65*exp(-b*b*160.);
    vec3 lit = material.rgb*(studio + .37*key);
    lit += vec3(.63,.76,.94)*edge*.42;
    lit += vec3(1.,.95,.86)*pow(max(dot(R,L),0.),40.)*.72;
    float rim = max(0.,dot(R,normalize(vec3(-.88,.14,-.45))));
    lit += vec3(1.,.45,.16)*pow(rim,12.)*.48;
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
    vec2 q=p-vec2(0.,.14);
    float glow=exp(-6.*dot(q,q));
    float floorLight=exp(-28.*(p.y+.34)*(p.y+.34)-5.*p.x*p.x);
    float shadow=exp(-220.*(p.y+.32)*(p.y+.32)-13.*p.x*p.x);
    vec3 c=vec3(.051,.059,.071)+glow*vec3(.17,.19,.22);
    c+=vec3(.115,.121,.13)*floorLight;
    pixel=vec4(c*(1.-.78*shadow),1.);
}
)GLSL";
}
