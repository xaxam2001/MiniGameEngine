#pragma once

#include <array>
#include <glm/vec2.hpp>

#include "MiniGameEngine/Core/InfraStructure.h"

struct GLFWwindow;

namespace mge
{
    class Input : public InfraStructure
    {
        static constexpr int MAX_KEYS = 350;
        static constexpr int MAX_MOUSE_BUTTONS = 8;

        GLFWwindow* m_Window = nullptr;
        bool bIsQuitButtonPressed = false;

        std::array<bool, MAX_KEYS> m_CurrentKeys{};
        std::array<bool, MAX_KEYS> m_PreviousKeys{};

        std::array<bool, MAX_MOUSE_BUTTONS> m_CurrentMouse{};
        std::array<bool, MAX_MOUSE_BUTTONS> m_PreviousMouse{};

        glm::vec2 m_MousePos{ 0.0f, 0.0f };
        glm::vec2 m_MouseDelta{ 0.0f, 0.0f };
        bool m_FirstMouse = true;

        float m_ScrollDelta = 0.0f;
        float m_PendingScrollDelta = 0.0f;

        static Input* s_ActiveInput;
        static void ScrollCallback(GLFWwindow* window, double xOffset, double yOffset);

    public:
        void SetWindow(GLFWwindow* window);

        bool Initialize() final;
        void DeInitialize() final;
        void Update();

        bool IsQuitButtonPressed() const;

        bool IsKeyDown(int glfwKey) const;
        bool IsKeyJustPressed(int glfwKey) const;

        bool IsMouseDown(int glfwButton) const;
        bool IsMouseJustPressed(int glfwButton) const;

        glm::vec2 GetMousePos() const { return m_MousePos; }
        glm::vec2 GetMouseDelta() const { return m_MouseDelta; }
        float GetScrollDelta() const { return m_ScrollDelta; }

        bool IsMouseCapturedByUI() const;
        bool IsKeyboardCapturedByUI() const;
    };
}