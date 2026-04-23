#include "world.h"
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>
#include <vector>

static const float PI = 3.14159265358979f;

void World::pushQuad(std::vector<float>& v,
                     glm::vec3 p0, glm::vec3 p1, glm::vec3 p2, glm::vec3 p3,
                     glm::vec3 normal,
                     float u0, float v0, float u1, float v1)
{
    // Two triangles: p0-p1-p2, p0-p2-p3
    // layout: pos(3) + normal(3) + uv(2) = 8 floats
    auto push = [&](glm::vec3 p, float u, float v_){
        v.push_back(p.x); v.push_back(p.y); v.push_back(p.z);
        v.push_back(normal.x); v.push_back(normal.y); v.push_back(normal.z);
        v.push_back(u);   v.push_back(v_);
    };
    push(p0, u0, v0); push(p1, u1, v0); push(p2, u1, v1);
    push(p0, u0, v0); push(p2, u1, v1); push(p3, u0, v1);
}

static GLuint uploadVAO(const std::vector<float>& verts)
{
    GLuint vao, vbo;
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(float), verts.data(), GL_STATIC_DRAW);
    // position
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    // normal
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    // uv
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);
    glBindVertexArray(0);
    return vao;
}

// ---- Floor ----
void World::buildFloor()
{
    float hx = WORLD_HX, hz = WORLD_HZ;
    std::vector<float> v;
    glm::vec3 n(0, 1, 0);
    pushQuad(v,
        glm::vec3(-hx, 0, -hz), glm::vec3( hx, 0, -hz),
        glm::vec3( hx, 0,  hz), glm::vec3(-hx, 0,  hz),
        n, 0, 0, 8, 8);
    floorVAO = uploadVAO(v);
    floorVBO = 0; // stored in VAO binding, not needed separately
}

// ---- Walls ----
void World::buildWalls()
{
    float hx = WORLD_HX, hz = WORLD_HZ, wh = WALL_H;
    std::vector<float> v;

    // North (Z = -hz)
    pushQuad(v,
        glm::vec3(-hx, 0, -hz),glm::vec3(hx, 0, -hz),
        glm::vec3(hx, wh,-hz), glm::vec3(-hx,wh,-hz),
        glm::vec3(0,0,1), 0,0,8,1);
    wallBoxes.push_back({ glm::vec3(-hx,-1,-hz-1), glm::vec3(hx, wh+1,-hz+1) });

    // South (Z = +hz)
    pushQuad(v,
        glm::vec3(hx,  0,  hz), glm::vec3(-hx, 0, hz),
        glm::vec3(-hx,wh,  hz), glm::vec3(hx, wh, hz),
        glm::vec3(0,0,-1), 0,0,8,1);
    wallBoxes.push_back({ glm::vec3(-hx,-1,hz-1), glm::vec3(hx, wh+1, hz+1) });

    // West (X = -hx)
    pushQuad(v,
        glm::vec3(-hx, 0,  hz), glm::vec3(-hx, 0,-hz),
        glm::vec3(-hx,wh,-hz),  glm::vec3(-hx,wh, hz),
        glm::vec3(1,0,0), 0,0,6,1);
    wallBoxes.push_back({ glm::vec3(-hx-1,-1,-hz), glm::vec3(-hx+1,wh+1,hz) });

    // East (X = +hx)
    pushQuad(v,
        glm::vec3(hx, 0,-hz), glm::vec3(hx, 0, hz),
        glm::vec3(hx,wh, hz), glm::vec3(hx,wh,-hz),
        glm::vec3(-1,0,0), 0,0,6,1);
    wallBoxes.push_back({ glm::vec3(hx-1,-1,-hz), glm::vec3(hx+1,wh+1,hz) });

    wallVertCount = (int)(v.size() / 8);
    wallVAO = uploadVAO(v);
}

// ---- Road (oval ring) ----
void World::buildRoad()
{
    int SEGS = 120;
    float outerX = ROAD_RX, outerZ = ROAD_RZ;
    float innerX = outerX - ROAD_W, innerZ = outerZ - ROAD_W;
    std::vector<float> v;

    for (int i = 0; i < SEGS; i++) {
        float a0 = 2.0f * PI * i       / SEGS;
        float a1 = 2.0f * PI * (i + 1) / SEGS;
        float c0=std::cos(a0), s0=std::sin(a0);
        float c1=std::cos(a1), s1=std::sin(a1);

        glm::vec3 o0(outerX*c0, 0.05f, outerZ*s0);
        glm::vec3 o1(outerX*c1, 0.05f, outerZ*s1);
        glm::vec3 i0(innerX*c0, 0.05f, innerZ*s0);
        glm::vec3 i1(innerX*c1, 0.05f, innerZ*s1);
        glm::vec3 norm(0,1,0);

        float u0 = (float)i / SEGS * 8.0f;
        float u1 = (float)(i+1) / SEGS * 8.0f;
        pushQuad(v, i0, o0, o1, i1, norm, u0, 0, u1, 1);
    }
    roadVertCount = (int)(v.size() / 8);
    roadVAO = uploadVAO(v);
}

void World::init(GLuint asphaltTex, GLuint concreteTex, GLuint grassTex)
{
    texAsphalt  = asphaltTex;
    texConcrete = concreteTex;
    texGrass    = grassTex;
    buildFloor();
    buildWalls();
    buildRoad();
}

void World::draw(Shader& shader) const
{
    glm::mat4 I(1.0f);
    // Floor
    shader.setMat4("model", I);
    shader.setMat3("normalMatrix", glm::mat3(I));
    shader.setFloat("shininess", 8.0f);
    shader.setVec3("specularColor", glm::vec3(0.05f));
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texGrass);
    shader.setInt("diffuseMap", 0);
    glBindVertexArray(floorVAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);

    // Walls
    glBindTexture(GL_TEXTURE_2D, texConcrete);
    shader.setFloat("shininess", 16.0f);
    shader.setVec3("specularColor", glm::vec3(0.1f));
    glBindVertexArray(wallVAO);
    glDrawArrays(GL_TRIANGLES, 0, wallVertCount);

    // Road
    glBindTexture(GL_TEXTURE_2D, texAsphalt);
    shader.setFloat("shininess", 32.0f);
    shader.setVec3("specularColor", glm::vec3(0.15f));
    glBindVertexArray(roadVAO);
    glDrawArrays(GL_TRIANGLES, 0, roadVertCount);

    glBindVertexArray(0);
}
