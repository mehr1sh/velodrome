#pragma once
#include <GL/glew.h>
#include <glm/glm.hpp>
#include "collision.h"
#include "shader.h"

class Building {
public:
    glm::vec3 position;
    float     width;
    float     height;
    float     depth;
    int       typeId; // for varying texture/look

    float fanAngle = 0.0f;
    float fanSpeed = 90.0f; // degrees per sec
    
    float swingAngle = 0.0f;
    float swingPhase = 0.0f; // oscillator phase

    // Unique point light color for this building
    glm::vec3 lightColor;

    Building(glm::vec3 pos, float w, float h, float d, int t, glm::vec3 col);

    void init();
    void update(float dt);
    void draw(Shader& s, GLuint texBrick, GLuint texWood) const;

    glm::vec3 getSwingLightPos() const;
    glm::vec3 getRotationDir() const;
    AABB getAABB() const;

private:
    static GLuint vaoBox, vaoFan;
    static int boxVerts, fanVerts;
    static bool initShared;
    static void buildShared();
};
