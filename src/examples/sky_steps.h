#pragma once

// Called only after CreateProjectFolder has cleared the scene and prepared the
// default entry document. Everything is built from editor primitives.
static void PopulateSkySteps(ScriptDocument& entry) {
  ApplySkyPreset(1);
  g_Physics = PhysicsState();
  g_Physics.Ground = false;
  g_Game.Title = "Sky Steps";
  g_Game.StartupScript = 0;
  g_Game.DefaultHUD = true;
  for (int i = 0; i < 5; ++i) {
    GameObject pad(i == 4 ? "Finish" : "Step " + std::to_string(i + 1));
    pad.Scale[0] = 4;
    pad.Scale[1] = .5f;
    pad.Scale[2] = 3;
    pad.Position[1] = -.25f + .2f * i;
    pad.Position[2] = 6.f - 3.6f * i;
    pad.Color[0] = i == 4 ? 1.f : .12f;
    pad.Color[1] = .5f + .08f * i;
    pad.Color[2] = i == 4 ? .1f : .95f;
    g_Objects.push_back(pad);
  }
  GameObject reset("Fall reset");
  reset.Trigger = 1;
  reset.Visible = false;
  reset.Scale[0] = reset.Scale[2] = 80;
  reset.Scale[1] = 2;
  reset.Position[1] = -5;
  g_Objects.push_back(reset);
  const int player = CreateCharacter(g_Objects, "Player", CharacterConfig());
  if (player < 0) throw std::runtime_error("Cannot create Sky Steps player");
  g_Objects[player].Position[2] = 6;
  g_Objects[player].Selected = true;
  g_SelectedObjectIndex = player;
  g_Game.CameraTarget = g_Objects[player].Id;
  std::snprintf(entry.Code, sizeof(entry.Code), "%s", R"STEPS(-- Sky Steps: change the HUD text, save, then Play.
local player = find_object('Player')
local finish = find_object('Finish')
follow_camera(player, 7, 24)
hud_text('WASD move | Space jump | Reach the gold platform | R restart')
function on_update(dt)
    if input_key('R') then restart_game(); return end
    local x, y, z = get_position(player)
    local fx, fy, fz = get_position(finish)
    if math.abs(x-fx) < 2 and math.abs(z-fz) < 1.5 and y > fy then
        hud_text('Sky Steps complete! Press R to restart.')
    end
end
)STEPS");
}
