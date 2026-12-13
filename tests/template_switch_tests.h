#pragma once

// Called with the saved Sky Steps tutorial open. Exercise the same button,
// first-save dialog and project transitions as the editor, not just the CLI.
static void CheckGemTrailFromTutorial(const std::filesystem::path& dir) {
  const auto original=g_OpenedProject, previousRecovery=ProjectRecoveryPath();
  const auto manifest=ReadAssetFile(original);
  const auto main=(dir/"tutorial"/"scripts"/"Main.amiryx").u8string();
  const auto source=ReadAssetFile(main);
  const auto settings=g_PreferencesPath;
  g_PreferencesPath=(dir/"settings.json").u8string();
  auto* ctx=ImGui::CreateContext();
  auto& io=ImGui::GetIO();
  io.DisplaySize={1400,900};io.IniFilename=nullptr;
  io.ConfigFlags|=ImGuiConfigFlags_NavEnableKeyboard;
  unsigned char* pixels=nullptr;
  int w=0,h=0;
  io.Fonts->GetTexDataAsRGBA32(&pixels,&w,&h);
  ImGuiID create=0;
  auto frame=[&]{
    ImGui::NewFrame();
    ImGui::SetNextWindowSize({540,720});
    ImGui::Begin("Build Game");
    create=ImGui::GetID("New third-person example");
    RenderGameSettings();
    ImGui::End();
    RenderProjectDialogs();
    ImGui::EndFrame();
  };
  auto activate=[&](ImGuiID id){ImGui::ActivateItemByID(id);frame();frame();};
  auto dialog=[&](const char* command){
    assert(ctx->OpenPopupStack.Size==1);
    activate(ctx->OpenPopupStack.back().Window->GetID(command));
  };
  auto path=[](const std::string& p){
    assert(p.size()<sizeof(g_ProjectPath));
    std::snprintf(g_ProjectPath,sizeof(g_ProjectPath),"%s",p.c_str());
  };
  frame();frame();activate(create);
  assert(g_Game.Title=="Gem Trail" && g_Game.StartupScript==0 && ProjectDirty());
  assert(g_ProjectDirectory.empty() && g_ProjectName.empty() && ScriptAssetRoot().empty());
  assert(g_OpenedProject.empty() && !SaveCurrentProject() && g_OpenSaveAs);
  frame();frame();
  path(""); // Editing an unconfirmed filename must not break recovery.
  assert(ProjectRecoveryPath()!=previousRecovery && SaveRecoverySnapshot());
  path(original);
  assert(!AssetExists(previousRecovery));
  dialog("Save"); // Do not overwrite an existing manifest, even if explicitly entered.
  assert(g_OpenedProject.empty() && ReadAssetFile(original)==manifest);
  dialog("Cancel");
  assert(ctx->OpenPopupStack.empty() && !SaveCurrentProject() && g_OpenSaveAs);
  frame();frame();
  const auto gem=(dir/"Gem Trail.lunoryx").u8string();
  path(gem);
  dialog("Save");
  assert(ctx->OpenPopupStack.empty() && !ProjectDirty() && !g_OpenedProject.empty());
  const auto image=g_Objects.at(0).Materials.at(0).Image;
  assert(!image.empty() && g_Sounds.size()==1 && g_Sounds[0].Data==ExampleTone());
  assert(SaveCurrentProject() && LoadStudioProject(gem));
  assert(g_Game.Title=="Gem Trail" && g_Game.StartupScript==0);
  assert(g_Objects[0].Materials[0].Texture.empty() && g_Objects[0].Materials[0].Image==image);
  assert(g_Sounds.at(0).Path.empty() && g_Sounds[0].Data==ExampleTone());
  const auto& script=g_Studio.Scripts[0];
  assert(std::string(script.Name)=="Collect.lua" && std::string(script.Code)==kCollectScript);
  assert(luaL_loadstring(g_LuaState,script.Code)==LUA_OK);
  assert(lua_pcall(g_LuaState,0,0,0)==LUA_OK);
  assert(luaL_dostring(g_LuaState,"on_update(0.016)")==LUA_OK);
  // A second new example must also detach from a single-file project.
  assert(LoadStudioProject(gem) && !ProjectDirty());
  activate(create);
  assert(g_OpenedProject.empty() && ProjectDirty());
  RequestProjectAction(2,original);
  frame();frame();
  const auto second=(dir/"Second.lunoryx").u8string();
  path(second);
  dialog("Save");
  assert(ctx->OpenPopupStack.empty() && AssetExists(second) && g_Game.Title=="Sky Steps");
  // Discard the next sample and create an ordinary folder in Projects.
  activate(create);
  RequestProjectAction(5);
  assert(g_PendingProjectAction==5 && ProjectDirty());
  frame();frame();dialog("Discard");
  assert(g_ShowProjectPicker && !g_PendingProjectAction && ctx->OpenPopupStack.empty());
  const auto fresh=(dir/"Fresh").u8string();
  assert(CreateProjectFolder("Fresh",fresh));
  assert(!g_UnfiledExample && !ProjectDirty() && !g_OpenSaveAs && !g_ShowProjectPicker);
  assert(g_OpenedProject==g_ProjectPath && g_ProjectName=="Fresh");
  assert(SaveCurrentProject() && OpenProjectFolder(fresh) && g_Objects.empty());
  assert(ReadAssetFile(original)==manifest && ReadAssetFile(main)==source);
  assert(!std::filesystem::exists(dir/"tutorial"/"scripts"/"Collect.lua"));
  ImGui::DestroyContext(ctx);
  g_PreferencesPath=settings;
  std::cout<<"PASS: Gem Trail from Sky Steps, independent Save As, recovery, embedded PNG/WAV, reopen, Lua and new folder\n";
}
