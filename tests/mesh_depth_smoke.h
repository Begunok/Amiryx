#pragma once
// LUNORYX_SELECTION_SMOKE=depth, TEST_TIMEOUT=30, engine-testing only.
// Run from a clean test profile, e.g. SDL_VIDEODRIVER=offscreen
// LIBGL_ALWAYS_SOFTWARE=1 TEST_TIMEOUT=30 LUNORYX_SELECTION_SMOKE=depth ./engine-testing
// Stages: P hidden / P front / V hidden / V front / X-ray V hidden / X-ray P hidden.
// The actual renderer supplies depth. A small radius isolates brush *centers*:
// the regular brush may still influence selected neighbors behind a surface.
struct MeshDepthSmoke {
  bool Enabled = false;
  int Stage = 0, Frame = -4;
  StudioMesh Original;
  std::string Folder;
  std::vector<float> Colors;

  static void Require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
  }
  ~MeshDepthSmoke() {
    std::error_code ignored;
    if (!Folder.empty()) ProjectFS::remove_all(ProjectFS::u8path(Folder), ignored);
  }
  void Initialize() {
    Enabled = true;
    g_PreferencesPath.clear();
    g_Preferences = EditorPreferences();
    g_Preferences.ViewportShading = 1;
    g_Preferences.RenderQuality = 0;
    g_ShowGrid = g_ShowAxes = g_GlobalWireframe = g_PhysicsRunning = g_SimulationRunning = false;
    const auto temp = ProjectFS::canonical(ProjectFS::temp_directory_path()) /
                      ("amiryx-depth-" + std::to_string(std::random_device{}()));
    Require(ProjectFS::create_directory(temp), "fresh directory");
    Folder = temp.u8string();
    g_OpenedProject = (temp / "paint.lunoryx").u8string();
    // Vertex 0 is inside the front quad. The same quad covers vertex 1 of
    // a separate rear triangle. A third triangle supplies the snap source.
    Original.Positions = {-1,.5f,1, 1,.5f,-1, -2,-1,1, 2,-1,1, 2,1.3f,1, -2,1.3f,1,
                           .5f,-.5f,-1, 1.5f,-.5f,-1, 0,-.3f,1.5f, -.4f,-.8f,1.5f, .4f,-.8f,1.5f};
    Original.Faces = {{2,3,0},{3,4,0},{4,5,0},{5,2,0},{6,7,1},{9,10,8}};
    g_Objects = {GameObject("Viewport depth")};
    auto& object = g_Objects[0];
    object.Position[1] = 1;
    object.Selected = true;
    Model::SetEditable(object, Original);
    g_SelectedObjectIndex = 0;
    g_Modeling.Edit = true;
    g_Modeling.Object = object.Id;
    g_Modeling.VertexColor = {0,.5f,1};
    g_Modeling.BrushRadius = .1f;
    g_Modeling.BrushStrength = 1;
    g_ObjectHistory.Clear();
    g_ObjectHistory.Capture(g_Objects);
  }
  void RoundTrip() {
    auto project = g_OpenedProject;
    Require(SaveStudioProject(project), "save");
    g_Objects.clear();
    Require(LoadStudioProject(project) && g_Objects.at(0).VertexColors == Colors, "reopen");
    auto glb = (ProjectFS::u8path(Folder) / "paint.glb").u8string();
    Require(ExportGLB(glb), "export");
    tinygltf::TinyGLTF reader;
    tinygltf::Model model;
    std::string err, warn;
    Require(reader.LoadBinaryFromFile(&model, &err, &warn, glb), "read GLB");
    int id = model.meshes.at(0).primitives.at(0).attributes.at("COLOR_0");
    Require(model.accessors.at(id).componentType == TINYGLTF_COMPONENT_TYPE_FLOAT &&
            ReadGLBAccessor(model,id,3) == std::vector<double>(Colors.begin(),Colors.end()), "COLOR_0");
  }
  void Input(float distance, const float target[3], bool& done, bool& passed) {
    // Warm up the dock layout and render the fixed camera before sampling.
    if (++Frame < 0 || (Frame >= 3 && g_ModelBusy)) return;
    try {
      const bool paint = Stage < 2 || Stage == 5;
      const uint32_t index = Stage == 1 || Stage == 3 ? 0 : 1;
      const bool blocked = Stage == 0 || Stage == 2;
      if (Frame >= 3) {
        const auto& object = g_Objects.at(0);
        Require(g_Studio.SceneHovered && g_Modeling.Stroke.Path.empty(), "gesture");
        if (blocked) {
          Require(object.VertexColors == Colors && object.Vertices == Original.Positions,
                  "hidden vertex received input");
        } else if (paint) {
          const auto before = Colors;
          if (Colors.empty()) Colors.assign(Original.Positions.size(),1);
          Colors[index*3] = 0;
          Colors[index*3+1] = .5f;
          Require(object.VertexColors == Colors, "paint target");
          Require(g_ObjectHistory.Undo(g_Objects) && g_Objects.at(0).VertexColors == before &&
                  g_ObjectHistory.Redo(g_Objects) && g_Objects.at(0).VertexColors == Colors, "paint history");
        } else {
          auto moved = Original.Positions;
          std::copy_n(moved.begin()+index*3,3,moved.begin()+8*3);
          Require(object.Vertices == moved && g_ObjectHistory.Undo(g_Objects) &&
                  g_Objects.at(0).Vertices == Original.Positions, "snap target or undo");
        }
        if (++Stage == 6) {
          RoundTrip();
          passed = done = true;
          std::cout << "PASS: viewport depth, P paint and V snap, visible/occluded/X-ray, Undo, paint Redo, reopen and GLB COLOR_0\n";
          return;
        }
        g_SelectedObjectIndex = 0; // History restoration clears the active index.
        Frame = -1;
        return;
      }

      auto& io = ImGui::GetIO();
      io.ConfigInputTrickleEventQueue = false;
      if (Frame == 2) {
        Require(g_Studio.SceneHovered && io.MouseDown[0] &&
                ImGui::IsKeyDown(paint ? ImGuiKey_P : ImGuiKey_V), "press missed viewport");
        if (blocked) Require(!g_ModelBusy && g_Modeling.Stroke.Path.empty(), "occluded press");
      }
      if (Frame == 0) {
        g_Modeling.Selected = paint ? std::set<uint32_t>{0,1} : std::set<uint32_t>{8};
        if (Stage == 4) {
          auto* workspace = ImGui::FindWindowByName("Workspace");
          Require(workspace && !g_Selection.XRay, "X-ray starts off");
          const auto tab = ImHashStr("Scene",0,workspace->GetID("StudioDocuments"));
          ImGui::ActivateItemByID(ImHashStr("X-ray",0,tab)); // Real workspace checkbox.
        }
      }
      if (Frame == 1) Require(g_Selection.XRay == (Stage >= 4), "X-ray toggle");
      StudioMatrix view, projection;
      auto size = g_Studio.SceneSize, origin = g_Studio.SceneMin;
      StudioCameraMatrices(distance,0,0,target,size.x/size.y,g_Preferences.Fov,g_Preferences.FarClip,view,projection);
      auto clip = StudioMultiply(projection,StudioMultiply(view,StudioObjectMatrix(g_Objects.at(0))));
      auto point = Model::Point(Original,index);
      auto p = StudioProjectPoint(clip,point,origin.x,origin.y,size.x,size.y);
      Require(p.Valid, "projection");
      if (Frame == 1 && Stage < 2) {
        auto& rt = g_ViewportTarget;
        auto pixel = StudioProjectPoint(clip,point,0,0,float(rt.Width),float(rt.Height));
        int x = int(pixel.X), y = rt.Height-1-int(pixel.Y);
        Require(rt.Depth && x>=0 && x<rt.Width && y>=0 && y<rt.Height, "depth target");
        GLint previous = 0;
        glGetIntegerv(GL_FRAMEBUFFER_BINDING,&previous);
        rt.BindFramebuffer(GL_FRAMEBUFFER,rt.Framebuffer);
        float depth = -1;
        glReadPixels(x,y,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&depth);
        rt.BindFramebuffer(GL_FRAMEBUFFER,GLuint(previous));
        const float candidate = .5f + .5f * p.Depth;
        std::cout << "Vertex " << index << ", scene depth " << depth << ", vertex depth " << candidate << "\n";
        Require(depth > 0 && depth < 1 && (index ? candidate-depth>.001f : std::abs(candidate-depth)<.00002f),
                "front surface not rendered at target");
      }
      io.AddMousePosEvent(p.X,p.Y);
      io.AddKeyEvent(ImGuiKey_P,paint);
      io.AddKeyEvent(ImGuiKey_V,!paint);
      io.AddMouseButtonEvent(0,Frame==1);
    } catch (const std::exception& e) {
      done = true;
      std::cerr << "FAIL: viewport depth stage " << Stage << ": " << e.what() << "\n";
    }
  }
};
