#include "building.h"
#include <glm/gtc/matrix_transform.hpp>
#include <vector>
#include <cmath>

GLuint Building::vaoBox = 0;
GLuint Building::vaoFan = 0;
int Building::boxVerts = 0;
int Building::fanVerts = 0;
bool Building::initShared = false;

static void pushBox(std::vector<float>& v, float hx, float hy, float hz, float uvScale)
{
    auto p = [&](glm::vec3 pos, glm::vec3 n, float u, float uv){
        v.push_back(pos.x); v.push_back(pos.y); v.push_back(pos.z);
        v.push_back(n.x);   v.push_back(n.y);   v.push_back(n.z);
        v.push_back(u * uvScale); v.push_back(uv * uvScale);
    };
    auto quad = [&](glm::vec3 p0, glm::vec3 p1, glm::vec3 p2, glm::vec3 p3, glm::vec3 n){
        p(p0,n,0,0); p(p1,n,1,0); p(p2,n,1,1);
        p(p0,n,0,0); p(p2,n,1,1); p(p3,n,0,1);
    };
    quad(glm::vec3(-hx,-hy, hz), glm::vec3( hx,-hy, hz), glm::vec3( hx, hy, hz), glm::vec3(-hx, hy, hz), glm::vec3(0,0,1));
    quad(glm::vec3( hx,-hy,-hz), glm::vec3(-hx,-hy,-hz), glm::vec3(-hx, hy,-hz), glm::vec3( hx, hy,-hz), glm::vec3(0,0,-1));
    quad(glm::vec3(-hx,-hy,-hz), glm::vec3(-hx,-hy, hz), glm::vec3(-hx, hy, hz), glm::vec3(-hx, hy,-hz), glm::vec3(-1,0,0));
    quad(glm::vec3( hx,-hy, hz), glm::vec3( hx,-hy,-hz), glm::vec3( hx, hy,-hz), glm::vec3( hx, hy, hz), glm::vec3(1,0,0));
    quad(glm::vec3(-hx, hy, hz), glm::vec3( hx, hy, hz), glm::vec3( hx, hy,-hz), glm::vec3(-hx, hy,-hz), glm::vec3(0,1,0));
    quad(glm::vec3(-hx,-hy,-hz), glm::vec3( hx,-hy,-hz), glm::vec3( hx,-hy, hz), glm::vec3(-hx,-hy, hz), glm::vec3(0,-1,0));
}

void Building::buildShared() {
    if(initShared) return;
    initShared = true;
    
    std::vector<float> bv;
    pushBox(bv, 0.5f, 0.5f, 0.5f, 2.0f); // unified box 1x1x1
    boxVerts = bv.size() / 8;
    GLuint vbo;
    glGenVertexArrays(1, &vaoBox);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vaoBox);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, bv.size() * sizeof(float), bv.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8*sizeof(float), (void*)0); glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8*sizeof(float), (void*)(3*sizeof(float))); glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8*sizeof(float), (void*)(6*sizeof(float))); glEnableVertexAttribArray(2);
    
    // Fan blades
    std::vector<float> fv;
    pushBox(fv, 1.5f, 0.1f, 0.1f, 1.0f); // long cross
    pushBox(fv, 0.1f, 0.1f, 1.5f, 1.0f);
    fanVerts = fv.size() / 8;
    GLuint fbo;
    glGenVertexArrays(1, &vaoFan);
    glGenBuffers(1, &fbo);
    glBindVertexArray(vaoFan);
    glBindBuffer(GL_ARRAY_BUFFER, fbo);
    glBufferData(GL_ARRAY_BUFFER, fv.size() * sizeof(float), fv.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8*sizeof(float), (void*)0); glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8*sizeof(float), (void*)(3*sizeof(float))); glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8*sizeof(float), (void*)(6*sizeof(float))); glEnableVertexAttribArray(2);
    glBindVertexArray(0);
}

Building::Building(glm::vec3 pos, float w, float h, float d, int t, glm::vec3 col)
    : position(pos), width(w), height(h), depth(d), typeId(t), lightColor(col)
{
    float hash = pos.x * 7.3f + pos.z * 11.23f;
    swingPhase = hash; // random phase
}

void Building::init() {
    buildShared();
}

void Building::update(float dt) {
    fanAngle += fanSpeed * dt;
    // Only Building 0 swings as per request
    if (position.x > -10.0f && position.x < 0.0f) { // identifying building 0
        swingPhase += dt * 1.5f; 
        swingAngle = std::sin(swingPhase) * 35.0f; // Swinging ±35 degrees
    } else {
        swingAngle = 0.0f; // static
    }
}

glm::vec3 Building::getSwingLightPos() const {
    // Top center edge of the roof facing the track
    // If Building 0 is at (-5,0,-5), its center is at (-2.5, 12.0, -2.5) or similar.
    // Let's place it at the edge of the roof facing the center (Z direction).
    return position + glm::vec3(width * 0.5f, height, depth);
}

glm::vec3 Building::getRotationDir() const {
    // Returns the swinging direction for the spotlight
    float rad = glm::radians(swingAngle);
    // Rotating around Z-axis (swinging left-right along the road)
    return glm::normalize(glm::vec3(std::sin(rad), -0.8f, -std::cos(rad)));
}

AABB Building::getAABB() const {
    AABB box;
    box.min = position;
    box.max = position + glm::vec3(width, height, depth);
    return box;
}

void Building::draw(Shader& s, GLuint texBrick, GLuint texWood) const {
    s.setFloat("shininess", 32.0f);
    s.setVec3("specularColor", glm::vec3(0.05f));
    glBindTexture(GL_TEXTURE_2D, typeId % 2 == 0 ? texBrick : texWood);

    // Main box
    glm::mat4 base(1.0f);
    base = glm::translate(base, position + glm::vec3(width/2, height/2, depth/2));
    base = glm::scale(base, glm::vec3(width, height, depth));
    s.setMat4("model", base);
    s.setMat3("normalMatrix", glm::transpose(glm::inverse(glm::mat3(base))));
    glBindVertexArray(vaoBox);
    glDrawArrays(GL_TRIANGLES, 0, boxVerts);

    // Fan on top (rotate around Y)
    glm::mat4 mFan(1.0f);
    mFan = glm::translate(mFan, position + glm::vec3(width/2, height + 0.5f, depth/2));
    mFan = glm::rotate(mFan, glm::radians(fanAngle), glm::vec3(0,1,0));
    s.setMat4("model", mFan);
    s.setMat3("normalMatrix", glm::transpose(glm::inverse(glm::mat3(mFan))));
    // Fan looks metallic
    glBindTexture(GL_TEXTURE_2D, texBrick); // or metal, we just reuse
    glBindVertexArray(vaoFan);
    glDrawArrays(GL_TRIANGLES, 0, fanVerts);

    // Swinging spotlight housing on top
    glm::mat4 mL(1.0f);
    mL = glm::translate(mL, getSwingLightPos());
    mL = glm::rotate(mL, glm::radians(swingAngle), glm::vec3(1,0,0)); // Swing around X
    mL = glm::scale(mL, glm::vec3(0.4f, 0.4f, 0.8f));
    s.setMat4("model", mL);
    s.setMat3("normalMatrix", glm::transpose(glm::inverse(glm::mat3(mL))));
    glBindVertexArray(vaoBox);
    glDrawArrays(GL_TRIANGLES, 0, boxVerts);
}
