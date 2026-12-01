#include "application/Application.hpp"

#include "core/math/FixedPoint.hpp"
#include "input/InputContext.hpp"
#include "simulation/Components.hpp"

#include <SDL3/SDL.h>

#include <chrono>
#include <cmath>
#include <memory>
#include <stdexcept>
#include <string>

namespace thj::application {

namespace {

constexpr int kWindowWidth = 960;
constexpr int kWindowHeight = 540;

constexpr float kEntitySize = 16.0F;

constexpr auto kStatisticsInterval = std::chrono::seconds{1};

void requireSdlSuccess(bool result, const char *operation) {
    if (!result) {
        throw std::runtime_error(std::string{operation} + ": " + SDL_GetError());
    }
}

} // namespace

void Application::WindowDeleter::operator()(SDL_Window *window) const noexcept {
    if (window != nullptr) {
        SDL_DestroyWindow(window);
    }
}

void Application::RendererDeleter::operator()(SDL_Renderer *renderer) const noexcept {
    if (renderer != nullptr) {
        SDL_DestroyRenderer(renderer);
    }
}

Application::Application(core::Logger &logger) : logger_(logger) {
    logger_.get().info("Initializing The Hollow Japan");

    window_.reset(SDL_CreateWindow("The Hollow Japan", kWindowWidth, kWindowHeight,
                                   SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY));

    if (!window_) {
        throw std::runtime_error(std::string{"SDL_CreateWindow failed: "} + SDL_GetError());
    }

    renderer_.reset(SDL_CreateRenderer(window_.get(), nullptr));

    if (!renderer_) {
        throw std::runtime_error(std::string{"SDL_CreateRenderer failed: "} + SDL_GetError());
    }

    vsyncEnabled_ = SDL_SetRenderVSync(renderer_.get(), 1);

    if (!vsyncEnabled_) {
        logger_.get().warn("VSync unavailable: {}", SDL_GetError());
    }

    const auto windowId = SDL_GetWindowID(window_.get());

    if (windowId == 0) {
        throw std::runtime_error(std::string{"SDL_GetWindowID failed: "} + SDL_GetError());
    }

    const bool initiallyFocused = (SDL_GetWindowFlags(window_.get()) & SDL_WINDOW_INPUT_FOCUS) != 0;

    inputAdapter_ = std::make_unique<platform::SdlInputAdapter>(windowId, initiallyFocused);

    const auto discovered = inputAdapter_->discoverGamepads();

    logger_.get().info("SDL input adapter initialized: "
                       "window={}, focused={}, gamepads={}",
                       windowId, initiallyFocused, discovered);

    if (const auto primary = inputAdapter_->primaryGamepad(); primary.has_value()) {
        logger_.get().info("Primary gamepad: {}", *primary);
    } else {
        logger_.get().info("No primary gamepad connected");
    }

    const char *videoDriver = SDL_GetCurrentVideoDriver();

    const char *rendererName = SDL_GetRendererName(renderer_.get());

    logger_.get().info("Video driver: {}", videoDriver != nullptr ? videoDriver : "unknown");

    logger_.get().info("Renderer: {}", rendererName != nullptr ? rendererName : "unknown");

    logger_.get().info("VSync: {}", vsyncEnabled_);

    logger_.get().info("Simulation frequency: {} Hz", core::kSimulationHz);

    initializePlayer();

    logger_.get().info("Controls: WASD / arrows / left stick, "
                       "Ctrl = sneak, Shift = run, Alt = sprint, "
                       "Q = tactical pause, Escape = exit");

    logger_.get().info("Application initialization completed");
}

int Application::run() {
    logger_.get().info("Entering application main loop");

    auto previousTime = core::MonotonicClock::now();

    while (running_) {
        const auto currentTime = core::MonotonicClock::now();

        const auto elapsed =
            std::chrono::duration_cast<core::Nanoseconds>(currentTime - previousTime);

        previousTime = currentTime;

        processEvents();

        if (!running_) {
            break;
        }

        processGlobalActions();

        if (!running_) {
            break;
        }

        auto simulationElapsed = elapsed;

        if (pauseChanged_) {
            simulationElapsed = core::Nanoseconds::zero();

            pauseChanged_ = false;
        }

        timestep_.beginFrame(simulationElapsed);

        while (timestep_.hasPendingTick()) {
            const auto tick = timestep_.nextTick();

            fixedUpdate(tick);

            timestep_.consumeTick();
        }

        const auto timing = timestep_.endFrame();

        render(timing.interpolationAlpha);

        logFrameTiming(timing, elapsed);

        if (!vsyncEnabled_) {
            SDL_Delay(16);
        }
    }

    logger_.get().info("Application main loop terminated");

    return 0;
}

void Application::processEvents() {
    SDL_Event event{};

    while (SDL_PollEvent(&event)) {
        (void)inputAdapter_->processEvent(event);

        auto &controls = inputAdapter_->inputSystem();

        switch (event.type) {
        case SDL_EVENT_QUIT:
            running_ = false;
            break;

        case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
            if (event.window.windowID == inputAdapter_->windowId()) {
                running_ = false;
            }

            break;

        case SDL_EVENT_WINDOW_RESIZED:
            if (event.window.windowID == inputAdapter_->windowId()) {
                logger_.get().info("Window resized: {}x{}", event.window.data1, event.window.data2);
            }

            break;

        case SDL_EVENT_WINDOW_FOCUS_LOST:
            if (event.window.windowID == inputAdapter_->windowId()) {

                controls.discardTransitions();

                logger_.get().info("Window focus lost");
            }

            break;

        case SDL_EVENT_WINDOW_FOCUS_GAINED:
            if (event.window.windowID == inputAdapter_->windowId()) {
                logger_.get().info("Window focus gained");
            }

            break;

        default:
            break;
        }

        if (!running_) {
            break;
        }

        processGlobalActions();

        if (!running_) {
            break;
        }
    }
}

void Application::processGlobalActions() {
    using input::InputAction;

    auto &controls = inputAdapter_->inputSystem();

    const auto menu = controls.consumeGlobal(InputAction::Menu);

    const auto tacticalPause = controls.consumeGlobal(InputAction::TacticalPause);

    if (menu.pressed) {
        running_ = false;

        return;
    }

    if (tacticalPause.pressed) {
        togglePause();
    }
}

void Application::initializePlayer() {
    using core::FixedPoint;

    using simulation::PlayerControlledComponent;
    using simulation::TransformComponent;
    using simulation::VelocityComponent;

    const auto entity = world_.queueCreate();

    const core::Position2 position{FixedPoint::fromPixels(kWindowWidth / 2 - 8),

                                   FixedPoint::fromPixels(kWindowHeight / 2 - 8)};

    world_.queueEmplace<TransformComponent>(entity, TransformComponent{position, position});

    world_.queueEmplace<VelocityComponent>(entity, VelocityComponent{});

    world_.queueEmplace<PlayerControlledComponent>(entity, PlayerControlledComponent{});

    logger_.get().info("Local player queued at ({}, {})", position.x.floorPixels(),
                       position.y.floorPixels());
}

void Application::fixedUpdate(core::SimulationTick tick) {
    auto &controls = inputAdapter_->inputSystem();

    const auto frame = controls.consume(tick);

    const auto report = world_.step(tick, frame);

    snapRender_ = false;

    if (report.beginBarrier.total() > 0 || report.endBarrier.total() > 0) {
        logger_.get().debug("Simulation tick {}: "
                            "begin commands={}, "
                            "end commands={}, "
                            "alive entities={}",
                            tick.value, report.beginBarrier.total(), report.endBarrier.total(),
                            world_.registry().aliveCount());
    }
}

void Application::render(double alpha) {
    const double renderAlpha = timestep_.isPaused() || snapRender_ ? 1.0 : alpha;

    if (timestep_.isPaused()) {
        requireSdlSuccess(SDL_SetRenderDrawColor(renderer_.get(), 42, 30, 44, 255),
                          "SDL_SetRenderDrawColor failed");
    } else {
        requireSdlSuccess(SDL_SetRenderDrawColor(renderer_.get(), 22, 24, 32, 255),
                          "SDL_SetRenderDrawColor failed");
    }

    requireSdlSuccess(SDL_RenderClear(renderer_.get()), "SDL_RenderClear failed");

    requireSdlSuccess(SDL_SetRenderDrawColor(renderer_.get(), 120, 200, 151, 255),
                      "SDL_SetRenderDrawColor failed");

    (void)world_.registry().each<simulation::TransformComponent>(
        [&](core::EntityHandle, const simulation::TransformComponent &transform) {
            const double x = std::lerp(transform.previousPosition.x.toDouble(),
                                       transform.position.x.toDouble(), renderAlpha);

            const double y = std::lerp(transform.previousPosition.y.toDouble(),
                                       transform.position.y.toDouble(), renderAlpha);

            const SDL_FRect rectangle{static_cast<float>(x), static_cast<float>(y), kEntitySize,
                                      kEntitySize};

            requireSdlSuccess(SDL_RenderFillRect(renderer_.get(), &rectangle),
                              "SDL_RenderFillRect failed");
        });

    requireSdlSuccess(SDL_RenderPresent(renderer_.get()), "SDL_RenderPresent failed");
}

void Application::togglePause() {
    using input::InputContext;

    auto &controls = inputAdapter_->inputSystem();

    const bool paused = !timestep_.isPaused();

    if (paused) {
        if (!controls.pushContext(InputContext::TacticalPause)) {
            throw std::logic_error("Cannot activate tactical pause context");
        }
    } else {
        if (!controls.popContext(InputContext::TacticalPause)) {
            throw std::logic_error("Cannot deactivate tactical pause context");
        }
    }

    controls.discardTransitions();

    timestep_.setPaused(paused);

    pauseChanged_ = true;

    snapRender_ = true;

    logger_.get().info("Simulation {}", paused ? "paused" : "resumed");
}

void Application::logFrameTiming(const core::FrameTiming &timing, core::Nanoseconds elapsed) {
    statsElapsed_ += elapsed;

    ++frameCount_;

    tickCount_ += timing.executedTicks;

    droppedTickCount_ += timing.droppedTicks;

    if (timing.deltaClamped) {
        ++clampedFrameCount_;
    }

    if (timing.droppedTicks > 0) {
        logger_.get().warn("Simulation overload: "
                           "executed={}, dropped={}",
                           timing.executedTicks, timing.droppedTicks);
    }

    if (statsElapsed_ < kStatisticsInterval) {
        return;
    }

    const double seconds = std::chrono::duration<double>(statsElapsed_).count();

    const double fps = static_cast<double>(frameCount_) / seconds;

    const double simulationFrequency = static_cast<double>(tickCount_) / seconds;

    logger_.get().info("Performance: FPS={:.2f}, "
                       "simulation={:.2f} Hz, ticks={}, "
                       "dropped={}, clamped={}, entities={}, "
                       "paused={}, gamepads={}",
                       fps, simulationFrequency, tickCount_, droppedTickCount_, clampedFrameCount_,
                       world_.registry().aliveCount(), timestep_.isPaused(),
                       inputAdapter_->gamepadCount());

    statsElapsed_ = core::Nanoseconds::zero();

    frameCount_ = 0;
    tickCount_ = 0;
    droppedTickCount_ = 0;
    clampedFrameCount_ = 0;
}

} // namespace thj::application