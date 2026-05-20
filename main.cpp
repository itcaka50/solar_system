#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <vector>
#include <cmath>
#include <iostream>

#include "Shader.h"
#include "Mesh.h"
#include "CelestialBody.h"

const float G = 1.0f; 
const unsigned int SCR_WIDTH = 1200;
const unsigned int SCR_HEIGHT = 800;

float cameraRadius = 3000.0f;
float cameraYaw = 0.0f;
float cameraPitch = 0.785f; 
double lastX = SCR_WIDTH / 2.0;
double lastY = SCR_HEIGHT / 2.0;
bool firstMouse = true;
bool isDragging = false;

float timeScale = 1.0f;
float physicsAccumulator = 0.0f;
const float physicsStep = 0.01f;

glm::vec3 cameraTarget = glm::vec3(0.0f);
int focusIndex = 0;
bool trackTarget = true;
int globalKeyCommand = -1;

void ComputeGravity(std::vector<CelestialBody>& bodies) {
    for (auto& b : bodies) b.ResetAcceleration();

    for (size_t i = 0; i < bodies.size(); ++i) {
        for (size_t j = i + 1; j < bodies.size(); ++j) {
            CelestialBody& a = bodies[i];
            CelestialBody& b = bodies[j];

            glm::vec3 dir = b.position - a.position;
            float dist = glm::length(dir);

            if (dist < 0.2f) continue; 

            glm::vec3 forceDir = dir / dist;
            float forceMag = G * (a.mass * b.mass) / (dist * dist);
            glm::vec3 force = forceDir * forceMag;

            a.AddForce(force);
            b.AddForce(-force);
        }
    }
}

void scroll_callback(GLFWwindow* window, double xoffset, double yoffset) {
    if (yoffset > 0) {
        cameraRadius *= 0.85f;
    } else if (yoffset < 0) {
        cameraRadius *= 1.15f;
    }

    if (cameraRadius < 10.0f) cameraRadius = 10.0f;
    if (cameraRadius > 80000.0f) cameraRadius = 80000.0f;
}

void mouse_button_callback(GLFWwindow* window, int button, int action, int mods) {
    if (button == GLFW_MOUSE_BUTTON_LEFT) {
        if (action == GLFW_PRESS) {
            isDragging = true;
            firstMouse = true;
        } else if (action == GLFW_RELEASE) {
            isDragging = false;
        }
    }
}

void cursor_position_callback(GLFWwindow* window, double xpos, double ypos) {
    if (!isDragging) return;

    if (firstMouse) {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos; 
    lastX = xpos;
    lastY = ypos;

    float sensitivity = 0.005f;
    cameraYaw -= xoffset * sensitivity;
    cameraPitch -= yoffset * sensitivity;

    if (cameraPitch > 1.50f) cameraPitch = 1.50f;
    if (cameraPitch < -1.50f) cameraPitch = -1.50f;
}

void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if (action == GLFW_PRESS) {
        if (key == GLFW_KEY_UP) {
            timeScale *= 2.0f;
            if (timeScale > 64.0f) timeScale = 64.0f;
            std::cout << "Скорост на времето: " << timeScale << "x\n";
        }
        else if (key == GLFW_KEY_DOWN) {
            timeScale /= 2.0f;
            if (timeScale < 0.125f) timeScale = 0.125f;
            std::cout << "Скорост на времето: " << timeScale << "x\n";
        }
        else if (key == GLFW_KEY_R) {
            timeScale = 1.0f;
            std::cout << "Скорост на времето нулирана: 1x\n";
        }
        else if ((key >= GLFW_KEY_1 && key <= GLFW_KEY_9) || key == GLFW_KEY_TAB) {
            globalKeyCommand = key;
        }
    }
}

