#pragma once
#include <vector>

#include "MiniGameEngine/Core/BaseSystem.h"
#include "MiniGameEngine/Core/InfraStructure.h"

namespace mge
{
    struct EngineContext;

    class Engine : public InfraStructure
    {
        std::vector<BaseSystem*> m_Systems;

        void ProcessSystems(double elapsedTime) const;

    public:
        bool Initialize() final;
        void DeInitialize() final;

        void Update(const EngineContext& context) const;
        void Render() const;
        void OnImGuiRender() const;
    };
}