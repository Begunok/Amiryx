#define main editor_main
#include "src/main.cpp"
#undef main
#include <cassert>
#include <fstream>
#include <stdexcept>
#include "sculpt_mode_tests.h"
#include "edit_mode_history_tests.h"
#include "patch_regressions.h"
#include "render_cache_regressions.h"
#include "geometry_node_tests.h"
#include "workspace_locale_tests.h"

static void CheckLua(const char* script) {
    const int top = lua_gettop(g_LuaState);
    if (luaL_dostring(g_LuaState, script) != LUA_OK) {
        std::cerr << LuaErrorText(g_LuaState) << '\n';
        std::abort();
    }
    assert(lua_gettop(g_LuaState) == top);
}
#include "player_slots_tests.h"
#include "animation_gameplay_tests.h"
#include "patch_121_tests.h"
#include "game_features_tests.h"
#include "audit_regressions.h"
#include "v13_regressions.h"
#include "v131_regressions.h"
#include "package_key_fixture.h"
#include "v140_auth_regressions.h"
#include "project_migration_tests.h"
#include "easing_integration_tests.h"
#include "camera_input_tests.h"
#include "text_editor_regressions.h"
#include "code_find_tests.h"
#include "editor_theme_tests.h"
#include "sky_steps_tests.h"
static int ThrowingBinding(lua_State*) { throw std::runtime_error("test exception"); }
int main() {
    // Test runner only, in the driver's fresh working directory. Use the same
    // template factory and folder save path as the Projects launcher.
    if (TestEnvironment("AMIRYX_TEST_SKY_FOLDER")) {
        InitializeStudio();
        InitLuaState();
        const std::string dir = "Sky Steps";
        const bool ok = !std::filesystem::exists(dir) && CreateProjectFolder("Tutorial", dir, true)
                     && OpenProjectFolder(dir) && SaveCurrentProject() && OpenProjectFolder(dir);
        if (!ok) std::cerr << g_ConsoleOutput;
        ShutdownLuaState();
        return ok ? 0 : 1;
    }
    TestTextEditorComments();
    CheckCodeFind();
    CheckEditorThemes();
    CheckEditorCameraInput();
    TestPackageKey packageKey;
    InitLuaState();
    CheckPlayerSlots();
    lua_register(g_LuaState, "throw_native", LuaBinding<ThrowingBinding>);
    CheckLua("local ok,e=pcall(throw_native); assert(not ok and e:find('test exception'))");
    ExecuteLuaScript("while true do end");
    assert(lua_gettop(g_LuaState) == 0);
    assert(g_ConsoleOutput.find("instruction budget exceeded") != std::string::npos);
    ExecuteLuaScript("function on_update(dt) while true do end end");
    UpdateLuaScript(0.01f);
    assert(!g_SimulationRunning && lua_gettop(g_LuaState) == 0);
    g_SimulationRunning = true;
    CheckLua(R"(
        local a = add_object('original', 'sphere')
        assert(a == 0)
        assert(not set_position(4294967296, 9, 9, 9))
        assert(not remove_object(4294967296))
        for _, setter in ipairs({set_position, set_rotation, set_scale, set_color}) do
            assert(not pcall(setter, a, 1, 0/0, 3))
            assert(not pcall(setter, a, 1, math.huge, 3))
            assert(not pcall(setter, a, 1, 1e300, 3))
            assert(not pcall(setter, a, 1, {}, 3))
        end
        local x,y,z = get_position(a); assert(x == 0 and y == 0 and z == 0)
        x,y,z = get_rotation(a); assert(x == 0 and y == 0 and z == 0)
        x,y,z = get_scale(a); assert(x == 1 and y == 1 and z == 1)
        assert(set_material(a, 2, -1))
        local m,r = get_material(a); assert(m == 1 and r == 0)
        assert(not pcall(set_material, a, 0/0, 0.5))
        m,r = get_material(a); assert(m == 1 and r == 0)
        local b = duplicate_object(a, 'copy'); assert(b == 1)
        assert(set_name(b, 'renamed') and find_object('renamed') == b)
        assert(set_name(b, '') and find_object('') == b)
        assert(duplicate_object(-1) == -1)
        assert(get_object_count() == 2)
        assert(not export_glb('tests/nonexistent-directory/scene.glb'))
        assert(not export_glb('tests/invalid' .. string.char(0) .. '.glb'))
        for i=1,100 do
            local value = setmetatable({}, {__tostring=function() error('print failed') end})
            local ok, err = pcall(print, value)
            assert(not ok and string.find(err, 'print failed'))
        end
    )");
    lua_pushinteger(g_LuaState, 123); // host calls preserve an existing stack prefix
    ExecuteLuaScript("function on_update(dt) error('stale') end");
    ExecuteLuaScript("return 1, 2, 3");
    assert(lua_gettop(g_LuaState) == 1 && lua_tointeger(g_LuaState, 1) == 123);
    CheckLua("assert(rawget(_G, 'on_update') == nil)");
    ExecuteLuaScript("error(setmetatable({}, {__tostring=function() error('nested') end}))");
    assert(lua_gettop(g_LuaState) == 1);
    ExecuteLuaScript("setmetatable(_G, {__index=function() error('index trap') end, __newindex=function() error('newindex trap') end})");
    UpdateLuaScript(0.01f); // missing callback must not invoke __index
    ExecuteLuaScript("return 42"); // clearing a missing callback must not invoke __newindex
    assert(lua_gettop(g_LuaState) == 1);
    CheckLua("setmetatable(_G, nil)");
    ExecuteLuaScript("function on_update(dt) error({}) end");
    UpdateLuaScript(0.01f);
    assert(!g_SimulationRunning && lua_gettop(g_LuaState) == 1);
    lua_pop(g_LuaState, 1);

    g_Objects.clear();
    for (int type = 0; type < 5; ++type) {
        g_Objects.emplace_back(GetMeshTypeName(static_cast<MeshType>(type)), static_cast<MeshType>(type));
    }
    g_Objects.emplace_back("hidden");
    g_Objects.back().Visible = false;
    if(!ExportGLB("tests/test-scene.glb")){std::cerr<<g_ConsoleOutput;std::abort();}
    assert(ExportGLB("tests/test-scene.glb")); // writable overwrite on every supported CRT
    std::ifstream file("tests/test-scene.glb", std::ios::binary);
    char magic[4] = {}; file.read(magic, 4);
    assert(file && std::memcmp(magic, "glTF", 4) == 0);
    file.close();
    tinygltf::Model model; tinygltf::TinyGLTF reader; std::string err, warn;
    assert(reader.LoadBinaryFromFile(&model, &err, &warn, "tests/test-scene.glb"));
    assert(model.nodes.size() == 5 && model.buffers.size() == 1);
    for (const auto& view : model.bufferViews) {
        assert(view.buffer == 0 && view.byteOffset % 4 == 0);
        assert(view.byteOffset + view.byteLength <= model.buffers[0].data.size());
    }
    for (int type = 0; type < 5; ++type) {
        std::vector<float> vertices; std::vector<uint32_t> indices;
        ObjectMesh(g_Objects[size_t(type)], vertices, indices);
        const auto& primitive = model.meshes.at(model.nodes.at(type).mesh).primitives.at(0);
        const auto& p = model.accessors.at(primitive.attributes.at("POSITION"));
        const auto& i = model.accessors.at(primitive.indices);
        const auto& pv = model.bufferViews.at(p.bufferView);
        const auto& iv = model.bufferViews.at(i.bufferView);
        assert(p.count == vertices.size()/3 && i.count == indices.size());
        assert(std::memcmp(model.buffers[0].data.data()+pv.byteOffset, vertices.data(), vertices.size()*sizeof(float)) == 0);
        assert(std::memcmp(model.buffers[0].data.data()+iv.byteOffset, indices.data(), indices.size()*sizeof(uint32_t)) == 0);
    }
    CheckLua(R"(
        local clay=add_object('Clay','sphere')
        assert(make_editable(clay,1))
        assert(not make_editable(clay,-1))
        assert(not pcall(sculpt,clay,0,0,0,1,0/0))
        assert(not sculpt(clay,0,0,0,0,1))
        assert(sculpt(clay,0,0.5,0,1,0.1,0))
        set_position(clay,2,0,0)
        local player=add_character('Player',2,0.65,0.45)
        assert(player>=0 and add_character('Invalid',0)==-1)
        assert(set_character(player,true,5,7))
        assert(not pcall(set_character,player,true,math.huge,7))
        assert(set_physics(player,true,3,0))
        assert(not pcall(set_physics,player,true,-1,0))
        assert(set_velocity(player,1,2,3))
        assert(not pcall(set_velocity,player,0,0,math.huge))
        local x,y,z=get_velocity(player);assert(x==1 and y==2 and z==3)
        assert(set_property(player,'Health',100))
        assert(set_property(player,'Name','Hero'))
        assert(set_property(player,'Enabled',true))
        assert(not set_property(player,'',1))
        assert(not pcall(set_property,player,'Bad',{}))
        assert(not pcall(set_property,player,'Health',0/0))
        assert(get_property(player,'Health')==100)
        assert(get_property(player,'Name')=='Hero')
        assert(get_property(player,'Enabled')==true)
        assert(set_property(player,'Name',nil) and get_property(player,'Name')==nil)
        assert(set_skybox('night') and not set_skybox('invalid'))
        assert(merge_objects({clay,99999},'bad')==-1)
        assert(merge_objects({clay,player},'WouldLoseData')==-1)
        assert(get_property(player,'Health')==100)
        local plain=add_object('Plain','cube')
        local joined=merge_objects({clay,plain},'Joined');assert(joined>=0)
        assert(export_glb('tests/test-scene.glb'))
    )");
    assert(reader.LoadBinaryFromFile(&model,&err,&warn,"tests/test-scene.glb"));
    const auto& joined=model.meshes.back().primitives[0];
    assert(joined.attributes.count("COLOR_0")==1);
    int index=int(g_Objects.size())-1;
    auto original=g_Objects[size_t(index)].Position[1];g_Objects[size_t(index)].Dynamic=true;
    StartSimulation();AdvancePhysics(g_Objects,g_Physics,.1f);StopSimulation();
    assert(g_Objects[size_t(index)].Position[1]==original&&!g_PhysicsRunning);
    if (!std::getenv("KEEP_TEST_GLB")) std::remove("tests/test-scene.glb");
    InitializeStudio();
    std::snprintf(g_Studio.Scripts[0].Code,sizeof(g_Studio.Scripts[0].Code),"print('loaded only on explicit Run')");
    ObjectProperty property;property.NumberValue=42;assert(SetProperty(g_Objects[0],"Health",property));
    g_Studio.Scripts[1].Allocated=true;g_Studio.Scripts[1].Open=false;std::snprintf(g_Studio.Scripts[1].Name,sizeof(g_Studio.Scripts[1].Name),"Closed.lua");
    auto savedName=g_Objects[0].Name;size_t savedCount=g_Objects.size();
    StudioSound clip;clip.Name="Saved sound";clip.Path="tests/missing.wav";clip.Volume=.4f;clip.Loop=true;g_Sounds.push_back(clip);
    assert(SaveStudioProject("tests/test-project.lunoryx"));
    auto validPosition=g_Objects[0].Position[0];g_Objects[0].Position[0]=std::numeric_limits<float>::quiet_NaN();
    assert(!SaveStudioProject("tests/test-project.lunoryx"));g_Objects[0].Position[0]=validPosition;
    assert(SaveStudioProject("tests/test-project.lunoryx")); // replacing an existing save works on Windows too
    g_Objects[0].Name="changed";
    assert(LoadStudioProject("tests/test-project.lunoryx"));
    assert(g_Objects.size()==savedCount&&g_Objects[0].Name==savedName);
    assert(g_Sounds.size()==1&&g_Sounds[0].Name=="Saved sound"&&g_Sounds[0].Loop&&std::abs(g_Sounds[0].Volume-.4f)<1e-6f);
    assert(g_Objects[0].Properties.at("Health").NumberValue==42);
    assert(std::strstr(g_Studio.Scripts[0].Code,"explicit Run"));
    assert(g_Studio.Scripts[1].Allocated&&!g_Studio.Scripts[1].Open);
    CheckLua("assert(rawget(_G, 'on_update')==nil)");
    assert(!SaveStudioProject("tests/nonexistent-directory/project.lunoryx"));
    assert(!LoadStudioProject("tests/missing-project.lunoryx"));
    {std::ofstream broken("tests/broken-project.lunoryx");broken<<"{bad json";}
    assert(!LoadStudioProject("tests/broken-project.lunoryx")&&g_Objects[0].Name==savedName);
    nlohmann::json corrupt;{std::ifstream f("tests/test-project.lunoryx");f>>corrupt;}
    auto legacy=corrupt;legacy["schema"]=1;legacy.erase("format_version");legacy.erase("sounds");{std::ofstream f("tests/legacy-project.lunoryx");f<<legacy;}assert(LoadStudioProject("tests/legacy-project.lunoryx")&&g_Sounds.empty());std::remove("tests/legacy-project.lunoryx");
    corrupt["objects"].back()["indices"][0]=4294967295u;
    {std::ofstream broken("tests/broken-project.lunoryx");broken<<corrupt;}
    assert(!LoadStudioProject("tests/broken-project.lunoryx")&&g_Objects.size()==savedCount);
    std::remove("tests/test-project.lunoryx");std::remove("tests/broken-project.lunoryx");
    g_PreferencesPath="tests/test-settings.json";g_Preferences.Fov=73;g_Preferences.OrbitSensitivity=.7f;g_Preferences.MoveSnap=2;g_Preferences.SnapEnabled=true;assert(SaveEditorPreferences());g_Preferences.Fov=45;LoadEditorPreferences();assert(g_Preferences.Fov==73&&std::abs(g_Preferences.OrbitSensitivity-.7f)<1e-6f&&g_Preferences.MoveSnap==2&&g_Preferences.SnapEnabled);
    {std::ofstream invalid("tests/test-settings.json");invalid<<"{\"fov\":0}";}LoadEditorPreferences();assert(g_Preferences.Fov==73);std::remove("tests/test-settings.json");g_PreferencesPath.clear();g_Preferences=EditorPreferences();
    CheckAnimationGameplay();
    CheckPatch121();
    ShutdownLuaState();
    for (int run = 0; run < 50; ++run) {
        InitLuaState();
        ExecuteLuaScript("local x = {}; for i=1,100 do x[i]=string.rep('x',100) end");
        assert(lua_gettop(g_LuaState) == 0);
        ShutdownLuaState();
    }
    g_Objects.clear();g_Objects.emplace_back("Stacked");StudioModifier mirror;Model::AddModifier(g_Objects[0],mirror);uint64_t stable=g_Objects[0].Id;
    assert(SaveStudioProject("tests/modeling.lunoryx"));g_Objects.clear();assert(LoadStudioProject("tests/modeling.lunoryx"));assert(g_Objects[0].Id==stable&&g_Objects[0].Modifiers.size()==1&&g_Objects[0].BaseMesh.Faces.size()==12);
    InitLuaState();CheckLua("assert(mesh_operation(0,'apply')==0)");ShutdownLuaState();assert(g_Objects[0].Modifiers.empty());
    g_Objects.clear();g_Objects.emplace_back("Textured round trip");auto uvMesh=Model::FromObject(g_Objects[0]);Model::Unwrap(uvMesh);assert(uvMesh.UV.size()==uvMesh.Positions.size()/3*2);for(float uv:uvMesh.UV)assert(std::isfinite(uv)&&uv>=0&&uv<=1);Model::ToObject(g_Objects[0],uvMesh);
    unsigned char pixels[12]={255,0,0,0,255,0,0,0,255,255,255,255};assert(stbi_write_png("tests/texture.png",2,2,3,pixels,6));StudioMaterial texture;texture.Texture=AbsoluteAssetPath("tests/texture.png");g_Objects[0].Materials.push_back(texture);g_Objects[0].Color[0]=g_Objects[0].Color[1]=g_Objects[0].Color[2]=1;
    assert(ExportGLB("tests/textured.glb"));std::string importReport;auto imported=ReadGLBObjects("tests/textured.glb",importReport);assert(imported.size()==1&&!imported[0].UV.empty()&&!imported[0].Materials[0].Image.empty());assert(imported[0].Normals.size()==imported[0].Vertices.size());g_Objects=imported;
    assert(SaveStudioProject("tests/textured.lunoryx"));assert(LoadStudioProject("tests/textured.lunoryx")&&!g_Objects[0].Materials[0].Image.empty());
    std::remove("tests/texture.png");
    // Completed operations cover audio and environment, and Play restores both.
    g_PhysicsRunning=false;g_ObjectHistory.Clear();g_Sounds.clear();g_ObjectHistory.Capture(g_Objects);
    float originalSky=g_SkyTop[0];g_SkyTop[0]=.37f;StudioSound tone;tone.Path="tests/missing.wav";g_Sounds.push_back(tone);g_ObjectHistory.Capture(g_Objects);
    assert(g_ObjectHistory.Undo(g_Objects)&&g_Sounds.empty()&&g_SkyTop[0]==originalSky);
    assert(g_ObjectHistory.Redo(g_Objects)&&g_Sounds.size()==1&&g_SkyTop[0]==.37f);
    StartSimulation();g_SkyTop[0]=.91f;g_Physics.Gravity=-1;g_Sounds.clear();StopSimulation();
    assert(g_SkyTop[0]==.37f&&g_Sounds.size()==1&&g_Physics.Gravity!=-1);
    assert(RelativeAssetPath("/tmp/game/assets/tone.wav","/tmp/game/scene.lunoryx")=="assets/tone.wav");
    assert(RelativeAssetPath("/tmp/shared/tone.wav","/tmp/game/scene.lunoryx")=="../shared/tone.wav");
    assert(SaveStudioProject("tests/history.lunoryx")&&!ProjectDirty());
    g_Studio.Scripts[0].Allocated=true;std::strcpy(g_Studio.Scripts[0].Code,"-- changed");assert(ProjectDirty());
    assert(!LoadStudioProject("tests/does-not-exist.lunoryx")&&ProjectDirty());
    StudioMesh seamed;seamed.Positions={0,0,0,1,0,0,2,0,0,0,0,1,1,0,1,2,0,1};seamed.Faces={{0,3,4,1},{1,4,5,2}};seamed.Seams={Model::Edge(1,4)};Model::Triangulate(seamed);Model::Unwrap(seamed);assert(seamed.Positions.size()/3>=8&&!seamed.Seams.empty());auto island=Model::UVIsland(seamed,0);assert(island.size()<seamed.Positions.size()/3);
    Model::Unwrap(seamed);assert(!seamed.Seams.empty());
    CreateSampleGame();uint64_t editorHash=CompleteDocumentHash();StartSimulation();g_SkyTop[0]=.99f;g_Objects[0].Position[0]=123;g_GameScore=2;StopSimulation();assert(CompleteDocumentHash()==editorHash&&g_GameScore==0);
    {auto savedData=ReadAssetFile("tests/textured.lunoryx");auto oversized=nlohmann::json::parse(savedData.begin(),savedData.end());auto object=oversized["objects"][0];object["modifiers"]=nlohmann::json::array();object["mesh"]["positions"]=std::vector<float>(MAX_EDIT_VERTICES*3,0);object["mesh"]["normals"]=nlohmann::json::array();object["mesh"]["uv"]=nlohmann::json::array();object["mesh"]["colors"]=nlohmann::json::array();oversized["objects"]=nlohmann::json::array();for(int i=0;i<6;++i){object["id"]=100000+i;oversized["objects"].push_back(object);}auto text=oversized.dump();WriteAssetFile("tests/over-budget.lunoryx",text.data(),text.size());auto count=g_Objects.size();size_t logStart=g_ConsoleOutput.size();assert(!LoadStudioProject("tests/over-budget.lunoryx")&&g_Objects.size()==count);assert(g_ConsoleOutput.find("budget",logStart)!=std::string::npos);std::remove("tests/over-budget.lunoryx");}
    std::map<std::string,std::vector<unsigned char>> tooManyResources;for(int i=0;i<4097;++i)tooManyResources["asset"+std::to_string(i)]={};bool budgetRejected=false;try{GamePackage::Write("unused","unused",tooManyResources);}catch(const std::runtime_error& e){budgetRejected=std::string(e.what()).find("4095")!=std::string::npos;}assert(budgetRejected);
    std::promise<void> gate;auto ready=gate.get_future().share();uint64_t beforeJob=StudioSceneFingerprint(g_Objects);QueueModelJob([ready](std::vector<GameObject>& objects){ready.wait();objects[0].Name="Stale worker result";});g_Game.StartupScript=-1;StartSimulation();gate.set_value();g_ModelJob.wait();PollModelJob();assert(!g_ModelBusy&&StudioSceneFingerprint(g_Objects)==beforeJob);StopSimulation();
    CheckPatchRegressions();
    CheckRenderCacheRegressions();
    CheckGeometryNodeRegressions();
    CheckGameBuildGUITriggers();
    ShutdownLuaState();
    CheckAuditRegressions();
    CheckV13Regressions();
    CheckV131Regressions();
    CheckV140PackageAuthentication();
    CheckProjectMigration();
    CheckEasingIntegration();
    CheckEasingTimeline();
    CheckWorkspaceLanguage();
    CheckObjectPanelLanguage();
    // Exercise the same queued operation as the panel button, through
    // history and the native project writer/reader.
    for (bool region : {false,true}) {
        const char* path = "tests/inset-roundtrip.lunoryx";
        std::remove(path);
        InitializeStudio();
        g_PhysicsRunning = false;
        g_Objects = {GameObject("Inset integration")};
        auto& object = g_Objects[0];
        object.Selected = true;
        object.Materials.resize(2);
        StudioMesh plane;
        plane.Positions = {0,0,0, 1,0,0, 1,1,0, 0,1,0};
        plane.Faces = {{0,1,2,3}};
        plane.UV = {0,0, 1,0, 1,1, 0,1};
        plane.FaceMaterials = {1};
        plane.Seams = {Model::Edge(0,1)};
        if (region) {
            plane.Positions = {0,0,0, 1,0,0, 2,0,0, 0,1,0, 1,1,0, 2,1,0};
            plane.Faces = {{0,1,4,3},{1,2,5,4}};
            plane.UV = {0,0, .5f,0, 1,0, 0,1, .5f,1, 1,1};
            plane.FaceMaterials = {1,0};
            plane.Seams.push_back(Model::Edge(1,4));
            Model::FillVertexColors(plane,{1,4},{.25f,.5f,.75f});
        }
        Model::SetEditable(object, plane);
        g_SelectedObjectIndex = 0;
        g_Modeling = ModelingState();
        g_Modeling.Edit = true;
        g_Modeling.Mode = 2;
        SelectAllViewport(false);
        assert(g_Modeling.Selected == (region ? std::set<uint32_t>{0,1} : std::set<uint32_t>{0}));
        g_ObjectHistory.Clear();
        g_AnimationPreview = true;
        QueueInsetSelectedFaces(.2f,region);
        assert(!g_ModelBusy && Model::Editable(object).Faces==plane.Faces);
        g_AnimationPreview = false;
        QueueInsetSelectedFaces(.2f,region);
        assert(g_ModelBusy);
        g_ModelJob.wait();
        PollModelJob();
        assert(!g_ModelBusy && g_Modeling.Selected.empty());
        const auto inset = Model::Editable(g_Objects[0]);
        if (region) {
            assert(inset.Faces.size()==8 && inset.Positions.size()==36);
            assert(inset.Faces[0][1]==inset.Faces[1][0] && inset.Faces[0][2]==inset.Faces[1][3]);
            assert((inset.FaceMaterials==std::vector<uint32_t>{1,0,1,0,0,0,1,1}));
            assert(inset.Seams.size()==2 && inset.Seams[1]==Model::Edge(inset.Faces[0][1],inset.Faces[0][2]));
            assert(inset.Colors.size()==36);
        } else {
            assert(inset.Faces.size() == 5 && inset.FaceMaterials == std::vector<uint32_t>(5,1));
            assert(inset.Seams==plane.Seams);
        }
        assert(g_ObjectHistory.Undo(g_Objects) && Model::Editable(g_Objects[0]).Faces == plane.Faces);
        assert(g_ObjectHistory.Redo(g_Objects) && Model::Editable(g_Objects[0]).Faces == inset.Faces);
        assert(SaveStudioProject(path));
        g_Objects.clear();
        assert(LoadStudioProject(path));
        const auto reopened = Model::Editable(g_Objects[0]);
        assert(reopened.Faces == inset.Faces && reopened.UV == inset.UV &&
               reopened.FaceMaterials == inset.FaceMaterials && reopened.Seams == inset.Seams &&
               reopened.Colors == inset.Colors && reopened.Positions == inset.Positions);
        std::remove(path);
        std::cout << "PASS: queued " << (region ? "connected region" : "individual face")
                  << " inset, undo, redo and project reopen\n";
    }
    CheckSculptMode();
    CheckEditHistorySelection();
    for (int mode=0; mode<2; ++mode) {
        InitializeStudio();
        g_Objects = {GameObject("Snap")};
        auto &object = g_Objects[0];
        object.Selected = true;
        object.Position[0] = 4;
        object.Scale[0] = 2;
        g_SelectedObjectIndex = 0;
        g_Modeling = ModelingState();
        g_Modeling.Edit = true;
        g_Modeling.Mode = mode;
        g_Modeling.Object = object.Id;
        g_Modeling.Edges = {{0,1},{0,2},{1,2},{3,4},{3,5},{4,5}};
        g_Modeling.Selected = {0};
        StudioMesh surface;
        surface.Positions={0,0,0, 1,0,0, 0,1,0, 2,0,2, 4,0,2, 2,1,2};
        surface.Faces={{0,1,2},{3,4,5}};
        Model::SetEditable(object,surface);
        g_ObjectHistory.Clear();
        object.Visible=false;
        QueueSnapElements(3,mode?4:3);
        assert(!g_ModelBusy);
        object.Visible=true;
        // Project the unselected target to the exact center of an offscreen
        // ImGui viewport. X-Ray avoids requiring an OpenGL depth attachment.
        const float target[3]={mode?10.f:8.f,0,2};
        ImGui::CreateContext();
        auto &io=ImGui::GetIO();
        io.IniFilename=nullptr;
        io.DisplaySize={800,600};
        io.ConfigInputTrickleEventQueue=false;
        unsigned char *pixels=nullptr;
        int w=0,h=0;
        io.Fonts->GetTexDataAsRGBA32(&pixels,&w,&h);
        g_Studio.SceneMin={0,0};
        g_Studio.SceneSize=io.DisplaySize;
        g_Studio.SceneHovered=true;
        g_Selection.Tool=0;
        const bool oldXRay=g_Selection.XRay;
        io.AddKeyEvent(ImGuiKey_V,true);
        for (int step=0;step<3;++step) {
            g_Selection.XRay=step>0;
            io.AddMousePosEvent(400,300);
            io.AddMouseButtonEvent(0,step!=1);
            ImGui::NewFrame();
            ImGui::Begin("Snap viewport");
            DrawModelSelection(16,0,0,target);
            ImGui::End();
            ImGui::EndFrame();
            assert(g_ModelBusy==(step==2));
        }
        g_Selection.XRay=oldXRay;
        ImGui::DestroyContext();
        assert(g_ModelBusy);
        g_ModelJob.wait(); PollModelJob();
        const auto moved = Model::Editable(g_Objects[0]).Positions;
        assert(moved[0]==(mode?2.5f:2.f) && moved[2]==2.f);
        assert(moved[3]==(mode?3.5f:1.f) && moved[5]==(mode?2.f:0.f));
        assert(g_Objects[0].Position[0]==4 && g_Objects[0].Scale[0]==2);
        assert(g_ObjectHistory.Undo(g_Objects));
        assert(Model::Editable(g_Objects[0]).Positions==surface.Positions);
        assert(!g_ObjectHistory.Undo(g_Objects));
        assert(g_ObjectHistory.Redo(g_Objects) && Model::Editable(g_Objects[0]).Positions==moved);
        std::cout << "PASS: snap selection, hidden mesh guard and undo/redo, mode " << mode << '\n';
    }
    for (int mode=0; mode<3; ++mode) {
        InitializeStudio();
        g_Objects = {GameObject("Move")};
        g_Objects[0].Selected = true;
        g_SelectedObjectIndex = 0;
        g_Modeling = ModelingState();
        g_Modeling.Edit = true;
        g_Modeling.Mode = mode;
        g_Modeling.Edges = {{0,1}};
        g_Modeling.Selected = {0};
        StudioMesh surface;
        surface.Positions={0,0,0, 1,0,0, 2,0,0, 0,1,0, 1,1,0, 2,1,0};
        surface.Faces={{0,1,4,3},{1,2,5,4}};
        Model::SetEditable(g_Objects[0],surface);
        g_ObjectHistory.Clear();
        QueueMoveElements({0,0,1}, Model::MoveFalloff::Linear, 2.f);
        assert(g_ModelBusy);
        g_ModelJob.wait();PollModelJob();
        const auto moved = Model::Editable(g_Objects[0]).Positions;
        assert(moved[2]==1 && moved[5]==(mode==0?.5f:1.f));
        assert(moved[8]==(mode==0?0.f:.5f) && moved[11]==(mode==2?1.f:.5f));
        assert(g_ObjectHistory.Undo(g_Objects));
        assert(Model::Editable(g_Objects[0]).Positions==surface.Positions);
        assert(!g_ObjectHistory.Undo(g_Objects));
        assert(g_ObjectHistory.Redo(g_Objects) && Model::Editable(g_Objects[0]).Positions==moved);
        std::cout << "PASS: proportional move, single undo/redo, mode " << mode << '\n';
    }
    for (auto kind:{MeshCutKind::Loop,MeshCutKind::Knife,MeshCutKind::Bevel}) {
        const bool knife=kind==MeshCutKind::Knife,bevel=kind==MeshCutKind::Bevel;
        const char* path=bevel?"tests/bevel-roundtrip.lunoryx":knife?"tests/knife-roundtrip.lunoryx":"tests/loop-roundtrip.lunoryx";
        const auto previewKey=bevel?ImGuiKey_J:knife?ImGuiKey_K:ImGuiKey_L;
        InitializeStudio();
        g_Objects={GameObject("Loop cut")};
        auto &object=g_Objects[0];
        object.Selected=true;
        object.Materials.resize(2);
        g_SelectedObjectIndex=0;
        g_Modeling=ModelingState();
        g_Modeling.Edit=true;
        g_Modeling.Mode=knife?0:1;
        g_Modeling.Object=object.Id;
        StudioMesh surface;
        surface.Positions={0,0,0, 1,0,0, 2,0,0, 0,1,0, 1,1,0, 2,1,0};
        surface.Faces={{0,1,4,3},{1,2,5,4}};
        surface.FaceMaterials={1,0};
        surface.UV={0,0, .5f,0, 1,0, 0,1, .5f,1, 1,1};
        surface.Seams={Model::Edge(1,4)};
        Model::FillVertexColors(surface,{1},{0,.5f,1});
        if (bevel) {
            StudioMesh box;
            box.Positions={0,0,0, 1,0,0, 1,1,0, 0,1,0, 0,0,1, 1,0,1, 1,1,1, 0,1,1};
            box.Faces={{3,2,1,0},{4,5,6,7},{0,1,5,4},{1,2,6,5},{2,3,7,6},{3,0,4,7}};
            box.FaceMaterials={0,0,1,0,1,0};
            box.Seams={Model::Edge(0,1),Model::Edge(0,3),Model::Edge(1,5)};
            box.Colors=box.Positions;
            for (size_t i=0;i<8;++i) box.UV.insert(box.UV.end(),{box.Positions[3*i+1],box.Positions[3*i+2]});
            surface=box;
            g_Modeling.EdgeWidth=.25f;
        }
        Model::SetEditable(object,surface);
        if (bevel) g_Modeling.Selected={0};
        g_ObjectHistory.Clear();
        const auto before=StudioSceneFingerprint(g_Objects);
        const float target[3]={1,.5f,0};
        const float distance=bevel?16.f:8.f;
        ImGui::CreateContext();
        auto &io=ImGui::GetIO();
        io.IniFilename=nullptr;
        io.DisplaySize={800,600};
        io.ConfigInputTrickleEventQueue=false;
        unsigned char *pixels=nullptr;
        int w=0,h=0;
        io.Fonts->GetTexDataAsRGBA32(&pixels,&w,&h);
        g_Studio.SceneMin={0,0};
        g_Studio.SceneSize=io.DisplaySize;
        g_Studio.SceneHovered=true;
        g_Selection.Tool=0;
        const bool oldXRay=g_Selection.XRay;
        g_Selection.XRay=true;
        auto frame=[&]() {
            ImGui::NewFrame();
            ImGui::Begin("Loop cut viewport");
            DrawModelSelection(distance,0,0,target);
            ImGui::End();
            ImGui::EndFrame();
        };
        auto key=[&](ImGuiKey button) {
            io.AddKeyEvent(button,true);
            frame();
            io.AddKeyEvent(button,false);
        };
        if (!bevel) {
            // Pick the actual vertices / edge in the X-ray viewport, without a gizmo.
            const auto priorMode=g_Studio.TransformMode;
            g_Studio.TransformMode=0;
            StudioMatrix view,projection;
            StudioCameraMatrices(distance,0,0,target,800.f/600.f,g_Preferences.Fov,g_Preferences.FarClip,view,projection);
            const auto clip=StudioMultiply(projection,StudioMultiply(view,StudioObjectMatrix(object)));
            auto click=[&](Vec3 point,bool shift) {
                const auto hit=StudioProjectPoint(clip,point,0,0,800,600);
                assert(hit.Valid);
                // The edge midpoint projects to (400,300); a midpoint-only hit test must miss.
                if (!knife) assert(std::abs(hit.Y-300.f)>12.f);
                io.AddKeyEvent(ImGuiMod_Shift,shift);
                io.AddMousePosEvent(hit.X,hit.Y);
                io.AddMouseButtonEvent(0,true);
                frame();
                io.AddMouseButtonEvent(0,false);
                io.AddKeyEvent(ImGuiMod_Shift,false);
                frame();
            };
            if (knife) {
                click(Model::Point(surface,0),false);
                click(Model::Point(surface,4),true);
                assert((g_Modeling.Selected==std::set<uint32_t>{0,4}));
            } else {
                click({1,.25f,0},false);
                assert(g_Modeling.Selected.size()==1);
                const auto edge=g_Modeling.Edges.at(*g_Modeling.Selected.begin());
                assert(edge.first==1 && edge.second==4);
            }
            // Edge (3,4) borders the cut face but is not crossed by either cut.
            auto ambiguous=surface;
            Model::AppendVertex(ambiguous,surface,3,{.5f,2,0});
            Model::AppendVertex(ambiguous,surface,3,{.5f,1,1});
            ambiguous.Faces.push_back({3,4,6});
            ambiguous.Faces.push_back({4,3,7});
            ambiguous.FaceMaterials.insert(ambiguous.FaceMaterials.end(),{0,1});
            Model::SetEditable(object,ambiguous);
            const auto unchanged=StudioSceneFingerprint(g_Objects);
            key(previewKey);
            assert(g_Modeling.CutLines.empty() && !g_ModelBusy && g_ObjectHistory.States.empty());
            key(ImGuiKey_Enter);
            assert(!g_ModelBusy && g_ObjectHistory.States.empty() && StudioSceneFingerprint(g_Objects)==unchanged);
            Model::SetEditable(object,surface);
            g_Studio.TransformMode=priorMode;
        }
        key(previewKey);
        assert(g_Modeling.CutLines.size()==(bevel?4u:knife?1u:2u) && StudioSceneFingerprint(g_Objects)==before);
        key(ImGuiKey_Escape);
        assert(g_Modeling.CutLines.empty() && !g_ModelBusy && StudioSceneFingerprint(g_Objects)==before);
        assert(g_ObjectHistory.States.empty());
        assert(!g_ObjectHistory.Undo(g_Objects));
        key(previewKey);
        object.Position[0]=1;
        key(ImGuiKey_Enter);
        assert(!g_ModelBusy && g_Modeling.CutLines.empty() && object.Faces==surface.Faces);
        object.Position[0]=0;
        key(previewKey);
        key(ImGuiKey_Enter);
        g_Selection.XRay=oldXRay;
        ImGui::DestroyContext();
        assert(g_ModelBusy);
        g_ModelJob.wait(); PollModelJob();
        const auto cut=Model::Editable(g_Objects[0]);
        if (bevel) {
            assert(cut.Faces.size()==7 && cut.Positions.size()==30 && cut.Seams.size()==4);
            assert(cut.Colors==cut.Positions && cut.FaceMaterials.back()==1 && cut.UV[1]==.25f);
        } else if (knife) {
            assert(cut.Faces.size()==3 && cut.Faces[1]==surface.Faces[1]);
            assert((cut.Faces[0]==std::vector<uint32_t>{0,1,4}));
            assert((cut.Faces[2]==std::vector<uint32_t>{4,3,0}));
            assert((cut.FaceMaterials==std::vector<uint32_t>{1,0,1}));
            assert(cut.Positions==surface.Positions && cut.Seams==surface.Seams &&
                   cut.Colors==surface.Colors && cut.UV==surface.UV);
        } else {
            assert(cut.Faces.size()==4 && cut.Positions.size()==27 && cut.Seams.size()==2);
            assert(cut.Colors[18]==.5f && cut.Colors[19]==.75f && cut.UV[13]==.5f);
        }
        const auto committed=StudioSceneFingerprint(g_Objects);
        assert(g_ObjectHistory.Undo(g_Objects) && StudioSceneFingerprint(g_Objects)==before);
        assert(!g_ObjectHistory.Undo(g_Objects));
        assert(g_ObjectHistory.Redo(g_Objects) && StudioSceneFingerprint(g_Objects)==committed);
        assert(SaveStudioProject(path));
        g_Objects.clear();
        assert(LoadStudioProject(path));
        const auto loaded=Model::Editable(g_Objects[0]);
        assert(loaded.Faces==cut.Faces && loaded.Seams==cut.Seams && loaded.Positions==cut.Positions &&
               loaded.Indices==cut.Indices && loaded.UV==cut.UV && loaded.Colors==cut.Colors &&
               loaded.FaceMaterials==cut.FaceMaterials);
        std::remove(path);
        g_Modeling=ModelingState();
        std::cout << "PASS: viewport " << (bevel?"edge bevel":knife?"knife":"loop")
                  << " preview, cancel, stale guard, apply, undo/redo and reopen\n";
    }
    {
        const char* path="tests/brush-roundtrip.lunoryx";
        const char* glb="tests/brush-roundtrip.glb";
        InitializeStudio();
        g_Objects={GameObject("Brush")};
        auto &object=g_Objects[0];
        object.Selected=true;
        object.Scale[0]=3;
        g_SelectedObjectIndex=0;
        g_Modeling=ModelingState();
        g_Modeling.Edit=true;
        g_Modeling.Object=object.Id;
        g_Modeling.Selected={0,1,2};
        g_Modeling.VertexColor={0,.5f,1};
        g_Modeling.BrushRadius=2.f;
        g_Modeling.BrushStrength=.5f;
        StudioMesh surface;
        surface.Positions={0,0,0, 1,0,0, 2,0,0, 0,1,0, 1,1,0, 2,1,0};
        surface.Faces={{0,1,4,3},{1,2,5,4}};
        Model::SetEditable(object,surface);
        g_ObjectHistory.Clear();
        assert(!g_ModelBusy);
        const float target[3]={0,0,0};
        ImGui::CreateContext();
        auto &io=ImGui::GetIO();
        io.IniFilename=nullptr;
        io.DisplaySize={800,600};
        io.ConfigInputTrickleEventQueue=false;
        unsigned char *pixels=nullptr;
        int w=0,h=0;
        io.Fonts->GetTexDataAsRGBA32(&pixels,&w,&h);
        g_Studio.SceneMin={0,0};
        g_Studio.SceneSize=io.DisplaySize;
        g_Studio.SceneHovered=true;
        g_Selection.Tool=0;
        const bool oldXRay=g_Selection.XRay;
        io.AddKeyEvent(ImGuiKey_P,true);
        StudioMatrix strokeView,projection;
        StudioCameraMatrices(16,0,0,target,800.f/600.f,g_Preferences.Fov,g_Preferences.FarClip,strokeView,projection);
        const auto clip=StudioMultiply(projection,StudioMultiply(strokeView,StudioObjectMatrix(object)));
        auto frame=[&](uint32_t index,bool down,bool escape=false) {
            const auto cursor=StudioProjectPoint(clip,Model::Point(surface,index),0,0,800,600);
            assert(cursor.Valid);
            io.AddMousePosEvent(cursor.X,cursor.Y);
            io.AddMouseButtonEvent(0,down);
            io.AddKeyEvent(ImGuiKey_Escape,escape);
            ImGui::NewFrame();
            ImGui::Begin("Vertex stamp viewport");
            DrawModelSelection(16,0,0,target);
            ImGui::End();
            ImGui::EndFrame();
        };
        g_Selection.XRay=false;
        frame(0,true);frame(0,false);
        assert(!g_ModelBusy && g_Modeling.Stroke.Path.empty());
        g_Selection.XRay=true;
        frame(3,true);frame(3,false);
        assert(!g_ModelBusy && g_Modeling.Stroke.Path.empty());
        frame(0,true);frame(2,true);
        assert(g_Modeling.Stroke.Path.size()==2 && g_Objects[0].VertexColors.empty());
        frame(2,true,true);frame(2,false);
        assert(!g_ModelBusy && g_Modeling.Stroke.Path.empty());
        frame(0,true);
        g_Modeling.Selected.erase(1);
        frame(2,true);frame(2,false);
        g_Modeling.Selected.insert(1);
        assert(!g_ModelBusy && g_Modeling.Stroke.Path.empty());
        frame(0,true);
        object.Position[1]=1.f;
        frame(2,false);
        object.Position[1]=0.f;
        assert(!g_ModelBusy && g_Modeling.Stroke.Path.empty());
        frame(0,true);
        g_Studio.SceneHovered=false;
        frame(0,false);
        g_Studio.SceneHovered=true;
        assert(!g_ModelBusy && g_Modeling.Stroke.Path.empty());
        assert(g_ObjectHistory.States.empty() && g_Objects[0].VertexColors.empty());
        frame(0,true);frame(0,true);
        assert(g_Modeling.Stroke.Path.size()==1 && !g_ModelBusy);
        frame(0,false);
        assert(g_ModelBusy);
        g_ModelJob.wait(); PollModelJob();
        assert((g_Modeling.Selected==std::set<uint32_t>{0,1,2}));
        const auto first=g_Objects[0].VertexColors;
        assert(first.size()==18 && first[0]==.5f && first[1]==.75f);
        assert(first[3]==.75f && first[4]==.875f);
        frame(0,true);frame(2,true);frame(2,true);
        assert(!g_ModelBusy && g_Objects[0].VertexColors==first && g_Modeling.Stroke.Path.size()==2);
        frame(2,false);
        assert(g_ModelBusy && g_Modeling.Stroke.Path.empty());
        g_Selection.XRay=oldXRay;
        ImGui::DestroyContext();
        g_ModelJob.wait(); PollModelJob();
        assert((g_Modeling.Selected==std::set<uint32_t>{0,1,2}));
        const auto painted=Model::Editable(g_Objects[0]);
        assert(painted.Positions==surface.Positions && painted.Faces==surface.Faces);
        assert(painted.Colors.size()==18 && painted.Colors[0]==.25f && painted.Colors[1]==.625f);
        assert(painted.Colors[3]==.375f && painted.Colors[4]==.6875f);
        assert(painted.Colors[6]==.5f && painted.Colors[7]==.75f);
        for(size_t i=9;i<painted.Colors.size();++i) assert(painted.Colors[i]==1.f);
        assert(g_ObjectHistory.Undo(g_Objects) && g_Objects[0].VertexColors==first);
        assert(g_ObjectHistory.Undo(g_Objects) && g_Objects[0].VertexColors.empty());
        assert(!g_ObjectHistory.Undo(g_Objects));
        assert(g_ObjectHistory.Redo(g_Objects) && g_Objects[0].VertexColors==first);
        assert(g_ObjectHistory.Redo(g_Objects) && g_Objects[0].VertexColors==painted.Colors);
        assert(SaveStudioProject(path));
        g_Objects.clear();
        assert(LoadStudioProject(path) && g_Objects[0].VertexColors==painted.Colors);
        assert(ExportGLB(glb));
        tinygltf::TinyGLTF reader; tinygltf::Model model; std::string err,warn;
        assert(reader.LoadBinaryFromFile(&model,&err,&warn,glb));
        auto index=model.meshes.at(0).primitives.at(0).attributes.at("COLOR_0");
        const auto &accessor=model.accessors.at(index);
        const auto &view=model.bufferViews.at(accessor.bufferView);
        const auto &data=model.buffers.at(view.buffer).data;
        const auto start=view.byteOffset+accessor.byteOffset;
        assert(accessor.componentType==TINYGLTF_COMPONENT_TYPE_FLOAT &&
               accessor.type==TINYGLTF_TYPE_VEC3 && accessor.count==6);
        assert(start+painted.Colors.size()*sizeof(float)<=data.size());
        assert(!std::memcmp(data.data()+start,painted.Colors.data(),painted.Colors.size()*sizeof(float)));
        std::remove(path); std::remove(glb);
        g_Modeling=ModelingState();
        std::cout << "PASS: P-click and drag, cancel, stale guard, per-stroke undo/redo, native reopen and exact GLB COLOR_0\n";
    }
    {
        const char* path = "tests/vertex-colors-roundtrip.lunoryx";
        InitializeStudio();
        g_Objects = {GameObject("Color fill")};
        g_Objects[0].Selected = true;
        g_SelectedObjectIndex = 0;
        g_Modeling = ModelingState();
        g_Modeling.Edit = true;
        StudioMesh surface;
        surface.Positions={0,0,0, 1,0,0, 2,0,0, 0,1,0, 1,1,0, 2,1,0};
        surface.Faces={{0,1,4,3},{1,2,5,4}};
        Model::SetEditable(g_Objects[0],surface);
        SelectMeshBoundaryEdges();
        assert(g_Modeling.Mode==1 && g_Modeling.Edges.size()==7 && g_Modeling.Selected.size()==6);
        for(auto index:g_Modeling.Selected) {
            const auto &edge=g_Modeling.Edges.at(index);
            assert(Model::Edge(edge.first,edge.second)!=Model::Edge(1,4));
        }
        g_Modeling.Mode=0;
        const auto initial = Model::Editable(g_Objects[0]);
        assert(initial.Colors.empty() && initial.Positions.size() > 3);
        g_Modeling.Selected = {0};
        InvertModelSelection();
        assert(!g_Modeling.Selected.count(0) && g_Modeling.Selected.size()+1 == initial.Positions.size()/3);
        InvertModelSelection();
        assert(g_Modeling.Selected == std::set<uint32_t>{0});
        g_ObjectHistory.Clear();
        QueueFillSelectedVertexColors({.25f,.5f,.75f});
        assert(g_ModelBusy);
        g_ModelJob.wait();PollModelJob();
        const auto colored = Model::Editable(g_Objects[0]).Colors;
        assert(colored.size()==initial.Positions.size() && colored[0]==.25f && colored[1]==.5f && colored[2]==.75f && colored[3]==1);
        assert(g_ObjectHistory.Undo(g_Objects) && Model::Editable(g_Objects[0]).Colors.empty());
        assert(g_ObjectHistory.Redo(g_Objects) && Model::Editable(g_Objects[0]).Colors==colored);
        assert(SaveStudioProject(path) && LoadStudioProject(path));
        assert(Model::Editable(g_Objects[0]).Colors==colored);
        assert(ExportGLB("tests/vertex-colors-roundtrip.glb"));
        tinygltf::TinyGLTF reader; tinygltf::Model gltf; std::string err,warn;
        assert(reader.LoadBinaryFromFile(&gltf,&err,&warn,"tests/vertex-colors-roundtrip.glb"));
        assert(gltf.meshes.at(0).primitives.at(0).attributes.count("COLOR_0")==1);
        std::remove(path);std::remove("tests/vertex-colors-roundtrip.glb");
        g_Modeling=ModelingState();
        std::cout << "PASS: boundary/invert mesh selection, vertex fill, undo/redo, native reopen and GLB colors\n";
    }
    TestSkySteps(packageKey);
    std::cout << "PASS: Lua bounds, stack recovery, hostile metamethods, GLB buffer round trip\n";
}
