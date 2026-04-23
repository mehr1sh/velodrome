#pragma once
#include <GL/glew.h>
#include <glm/glm.hpp>
#include "collision.h"
#include "shader.h"

// Car dimensions
constexpr float CAR_HALF_W = 1.0f;
constexpr float CAR_HALF_H = 0.5f;
constexpr float CAR_HALF_L = 2.0f;
constexpr float WHEEL_RADIUS = 0.4f;
constexpr float WHEEL_WIDTH  = 0.25f;

class Car {
public:
    glm::vec3 position  = glm::vec3(0.0f, WHEEL_RADIUS, 0.0f);
    glm::vec3 direction = glm::vec3(0.0f, 0.0f, -1.0f);
    float     speed     = 0.0f;
    float     wheelAngle= 0.0f; // cumulative rotation in degrees
    bool      collided  = false;

    void init(GLuint metalTex);
    void update(float dt);
    void draw(Shader& shader) const;
    void reset();

    // Headlight positions in world space
    glm::vec3 headlightL() const;
    glm::vec3 headlightR() const;

    AABB getAABB() const;
    AABB getAABB(const glm::vec3& pos) const;

    // Input
    void accelerate(float dt);
    void decelerate(float dt);
    void turnLeft(float dt);
    void turnRight(float dt);

private:
    GLuint vaoBox=0, vaoWheel=0;
    int    wheelVerts=0;
    GLuint texMetal=0;

    void buildBox();
    void buildWheel();
    void drawBox(Shader& s, const glm::mat4& model) const;
    void drawWheel(Shader& s, const glm::mat4& model) const;
};
