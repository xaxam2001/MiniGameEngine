#include "MiniGameEngine/Core/Engine.h"

#include <algorithm>
#include <iostream>

#include "MiniGameEngine/Core/EngineContext.h"
#include "MiniGameEngine/Math/GeometrySystem.h"
#include "MiniGameEngine/Time/Timer.h"

namespace mge
{
    bool Engine::Initialize()
    {
#ifdef _DEBUG
        m_DebugName = "Engine";
#endif
        m_Systems.push_back(new GeometrySystem());

        for (auto* system : m_Systems)
        {
            std::cout << "[Engine] Initializing system\n";
            system->Create();
            system->Initialize();
        }

        return true;
    }

    void Engine::DeInitialize()
    {
        for (auto* system : m_Systems)
        {
            system->DeInitialize();
            system->Destroy();
            delete system;
        }
        m_Systems.clear();
    }

    void Engine::Update(const EngineContext& context) const
    {
        double elapsedTime = context.Clock().ElapsedTime;
        elapsedTime = std::min(elapsedTime, 0.1);
        ProcessSystems(elapsedTime);
    }

    void Engine::Render() const
    {
        for (auto* system : m_Systems)
        {
            system->Render();
        }
    }

    void Engine::OnImGuiRender() const
    {
        for (auto* system : m_Systems)
        {
            system->OnImGuiRender();
        }
    }

    void Engine::ProcessSystems(double elapsedTime) const
    {
        const float deltaTime = static_cast<float>(elapsedTime);

        for (auto* system : m_Systems)
        {
            system->accumulatedTime += elapsedTime;
            system->Update(deltaTime);

            int loops = system->maxIterations;

            while (system->accumulatedTime >= system->targetFrameRate && loops > 0)
            {
                system->accumulatedTime -= system->targetFrameRate;
                system->FixedUpdate(static_cast<float>(system->targetFrameRate));
                --loops;
            }
        }
    }
}