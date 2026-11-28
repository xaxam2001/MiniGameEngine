#include "MiniGameEngine/Core/Application.h"

#include <iostream>
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#include "MiniGameEngine/Core/Utils.h"

namespace mge
{
    EngineContext& Application::CreateContext()
    {
        Clock* clock = new Clock;
        Input* input = new Input;
        Renderer* renderer = new Renderer;
        Engine* engine = new Engine;

        static EngineContext context(*clock, *input, *renderer, *engine);
        EngineContext::Instance = &context;
        return context;
    }

    bool Application::Create()
    {
        m_cores.reserve(4);
        m_cores.emplace_back(&m_context.clock);
        m_cores.emplace_back(&m_context.input);
        m_cores.emplace_back(&m_context.renderer);
        m_cores.emplace_back(&m_context.engine);
        return true;
    }

    void Application::Destroy()
    {
        for (auto* core : make_reverse(m_cores))
        {
#ifdef _DEBUG
            std::cout << "destroying core " << core->DebugName().c_str() << "\n";
#endif
            delete core;
        }

        m_cores.clear();
        m_cores.shrink_to_fit();
    }

    bool Application::Initialize()
    {
        if (!glfwInit())
        {
            std::cerr << "Failed to initialize GLFW\n";
            return false;
        }

        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
        glfwWindowHint(GLFW_SAMPLES, 4);

        m_window = glfwCreateWindow(1280, 720, "MiniGameEngine - 3D Geometry", nullptr, nullptr);
        if (!m_window)
        {
            std::cerr << "Failed to create GLFW window\n";
            glfwTerminate();
            return false;
        }

        glfwMakeContextCurrent(m_window);
        glfwSwapInterval(1);

        glewExperimental = GL_TRUE;
        if (glewInit() != GLEW_OK)
        {
            std::cerr << "Failed to initialize GLEW\n";
            return false;
        }

        std::cout << "OpenGL version: " << glGetString(GL_VERSION) << '\n';

        // Register window pointers BEFORE ImGui so ImGui chains Input's scroll callback
        m_context.input.SetWindow(m_window);
        m_context.renderer.SetWindow(m_window);

        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGui::StyleColorsDark();
        ImGui_ImplGlfw_InitForOpenGL(m_window, true);
        ImGui_ImplOpenGL3_Init("#version 330");
        m_bImGuiInitialized = true;

        bool bAllOk = true;
        for (auto* core : m_cores)
        {
#ifdef _DEBUG
            std::cout << "initializing core " << core->DebugName().c_str() << "\n";
#endif
            bAllOk &= core->Initialize();
        }

        return bAllOk;
    }

    void Application::DeInitialize()
    {
        for (auto* core : make_reverse(m_cores))
        {
            core->DeInitialize();
        }

        if (m_bImGuiInitialized)
        {
            ImGui_ImplOpenGL3_Shutdown();
            ImGui_ImplGlfw_Shutdown();
            ImGui::DestroyContext();
            m_bImGuiInitialized = false;
        }

        if (m_window)
        {
            glfwDestroyWindow(m_window);
            m_window = nullptr;
        }
        glfwTerminate();
    }

    void Application::Update() const
    {
        m_context.Clock().Update();
        m_context.Input().Update();
        m_context.Renderer().Update(m_context.Input(), static_cast<float>(m_context.Clock().ElapsedTime));
        m_context.Engine().Update(m_context);
    }

    void Application::Run()
    {
        bool bInitOk = Create();
        if (bInitOk) bInitOk &= Initialize();

        m_bQuitApp = !bInitOk;

        while (!m_bQuitApp)
        {
            glfwPollEvents();

            ImGui_ImplOpenGL3_NewFrame();
            ImGui_ImplGlfw_NewFrame();
            ImGui::NewFrame();

            Update();

            m_context.Renderer().BeginFrame();
            m_context.Engine().Render();
            m_context.Engine().OnImGuiRender();

            ImGui::Render();
            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

            glfwSwapBuffers(m_window);

            m_bQuitApp = m_context.Input().IsQuitButtonPressed();
            m_frameIndex++;
        }

        DeInitialize();
        Destroy();
    }
}