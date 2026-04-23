#pragma once
#include <glm/glm.hpp>

struct DirectionalLight {
    glm::vec3 direction  = glm::vec3(-0.4f, -1.0f, -0.5f);
    glm::vec3 ambient    = glm::vec3(0.25f);
    glm::vec3 diffuse    = glm::vec3(0.85f);
    glm::vec3 specular   = glm::vec3(0.5f);
};

struct PointLight {
    glm::vec3 position   = glm::vec3(0.0f);
    glm::vec3 color      = glm::vec3(1.0f);
    float     constant   = 1.0f;
    float     linear     = 0.09f;
    float     quadratic  = 0.032f;
};
