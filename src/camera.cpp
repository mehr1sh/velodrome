#include "camera.h"
#include "building.h"
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>

// World up
static const glm::vec3 UP(0, 1, 0);

void Camera::update(const CarState& car, float dt)
{
    float alpha = 1.0f - std::exp(-5.0f * dt); // exponential smooth
    
    if (mode == CameraMode::HELICOPTER) {
        // Desired position: 8 units up, 14 units behind car
        glm::vec3 behind = -glm::normalize(car.direction);
        glm::vec3 desired = car.position + behind * 14.0f + glm::vec3(0, 6.0f, 0);
        heliPos    = glm::mix(heliPos, desired, alpha);
        heliTarget = glm::mix(heliTarget, car.position + glm::vec3(0, 1.5f, 0), alpha);
    }
    
    // Roof-view: Front of the roof looking down at the hood
    float lagAlpha = 1.0f - std::exp(-15.0f * dt); // faster lag
    glm::vec3 desiredPos = car.position + car.direction * 0.5f + glm::vec3(0, 1.6f, 0);
    glm::vec3 desiredTarget = car.position + car.direction * 15.0f + glm::vec3(0, 0.4f, 0);
    carCamPos = glm::mix(carCamPos, desiredPos, lagAlpha);
    carCamTarget = glm::mix(carCamTarget, desiredTarget, lagAlpha);

    if (car.bulletTime) {
        orbitTime += dt * 0.8f; // Slow cinematic orbit
    } else {
        orbitTime = 0.0f;
    }
}

glm::vec3 Camera::getPosition(const CarState& car,
                               const std::vector<Building>& buildings,
                               const glm::vec3& groundAnchor) const
{
    switch (mode) {
        case CameraMode::SKY:        return glm::vec3(0, 120.0f, 0);
        case CameraMode::CAR:        return carCamPos;
        case CameraMode::GROUND:     return groundAnchor;
        case CameraMode::LIGHT:      return buildings[0].getSwingLightPos() + glm::vec3(0, 10, -15);
        case CameraMode::HELICOPTER: return heliPos;
    }
    return glm::vec3(0, 10, 0);
}

glm::mat4 Camera::getViewMatrix(const CarState& car,
                                 const std::vector<Building>& buildings,
                                 const glm::vec3& groundAnchor) const
{
    glm::mat4 baseView;
    switch (mode) {
        case CameraMode::SKY:
            baseView = glm::lookAt(glm::vec3(0, 120.0f, 0), glm::vec3(0), glm::vec3(0, 0, -1));
            break;
        case CameraMode::CAR:
            baseView = glm::lookAt(carCamPos, carCamTarget, UP);
            break;
        case CameraMode::GROUND: {
            // Stationary ground camera with manual yaw control
            float yawRad = glm::radians(groundYaw);
            glm::vec3 facing = glm::vec3(std::cos(yawRad), -0.1f, std::sin(yawRad));
            baseView = glm::lookAt(groundAnchor, groundAnchor + facing, UP);
            break;
        }
        case CameraMode::LIGHT: {
            // God's Eye View: from behind the building 0 light pivot
            // Anchor slightly higher and back from the pivot to see the roof
            glm::vec3 pivot = buildings[0].getSwingLightPos();
            glm::vec3 camPos = pivot + glm::vec3(0, 10.0f, -15.0f); 
            baseView = glm::lookAt(camPos, pivot + buildings[0].getRotationDir() * 5.0f, UP);
            break;
        }
        case CameraMode::HELICOPTER:
            baseView = glm::lookAt(heliPos, heliTarget, UP);
            break;
        default:
            baseView = glm::mat4(1.0f);
            break;
    }

    if (!car.bulletTime) return baseView;

    // Apply Orbit during Bullet Time
    glm::vec3 target = car.position + glm::vec3(0, 1.0f, 0);
    glm::mat4 orbit = glm::rotate(glm::mat4(1.0f), orbitTime, glm::vec3(0, 1, 0));
    
    // Decompose current view for orbit
    glm::mat4 invView = glm::inverse(baseView);
    glm::vec3 camPos = glm::vec3(invView[3]);
    
    glm::vec3 rel = camPos - target;
    // Zoom in slightly by scaling the distance (0.6x)
    glm::vec3 zoomedRel = rel * 0.6f;
    glm::vec3 rotatedRel = glm::vec3(orbit * glm::vec4(zoomedRel, 1.0f));
    
    return glm::lookAt(target + rotatedRel, target, UP);
}
