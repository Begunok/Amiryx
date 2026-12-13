#pragma once

// Exercise the actual Tools checkbox and scene interaction, with a disposable
// sphere dense enough that the default local brush hits several vertices.
static void CheckSculptMode() {
    InitializeStudio();
    g_Objects = {GameObject("Clay", MeshType::Sphere)};
    g_Objects.front().Selected = true;
    g_SelectedObjectIndex = 0;
    g_Modeling = ModelingState();
    g_Selection = ViewportSelectionState();
    g_Studio.SculptEnabled = false;
    g_Studio.HasSculptUndo = false;
    g_ObjectHistory.Clear();
    ToggleModelEdit();
    assert(g_Modeling.Edit && g_ModelBusy);
    g_ModelJob.wait(); PollModelJob();
    const auto original = g_Objects.front().Vertices;
    assert(!original.empty());
    ImGui::CreateContext();
    auto& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.ConfigInputTrickleEventQueue = false;
    io.DisplaySize = {800,600};
    unsigned char *pixels = nullptr;
    int w=0,h=0;
    io.Fonts->GetTexDataAsRGBA32(&pixels,&w,&h);
    g_Studio.SceneMin = {0,0};
    g_Studio.SceneSize = io.DisplaySize;
    ImVec2 button(0,0);
    const float target[3] = {0,0,0};
    auto frame = [&](bool tools, bool pressed) {
        io.AddMousePosEvent(tools ? button.x : 400.f, tools ? button.y : 300.f);
        io.AddMouseButtonEvent(0,pressed);
        ImGui::NewFrame();
        ImGui::SetNextWindowPos({10,10});
        ImGui::SetNextWindowSize({300,180});
        ImGui::Begin("Tools");
        RenderSurfaceBrushControl();
        button = ImGui::GetItemRectMin();
        button.x += 5;
        button.y += 5;
        g_Studio.SceneHovered = !tools;
        UpdateSelectionGesture();
        ImGui::End();
        SceneInteraction(5,0,0,target,1.f/60);
        ImGui::EndFrame();
    };
    auto clickBrush = [&] {
        frame(true,false); // Resolve the control position before mouse-down.
        frame(true,false);
        frame(true,true);
        frame(true,false);
    };
    frame(true,false);
    clickBrush();
    frame(false,true);
    frame(false,false);
    assert(g_Studio.SculptEnabled && !g_Modeling.Edit);
    assert(g_Studio.HasSculptUndo && g_SculptUndo.Vertices == original);
    assert(g_Objects.front().Vertices != original);
    ToggleModelEdit();
    assert(g_Modeling.Edit && !g_Studio.SculptEnabled && g_ModelBusy);
    g_ModelJob.wait(); PollModelJob();
    for (int selector : {1,2}) {
        g_Selection.Tool = selector;
        frame(true,false);
        assert(!g_Studio.SculptEnabled);
        clickBrush();
        assert(g_Studio.SculptEnabled && !g_Modeling.Edit && g_Selection.Tool == 0);
    }
    ImGui::DestroyContext();
    g_Studio.SculptEnabled = g_Studio.HasSculptUndo = g_Studio.SceneHovered = false;
    g_ObjectHistory.Clear();
    std::cout << "PASS: Sculpt checkbox from Edit, Box and Circle, surface stroke, undo snapshot and Edit return\n";
}
