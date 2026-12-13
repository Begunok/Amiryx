#pragma once

static void CheckWorkspaceLanguage() {
    const auto path=g_PreferencesPath;
    const auto prefs=g_Preferences;
    const auto studio=std::make_unique<StudioState>(g_Studio);
    const auto selection=g_Selection;
    const int selected=g_SelectedObjectIndex;
    g_SelectedObjectIndex=-1;
    g_Selection=ViewportSelectionState();
    const auto dir=ProjectFS::temp_directory_path()/("amiryx-workspace-"+std::to_string(std::random_device{}()));
    assert(ProjectFS::create_directory(dir));
    g_PreferencesPath=(dir/"settings.json").u8string();
    g_Preferences=EditorPreferences();
    assert(ChooseInterfaceLanguage(0));
    for(int language : {0,1}) {
        g_Preferences=EditorPreferences();
        LoadEditorPreferences();
        assert(g_Preferences.InterfaceLanguage==language && g_Preferences.SnapEnabled==bool(language));
        assert(g_Preferences.ViewportShading==(language?1:3));
        g_Studio.RequestDocument=-2;
        g_Studio.TransformMode=0;
        g_Studio.TransformSnap=g_Preferences.SnapEnabled;
        auto* ctx=ImGui::CreateContext();
        auto& io=ImGui::GetIO();
        io.IniFilename=nullptr;
        io.DisplaySize={language?900.f:1360.f,800};
        io.ConfigFlags|=ImGuiConfigFlags_DockingEnable|ImGuiConfigFlags_NavEnableKeyboard;
        ImFontConfig config;
        config.FontDataOwnedByAtlas=false;
        io.Fonts->AddFontFromMemoryTTF((void*)kStudioFont,sizeof(kStudioFont),17,&config,io.Fonts->GetGlyphRangesCyrillic());
        unsigned char* pixels=nullptr;
        int w=0,h=0;
        io.Fonts->GetTexDataAsRGBA32(&pixels,&w,&h);
        auto frame=[](bool log=false) {
            ImGui::NewFrame();
            const auto dock=ImHashStr("Language test");
            BuildStudioLayout(dock,ImGui::GetMainViewport());
            ImGui::DockSpaceOverViewport(dock);
            const float target[3]={};
            if(log)ImGui::LogToBuffer();
            RenderWorkspace(10,25,-35,target,1.f/60);
            std::string result;
            if(log){result=GImGui->LogBuffer.c_str();ImGui::LogFinish();}
            ImGui::EndFrame();
            return result;
        };
        frame();frame();
        auto* workspace=ImGui::FindWindowByName("Workspace");
        assert(workspace && workspace->DockId && g_Studio.SceneActive);
        const auto dock=workspace->DockId;
        const auto tab=ImHashStr("Scene",0,workspace->GetID("StudioDocuments"));
        auto activate=[&](ImGuiID id){ImGui::ActivateItemByID(id);frame();frame();};
        auto check=[&](int ru) {
            auto text=frame(true);
            assert(text.find(ru?"Рабочая область":"Workspace")!=std::string::npos);
            assert(text.find(ru?"Сцена":"Scene")!=std::string::npos);
            assert(text.find("###")==std::string::npos);
            assert(text.find(ru?"Объекты (Tab)":"Object Mode (Tab)")!=std::string::npos);
            assert(text.find(ru?"Масштаб (R)":"Scale (R)")!=std::string::npos);
            assert(workspace->ContentSize.x<=workspace->InnerRect.GetWidth()+1.f);
            assert(ImGui::FindWindowByName("Workspace")==workspace && workspace->DockId==dock && g_Studio.SceneActive);
        };
        check(language);
        activate(ImHashStr("Rotate (E)",0,tab));
        assert(g_Studio.TransformMode==2);
        assert(ChooseInterfaceLanguage(1-language));
        frame();
        check(1-language);
        assert(g_Studio.TransformMode==2);
        activate(ImHashStr("Snap",0,tab));
        assert(g_Studio.TransformSnap!=bool(language));
        activate(ImHashStr("View shading",0,tab));
        assert(ctx->OpenPopupStack.Size==1);
        auto* popup=ctx->OpenPopupStack.back().Window;
        const int index=language?0:1;
        activate(ImHashStr(language?"Wireframe":"Solid",0,popup->GetID(index)));
        assert(ctx->OpenPopupStack.empty() && g_Preferences.ViewportShading==index);
        PersistStudioPreferences();
        ImGui::DestroyContext(ctx);
    }
    g_Preferences=prefs;
    g_PreferencesPath=path;
    g_Studio=*studio;
    g_Selection=selection;
    g_SelectedObjectIndex=selected;
    ProjectFS::remove_all(dir);
    std::cout<<"PASS: workspace EN/RU labels, original dock and scene IDs, transform, snap and shading after language switch and reload\n";
}

