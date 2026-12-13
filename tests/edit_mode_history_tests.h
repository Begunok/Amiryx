#pragma once

// Drive Edit > Undo/Redo through the editor menu, not just StudioHistory.
static void CheckEditHistorySelection() {
    InitializeStudio();
    g_Objects = {GameObject("Other"), GameObject("Active")};
    g_ObjectHistory.Clear();
    g_ObjectHistory.Capture(g_Objects);
    const uint64_t active = g_Objects.back().Id;
    std::swap(g_Objects.front(), g_Objects.back());
    g_Objects.front().Selected = true;
    g_SelectedObjectIndex = 0;
    g_Modeling = ModelingState();
    g_Modeling.Edit = true;
    g_Modeling.Object = active;
    g_Modeling.Selected = {2};
    g_Modeling.Edges = {{0,1}};
    g_Modeling.CutLines = {{{0,0,0},{1,0,0}}};
    g_Objects.front().Position[0] = 3;
    g_ObjectHistory.Capture(g_Objects);

    auto* ctx = ImGui::CreateContext();
    auto& io = ImGui::GetIO();
    io.DisplaySize={1600,900};
    io.IniFilename=nullptr;
    io.ConfigFlags|=ImGuiConfigFlags_NavEnableKeyboard;
    unsigned char* pixels=nullptr;
    int width=0,height=0;
    io.Fonts->GetTexDataAsRGBA32(&pixels,&width,&height);
    ImGuiID edit=0;
    auto frame=[&] {
        ImGui::NewFrame();
        if(ImGui::BeginMainMenuBar()){
            edit=ImGui::GetID("Edit");
            StudioMenu();
            ImGui::EndMainMenuBar();
        }
        ImGui::EndFrame();
    };
    auto activate=[&](ImGuiID id) {
        ImGui::ActivateItemByID(id);
        frame(); frame();
    };
    auto history=[&](bool redo) {
        activate(edit);
        assert(ctx->OpenPopupStack.Size==1);
        const char* command=redo ? UiText("Redo scene edit","Повторить правку сцены") :
                                   UiText("Undo scene edit","Отменить правку сцены");
        activate(ctx->OpenPopupStack.back().Window->GetID(command));
        assert(ctx->OpenPopupStack.empty());
    };
    frame();
    history(false);
    assert(g_Objects[1].Id==active && g_Objects[1].Position[0]!=3);
    assert(g_Modeling.Edit && g_SelectedObjectIndex==1 && g_Objects[1].Selected);
    assert(g_Modeling.Selected.empty() && g_Modeling.Edges.empty() && g_Modeling.CutLines.empty());
    history(true);
    assert(g_Modeling.Edit && g_SelectedObjectIndex==0 && g_Objects[0].Id==active);
    assert(g_Objects[0].Position[0]==3);
    g_ObjectHistory.Clear();
    g_Objects.erase(g_Objects.begin());
    g_ObjectHistory.Capture(g_Objects);
    g_Objects.emplace_back("Temporary");
    g_SelectedObjectIndex=1;
    g_Modeling.Object=g_Objects.back().Id;
    history(false);
    assert(g_Objects.size()==1 && g_SelectedObjectIndex==-1 && !g_Modeling.Edit);
    ImGui::DestroyContext();
    g_ObjectHistory.Clear();
    std::cout<<"PASS: Edit menu Undo/Redo follows object ID, clears stale elements and leaves Edit if removed\n";
}
