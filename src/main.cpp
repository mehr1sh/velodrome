#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <vector>
#include <glm/gtc/matrix_transform.hpp>
#include <imgui.h>
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

#include "shader.h"
#include "world.h"
#include "car.h"
#include "building.h"
#include "camera.h"
#include "texture.h"
#include "light.h"

int SCR_WIDTH = 1280;
int SCR_HEIGHT = 720;

// Globals
Camera camera;
Car car;
World world;
std::vector<Building> buildings;
bool bulletTime = false;
bool isNight = false;
float nightFactor = 0.0f; // 0=Day, 1=Night

// Light setup
DirectionalLight sun;

// Textures
GLuint t1, t2, t3, t4, t5, t6;

void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
    SCR_WIDTH = width;
    SCR_HEIGHT = height;
}

void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
    if (action == GLFW_PRESS) {
        if (key == GLFW_KEY_ESCAPE) glfwSetWindowShouldClose(window, true);
        if (key == GLFW_KEY_1) camera.mode = CameraMode::SKY;
        if (key == GLFW_KEY_2) camera.mode = CameraMode::CAR;
        if (key == GLFW_KEY_3) camera.mode = CameraMode::GROUND;
        if (key == GLFW_KEY_4) camera.mode = CameraMode::LIGHT;
        if (key == GLFW_KEY_5) camera.mode = CameraMode::HELICOPTER;
        if (key == GLFW_KEY_B) bulletTime = !bulletTime;
        if (key == GLFW_KEY_N) isNight = !isNight;
        if (key == GLFW_KEY_X) {
            car.reset();
            bulletTime = false;
        }
    }
}

void processInput(GLFWwindow *window, float dt)
{
    if (glfwGetKey(window, GLFW_KEY_F) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS) car.accelerate(dt);
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS) car.decelerate(dt);
    if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS) car.turnLeft(dt);
    if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) car.turnRight(dt);

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) {
        if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) {
            for(auto& b: buildings) b.fanSpeed = std::max(0.0f, b.fanSpeed - 100.0f * dt);
        } else {
            for(auto& b: buildings) b.fanSpeed += 100.0f * dt;
        }
    }
    
    if (camera.mode == CameraMode::GROUND) {
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)  camera.groundYaw += 40.0f * dt;
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) camera.groundYaw -= 40.0f * dt;
        if (camera.groundYaw > 30.0f) camera.groundYaw = 30.0f;
        if (camera.groundYaw < -30.0f) camera.groundYaw = -30.0f;
    }
}

bool isColliding(const AABB& ca)
{
    for (const auto& w : world.getWallAABBs()) {
        if (ca.intersects(w)) return true;
    }
    for (const auto& b : buildings) {
        if (ca.intersects(b.getAABB())) return true;
    }
    return false;
}

