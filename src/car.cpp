#include "car.h"
#include <glm/gtc/matrix_transform.hpp>
#include <vector>
#include <cmath>

static const float PI = 3.14159265358979f;

static void pushBoxVerts(std::vector<float>& v, float hx, float hy, float hz)
{
    // 6 faces (2 tris each) = 36 verts, 8 floats per vert = 288 floats
    // layout: pos(3), normal(3), uv(2)
    auto p = [&](glm::vec3 pos, glm::vec3 n, float u, float uv){
        v.push_back(pos.x); v.push_back(pos.y); v.push_back(pos.z);
        v.push_back(n.x);   v.push_back(n.y);   v.push_back(n.z);
        v.push_back(u);     v.push_back(uv);
    };
    auto quad = [&](glm::vec3 p0, glm::vec3 p1, glm::vec3 p2, glm::vec3 p3, glm::vec3 n){
        p(p0,n,0,0); p(p1,n,1,0); p(p2,n,1,1);
        p(p0,n,0,0); p(p2,n,1,1); p(p3,n,0,1);
    };
    // Front (+Z)
    quad(glm::vec3(-hx,-hy, hz), glm::vec3( hx,-hy, hz), glm::vec3( hx, hy, hz), glm::vec3(-hx, hy, hz), glm::vec3(0,0,1));
    // Back (-Z)
    quad(glm::vec3( hx,-hy,-hz), glm::vec3(-hx,-hy,-hz), glm::vec3(-hx, hy,-hz), glm::vec3( hx, hy,-hz), glm::vec3(0,0,-1));
    // Left (-X)
    quad(glm::vec3(-hx,-hy,-hz), glm::vec3(-hx,-hy, hz), glm::vec3(-hx, hy, hz), glm::vec3(-hx, hy,-hz), glm::vec3(-1,0,0));
    // Right (+X)
    quad(glm::vec3( hx,-hy, hz), glm::vec3( hx,-hy,-hz), glm::vec3( hx, hy,-hz), glm::vec3( hx, hy, hz), glm::vec3(1,0,0));
    // Top (+Y)
    quad(glm::vec3(-hx, hy, hz), glm::vec3( hx, hy, hz), glm::vec3( hx, hy,-hz), glm::vec3(-hx, hy,-hz), glm::vec3(0,1,0));
    // Bottom (-Y)
    quad(glm::vec3(-hx,-hy,-hz), glm::vec3( hx,-hy,-hz), glm::vec3( hx,-hy, hz), glm::vec3(-hx,-hy, hz), glm::vec3(0,-1,0));
}

void Car::buildBox()
{
    std::vector<float> v;
    pushBoxVerts(v, CAR_HALF_W, CAR_HALF_H, CAR_HALF_L);
    GLuint vbo;
    glGenVertexArrays(1, &vaoBox);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vaoBox);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, v.size() * sizeof(float), v.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);
    glBindVertexArray(0);
}

void Car::buildWheel()
{
    // Cylinder along X-axis
    int SEGS = 24;
    float r = WHEEL_RADIUS, hw = WHEEL_WIDTH * 0.5f;
    std::vector<float> v;
    // For simplicity, just build the rim strip (no caps to save code space, or simple quads)
    for (int i = 0; i < SEGS; i++) {
        float a0 = 2.0f * PI * i / SEGS;
        float a1 = 2.0f * PI * (i + 1) / SEGS;
        float s0=std::sin(a0), c0=std::cos(a0);
        float s1=std::sin(a1), c1=std::cos(a1);
        glm::vec3 n0(0, c0, s0);
        glm::vec3 n1(0, c1, s1);
        glm::vec3 p0(-hw, r*c0, r*s0);
        glm::vec3 p1( hw, r*c0, r*s0);
        glm::vec3 p2( hw, r*c1, r*s1);
        glm::vec3 p3(-hw, r*c1, r*s1);

        auto p = [&](glm::vec3 pos, glm::vec3 n){
            v.push_back(pos.x); v.push_back(pos.y); v.push_back(pos.z);
            v.push_back(n.x);   v.push_back(n.y);   v.push_back(n.z);
            v.push_back(0);     v.push_back(0); // UVs unused for wheel (solid color usually)
        };
        p(p0,n0); p(p1,n0); p(p2,n1);
        p(p0,n0); p(p2,n1); p(p3,n1);
    }
    wheelVerts = (int)(v.size() / 8);

    GLuint vbo;
    glGenVertexArrays(1, &vaoWheel);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vaoWheel);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, v.size() * sizeof(float), v.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);
    glBindVertexArray(0);
}

void Car::init(GLuint metalTex)
{
    texMetal = metalTex;
    buildBox();
    buildWheel();
}

