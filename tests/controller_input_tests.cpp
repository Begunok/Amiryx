// SDL 2.0.14+; run with SDL_VIDEODRIVER=dummy and no physical pads.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../src/platform/controller_input.h"
#include <cassert>
#include <cstdio>

int main() {
    // The hidden dummy window never receives OS focus. Only the fixture
    // enables background delivery to exercise the application focus gate.
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) == 0);
    SDL_Window* window = SDL_CreateWindow("test", 0, 0, 32, 32, SDL_WINDOW_HIDDEN);
    assert(window);
    auto attach = [] {
        const int index = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER,
            SDL_CONTROLLER_AXIS_MAX, SDL_CONTROLLER_BUTTON_MAX, 0);
        assert(index >= 0);
        auto* stick = SDL_JoystickOpen(index);
        assert(stick);
        return stick;
    };
    auto* a = attach();
    AmiryxInput::Controllers pads(window);
    auto drain = [&] {
        SDL_Event e;
        while (SDL_PollEvent(&e)) pads.handle(e);
    };
    auto focus = [&](Uint8 kind, Uint32 id) {
        SDL_Event e{};
        e.type = SDL_WINDOWEVENT;
        e.window.windowID = id;
        e.window.event = kind;
        pads.handle(e);
    };
    const auto id = SDL_GetWindowID(window);
    drain();
    focus(SDL_WINDOWEVENT_FOCUS_GAINED, id);
    assert(pads.size() == 1);
    auto* b = attach();
    drain();
    assert(pads.size() == 2);
    auto set = [&](SDL_Joystick* stick, Sint16 x, Sint16 z) {
        assert(SDL_JoystickSetVirtualAxis(stick, SDL_CONTROLLER_AXIS_LEFTX, x) == 0);
        assert(SDL_JoystickSetVirtualAxis(stick, SDL_CONTROLLER_AXIS_LEFTY, z) == 0);
        SDL_JoystickUpdate();
    };
    set(a, 3000, 3000);
    assert(pads.read().x == 0 && pads.read().z == 0);
    set(a, 16384, 0);
    assert(pads.read().x > .38f && pads.read().x < .40f);
    set(a, -32768, 32767);
    assert(std::abs(pads.read().x + .707107f) < .001f);
    assert(std::abs(pads.read().z - .707107f) < .001f);
    set(a, -32768, 0);
    assert(SDL_JoystickSetVirtualButton(b, SDL_CONTROLLER_BUTTON_A, 1) == 0);
    set(b, 32767, 0);
    assert(pads.read().x == -1 && !pads.read().jump);
    assert(pads.read(1).x == 1 && pads.read(1).jump);
    assert(!pads.read(2).jump);
    Uint8 keys[SDL_NUM_SCANCODES]{};
    keys[SDL_SCANCODE_D] = keys[SDL_SCANCODE_SPACE] = 1;
    assert(pads.gameplay(keys).x == 1 && pads.gameplay(keys).jump);
    focus(SDL_WINDOWEVENT_FOCUS_LOST, id + 1);
    assert(pads.read().x == -1);
    focus(SDL_WINDOWEVENT_FOCUS_LOST, id);
    assert(!pads.gameplay(keys).jump && pads.gameplay(keys).x == 0 && !pads.read(1).jump);
    focus(SDL_WINDOWEVENT_FOCUS_GAINED, id);
    SDL_JoystickClose(a);
    assert(SDL_JoystickDetachVirtual(0) == 0);
    drain();
    assert(pads.size() == 1 && pads.read().jump && pads.read().x == 1);
    SDL_JoystickClose(b);
    assert(SDL_JoystickDetachVirtual(0) == 0);
    drain();
    assert(pads.size() == 0 && pads.read().x == 0 && pads.gameplay(keys).jump);
    pads.close();
    SDL_DestroyWindow(window);
    SDL_Quit();
    std::puts("PASS: SDL virtual pad lifecycle, deadzone, focus, keyboard, reassignment");
}
