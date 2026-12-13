#pragma once
static void CheckEasingIntegration(){
  StopSimulation();g_ProjectDirectory.clear();ScriptAssetRoot().clear();g_OpenedProject.clear();g_Objects.clear();g_Sounds.clear();g_Game=StudioGameSettings();
  for(auto& script:StudioScripts())script=ScriptDocument();
  InitLuaState();g_Objects.emplace_back("Curve cube");auto& object=g_Objects[0];object.AnimationDuration=2;
  assert(CaptureAnimationKey(object,0,LNX_EASE_SINE_IN_OUT));object.Position[0]=8;assert(CaptureAnimationKey(object,2,LNX_EASE_LINEAR));
  SampleObjectAnimation(object,.5,false);assert(std::abs(object.Position[0]-float(8*.14644660940672624))<1e-6f);
  CheckLua("assert(animation_key(0,0,9));assert(not animation_key(0,0,10));assert(not animation_key(0,0,-1));assert(not animation_key(0,0,9223372036854775807));assert(not pcall(animation_key,0,0/0,9))");
  g_ObjectHistory.Clear();g_ObjectHistory.Capture(g_Objects);g_Objects[0].AnimationKeys[0].Easing=LNX_EASE_CUBIC_IN;g_ObjectHistory.Capture(g_Objects);
  assert(g_ObjectHistory.Undo(g_Objects)&&g_Objects[0].AnimationKeys[0].Easing==LNX_EASE_SINE_IN_OUT);
  assert(g_ObjectHistory.Redo(g_Objects)&&g_Objects[0].AnimationKeys[0].Easing==LNX_EASE_CUBIC_IN);
  auto folder=ProjectFS::temp_directory_path()/ProjectFS::path("lunoryx-curves-"+std::to_string(std::random_device{}()));ProjectFS::create_directory(folder);
  auto path=(folder/"curves.lunoryx").u8string();assert(SaveStudioProject(path));g_Objects.clear();assert(LoadStudioProject(path));assert(g_Objects[0].AnimationKeys[0].Easing==LNX_EASE_CUBIC_IN);
  auto invalid=StudioProjectJson(path);invalid["schema"]=3;invalid["format_version"]=3;auto text=invalid.dump();auto old=(folder/"old.lunoryx").u8string();WriteAssetFileAtomic(old,text.data(),text.size());
  auto hash=CompleteDocumentHash();assert(!LoadStudioProject(old)&&CompleteDocumentHash()==hash);
  for(auto& key:invalid["objects"][0]["animation"]["keys"])key["easing"]=1;
  text=invalid.dump();WriteAssetFileAtomic(old,text.data(),text.size());assert(LoadStudioProject(old)&&g_Objects[0].AnimationKeys[0].Easing==1);
  auto& restored=g_Objects[0];for(int curve=0;curve<LNX_EASE_COUNT;++curve){assert(CaptureAnimationKey(restored,0,curve));assert(ValidAnimation(restored));}
  assert(!CaptureAnimationKey(restored,0,LNX_EASE_COUNT));
  ShutdownLuaState();g_OpenedProject.clear();g_ProjectDirectory.clear();ScriptAssetRoot().clear();
  {std::lock_guard<std::recursive_mutex> lock(AssetPolicyMutex());ConfinedAssetPolicies().clear();AssetRootAnchors().clear();}
  ProjectFS::remove_all(folder);
  std::cout<<"PASS: easing Lua bounds, schema 4 persistence, legacy schema validation and undo/redo\n";
}