// Submit the actual panels, then switch language without rebuilding the docking
// tree. Persist the ImGui layout in memory and reload it in a fresh context.
static void CheckObjectPanelLanguage() {
    const auto prefs=g_Preferences;
    const auto studio=std::make_unique<StudioState>(g_Studio);
    auto objects=std::move(g_Objects);
    const int selected=g_SelectedObjectIndex;
    const bool preview=g_AnimationPreview,scroll=g_AutoScrollConsole,bottom=g_ConsoleScrollToBottom;
    auto lines=std::move(g_ConsoleLines);
    auto output=std::move(g_ConsoleOutput);
    const std::string filter=g_OutlinerFilter;
    g_AnimationPreview=false;
    g_Studio.ShowExplorer=g_Studio.ShowProperties=g_Studio.ShowOutput=true;
    g_Studio.ResetLayout=false;
    auto& script=g_Studio.Scripts[0];
    script.Allocated=true;
    std::strcpy(script.Name,"Hero.amiryx");
    g_Objects={GameObject("Orbit#",MeshType::Sphere),GameObject("Мир")};
    g_Objects[1].Visible=false;
    g_Objects[0].Properties["Health"].NumberValue=73;
    g_Objects[0].Materials.emplace_back();
    const auto original=StudioSceneFingerprint(g_Objects);
    std::string ini;
    std::array<ImGuiID,3> docks{};
    for(int ru : {0,1}) {
        g_SelectedObjectIndex=-1;
        g_Objects[0].Selected=false;
        g_Studio.RequestDocument=-1;
        script.Open=false;
        g_Preferences.InterfaceLanguage=ru;
        g_OutlinerFilter[0]=0;
        ClearConsole();AppendConsole("Lua: Player.Health");
        auto* ctx=ImGui::CreateContext();
        auto& io=ImGui::GetIO();
        io.IniFilename=nullptr;
        io.DisplaySize={ru?1360.f:1024.f,900};
        io.ConfigFlags|=ImGuiConfigFlags_DockingEnable|ImGuiConfigFlags_NavEnableKeyboard;
        ImFontConfig config;
        config.FontDataOwnedByAtlas=false;
        io.Fonts->AddFontFromMemoryTTF((void*)kStudioFont,sizeof(kStudioFont),17,&config,io.Fonts->GetGlyphRangesCyrillic());
        unsigned char* pixels=nullptr;
        int w=0,h=0;
        io.Fonts->GetTexDataAsRGBA32(&pixels,&w,&h);
        if(!ini.empty())ImGui::LoadIniSettingsFromMemory(ini.c_str());
        const ImGuiID root=ImHashStr("Object panels");
        auto frame=[&](bool log=false) {
            ImGui::NewFrame();
            if(ini.empty())BuildStudioLayout(root,ImGui::GetMainViewport());
            ImGui::DockSpaceOverViewport(root);
            float target[3]={};
            if(log)ImGui::LogToBuffer();
            RenderExplorer();RenderProperties(target);RenderOutput();
            std::string result;
            if(log){result=ctx->LogBuffer.c_str();ImGui::LogFinish();}
            ImGui::EndFrame();
            return result;
        };
        frame();frame();
        const auto explorer=ImGui::FindWindowByName("Explorer");
        const auto properties=ImGui::FindWindowByName("Properties");
        const auto console=ImGui::FindWindowByName("Output");
        assert(explorer&&properties&&console);
        auto checkDock=[&] {
            std::array<ImGuiID,3> ids={explorer->DockId,properties->DockId,console->DockId};
            if(!docks[0])docks=ids;
            assert(ids==docks && ids[0] && ids[1] && ids[2] && ids[0]!=ids[1] && ids[1]!=ids[2]);
        };
        checkDock();
        if(!ru)ini=ImGui::SaveIniSettingsToMemory();
        auto labels=frame(true);
        assert(labels.find(ru?"Выберите объект":"Select an object")!=std::string::npos);
        assert(labels.find(ru?"[Куб] Мир (скрыт)":"[Cube] Мир (hidden)")!=std::string::npos);
        assert(labels.find(ru?"Очистить":"Clear")!=std::string::npos);
        assert(labels.find("Lua: Player.Health")!=std::string::npos);
        std::strcpy(g_OutlinerFilter,"Orbit");
        labels=frame(true);
        assert(labels.find(ru?"[Сфера] Orbit#":"[Sphere] Orbit#")!=std::string::npos && labels.find("Мир")==std::string::npos);
        auto activate=[&](ImGuiID id){ImGui::ActivateItemByID(id);frame();frame();};
        const int slot=0;
        activate(ImHashStr("Hero.amiryx",0,ImHashData(&slot,sizeof(slot),explorer->GetID("Scripts"))));
        assert(script.Open && g_Studio.RequestDocument==0 && std::string(script.Name)=="Hero.amiryx");
        const int objectId=int(g_Objects[0].Id);
        const auto row=ImHashData(&objectId,sizeof(objectId),explorer->GetID("Workspace"));
        activate(ImHashStr("[Sphere] Orbit#",0,row));
        assert(g_SelectedObjectIndex==0 && g_Objects[0].Selected);
        activate(properties->GetID("Materials / Texture"));
        auto checkSelected=[&](int language) {
            const auto text=frame(true);
            if(properties->ContentSize.x>properties->InnerRect.GetWidth()+1.f)
                std::cerr<<"Properties language "<<language<<": width "<<properties->ContentSize.x<<" > "<<properties->InnerRect.GetWidth()<<'\n';
            assert(properties->ContentSize.x<=properties->InnerRect.GetWidth()+1.f);
            assert(text.find(language?"Свойства":"Properties")!=std::string::npos);
            assert(text.find(language?"Физика и персонаж":"Physics / Character")!=std::string::npos);
            assert(text.find(language?"Основной цвет":"Base Color")!=std::string::npos);
            assert(text.find(language?"Загрузить текстуру":"Load texture")!=std::string::npos);
            // CollapsingHeader inserts "### " in ImGui's log; real ID suffixes must stay hidden.
            assert(text.find("} Health")!=std::string::npos && g_Objects[0].Properties.at("Health").NumberValue==73);
            for(const char* leaked:{"###Explorer","###Properties","###Output","###Name","###Trigger","###Base Color"})
                assert(text.find(leaked)==std::string::npos);
            checkDock();
            assert(StudioSceneFingerprint(g_Objects)==original);
        };
        checkSelected(ru);
        activate(properties->GetID("Visible"));
        assert(!g_Objects[0].Visible);
        g_Preferences.InterfaceLanguage=1-ru;
        activate(properties->GetID("Visible"));
        assert(g_Objects[0].Visible);
        checkSelected(1-ru);
        g_AnimationPreview=true;
        assert(frame(true).find(ru?"Stop Animation preview":"Остановите просмотр")!=std::string::npos);
        g_AnimationPreview=false;
        const bool before=g_AutoScrollConsole;
        activate(console->GetID("Auto-scroll"));
        assert(g_AutoScrollConsole!=before);
        activate(console->GetID("Clear"));
        assert(g_ConsoleLines.empty() && g_ConsoleOutput.empty());
        ImGui::DestroyContext(ctx);
    }
    g_Studio=*studio;
    g_Preferences=prefs;
    g_Objects=std::move(objects);
    g_SelectedObjectIndex=selected;
    g_AnimationPreview=preview;
    g_AutoScrollConsole=scroll;
    g_ConsoleScrollToBottom=bottom;
    g_ConsoleLines=std::move(lines);
    g_ConsoleOutput=std::move(output);
    std::strcpy(g_OutlinerFilter,filter.c_str());
    std::cout<<"PASS: Explorer, Properties and Output EN/RU, row IDs, filter, selection, Lua keys and docking reload\n";
}
