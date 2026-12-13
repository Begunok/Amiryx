#pragma once

// Exercise the real settings reader/writer, theme selector and live Lua tab.
static void CheckEditorThemes() {
    const auto path=g_PreferencesPath;
    const bool grid=g_ShowGrid,axes=g_ShowAxes;
    const auto prefs=g_Preferences;
    const auto scripts=std::make_unique<ScriptDocuments>(StudioScripts());
    auto tabs=std::move(g_ScriptEditors);
    const auto dir=ProjectFS::temp_directory_path()/("amiryx-theme-"+std::to_string(std::random_device{}()));
    assert(ProjectFS::create_directory(dir));
    g_PreferencesPath=(dir/"settings.json").u8string();
    auto load=[](const std::string& data,int expected) {
        WriteAssetFile(g_PreferencesPath,data.data(),data.size());
        g_Preferences=EditorPreferences();
        g_Preferences.Theme=EditorTheme::Graphite;
        LoadEditorPreferences();
        assert(g_Preferences.Theme==expected && g_Preferences.InterfaceLanguage==1 && g_Preferences.FlySpeed==7.f);
    };
    assert(EditorPreferences().Theme==EditorTheme::Amiryx);
    load(R"({"ui_language":1,"fly_speed":7})",EditorTheme::Amiryx);
    for(const char* item:{"-1","3","4294967297","0.5","false","null","\"unknown\""})
        load(std::string(R"({"ui_language":1,"fly_speed":7,"theme":)")+item+"}",EditorTheme::Amiryx);
    load(R"({"ui_language":1,"fly_speed":7,"theme":0})",EditorTheme::Graphite);
    load(R"({"ui_language":1,"fly_speed":7,"theme":1})",EditorTheme::Light);

    auto* ctx=ImGui::CreateContext();
    auto& io=ImGui::GetIO();
    io.IniFilename=nullptr;
    io.DisplaySize={1024,700};
    unsigned char* pixels=nullptr;int w=0,h=0;
    io.Fonts->GetTexDataAsRGBA32(&pixels,&w,&h);
    std::strcpy(StudioScripts()[0].Code,"-- unsaved\nprint('hello')");
    ResetScriptEditors();
    auto frame=[] {
        EditorTheme::Apply();
        ImGui::NewFrame();
        ImGui::SetNextWindowSize({860,600});
        ImGui::Begin("Theme test");
        EditorTheme::Picker();
        RenderCodeEditor(0);
        ImGui::End();
        ImGui::EndFrame();
    };
    frame();frame();
    auto& tab=g_ScriptEditors[0];
    auto* original=tab.Editor.get();
    tab.Editor->SetSelection({1,0},{1,5});
    const auto picker=ImGui::FindWindowByName("Theme test")->GetID("###EditorTheme");
    for(int language:{0,1}) {
        g_Preferences.InterfaceLanguage=language;
        for(int id:{EditorTheme::Amiryx,EditorTheme::Graphite,EditorTheme::Light}) {
            ImGui::ActivateItemByID(picker);frame();frame();
            assert(ctx->OpenPopupStack.Size==1);
            auto* popup=ctx->OpenPopupStack.back().Window;
            const char* names[]={UiText("Graphite","Графит"),UiText("Light","Светлая"),"Amiryx"};
            const auto previous=tab.Editor->GetPalette();
            ImGui::ActivateItemByID(ImHashStr(names[id],0,popup->GetID(id)));frame();frame();
            assert(ctx->OpenPopupStack.empty() && g_Preferences.Theme==id);
            assert(tab.Editor.get()==original && tab.Editor->GetSelectedText()=="print");
            assert(ScriptEditorText(*tab.Editor)=="-- unsaved\nprint('hello')");
            assert(tab.Editor->GetPalette()!=previous && tab.Editor->GetPalette()==EditorTheme::ScriptPalette());
            g_Preferences=EditorPreferences();
            LoadEditorPreferences();
            assert(g_Preferences.Theme==id && g_Preferences.InterfaceLanguage==language && g_Preferences.FlySpeed==7.f);
        }
    }
    ImGui::DestroyContext(ctx);
    g_ScriptEditors=std::move(tabs);
    StudioScripts()=*scripts;
    g_Preferences=prefs;
    g_PreferencesPath=path;
    g_ShowGrid=grid;g_ShowAxes=axes;
    ProjectFS::remove_all(dir);
    std::cout<<"PASS: three EN/RU editor themes, missing/legacy/unknown IDs, reload and live Lua selection\n";
}
