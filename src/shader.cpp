#include "shader.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <glm/gtc/type_ptr.hpp>

Shader::Shader(const char* vertexPath, const char* fragmentPath)
{
    GLuint vert = compileShader(vertexPath, GL_VERTEX_SHADER);
    GLuint frag = compileShader(fragmentPath, GL_FRAGMENT_SHADER);

    ID = glCreateProgram();
    glAttachShader(ID, vert);
    glAttachShader(ID, frag);
    glLinkProgram(ID);
    checkErrors(ID, true);

    glDeleteShader(vert);
    glDeleteShader(frag);
}

void Shader::use() const { glUseProgram(ID); }

void Shader::setInt(const std::string& n, int v)   const { glUniform1i(glGetUniformLocation(ID, n.c_str()), v); }
void Shader::setFloat(const std::string& n, float v) const { glUniform1f(glGetUniformLocation(ID, n.c_str()), v); }
void Shader::setVec3(const std::string& n, const glm::vec3& v) const {
    glUniform3fv(glGetUniformLocation(ID, n.c_str()), 1, glm::value_ptr(v));
}
void Shader::setMat3(const std::string& n, const glm::mat3& m) const {
    glUniformMatrix3fv(glGetUniformLocation(ID, n.c_str()), 1, GL_FALSE, glm::value_ptr(m));
}
void Shader::setMat4(const std::string& n, const glm::mat4& m) const {
    glUniformMatrix4fv(glGetUniformLocation(ID, n.c_str()), 1, GL_FALSE, glm::value_ptr(m));
}

GLuint Shader::compileShader(const char* path, GLenum type)
{
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cerr << "ERROR: Cannot open shader: " << path << "\n";
        return 0;
    }
    std::stringstream ss;
    ss << file.rdbuf();
    std::string src = ss.str();
    const char* cstr = src.c_str();

    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &cstr, nullptr);
    glCompileShader(shader);
    checkErrors(shader, false);
    return shader;
}

void Shader::checkErrors(GLuint obj, bool isProgram)
{
    GLint ok; char log[1024];
    if (isProgram) {
        glGetProgramiv(obj, GL_LINK_STATUS, &ok);
        if (!ok) { glGetProgramInfoLog(obj, 1024, nullptr, log); std::cerr << "LINK ERROR:\n" << log << "\n"; }
    } else {
        glGetShaderiv(obj, GL_COMPILE_STATUS, &ok);
        if (!ok) { glGetShaderInfoLog(obj, 1024, nullptr, log); std::cerr << "COMPILE ERROR:\n" << log << "\n"; }
    }
}
