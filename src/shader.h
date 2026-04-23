#pragma once
#include <string>
#include <GL/glew.h>
#include <glm/glm.hpp>

class Shader {
public:
    GLuint ID;
    Shader(const char* vertexPath, const char* fragmentPath);
    void use() const;
    void setInt(const std::string& name, int v)                      const;
    void setFloat(const std::string& name, float v)                  const;
    void setVec3(const std::string& name, const glm::vec3& v)        const;
    void setMat3(const std::string& name, const glm::mat3& m)        const;
    void setMat4(const std::string& name, const glm::mat4& m)        const;
private:
    static GLuint compileShader(const char* path, GLenum type);
    static void   checkErrors(GLuint obj, bool isProgram);
};