int main()
{
    if (!glfwInit()) return -1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 4); // Anti-aliasing

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Hierarchical Scene SIM", NULL, NULL);
    if (!window) { glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetKeyCallback(window, key_callback);

    glewExperimental = GL_TRUE;
    glewInit();
    
    // ImGui Init
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    ImGui::StyleColorsDark();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330 core");

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE); // Anti-aliasing

    Shader sceneShader("shaders/scene.vert", "shaders/scene.frag");

    // Generate textures
    t1 = genProceduralTexture("asphalt");
    t2 = genProceduralTexture("concrete");
    t3 = genProceduralTexture("brick");
    t4 = genProceduralTexture("wood");
    t5 = genProceduralTexture("metal");
    t6 = genProceduralTexture("grass");

    world.init(t1, t2, t6);
    car.init(t5);
    
    // Start strictly on track (X=27 midway between 24-30), tangent direction (+Z)
    car.position = glm::vec3(27.0f, 0.4f /*WHEEL_RADIUS*/, 0.0f);
    car.direction = glm::vec3(0.0f, 0.0f, 1.0f);

    // Place buildings safely off the road (World is +/-50 X, +/-40 Z. Road is outer radius 30X, 22Z)
    buildings.push_back(Building(glm::vec3(-5, 0, -5), 8, 12, 8, 0, glm::vec3(1.0, 0.4, 0.4)));      // Center park
    buildings.push_back(Building(glm::vec3(-40, 0, -32), 10, 20, 8, 1, glm::vec3(0.4, 1.0, 0.4)));   // Far Top-Left
    buildings.push_back(Building(glm::vec3( 35, 0, -30), 8, 15, 6, 0, glm::vec3(0.4, 0.4, 1.0)));    // Far Top-Right
    buildings.push_back(Building(glm::vec3(-42, 0,  25), 7, 10, 7, 1, glm::vec3(1.0, 1.0, 0.4)));    // Far Bottom-Left
    buildings.push_back(Building(glm::vec3( 32, 0,  22), 9, 14, 8, 0, glm::vec3(1.0, 0.5, 0.8)));    // Far Bottom-Right
    
    for (auto& b : buildings) b.init();

    float lastTime = glfwGetTime();

    while (!glfwWindowShouldClose(window))
    {
        float currentFrame = glfwGetTime();
        float dt = currentFrame - lastTime;
        lastTime = currentFrame;

        if (bulletTime) dt *= 0.2f; // Original feel

        // Start ImGui frame
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
        
        ImGui::SetNextWindowPos(ImVec2(20, 20), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowBgAlpha(0.7f);
        ImGui::Begin("Controls & Info", nullptr, ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_AlwaysAutoResize);
        ImGui::Text("Camera Modes");
        ImGui::BulletText("1: Sky View");
        ImGui::BulletText("2: Car View");
        ImGui::BulletText("3: Ground View (Building Front)");
        ImGui::BulletText("4: Swinging Light Tracker");
        ImGui::BulletText("5: Helicopter Follow");
        ImGui::Separator();
        ImGui::Text("Car Controls");
        ImGui::BulletText("Up / F: Accelerate");
        ImGui::BulletText("Down / S: Reverse/Brake");
        ImGui::BulletText("Left / Right: Steer");
        ImGui::Separator();
        ImGui::Text("Environment");
        ImGui::BulletText("A / D: Ground Cam Yaw (Mode 3)");
        ImGui::BulletText("N: Toggle Day/Night");
        ImGui::BulletText("B: Bullet Time Toggle");
        ImGui::BulletText("X: Reset State");
        ImGui::End();

        // Speedometer HUD - Stylish Overlay
        ImGui::SetNextWindowPos(ImVec2(SCR_WIDTH - 220, SCR_HEIGHT - 100), ImGuiCond_Always);
        ImGui::SetNextWindowBgAlpha(0.6f);
        ImGui::Begin("Dashboard", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoInputs);
        ImGui::TextColored(ImVec4(0, 1, 1, 1), "SPD: %.1f km/h", std::abs(car.speed) * 3.6f);
        ImGui::ProgressBar(std::abs(car.speed) / 50.0f, ImVec2(180, 15), "");
        ImGui::End();

        // Update Night Factor
        float targetNight = isNight ? 1.0f : 0.0f;
        nightFactor = glm::mix(nightFactor, targetNight, 3.0f * dt); 
        
        processInput(window, dt);
        
        // Predict next position
        glm::vec3 nextPos = car.position + car.direction * car.speed * dt;
        AABB nextBox = car.getAABB(nextPos);
        
        if (!isColliding(nextBox)) {
            car.update(dt);
            car.collided = false;
        } else {
            // Impact! Stop the car's forward/backward speed
            car.speed = 0;
            car.collided = true;
        }

        for(auto& b: buildings) b.update(dt);

        CarState cst = { car.position, car.direction, bulletTime };
        camera.update(cst, dt);

        glClearColor(0.2f * (1.0f - nightFactor), 0.3f * (1.0f - nightFactor), 0.4f * (1.1f - nightFactor), 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        sceneShader.use();
        sceneShader.setFloat("nightFactor", nightFactor);
        
        // Bullet time uniform
        sceneShader.setFloat("bulletTimeFactor", bulletTime ? 1.0f : 0.0f);

        glm::vec3 gAnch = glm::vec3(-35, 3.0f, 0.0f);
        glm::mat4 proj = glm::perspective(glm::radians(45.0f), (float)SCR_WIDTH/(float)SCR_HEIGHT, 0.1f, 1000.0f);
        glm::mat4 view = camera.getViewMatrix(cst, buildings, gAnch);
        
        sceneShader.setMat4("projection", proj);
        sceneShader.setMat4("view", view);
        sceneShader.setVec3("viewPos", camera.getPosition(cst, buildings, gAnch));

        // Sun - Dim and shift to blue at night
        glm::vec3 sunAmb = glm::mix(glm::vec3(0.3f), glm::vec3(0.02f, 0.02f, 0.08f), nightFactor);
        glm::vec3 sunDif = glm::mix(glm::vec3(0.8f), glm::vec3(0.1f, 0.1f, 0.25f), nightFactor);
        
        sceneShader.setVec3("dirLight.direction", sun.direction);
        sceneShader.setVec3("dirLight.ambient", sunAmb);
        sceneShader.setVec3("dirLight.diffuse", sunDif);
        sceneShader.setVec3("dirLight.specular", sun.specular * (1.0f - nightFactor));

        // Moving lights (buildings + headlights)
        int pidx=0;
        auto addPoint = [&](glm::vec3 pos, glm::vec3 dir, float cut, float outCut, glm::vec3 col) {
            std::string base = "pointLights[" + std::to_string(pidx) + "]";
            sceneShader.setVec3(base + ".position", pos);
            sceneShader.setVec3(base + ".direction", dir);
            sceneShader.setFloat(base + ".cutOff", glm::cos(glm::radians(cut)));
            sceneShader.setFloat(base + ".outerCutOff", glm::cos(glm::radians(outCut)));
            sceneShader.setVec3(base + ".color", col);
            sceneShader.setFloat(base + ".constant", 1.0f);
            sceneShader.setFloat(base + ".linear", 0.045f);
            sceneShader.setFloat(base + ".quadratic", 0.0075f);
            pidx++;
        };

        // Only Building 0 has a swinging light - Boost intensity at night
        glm::vec3 buildingLightCol = buildings[0].lightColor * (1.0f + 2.0f * nightFactor);
        addPoint(buildings[0].getSwingLightPos(), buildings[0].getRotationDir(), 25.0f, 35.0f, buildingLightCol);
        
        // Headlights - Substantially brighter at night for visibility
        glm::vec3 headDir = glm::normalize(car.direction + glm::vec3(0, -0.1f, 0));
        glm::vec3 hCol = glm::vec3(0.9f, 0.9f, 0.8f) * (2.0f + 6.0f * nightFactor);
        addPoint(car.headlightL(), headDir, 12.5f, 17.5f, hCol);
        addPoint(car.headlightR(), headDir, 12.5f, 17.5f, hCol);
        sceneShader.setInt("numPointLights", pidx);

        // Draw
        world.draw(sceneShader);
        car.draw(sceneShader);
        for(auto& b: buildings) b.draw(sceneShader, t3, t4);
        
        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwTerminate();
    return 0;
}
