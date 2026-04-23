#pragma once
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <vector>
#include "collision.h"
#include "shader.h"

// World dimensions
constexpr float WORLD_HX = 50.0f;  // half-extents X
constexpr float WORLD_HZ = 40.0f;  // half-extents Z
constexpr float WALL_H   = 6.0f;   // wall height
constexpr float ROAD_RX  = 30.0f;  // oval road outer X radius
constexpr float ROAD_RZ  = 22.0f;  // oval road outer Z radius
constexpr float ROAD_W   = 6.0f;   // road width (inner radius = outer - ROAD_W)

class World {
public:
    void init(GLuint asphaltTex, GLuint concreteTex, GLuint grassTex);
    void draw(Shader& shader) const;

    // Wall AABBs for collision
    const std::vector<AABB>& getWallAABBs() const { return wallBoxes; }

private:
    GLuint floorVAO=0, floorVBO=0;
    GLuint wallVAO=0,  wallVBO=0;
    GLuint roadVAO=0,  roadVBO=0;

    int wallVertCount = 0;
    int roadVertCount = 0;

    GLuint texAsphalt=0, texConcrete=0, texGrass=0;
    std::vector<AABB> wallBoxes;

    void buildFloor();
    void buildWalls();
    void buildRoad();

    static void pushQuad(std::vector<float>& v,
                         glm::vec3 p0, glm::vec3 p1, glm::vec3 p2, glm::vec3 p3,
                         glm::vec3 normal,
                         float u0, float v0, float u1, float v1);
};
