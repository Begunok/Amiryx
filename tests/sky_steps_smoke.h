#pragma once
// Drives only the test player's input. Never change the scene, score, Lua or HUD.
struct SkyStepsSmoke {
    bool Enabled = TestEnvironment("AMIRYX_SKY_COURSE") != nullptr, Passed = false;
    enum Phase { Spawn, Fall, Respawn, Jump, Restart } Step = Spawn;
    std::array<Uint8, SDL_NUM_SCANCODES> Keys{};
    int Frames = 0, Pad = 0;
    bool Fell = false, Rose = false, Descended = false;
    float LastZ = 6.f;

    const Uint8* Input(AmiryxInput::Controllers& pads, SDL_Window* window) const {
        // Headless SDL and hosted desktops do not guarantee OS window focus.
        // Feed a focused-window event and scan codes through the real mapping.
        SDL_Event focus{};
        focus.type = SDL_WINDOWEVENT;
        focus.window.windowID = SDL_GetWindowID(window);
        focus.window.event = SDL_WINDOWEVENT_FOCUS_GAINED;
        pads.handle(focus);
        return Keys.data();
    }

    void NextJump() {
        Step = Jump;
        ++Pad;
        Rose = Descended = false;
        Keys[SDL_SCANCODE_W] = Keys[SDL_SCANCODE_SPACE] = 1;
    }

    void Check(bool& done) {
        auto fail = [&](const char* why) {
            std::cerr << "FAIL: Sky Steps " << why << " (frame " << Frames
                      << ", pad " << Pad << ")\n";
            done = true;
        };
        if (++Frames > 800 || !g_PlayerMode || !g_PhysicsRunning || !g_SimulationRunning ||
            g_DebugPaused || !g_Game.DefaultHUD || g_Game.Title != "Sky Steps" ||
            VirtualAssets().size() != 1 || !VirtualAssets().count("/__lunoryx_bundle__/project.lunoryx"))
            return fail("not running the standalone tutorial or frame budget exceeded");
        const auto player = std::find_if(g_Objects.begin(), g_Objects.end(),
            [](const GameObject& o) { return o.Character && o.Name == "Player"; });
        if (player == g_Objects.end() || !player->Dynamic || player->Id != g_Game.CameraTarget)
            return fail("missing player or camera");
        const float x = player->Position[0], y = player->Position[1], z = player->Position[2];
        const bool spawn = std::abs(x) < .01f && std::abs(y) < .01f && std::abs(z-6) < .01f;
        const bool hint = g_GameHud == "WASD move | Space jump | Reach the gold platform | R restart";
        const bool won = g_GameHud == "Sky Steps complete! Press R to restart.";
        if (!hint && !(won && Step == Jump && Pad == 4 && std::abs(z+8.4f) < 1.6f && y > .55f))
            return fail("unexpected HUD or premature victory");
        if (Step == Spawn || Step == Restart) {
            if (!spawn || g_DeathCount) return fail("wrong spawn or restart");
            if (!player->Grounded) return;
            if (Step == Restart) {
                std::cout << "PASS: Sky Steps fall, four landings, victory HUD and SDL restart\n";
                Passed = done = true;
            } else {
                Step = Fall;
                Keys[SDL_SCANCODE_D] = 1;
            }
            return;
        }
        if (Step == Fall) {
            if (y < -6.f) return fail("fell through the reset trigger");
            if (x > 2.f && y < -2.f) Fell = true;
            if (!g_DeathCount) return;
            if (!Fell || !spawn) return fail("wrong fall or respawn");
            Keys.fill(0);
            Step = Respawn;
            return;
        }
        if (g_DeathCount != 1) return fail("unexpected death during the course");
        if (Step == Respawn) {
            if (!spawn) return fail("unstable respawn");
            if (player->Grounded) NextJump();
            return;
        }
        if (std::abs(x) > .01f || y < -.05f || z > LastZ+.001f || LastZ-z > .10f)
            return fail("unexpected jump trajectory");
        LastZ = z;
        const float target = 6.f - 3.6f*Pad, height = .2f*Pad;
        if (player->Velocity[1] > 1.f && y > height+.6f) Rose = true;
        if (Rose && player->Velocity[1] < -.5f) Descended = true;
        if (z <= target+.1f) Keys.fill(0);
        if (!Descended || !player->Grounded) return;
        if (std::abs(z-target) > .15f || std::abs(y-height) > .01f ||
            std::abs(player->Velocity[1]) > .001f || std::abs(player->Velocity[2]) > .001f)
            return fail("wrong landing");
        if (Pad < 4) return NextJump();
        if (!won) return fail("missing victory HUD");
        SDL_Event restart{};
        restart.type = SDL_KEYDOWN;
        restart.key.state = SDL_PRESSED;
        restart.key.keysym.sym = SDLK_r;
        restart.key.keysym.scancode = SDL_SCANCODE_R;
        if (SDL_PushEvent(&restart) != 1) return fail("cannot queue restart");
        Step = Restart;
    }
};
