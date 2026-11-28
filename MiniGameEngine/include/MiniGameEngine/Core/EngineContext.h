#pragma once

namespace mge
{
    class Clock;
    class Input;
    class Renderer;
    class Engine;

    struct EngineContext
    {
        Clock& clock;
        Input& input;
        Renderer& renderer;
        Engine& engine;

        static EngineContext* Instance;

        EngineContext(Clock& c, Input& i, Renderer& r, Engine& e)
            : clock(c), input(i), renderer(r), engine(e) {}
        ~EngineContext() = default;

        Clock& Clock() const { return clock; }
        Input& Input() const { return input; }
        Renderer& Renderer() const { return renderer; }
        Engine& Engine() const { return engine; }
    };
}