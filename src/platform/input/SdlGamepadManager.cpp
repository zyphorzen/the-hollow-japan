
#include "platform/input/SdlGamepadManager.hpp"

#include "platform/input/SdlInputTranslation.hpp"

#include <algorithm>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

namespace thj::platform {

namespace {

struct SdlMemoryDeleter {
    void operator()(void *memory) const noexcept { SDL_free(memory); }
};

} // namespace

void SdlGamepadManager::GamepadDeleter::operator()(SDL_Gamepad *gamepad) const noexcept {
    if (gamepad != nullptr) {
        SDL_CloseGamepad(gamepad);
    }
}

SdlGamepadManager::SdlGamepadManager(input::InputSystem &input) : input_(input) {

    if (!SDL_InitSubSystem(SDL_INIT_GAMEPAD)) {
        throw std::runtime_error(std::string{"SDL gamepad initialization failed: "} +
                                 SDL_GetError());
    }

    SDL_SetGamepadEventsEnabled(true);
}

SdlGamepadManager::~SdlGamepadManager() noexcept {
    closeAll();

    SDL_QuitSubSystem(SDL_INIT_GAMEPAD);
}

std::size_t SdlGamepadManager::discover() {
    int count = 0;

    std::unique_ptr<SDL_JoystickID, SdlMemoryDeleter> devices{SDL_GetGamepads(&count)};

    if (!devices) {
        throw std::runtime_error(std::string{"SDL gamepad enumeration failed: "} + SDL_GetError());
    }

    auto *ids = devices.get();

    std::sort(ids, ids + count);

    std::size_t opened = 0;

    for (int index = 0; index < count; ++index) {
        if (open(ids[index])) {
            ++opened;
        }
    }

    return opened;
}

bool SdlGamepadManager::open(SDL_JoystickID instanceId) {
    const auto deviceId = translateDeviceId(instanceId);

    if (!deviceId.has_value()) {
        return false;
    }

    if (contains(instanceId)) {
        return false;
    }

    GamepadHandle handle{SDL_OpenGamepad(instanceId)};

    if (!handle) {
        SDL_LogWarn(SDL_LOG_CATEGORY_INPUT, "Cannot open gamepad %u: %s",
                    static_cast<unsigned int>(instanceId), SDL_GetError());

        return false;
    }

    const auto [it, inserted] = gamepads_.try_emplace(instanceId, std::move(handle));

    if (!inserted) {
        return false;
    }

    try {
        if (!input_.connectGamepad(*deviceId)) {
            gamepads_.erase(it);

            return false;
        }
    } catch (...) {

        gamepads_.erase(it);

        throw;
    }

    SDL_Log("Gamepad connected: id=%u", static_cast<unsigned int>(instanceId));

    return true;
}

bool SdlGamepadManager::close(SDL_JoystickID instanceId) noexcept {
    const auto it = gamepads_.find(instanceId);

    if (it == gamepads_.end()) {
        return false;
    }

    const auto deviceId = translateDeviceId(instanceId);

    if (deviceId.has_value()) {

        (void)input_.disconnectGamepad(*deviceId);
    }

    gamepads_.erase(it);

    SDL_Log("Gamepad disconnected: id=%u", static_cast<unsigned int>(instanceId));

    return true;
}

bool SdlGamepadManager::remap(SDL_JoystickID instanceId) noexcept {
    if (!contains(instanceId)) {
        return false;
    }

    const auto deviceId = translateDeviceId(instanceId);

    if (!deviceId.has_value()) {
        return false;
    }

    return input_.resetDevice({input::InputDeviceType::Gamepad, *deviceId});
}

void SdlGamepadManager::closeAll() noexcept {
    while (!gamepads_.empty()) {
        (void)close(gamepads_.begin()->first);
    }
}

bool SdlGamepadManager::contains(SDL_JoystickID instanceId) const noexcept {
    return gamepads_.contains(instanceId);
}

std::size_t SdlGamepadManager::count() const noexcept { return gamepads_.size(); }

std::optional<input::DeviceId> SdlGamepadManager::firstDevice() const noexcept {
    if (gamepads_.empty()) {
        return std::nullopt;
    }

    return translateDeviceId(gamepads_.begin()->first);
}

} // namespace thj::platform
