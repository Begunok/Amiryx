// SDL 2.0.14+; run with SDL_VIDEODRIVER=dummy and no physical pads.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../src/platform/controller_input.h"
#include <cassert>
#include <cstdio>

int main() {
    SDL_SetMainReady(); // SDL_MAIN_HANDLED on the MinGW console target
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
    auto detach = [](SDL_Joystick* stick) {
        const auto instance = SDL_JoystickInstanceID(stick);
        assert(instance >= 0);
        int index = 0;
        while (index < SDL_NumJoysticks() &&
               SDL_JoystickGetDeviceInstanceID(index) != instance) ++index;
        assert(index < SDL_NumJoysticks() && SDL_JoystickIsVirtual(index));
        SDL_JoystickClose(stick);
        assert(SDL_JoystickDetachVirtual(index) == 0);
    };
    auto* a = attach();
    AmiryxInput::Controllers pads(window);
    auto drain = [&](bool allowClaim = true) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) pads.handle(e, allowClaim);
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
    auto start = [&](SDL_Joystick* stick, bool allowClaim = true) {
        for (Uint8 state : {SDL_PRESSED, SDL_RELEASED}) {
            assert(SDL_JoystickSetVirtualButton(stick, SDL_CONTROLLER_BUTTON_START, state) == 0);
            SDL_JoystickUpdate();
            drain(allowClaim);
        }
    };
    assert(pads.gameplay(keys).x == -1);
    start(b, false); // editor or text input
    assert(pads.gameplay(keys).x == -1);
    start(b);
    assert(pads.gameplay(keys).x == 1 && pads.gameplay(keys).jump);
    assert(pads.read().x == -1 && pads.read(1).x == 1); // slots stay in attachment order
    keys[SDL_SCANCODE_A] = 1;
    assert(pads.gameplay(keys).x == -1 && pads.gameplay(keys).jump);
    keys[SDL_SCANCODE_A] = 0;
    focus(SDL_WINDOWEVENT_FOCUS_LOST, id);
    start(a);
    focus(SDL_WINDOWEVENT_FOCUS_GAINED, id);
    assert(pads.gameplay(keys).x == 1);
    start(a);
    assert(pads.gameplay(keys).x == -1 && !pads.gameplay(keys).jump);
    keys[SDL_SCANCODE_D] = keys[SDL_SCANCODE_SPACE] = 1;
    assert(pads.gameplay(keys).x == 1 && pads.gameplay(keys).jump);
    focus(SDL_WINDOWEVENT_FOCUS_LOST, id + 1);
    assert(pads.read().x == -1);
    focus(SDL_WINDOWEVENT_FOCUS_LOST, id);
    assert(!pads.gameplay(keys).jump && pads.gameplay(keys).x == 0 && !pads.read(1).jump);
    focus(SDL_WINDOWEVENT_FOCUS_GAINED, id);
    detach(a);
    drain();
    assert(pads.size() == 1 && pads.read().jump && pads.read().x == 1);
    detach(b);
    drain();
    assert(pads.size() == 0 && pads.read().x == 0 && pads.gameplay(keys).jump);
    // All four tracked slots fill; a waiting fifth pad joins on unplug.
    keys[SDL_SCANCODE_D] = keys[SDL_SCANCODE_SPACE] = 0;
    auto* first = attach();
    auto* second = attach();
    auto* third = attach();
    auto* fourth = attach();
    auto* waiting = attach();
    drain();
    assert(pads.size() == 4);
    set(waiting, 32767, 0);
    assert(pads.read(3).x == 0 && pads.read(4).x == 0);
    set(first, -32768, 0);
    set(third, 16384, 0);
    start(third);
    assert(pads.gameplay(keys).x > .38f && pads.gameplay(keys).x < .40f);
    detach(second);
    drain();
    assert(pads.size() == 4 && pads.read(3).x == 1);
    assert(pads.gameplay(keys).x > .38f && pads.gameplay(keys).x < .40f);
    detach(third);
    drain();
    assert(pads.gameplay(keys).x == -1); // selected pad unplugged; first remaining pad wins
    detach(waiting);
    detach(first);
    detach(fourth);
    drain();
    assert(pads.size() == 0);
    pads.close();
    SDL_DestroyWindow(window);
    SDL_Quit();
    std::puts("PASS: SDL virtual pad lifecycle, deadzone, focus, keyboard, Start claim, unplug fallback and four-slot rescan");
}
