#pragma once

#include "core/logging/Logger.hpp"
#include "core/time/FixedTimestep.hpp"
#include "platform/SdlContext.hpp"
#include "platform/input/SdlInputAdapter.hpp"
#include "simulation/SimulationWorld.hpp"

#include <SDL3/SDL.h>

#include <memory>

namespace thj::application {

class Application final {
  public:
    explicit Application(core::Logger &logger);

    ~Application() = default;

    Application(const Application &) = delete;

    Application &operator=(const Application &) = delete;

    Application(Application &&) = delete;

    Application &operator=(Application &&) = delete;

    int run();

  private:
    struct WindowDeleter {
        void operator()(SDL_Window *window) const noexcept;
    };

    struct RendererDeleter {
        void operator()(SDL_Renderer *renderer) const noexcept;
    };

    using WindowHandle = std::unique_ptr<SDL_Window, WindowDeleter>;

    using RendererHandle = std::unique_ptr<SDL_Renderer, RendererDeleter>;

    void processEvents();

    void processGlobalActions();

    void initializePlayer();

    void fixedUpdate(core::SimulationTick tick);

    void render(double alpha);

    void togglePause();

    void logFrameTiming(const core::FrameTiming &timing, core::Nanoseconds elapsed);

    core::Logger &logger_;

    platform::SdlContext sdlContext_;

    WindowHandle window_;

    RendererHandle renderer_;

    std::unique_ptr<platform::SdlInputAdapter> inputAdapter_;

    core::FixedTimestep timestep_;

    simulation::SimulationWorld world_;

    bool running_{true};

    bool vsyncEnabled_{false};

    bool pauseChanged_{false};

    bool snapRender_{true};

    core::Nanoseconds statsElapsed_{};

    core::u64 frameCount_{};

    core::u64 tickCount_{};

    core::u64 droppedTickCount_{};

    core::u64 clampedFrameCount_{};
};

} // namespace thj::application