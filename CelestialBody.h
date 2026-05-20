#ifndef CELESTIAL_BODY_H
#define CELESTIAL_BODY_H

#include <GL/glew.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <vector>
#include <string>
#include <utility>
#include "Shader.h"
#include "Mesh.h"

class CelestialBody {
public:
    std::string name;
    float radius;
    float mass;
    glm::vec3 position;
    glm::vec3 velocity;
    glm::vec3 acceleration;
    glm::vec3 color;

    std::vector<glm::vec3> trajectory;
    unsigned int maxPoints = 3000;
    unsigned int trailVAO = 0, trailVBO = 0;
    float timeTracker = 0.0f;
    float recordInterval = 0.02f;

    CelestialBody(std::string name, float radius, float mass, glm::vec3 pos, glm::vec3 vel, glm::vec3 col)
        : name(name), radius(radius), mass(mass), position(pos), velocity(vel), acceleration(0.0f), color(col)
    {
        glGenVertexArrays(1, &trailVAO);
        glGenBuffers(1, &trailVBO);

        glBindVertexArray(trailVAO);
        glBindBuffer(GL_ARRAY_BUFFER, trailVBO);
        glBufferData(GL_ARRAY_BUFFER, maxPoints * sizeof(glm::vec3), nullptr, GL_DYNAMIC_DRAW);
        
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0);
        glBindVertexArray(0);
    }

    ~CelestialBody() {
        if (trailVAO != 0) glDeleteVertexArrays(1, &trailVAO);
        if (trailVBO != 0) glDeleteBuffers(1, &trailVBO);
    }

    CelestialBody(const CelestialBody&) = delete;
    CelestialBody& operator=(const CelestialBody&) = delete;

    CelestialBody(CelestialBody&& other) noexcept 
        : name(std::move(other.name)), radius(other.radius), mass(other.mass),
          position(other.position), velocity(other.velocity), acceleration(other.acceleration),
          color(other.color), trajectory(std::move(other.trajectory)), maxPoints(other.maxPoints),
          trailVAO(other.trailVAO), trailVBO(other.trailVBO), timeTracker(other.timeTracker),
          recordInterval(other.recordInterval)
    {
        other.trailVAO = 0;
        other.trailVBO = 0;
    }

    CelestialBody& operator=(CelestialBody&& other) noexcept {
        if (this != &other) {
            if (trailVAO != 0) glDeleteVertexArrays(1, &trailVAO);
            if (trailVBO != 0) glDeleteBuffers(1, &trailVBO);

            name = std::move(other.name);
            radius = other.radius;
            mass = other.mass;
            position = other.position;
            velocity = other.velocity;
            acceleration = other.acceleration;
            color = other.color;
            trajectory = std::move(other.trajectory);
            maxPoints = other.maxPoints;
            trailVAO = other.trailVAO;
            trailVBO = other.trailVBO;
            timeTracker = other.timeTracker;
            recordInterval = other.recordInterval;

            other.trailVAO = 0;
            other.trailVBO = 0;
        }
        return *this;
    }

    void ResetAcceleration() {
        acceleration = glm::vec3(0.0f);
    }

    void AddForce(glm::vec3 force) {
        if (mass > 0.0f) {
            acceleration += force / mass;
        }
    }

    void UpdatePhysics(float dt) {
        velocity += acceleration * dt;
        position += velocity * dt;

        timeTracker += dt;
        if (timeTracker >= recordInterval) {
            timeTracker = 0.0f;
            trajectory.push_back(position);

            if (trajectory.size() > maxPoints) {
                trajectory.erase(trajectory.begin());
            }

            glBindBuffer(GL_ARRAY_BUFFER, trailVBO);
            glBufferSubData(GL_ARRAY_BUFFER, 0, trajectory.size() * sizeof(glm::vec3), trajectory.data());
        }
    }

    void DrawTrail(const Shader& lineShader) const {
        if (trajectory.size() < 2) {
            return;
        }
        lineShader.Use();
        lineShader.SetVec3("color", color * 0.6f);

        glBindVertexArray(trailVAO);
        glDrawArrays(GL_LINE_STRIP, 0, static_cast<GLsizei>(trajectory.size()));
        glBindVertexArray(0);
    }

    void Draw(const Shader& planetShader, const Mesh& sphereMesh) const {
        planetShader.Use();
        glm::mat4 model = glm::translate(glm::mat4(1.0f), position);
        model = glm::scale(model, glm::vec3(radius));
        
        planetShader.SetMat4("model", model);
        planetShader.SetVec3("objectColor", color);
        sphereMesh.Draw();
    }
};

#endif