// Drive the actual timeline and menu, not a second implementation of their actions.
// ActivateItemByID queues normal Dear ImGui navigation on the following frame.
static void CheckEasingTimeline() {
    StopSimulation();
    g_Game=StudioGameSettings();
    g_ProjectDirectory.clear();
    ScriptAssetRoot().clear();
    g_Sounds.clear();
    g_Objects={GameObject("Timeline test")};
    for(auto& script:StudioScripts()) script=ScriptDocument();
    auto folder=ProjectFS::temp_directory_path()/("amiryx-timeline-"+std::to_string(std::random_device{}()));
    if(!ProjectFS::create_directory(folder)) throw std::runtime_error("Need a fresh timeline fixture");
    const auto path=(folder/"timeline.lunoryx").u8string();
    g_OpenedProject=path;
    g_Objects[0].AnimationDuration=2;
    g_Objects[0].Position[0]=8;
    assert(CaptureAnimationKey(g_Objects[0],2,LNX_EASE_LINEAR));
    g_Objects[0].Position[0]=0;
    g_TimelineTime=0;
    g_ShowAnimation=true;
    g_SelectedObjectIndex=0;
    g_ObjectHistory.Clear();

    auto* ctx=ImGui::CreateContext();
    auto& io=ImGui::GetIO();
    io.DisplaySize={1600,900};
    io.IniFilename=nullptr;
    io.ConfigFlags|=ImGuiConfigFlags_NavEnableKeyboard;
    unsigned char* pixels=nullptr;
    int width=0,height=0;
    io.Fonts->GetTexDataAsRGBA32(&pixels,&width,&height);
    ImGuiID edit=0,save=0;
    auto frame=[&] {
        ImGui::NewFrame();
        if(ImGui::BeginMainMenuBar()){
            edit=ImGui::GetID("Edit");
            save=ImGui::GetID("Save project");
            StudioMenu();
            ImGui::EndMainMenuBar();
        }
        RenderAnimationEditor(1.f/60);
        ImGui::EndFrame();
    };
    auto activate=[&](ImGuiID id){
        ImGui::ActivateItemByID(id);
        frame();
        frame();
    };
    auto press=[&](ImGuiKey key){
        io.AddKeyEvent(key,true);
        frame();
        io.AddKeyEvent(key,false);
        frame();
    };
    auto action=[&](const char* command){
        activate(edit);
        assert(ctx->OpenPopupStack.Size==1);
        activate(ctx->OpenPopupStack.back().Window->GetID(command));
        assert(ctx->OpenPopupStack.empty());
    };
    frame();
    auto* timeline=ImGui::FindWindowByName("Animation");
    assert(timeline);
    activate(timeline->GetID("Capture current pose"));
    assert(g_Objects[0].AnimationKeys.size()==2);
    assert(g_Objects[0].AnimationKeys[0].Easing==LNX_EASE_SMOOTH);
    activate(save);
    assert(!ProjectDirty()&&ProjectFS::exists(ProjectFS::u8path(path)));

    // Match BeginTable("Keyframes") / PushID(row) / Combo("##curve").
    const int row=0;
    const auto curve=ImHashStr("##curve",0,ImHashData(&row,sizeof(row),timeline->GetID("Keyframes")));
    activate(timeline->GetID("Preview"));
    assert(g_AnimationPreview);
    activate(curve);
    assert(ctx->OpenPopupStack.empty());
    activate(timeline->GetID("Stop / restore pose"));
    assert(!g_AnimationPreview&&!ProjectDirty());

    const char* labels[]={"Linear","Smooth","Step","Quad in","Quad out","Quad in/out",
                           "Cubic in","Cubic out","Cubic in/out","Sine in/out"};
    static_assert(sizeof(labels)/sizeof(*labels)==LNX_EASE_COUNT,"Cover each curve label");
    for(int id=0;id<LNX_EASE_COUNT;++id){
        g_SelectedObjectIndex=0; // Reload and scene Undo intentionally deselect objects.
        frame();
        const int old=g_Objects[0].AnimationKeys[0].Easing;
        assert(old==(id?id-1:LNX_EASE_SMOOTH));
        activate(curve);
        assert(ctx->OpenPopupStack.Size==1);
        press(id?ImGuiKey_DownArrow:ImGuiKey_UpArrow);
        assert(ctx->OpenPopupStack.Size==1);
        auto* popup=ctx->OpenPopupStack.back().Window;
        assert(ctx->NavId==ImHashStr(labels[id],0,popup->GetID(id)));
        press(ImGuiKey_Enter);
        assert(ctx->OpenPopupStack.empty());
        auto check=[&](int expected){
            assert(g_Objects.size()==1);
            const auto& keys=g_Objects[0].AnimationKeys;
            assert(keys.size()==2&&keys[0].Time==0&&keys[1].Time==2);
            assert(keys[0].Easing==expected&&keys[1].Easing==LNX_EASE_LINEAR);
            assert(keys[0].Pose.Position[0]==0&&keys[1].Pose.Position[0]==8);
        };
        check(id); assert(ProjectDirty());
        action("Undo scene edit");check(old);assert(!ProjectDirty());
        action("Redo scene edit");check(id);assert(ProjectDirty());
        activate(save);assert(!ProjectDirty());
        g_Objects.clear();
        assert(LoadStudioProject(path));
        check(id);assert(!ProjectDirty());
    }
    ImGui::DestroyContext(ctx);
    g_ShowAnimation=false;
    ShutdownLuaState();
    g_OpenedProject.clear();
    g_ProjectDirectory.clear();
    ScriptAssetRoot().clear();
    {std::lock_guard<std::recursive_mutex> lock(AssetPolicyMutex());ConfinedAssetPolicies().clear();AssetRootAnchors().clear();}
    ProjectFS::remove_all(folder);
    std::cout<<"PASS: timeline capture, preview guard, 10 interpolation choices, menu Undo/Redo, Save and reopen\n";
}
