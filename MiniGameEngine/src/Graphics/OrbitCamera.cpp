#include "MiniGameEngine/Graphics/OrbitCamera.h"

#include <algorithm>
#include <cmath>
#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>

#include "MiniGameEngine/Input/Input.h"

namespace mge
{
    void OrbitCamera::Reset()
    {
        m_Target = glm::vec3(0.0f);
        m_Distance = 8.0f;
        m_Yaw = 0.65f;
        m_Pitch = 0.45f;
    }

    void OrbitCamera::Update(const Input& input, float /*deltaTime*/)
    {
        if (!input.IsKeyboardCapturedByUI() && input.IsKeyJustPressed(GLFW_KEY_R))
        {
            Reset();
        }

        if (input.IsMouseCapturedByUI())
            return;

        const glm::vec2 delta = input.GetMouseDelta();

        // Orbit with left mouse button
        if (input.IsMouseDown(GLFW_MOUSE_BUTTON_LEFT))
        {
            constexpr float orbitSpeed = 0.006f;
            m_Yaw -= delta.x * orbitSpeed;
            m_Pitch += delta.y * orbitSpeed;
            m_Pitch = std::max(-1.52f, std::min(m_Pitch, 1.52f));
        }

        // Pan with right or middle mouse button
        if (input.IsMouseDown(GLFW_MOUSE_BUTTON_RIGHT) || input.IsMouseDown(GLFW_MOUSE_BUTTON_MIDDLE))
        {
            glm::vec3 pos = GetPosition();
            glm::vec3 forward = glm::normalize(m_Target - pos);
            glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3(0.0f, 1.0f, 0.0f)));
            glm::vec3 up = glm::normalize(glm::cross(right, forward));

            float panSpeed = m_Distance * 0.0015f;
            m_Target -= right * (delta.x * panSpeed);
            m_Target += up * (delta.y * panSpeed);
        }

        // Zoom with scroll wheel
        const float scroll = input.GetScrollDelta();
        if (std::abs(scroll) > 0.0001f)
        {
            m_Distance *= std::pow(0.9f, scroll);
            m_Distance = std::max(0.5f, std::min(m_Distance, 80.0f));
        }
    }

    glm::vec3 OrbitCamera::GetPosition() const
    {
        float cosPitch = std::cos(m_Pitch);
        glm::vec3 offset(
            m_Distance * cosPitch * std::sin(m_Yaw),
            m_Distance * std::sin(m_Pitch),
            m_Distance * cosPitch * std::cos(m_Yaw)
        );
        return m_Target + offset;
    }

    glm::mat4 OrbitCamera::GetViewMatrix() const
    {
        return glm::lookAt(GetPosition(), m_Target, glm::vec3(0.0f, 1.0f, 0.0f));
    }

    glm::mat4 OrbitCamera::GetProjectionMatrix(float aspectRatio) const
    {
        if (aspectRatio <= 0.0001f) aspectRatio = 16.0f / 9.0f;
        return glm::perspective(glm::radians(m_FovDeg), aspectRatio, m_NearPlane, m_FarPlane);
    }
}