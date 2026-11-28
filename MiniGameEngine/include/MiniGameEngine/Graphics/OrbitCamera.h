#pragma once

#include <glm/glm.hpp>

namespace mge
{
    class Input;

    class OrbitCamera
    {
        glm::vec3 m_Target{ 0.0f, 0.0f, 0.0f };
        float m_Distance = 8.0f;
        float m_Yaw = 0.65f;    // radians
        float m_Pitch = 0.45f;  // radians

        float m_FovDeg = 45.0f;
        float m_NearPlane = 0.05f;
        float m_FarPlane = 200.0f;

    public:
        void Update(const Input& input, float deltaTime);
        void Reset();

        glm::vec3 GetPosition() const;
        glm::mat4 GetViewMatrix() const;
        glm::mat4 GetProjectionMatrix(float aspectRatio) const;

        const glm::vec3& GetTarget() const { return m_Target; }
        void SetTarget(const glm::vec3& target) { m_Target = target; }
        void SetDistance(float distance) { m_Distance = distance; }
    };
}