void Car::update(float dt)
{
    position += direction * speed * dt;
    // Rotation roughly matches arc length
    wheelAngle -= (speed / WHEEL_RADIUS) * dt * (180.0f / PI);
}

void Car::reset()
{
    position = glm::vec3(27.0f, WHEEL_RADIUS, 0.0f);
    direction= glm::vec3(0.0f, 0.0f, 1.0f);
    speed    = 0.0f;
    wheelAngle = 0.0f;
    collided = false;
}

void Car::accelerate(float dt) { speed += 18.0f * dt; }
void Car::decelerate(float dt) { speed -= 22.0f * dt; }
void Car::turnLeft(float dt)
{
    if(std::abs(speed) > 0.1f) {
        float a = glm::radians(45.0f * dt * (speed>0?1:-1));
        direction = glm::mat3(glm::rotate(glm::mat4(1.0f), a, glm::vec3(0,1,0))) * direction;
    }
}
void Car::turnRight(float dt)
{
    if(std::abs(speed) > 0.1f) {
        float a = glm::radians(-45.0f * dt * (speed>0?1:-1));
        direction = glm::mat3(glm::rotate(glm::mat4(1.0f), a, glm::vec3(0,1,0))) * direction;
    }
}

glm::vec3 Car::headlightL() const { return position + glm::vec3(0, CAR_HALF_H, 0) + direction * CAR_HALF_L + glm::cross(direction, glm::vec3(0,1,0)) * (CAR_HALF_W * 0.8f); }
glm::vec3 Car::headlightR() const { return position + glm::vec3(0, CAR_HALF_H, 0) + direction * CAR_HALF_L - glm::cross(direction, glm::vec3(0,1,0)) * (CAR_HALF_W * 0.8f); }

AABB Car::getAABB() const { return getAABB(position); }

AABB Car::getAABB(const glm::vec3& pos) const
{
    AABB box;
    // Center is pos, but wheels are at WHEEL_RADIUS. 
    // Car body extends +/- L, +/- W, +/- H from pivot?
    // Pivot is between rear wheels in some models, but mine is center.
    box.min = pos - glm::vec3(CAR_HALF_W, 0, CAR_HALF_L);
    box.max = pos + glm::vec3(CAR_HALF_W, CAR_HALF_H*2.5f, CAR_HALF_L);
    return box;
}

void Car::drawBox(Shader& s, const glm::mat4& model) const {
    s.setMat4("model", model);
    s.setMat3("normalMatrix", glm::transpose(glm::inverse(glm::mat3(model))));
    glBindVertexArray(vaoBox);
    glDrawArrays(GL_TRIANGLES, 0, 36);
}

void Car::drawWheel(Shader& s, const glm::mat4& model) const {
    s.setMat4("model", model);
    s.setMat3("normalMatrix", glm::transpose(glm::inverse(glm::mat3(model))));
    glBindVertexArray(vaoWheel);
    glDrawArrays(GL_TRIANGLES, 0, wheelVerts);
}

void Car::draw(Shader& s) const
{
    // Car body setup
    s.setFloat("shininess", 128.0f);
    s.setVec3("specularColor", glm::vec3(1.0f));
    glBindTexture(GL_TEXTURE_2D, texMetal);
    
    // Y-rotation derived from direction
    float yaw = std::atan2(-direction.x, -direction.z);
    
    glm::mat4 base = glm::mat4(1.0f);
    base = glm::translate(base, position);
    base = glm::rotate(base, yaw, glm::vec3(0,1,0));
    
    // 1. Draw Body
    glm::mat4 bodyM = base;
    bodyM = glm::translate(bodyM, glm::vec3(0, CAR_HALF_H + WHEEL_RADIUS, 0));
    drawBox(s, bodyM);

    // Wheels (rubber)
    s.setFloat("shininess", 4.0f);
    s.setVec3("specularColor", glm::vec3(0.0f));
    
    float wX = CAR_HALF_W + WHEEL_WIDTH*0.5f;
    float wZ = CAR_HALF_L * 0.7f;
    float wY = WHEEL_RADIUS;

    auto drawW = [&](float x, float z) {
        glm::mat4 wm = base;
        wm = glm::translate(wm, glm::vec3(x, wY, z));
        // simple steering for front wheels (z > 0)
        if (z > 0 && std::abs(speed) > 0.1f) {
            // fake visual steering angle based on direction change not strictly needed but nice
        }
        wm = glm::rotate(wm, glm::radians(wheelAngle), glm::vec3(1,0,0));
        drawWheel(s, wm);
    };

    drawW( wX,  wZ); // Front-Right
    drawW(-wX,  wZ); // Front-Left
    drawW( wX, -wZ); // Back-Right
    drawW(-wX, -wZ); // Back-Left
    
    glBindVertexArray(0);
}
