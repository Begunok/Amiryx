#pragma once
#include <SDL.h>
#include <array>
#include <cmath>
#include <cstddef>

namespace AmiryxInput {
struct Movement {
    float x = 0, z = 0;
    bool jump = false;
};

// SDL's built-in, offline controller mappings only. First attached pad owns
// the single gameplay player; remaining pads move up on unplug.
class Controllers {
    struct Pad {
        SDL_GameController* handle = nullptr;
        SDL_JoystickID id = -1;
    };
    std::array<Pad, 4> pads{};
    std::size_t count = 0;
    Uint32 windowId;
    bool focused;

    void add(int index) {
        if (count == pads.size() || index < 0 || !SDL_IsGameController(index)) return;
        auto* device = SDL_GameControllerOpen(index);
        if (!device) return;
        const auto id = SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(device));
        bool duplicate = false;
        for (const auto& pad : pads) duplicate |= pad.id == id;
        if (id < 0 || duplicate) SDL_GameControllerClose(device);
        else pads[count++] = {device, id};
    }

    void scan() {
        const int devices = SDL_NumJoysticks();
        for (int i = 0; i < devices && count < pads.size(); ++i) add(i);
    }

    static float axis(Sint16 value) {
        return value / (value < 0 ? 32768.f : 32767.f);
    }

public:
    explicit Controllers(SDL_Window* window)
        : windowId(SDL_GetWindowID(window)), focused(SDL_GetKeyboardFocus() == window) {
        scan();
    }
    Controllers(const Controllers&) = delete;
    Controllers& operator=(const Controllers&) = delete;
    ~Controllers() { close(); }

    void close() {
        while (count) {
            SDL_GameControllerClose(pads[--count].handle);
            pads[count] = {};
        }
    }

    void handle(const SDL_Event& event) {
        if (event.type == SDL_WINDOWEVENT && event.window.windowID == windowId) {
            if (event.window.event == SDL_WINDOWEVENT_FOCUS_LOST) focused = false;
            if (event.window.event == SDL_WINDOWEVENT_FOCUS_GAINED) focused = true;
        } else if (event.type == SDL_CONTROLLERDEVICEADDED) {
            add(event.cdevice.which); // device index, not instance ID
        } else if (event.type == SDL_CONTROLLERDEVICEREMOVED) {
            for (std::size_t i = 0; i < count; ++i) {
                if (pads[i].id != event.cdevice.which) continue;
                SDL_GameControllerClose(pads[i].handle);
                for (++i; i < count; ++i) pads[i - 1] = pads[i];
                pads[--count] = {};
                scan();
                break;
            }
        }
    }

    std::size_t size() const { return count; }
    Movement read(std::size_t slot = 0) const {
        if (!focused || slot >= count) return {};
        auto* pad = pads[slot].handle;
        if (!SDL_GameControllerGetAttached(pad)) return {};
        float x = axis(SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTX));
        float z = axis(SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTY));
        const float radius = std::sqrt(x*x + z*z);
        constexpr float deadzone = 0.18f;
        const float scale = radius <= deadzone ? 0.f :
            ((radius > 1.f ? 1.f : radius) - deadzone) / ((1.f - deadzone) * radius);
        return {x * scale, z * scale, SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_A) != 0};
    }

    Movement gameplay(const Uint8* keys) const {
        Movement result = read();
        if (!focused) return {};
        if (keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_D])
            result.x = float(keys[SDL_SCANCODE_D]) - float(keys[SDL_SCANCODE_A]);
        if (keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_S])
            result.z = float(keys[SDL_SCANCODE_S]) - float(keys[SDL_SCANCODE_W]);
        result.jump |= keys[SDL_SCANCODE_SPACE] != 0;
        return result;
    }
};
}
