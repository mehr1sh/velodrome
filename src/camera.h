#include <glm/glm.hpp>
#include <vector>
#include <string>

class Building;
enum class CameraMode { SKY=0, CAR, GROUND, LIGHT, HELICOPTER };

struct CarState {
    glm::vec3 position;
    glm::vec3 direction;
    bool bulletTime;
};

class Camera {
public:
    CameraMode mode = CameraMode::SKY;
    float      groundYaw = 0.0f;   // ±30° for ground view

    glm::mat4 getViewMatrix(const CarState& car,
                            const std::vector<Building>& buildings,
                            const glm::vec3& groundAnchor) const;

    // Helicopter smooth follow
    void update(const CarState& car, float dt);

    glm::vec3 getPosition(const CarState& car,
                          const std::vector<Building>& buildings,
                          const glm::vec3& groundAnchor) const;
private:
    mutable glm::vec3 heliPos  = glm::vec3(0.0f, 8.0f, 20.0f);
    mutable glm::vec3 heliTarget = glm::vec3(0.0f);
    
    mutable float orbitTime = 0.0f;
    mutable glm::vec3 carCamPos = glm::vec3(0.0f, 2.0f, 0.0f);
    mutable glm::vec3 carCamTarget = glm::vec3(0.0f, 1.0f, -1.0f);
};