int main() {
    if (!glfwInit()) {
        std::cout << "Failed to initialize GLFW\n";
        return -1;
    }
    
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE); 
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE); 

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Solar System Gravity Engine", NULL, NULL);
    if (!window) {
        std::cout << "Failed to create window\n";
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);

    glfwSetScrollCallback(window, scroll_callback);
    glfwSetMouseButtonCallback(window, mouse_button_callback);
    glfwSetCursorPosCallback(window, cursor_position_callback);
    glfwSetKeyCallback(window, key_callback);

    glewExperimental = GL_TRUE;
    glewInit();
    
    if (!glGenVertexArrays) {
        std::cout << "Critical GLEW error: Core functions failed to load.\n";
        return -1;
    }

    glGetError(); 

    glEnable(GL_DEPTH_TEST);

    Shader planetShader(planetVertexShader, planetFragmentShader);
    Shader lineShader(lineVertexShader, lineFragmentShader);
    Mesh sphereMesh(1.0f, 32, 32);

    std::vector<CelestialBody> system;

    system.emplace_back("Sun", 45.0f, 333000.0f, glm::vec3(0.0f), glm::vec3(0.0f), glm::vec3(1.0f, 0.85f, 0.0f));

    float mercuryDist = 387.0f;
    float mercurySpeed = std::sqrt((G * 333000.0f) / mercuryDist);
    system.emplace_back("Mercury", 5.0f, 0.055f, glm::vec3(mercuryDist, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, mercurySpeed), glm::vec3(0.57f, 0.57f, 0.57f));

    float venusDist = 723.0f;
    float venusSpeed = std::sqrt((G * 333000.0f) / venusDist);
    system.emplace_back("Venus", 11.5f, 0.815f, glm::vec3(venusDist, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, venusSpeed), glm::vec3(0.88f, 0.76f, 0.54f));

    float earthDist = 1000.0f;
    float earthSpeed = std::sqrt((G * 333000.0f) / earthDist); 
    system.emplace_back("Earth", 12.0f, 5000.0f, glm::vec3(earthDist, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, earthSpeed), glm::vec3(0.0f, 0.4f, 1.0f));

    float moonDist = 35.0f; 
    float moonSpeedRelative = std::sqrt((G * 5000.0f) / moonDist); 
    system.emplace_back("Moon", 3.5f, 0.012f, glm::vec3(earthDist + moonDist, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, earthSpeed + moonSpeedRelative), glm::vec3(0.6f, 0.6f, 0.6f));

    float marsDist = 1524.0f;
    float marsSpeed = std::sqrt((G * 333000.0f) / marsDist); 
    system.emplace_back("Mars", 8.0f, 800.0f, glm::vec3(marsDist, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, marsSpeed), glm::vec3(0.9f, 0.2f, 0.1f));

    float phobosDist = 16.0f;
    float phobosSpeed = std::sqrt((G * 800.0f) / phobosDist);
    system.emplace_back("Phobos", 1.2f, 0.005f, glm::vec3(marsDist + phobosDist, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, marsSpeed + phobosSpeed), glm::vec3(0.5f, 0.45f, 0.4f));

    float deimosDist = 26.0f;
    float deimosSpeed = std::sqrt((G * 800.0f) / deimosDist);
    system.emplace_back("Deimos", 0.9f, 0.003f, glm::vec3(marsDist + deimosDist, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, marsSpeed + deimosSpeed), glm::vec3(0.6f, 0.55f, 0.5f));

    float jupiterDist = 5203.0f;
    float jupiterSpeed = std::sqrt((G * 333000.0f) / jupiterDist);
    system.emplace_back("Jupiter", 28.0f, 9000.0f, glm::vec3(jupiterDist, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, jupiterSpeed), glm::vec3(0.83f, 0.67f, 0.53f));

    float amaltheaDist = 45.0f;
    float amaltheaSpeed = std::sqrt((G * 9000.0f) / amaltheaDist);
    system.emplace_back("Amalthea", 1.2f, 0.01f, glm::vec3(jupiterDist + amaltheaDist, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, jupiterSpeed + amaltheaSpeed), glm::vec3(0.7f, 0.5f, 0.4f));

    float ioDist = 60.0f;
    float ioSpeed = std::sqrt((G * 9000.0f) / ioDist);
    system.emplace_back("Io", 2.2f, 0.03f, glm::vec3(jupiterDist + ioDist, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, jupiterSpeed + ioSpeed), glm::vec3(0.9f, 0.8f, 0.3f));

    float europaDist = 80.0f;
    float europaSpeed = std::sqrt((G * 9000.0f) / europaDist);
    system.emplace_back("Europa", 2.0f, 0.025f, glm::vec3(jupiterDist + europaDist, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, jupiterSpeed + europaSpeed), glm::vec3(0.75f, 0.7f, 0.65f));

    float ganymedeDist = 105.0f;
    float ganymedeSpeed = std::sqrt((G * 9000.0f) / ganymedeDist);
    system.emplace_back("Ganymede", 3.0f, 0.05f, glm::vec3(jupiterDist + ganymedeDist, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, jupiterSpeed + ganymedeSpeed), glm::vec3(0.6f, 0.6f, 0.6f));

    float callistoDist = 135.0f;
    float callistoSpeed = std::sqrt((G * 9000.0f) / callistoDist);
    system.emplace_back("Callisto", 2.7f, 0.045f, glm::vec3(jupiterDist + callistoDist, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, jupiterSpeed + callistoSpeed), glm::vec3(0.5f, 0.45f, 0.4f));

    float saturnDist = 9582.0f;
    float saturnSpeed = std::sqrt((G * 333000.0f) / saturnDist);
    system.emplace_back("Saturn", 24.0f, 7500.0f, glm::vec3(saturnDist, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, saturnSpeed), glm::vec3(0.88f, 0.82f, 0.62f));

    float mimasDist = 38.0f;
    float mimasSpeed = std::sqrt((G * 7500.0f) / mimasDist);
    system.emplace_back("Mimas", 1.0f, 0.005f, glm::vec3(saturnDist + mimasDist, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, saturnSpeed + mimasSpeed), glm::vec3(0.55f, 0.55f, 0.55f));

    float enceladusDist = 48.0f;
    float enceladusSpeed = std::sqrt((G * 7500.0f) / enceladusDist);
    system.emplace_back("Enceladus", 1.2f, 0.006f, glm::vec3(saturnDist + enceladusDist, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, saturnSpeed + enceladusSpeed), glm::vec3(0.75f, 0.8f, 0.85f));

    float tethysDist = 58.0f;
    float tethysSpeed = std::sqrt((G * 7500.0f) / tethysDist);
    system.emplace_back("Tethys", 1.4f, 0.008f, glm::vec3(saturnDist + tethysDist, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, saturnSpeed + tethysSpeed), glm::vec3(0.65f, 0.65f, 0.65f));

    float dioneDist = 70.0f;
    float dioneSpeed = std::sqrt((G * 7500.0f) / dioneDist);
    system.emplace_back("Dione", 1.6f, 0.01f, glm::vec3(saturnDist + dioneDist, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, saturnSpeed + dioneSpeed), glm::vec3(0.6f, 0.6f, 0.6f));

    float rheaDist = 85.0f;
    float rheaSpeed = std::sqrt((G * 7500.0f) / rheaDist);
    system.emplace_back("Rhea", 1.9f, 0.015f, glm::vec3(saturnDist + rheaDist, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, saturnSpeed + rheaSpeed), glm::vec3(0.55f, 0.55f, 0.55f));

    float titanDist = 110.0f;
    float titanSpeed = std::sqrt((G * 7500.0f) / titanDist);
    system.emplace_back("Titan", 3.8f, 0.08f, glm::vec3(saturnDist + titanDist, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, saturnSpeed + titanSpeed), glm::vec3(0.85f, 0.75f, 0.45f));

    float hyperionDist = 128.0f;
    float hyperionSpeed = std::sqrt((G * 7500.0f) / hyperionDist);
    system.emplace_back("Hyperion", 0.9f, 0.002f, glm::vec3(saturnDist + hyperionDist, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, saturnSpeed + hyperionSpeed), glm::vec3(0.5f, 0.45f, 0.4f));

    float iapetusDist = 150.0f;
    float iapetusSpeed = std::sqrt((G * 7500.0f) / iapetusDist);
    system.emplace_back("Iapetus", 1.8f, 0.012f, glm::vec3(saturnDist + iapetusDist, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, saturnSpeed + iapetusSpeed), glm::vec3(0.4f, 0.4f, 0.45f));

    float phoebeDist = 175.0f;
    float phoebeSpeed = std::sqrt((G * 7500.0f) / phoebeDist);
    system.emplace_back("Phoebe", 0.8f, 0.001f, glm::vec3(saturnDist + phoebeDist, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, saturnSpeed + phoebeSpeed), glm::vec3(0.3f, 0.3f, 0.3f));

    float uranusDist = 19218.0f;
    float uranusSpeed = std::sqrt((G * 333000.0f) / uranusDist);
    system.emplace_back("Uranus", 16.0f, 4000.0f, glm::vec3(uranusDist, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, uranusSpeed), glm::vec3(0.64f, 0.81f, 0.84f));

    float mirandaDist = 35.0f;
    float mirandaSpeed = std::sqrt((G * 4000.0f) / mirandaDist);
    system.emplace_back("Miranda", 1.0f, 0.004f, glm::vec3(uranusDist + mirandaDist, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, uranusSpeed + mirandaSpeed), glm::vec3(0.6f, 0.6f, 0.6f));

    float arielDist = 46.0f;
    float arielSpeed = std::sqrt((G * 4000.0f) / arielDist);
    system.emplace_back("Ariel", 1.3f, 0.006f, glm::vec3(uranusDist + arielDist, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, uranusSpeed + arielSpeed), glm::vec3(0.7f, 0.7f, 0.7f));

    float umbrielDist = 58.0f;
    float umbrielSpeed = std::sqrt((G * 4000.0f) / umbrielDist);
    system.emplace_back("Umbriel", 1.2f, 0.005f, glm::vec3(uranusDist + umbrielDist, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, uranusSpeed + umbrielSpeed), glm::vec3(0.45f, 0.45f, 0.45f));

    float titaniaDist = 72.0f;
    float titaniaSpeed = std::sqrt((G * 4000.0f) / titaniaDist);
    system.emplace_back("Titania", 1.8f, 0.01f, glm::vec3(uranusDist + titaniaDist, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, uranusSpeed + titaniaSpeed), glm::vec3(0.65f, 0.65f, 0.7f));

    float oberonDist = 88.0f;
    float oberonSpeed = std::sqrt((G * 4000.0f) / oberonDist);
    system.emplace_back("Oberon", 1.7f, 0.009f, glm::vec3(uranusDist + oberonDist, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, uranusSpeed + oberonSpeed), glm::vec3(0.55f, 0.55f, 0.6f));

    float neptuneDist = 30047.0f;
    float neptuneSpeed = std::sqrt((G * 333000.0f) / neptuneDist);
    system.emplace_back("Neptune", 15.5f, 4500.0f, glm::vec3(neptuneDist, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, neptuneSpeed), glm::vec3(0.24f, 0.44f, 0.73f));

    float tritonDist = 42.0f;
    float tritonSpeed = std::sqrt((G * 4500.0f) / tritonDist);
    system.emplace_back("Triton", 2.2f, 0.02f, glm::vec3(neptuneDist + tritonDist, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, neptuneSpeed + tritonSpeed), glm::vec3(0.7f, 0.75f, 0.75f));

    float nereidDist = 110.0f;
    float nereidSpeed = std::sqrt((G * 4500.0f) / nereidDist);
    system.emplace_back("Nereid", 0.9f, 0.002f, glm::vec3(neptuneDist + nereidDist, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, neptuneSpeed + nereidSpeed), glm::vec3(0.5f, 0.55f, 0.5f));

    float lastTime = 0.0f;

    while (!glfwWindowShouldClose(window)) {
        float currTime = (float)glfwGetTime();
        float dt = currTime - lastTime;
        lastTime = currTime;

        if (dt > 0.1f) dt = 0.1f; 

        if (globalKeyCommand != -1) {
            if (globalKeyCommand >= GLFW_KEY_1 && globalKeyCommand <= GLFW_KEY_9) {
                int num = globalKeyCommand - GLFW_KEY_1;
                std::string names[] = {"Sun", "Mercury", "Venus", "Earth", "Mars", "Jupiter", "Saturn", "Uranus", "Neptune"};
                if (num < 9) {
                    for (size_t i = 0; i < system.size(); ++i) {
                        if (system[i].name == names[num]) {
                            focusIndex = i;
                            trackTarget = true;
                            std::cout << "Фокус върху: " << system[i].name << "\n";
                            break;
                        }
                    }
                }
            }
            else if (globalKeyCommand == GLFW_KEY_TAB) {
                focusIndex = (focusIndex + 1) % system.size();
                trackTarget = true;
                std::cout << "Фокус върху: " << system[focusIndex].name << "\n";
            }
            globalKeyCommand = -1;
        }

        if (trackTarget) {
            cameraTarget = system[focusIndex].position;
        }

        float camX = cameraRadius * cos(cameraPitch) * sin(cameraYaw);
        float camY = cameraRadius * sin(cameraPitch);
        float camZ = cameraRadius * cos(cameraPitch) * cos(cameraYaw);
        glm::vec3 cameraPos = cameraTarget + glm::vec3(camX, camY, camZ);

        glm::vec3 forward = glm::normalize(cameraTarget - cameraPos);
        glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3(0.0f, 1.0f, 0.0f)));
        glm::vec3 flatForward = glm::normalize(glm::vec3(forward.x, 0.0f, forward.z));

        float panSpeed = cameraRadius * 1.0f * dt;
        bool moved = false;
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) { cameraTarget += flatForward * panSpeed; moved = true; }
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) { cameraTarget -= flatForward * panSpeed; moved = true; }
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) { cameraTarget -= right * panSpeed; moved = true; }
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) { cameraTarget += right * panSpeed; moved = true; }
        
        if (moved && trackTarget) {
            trackTarget = false;
            std::cout << "Камерата премина в режим Свободно Летене (Freecam)!\n";
        }

        physicsAccumulator += dt * timeScale;
        int substeps = 0;
        while (physicsAccumulator >= physicsStep && substeps < 100) {
            ComputeGravity(system);
            for (auto& b : system) b.UpdatePhysics(physicsStep);
            physicsAccumulator -= physicsStep;
            substeps++;
        }

        glClearColor(0.03f, 0.03f, 0.05f, 1.0f); 
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glm::mat4 projection = glm::perspective(glm::radians(45.0f), (float)SCR_WIDTH / SCR_HEIGHT, 0.1f, 80000.0f);

        camX = cameraRadius * cos(cameraPitch) * sin(cameraYaw);
        camY = cameraRadius * sin(cameraPitch);
        camZ = cameraRadius * cos(cameraPitch) * cos(cameraYaw);
        glm::mat4 view = glm::lookAt(cameraTarget + glm::vec3(camX, camY, camZ), cameraTarget, glm::vec3(0.0f, 1.0f, 0.0f));

        lineShader.Use();
        lineShader.SetMat4("view", view);
        lineShader.SetMat4("projection", projection);
        for (const auto& b : system) b.DrawTrail(lineShader);

        planetShader.Use();
        planetShader.SetMat4("view", view);
        planetShader.SetMat4("projection", projection);
        planetShader.SetVec3("lightPos", system[0].position); 
        
        for (const auto& b : system) b.Draw(planetShader, sphereMesh);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}