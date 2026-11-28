#include "MiniGameEngine/Input/Input.h"

#include <iostream>
#include <GLFW/glfw3.h>
#include <imgui.h>

namespace mge
{
    Input* Input::s_ActiveInput = nullptr;

    void Input::ScrollCallback(GLFWwindow* /*window*/, double /*xOffset*/, double yOffset)
    {
        if (s_ActiveInput)
        {
            s_ActiveInput->m_PendingScrollDelta += static_cast<float>(yOffset);
        }
    }

    void Input::SetWindow(GLFWwindow* window)
    {
        m_Window = window;
        s_ActiveInput = this;
        if (m_Window)
        {
            // Registered before ImGui init so ImGui automatically chains this callback
            glfwSetScrollCallback(m_Window, ScrollCallback);
        }
    }

    bool Input::Initialize()
    {
#ifdef _DEBUG
        m_DebugName = "Input";
#endif
        m_FirstMouse = true;
        return true;
    }

    void Input::DeInitialize()
    {
        if (s_ActiveInput == this)
            s_ActiveInput = nullptr;
    }

    void Input::Update()
    {
        if (!m_Window)
        {
            bIsQuitButtonPressed = false;
            return;
        }

        m_PreviousKeys = m_CurrentKeys;
        for (int key = GLFW_KEY_SPACE; key <= GLFW_KEY_LAST && key < MAX_KEYS; ++key)
        {
            m_CurrentKeys[key] = (glfwGetKey(m_Window, key) == GLFW_PRESS);
        }

        m_PreviousMouse = m_CurrentMouse;
        for (int btn = 0; btn <= GLFW_MOUSE_BUTTON_LAST && btn < MAX_MOUSE_BUTTONS; ++btn)
        {
            m_CurrentMouse[btn] = (glfwGetMouseButton(m_Window, btn) == GLFW_PRESS);
        }

        double xpos = 0.0, ypos = 0.0;
        glfwGetCursorPos(m_Window, &xpos, &ypos);
        glm::vec2 currentPos(static_cast<float>(xpos), static_cast<float>(ypos));

        if (m_FirstMouse)
        {
            m_MousePos = currentPos;
            m_MouseDelta = glm::vec2(0.0f);
            m_FirstMouse = false;
        }
        else
        {
            m_MouseDelta = currentPos - m_MousePos;
            m_MousePos = currentPos;
        }

        m_ScrollDelta = m_PendingScrollDelta;
        m_PendingScrollDelta = 0.0f;

        bIsQuitButtonPressed = IsQuitButtonPressed();
    }

    bool Input::IsQuitButtonPressed() const
    {
        if (!m_Window)
        {
            std::cerr << "[Input] current window not specified.\n";
            return false;
        }

        if (glfwWindowShouldClose(m_Window))
            return true;

        if (!IsKeyboardCapturedByUI() && glfwGetKey(m_Window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            return true;

        return false;
    }

    bool Input::IsKeyDown(int glfwKey) const
    {
        if (glfwKey < 0 || glfwKey >= MAX_KEYS) return false;
        return m_CurrentKeys[glfwKey];
    }

    bool Input::IsKeyJustPressed(int glfwKey) const
    {
        if (glfwKey < 0 || glfwKey >= MAX_KEYS) return false;
        return m_CurrentKeys[glfwKey] && !m_PreviousKeys[glfwKey];
    }

    bool Input::IsMouseDown(int glfwButton) const
    {
        if (glfwButton < 0 || glfwButton >= MAX_MOUSE_BUTTONS) return false;
        return m_CurrentMouse[glfwButton];
    }

    bool Input::IsMouseJustPressed(int glfwButton) const
    {
        if (glfwButton < 0 || glfwButton >= MAX_MOUSE_BUTTONS) return false;
        return m_CurrentMouse[glfwButton] && !m_PreviousMouse[glfwButton];
    }

    bool Input::IsMouseCapturedByUI() const
    {
        return ImGui::GetCurrentContext() != nullptr && ImGui::GetIO().WantCaptureMouse;
    }

    bool Input::IsKeyboardCapturedByUI() const
    {
        return ImGui::GetCurrentContext() != nullptr && ImGui::GetIO().WantCaptureKeyboard;
    }
}