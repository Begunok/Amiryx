#pragma once

// Type into the actual editor fields; ImGui owns the edit buffer and commit.
static void CheckEditorCameraInput() {
    const EditorPreferences previous = g_Preferences;
    const std::string previousPath = g_PreferencesPath;
    const auto folder = ProjectFS::temp_directory_path() /
        ("amiryx-camera-input-" + std::to_string(std::random_device{}()));
    if(!ProjectFS::create_directory(folder))throw std::runtime_error("Need a fresh camera fixture");
    g_PreferencesPath=(folder/"preferences.json").u8string();
    g_Preferences=EditorPreferences();
    g_Preferences.InterfaceLanguage=1;
    float distance=10, pitch=25, yaw=-35, target[3]={0,1,0};
    auto* ctx=ImGui::CreateContext();
    auto& io=ImGui::GetIO();
    io.DisplaySize={1000,800};
    io.IniFilename=nullptr;
    io.ConfigFlags|=ImGuiConfigFlags_NavEnableKeyboard;
    unsigned char* pixels=nullptr;
    int width=0,height=0;
    io.Fonts->GetTexDataAsRGBA32(&pixels,&width,&height);
    auto frame=[&] {
        ImGui::NewFrame();
        ImGui::SetNextWindowSize({430,720},ImGuiCond_Always);
        ImGui::Begin("Camera input fixture");
        RenderEditorCameraFields(distance,pitch,yaw,target);
        ImGui::End();
        ImGui::EndFrame();
    };
    auto press=[&](ImGuiKey key){
        io.AddKeyEvent(key,true);
        frame();
        io.AddKeyEvent(key,false);
        frame();
    };
    frame();
    auto* window=ImGui::FindWindowByName("Camera input fixture");
    assert(window);
    auto enterId=[&](ImGuiID id,const char* value,bool cancel=false){
        ImGui::ActivateItemByID(id);
        frame();frame();
        assert(ctx->ActiveId==id);
        io.AddKeyEvent(ImGuiMod_Ctrl,true);
        press(ImGuiKey_A);
        io.AddKeyEvent(ImGuiMod_Ctrl,false);
        frame();
        io.AddInputCharactersUTF8(value);
        frame();
        press(cancel?ImGuiKey_Escape:ImGuiKey_Enter);
        assert(ctx->ActiveId!=id);
    };
    auto enter=[&](const char* field,const char* value,bool cancel=false){
        enterId(window->GetID(field),value,cancel);
    };
    enter("###CameraYaw","270");
    assert(yaw==-90);
    enter("###CameraPitch","120");
    assert(pitch==89);
    enter("###CameraDistance","55");
    assert(distance==55);
    enter("###CameraDistance","20",true);
    assert(distance==55);
    const auto targetId=window->GetID("###CameraTarget");
    for(int i=0;i<3;++i) {
        const char* values[]={"12.5","-3.25","8"};
        const auto fieldId=ImHashStr("",0,ImHashData(&i,sizeof(i),targetId));
        enterId(fieldId,values[i]);
    }
    assert(target[0]==12.5f&&target[1]==-3.25f&&target[2]==8);
    enter("###CameraFlySpeed","25");
    enter("###CameraOrbit","1.5");
    enter("###CameraPan","0.08");
    enter("###CameraZoom","2.5");
    assert(g_Preferences.FlySpeed==25&&g_Preferences.OrbitSensitivity==1.5f&&
           g_Preferences.PanSensitivity==.08f&&g_Preferences.ZoomSensitivity==2.5f);
    ImGui::DestroyContext(ctx);
    g_Preferences=EditorPreferences();
    LoadEditorPreferences();
    assert(g_Preferences.InterfaceLanguage==1&&g_Preferences.FlySpeed==25&&
           g_Preferences.OrbitSensitivity==1.5f&&g_Preferences.PanSensitivity==.08f&&
           g_Preferences.ZoomSensitivity==2.5f);
    g_Preferences=previous;
    g_PreferencesPath=previousPath;
    ProjectFS::remove_all(folder);
    std::cout<<"PASS: typed camera angles, distance and target, Escape, stable degree bounds and speed preferences after reload\n";
}
