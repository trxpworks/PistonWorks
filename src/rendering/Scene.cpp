#include <glad/gl.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include "rendering/Scene.h"
#include "rendering/Shaders.h"
#include <glm/gtc/type_ptr.hpp>
#include <stdexcept>
#include <string>

namespace pw {
namespace {
struct Shader {
    GLuint id;
    ~Shader() { glDeleteShader(id); }
    void compile(const char* source) const {
        glShaderSource(id,1,&source,nullptr);
        glCompileShader(id);
        GLint ok{};
        glGetShaderiv(id,GL_COMPILE_STATUS,&ok);
        if (!ok) {
            char log[2048]{};
            glGetShaderInfoLog(id,sizeof(log),nullptr,log);
            throw std::runtime_error(std::string("Shader compilation failed: ")+log);
        }
    }
};
GLuint linkProgram(const char* vs, const char* fs) {
    Shader vertex{glCreateShader(GL_VERTEX_SHADER)}, fragment{glCreateShader(GL_FRAGMENT_SHADER)};
    vertex.compile(vs);
    fragment.compile(fs);
    GLuint id = glCreateProgram();
    glAttachShader(id,vertex.id);
    glAttachShader(id,fragment.id);
    glLinkProgram(id);
    GLint ok{};
    glGetProgramiv(id,GL_LINK_STATUS,&ok);
    if (!ok) {
        char log[2048]{};
        glGetProgramInfoLog(id,sizeof(log),nullptr,log);
        glDeleteProgram(id);
        throw std::runtime_error(std::string("Shader link failed: ")+log);
    }
    return id;
}
void attribute(GLuint slot, GLint size, GLsizei stride, size_t offset, GLuint divisor) {
    glEnableVertexAttribArray(slot);
    glVertexAttribPointer(slot,size,GL_FLOAT,GL_FALSE,stride,reinterpret_cast<void*>(offset));
    glVertexAttribDivisor(slot,divisor);
}
}

Scene::Scene() {
    if (!gladLoadGL(glfwGetProcAddress) || !GLAD_GL_VERSION_3_3)
        throw std::runtime_error("OpenGL 3.3 functions unavailable");
    program = linkProgram(vertexShader,fragmentShader);
    try { backdrop = linkProgram(screenVertex,screenFragment); }
    catch (...) { glDeleteProgram(program); throw; }
    for (auto& b : buffers) {
        glGenVertexArrays(1,&b.vao);
        glBindVertexArray(b.vao);
        glGenBuffers(1,&b.vertices);
        glGenBuffers(1,&b.indices);
        glGenBuffers(1,&b.instances);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,b.indices);
        glBindBuffer(GL_ARRAY_BUFFER,b.vertices);
        attribute(0,3,sizeof(Vertex),offsetof(Vertex,position),0);
        attribute(1,3,sizeof(Vertex),offsetof(Vertex,normal),0);
        glBindBuffer(GL_ARRAY_BUFFER,b.instances);
        for (unsigned i=0; i<4; ++i) attribute(i+2,4,sizeof(Instance),sizeof(glm::vec4)*i,1);
        attribute(6,4,sizeof(Instance),offsetof(Instance,color),1);
    }
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER,0);
}

Scene::~Scene() {
    for (auto& b : buffers) {
        glDeleteVertexArrays(1,&b.vao);
        glDeleteBuffers(1,&b.vertices);
        glDeleteBuffers(1,&b.indices);
        glDeleteBuffers(1,&b.instances);
    }
    glDeleteProgram(program);
    glDeleteProgram(backdrop);
}

void Scene::upload(int detail) {
    constexpr int segments[] = {16,48,96};
    for (size_t i=0; i<buffers.size(); ++i) {
        const auto mesh = makeMesh(static_cast<Shape>(i),segments[detail]);
        auto& b = buffers[i];
        glBindVertexArray(b.vao);
        glBindBuffer(GL_ARRAY_BUFFER,b.vertices);
        glBufferData(GL_ARRAY_BUFFER,mesh.vertices.size()*sizeof(Vertex),mesh.vertices.data(),GL_STATIC_DRAW);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER,mesh.indices.size()*sizeof(std::uint32_t),mesh.indices.data(),GL_STATIC_DRAW);
        b.count = static_cast<int>(mesh.indices.size());
    }
    quality = detail;
}

void Scene::draw(const View& v, int framebufferHeight) {
    stats = {};
    if (!v.show3D || v.width < 1 || v.height < 1) return;
    if (v.detail != quality) upload(v.detail);
    assemble(v,batches);
    glViewport(static_cast<int>(v.x),framebufferHeight-static_cast<int>(v.y+v.height),
               static_cast<int>(v.width),static_cast<int>(v.height));
    glBindVertexArray(buffers.front().vao);
    glUseProgram(backdrop);
    glDrawArrays(GL_TRIANGLES,0,3);
    stats.calls = stats.triangles = 1;

    glm::vec3 eye;
    const auto vp = cameraMatrix(v,eye);
    glUseProgram(program);
    glUniformMatrix4fv(glGetUniformLocation(program,"vp"),1,GL_FALSE,glm::value_ptr(vp));
    glUniform3fv(glGetUniformLocation(program,"eye"),1,glm::value_ptr(eye));
    glEnable(GL_DEPTH_TEST);
    if (v.detail == 0) glDisable(GL_MULTISAMPLE);
    else glEnable(GL_MULTISAMPLE);
    glEnable(GL_CULL_FACE);
    glClear(GL_DEPTH_BUFFER_BIT);
    for (size_t i=0; i<buffers.size(); ++i) {
        const auto& data = batches[i];
        if (data.empty()) continue;
        const auto& b = buffers[i];
        glBindVertexArray(b.vao);
        glBindBuffer(GL_ARRAY_BUFFER,b.instances);
        glBufferData(GL_ARRAY_BUFFER,data.size()*sizeof(Instance),data.data(),GL_STREAM_DRAW);
        stats.instances += static_cast<unsigned>(data.size());
        auto drawBatch = [&] {
            ++stats.calls;
            stats.triangles += static_cast<unsigned>(b.count/3) * static_cast<unsigned>(data.size());
            glDrawElementsInstanced(GL_TRIANGLES,b.count,GL_UNSIGNED_INT,nullptr,
                                    static_cast<GLsizei>(data.size()));
        };
        // The sleeve is the sole translucent batch. Draw far faces first.
        if (i == static_cast<size_t>(Shape::sleeve)) {
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
            glDepthMask(GL_FALSE);
            glCullFace(GL_FRONT);
            drawBatch();
            glCullFace(GL_BACK);
        }
        drawBatch();
    }
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glUseProgram(0);
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER,0);
}
}
