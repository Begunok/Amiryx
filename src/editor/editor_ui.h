#include "src/editor/code_editor.h"
#pragma once
#include "imgui_internal.h"
#include "src/render/viewport_target.h"
#include "src/editor/editor_docs.h"
#include "src/editor/build_info.h"
#include "src/editor/editor_guide_data.h"
#include <array>
#include <fstream>

struct StudioState {
    bool ShowExplorer=true,ShowProperties=true,ShowTools=true,ShowOutput=true,ShowDocs=false;
    bool FullscreenCode=false,WasFullscreen=false,SceneActive=true,SceneHovered=false;
    bool SculptEnabled=false,SculptSymmetry=false,HasSculptUndo=false,BrushHit=false,ResetLayout=false;
    int ActiveScript=0,RequestDocument=-2,RequestTool=-1,BrushMode=0;
    float BrushRadius=.4f,BrushStrength=.1f;
    float Snap=.5f;
    int TransformMode=1;
    bool LocalTransform=false,TransformSnap=false,TransformDragging=false;
    ImVec2 SceneMin={0,0},SceneSize={1,1};
    Vec3 BrushWorld={0,0,0};
    CharacterConfig Character;
    ScriptDocuments Scripts;
};
static StudioState g_Studio;
static ScriptDocuments& StudioScripts(){return g_Studio.Scripts;}
static bool g_ModelBusy=false;
static bool g_ShowNodes=false;
static bool g_ShowUV=false;
static GameObject g_SculptUndo("Sculpt Undo");
static GLuint g_LogoTexture=0;
#include "src/editor/editor_project.h"
#include "src/io/game_package.h"

static void SelectObject(int index,bool toggle=false) {
    if(index<0||size_t(index)>=g_Objects.size())return;
    if(!toggle)for(auto& o:g_Objects)o.Selected=false;
    g_Objects[size_t(index)].Selected=toggle?!g_Objects[size_t(index)].Selected:true;
    g_SelectedObjectIndex=g_Objects[size_t(index)].Selected?index:-1;
}
static void NewScript(bool module=false) {
    for(size_t i=0;i<g_Studio.Scripts.size();++i)if(!g_Studio.Scripts[i].Allocated) {
        g_ScriptEditors[i]=ScriptEditorTab{};
        auto& script=g_Studio.Scripts[i];script.Open=true;script.Allocated=true;script.Code[0]='\0';script.Module=module;
        std::snprintf(script.Name,sizeof(script.Name),"%s%d.%s",module?"Module":"Script",int(i)+1,"amiryx");
        std::snprintf(script.Code,sizeof(script.Code),"%s",module?"local Module = {}\n\nfunction Module.greet()\n    return \"Hello from an Amiryx module\"\nend\n\nreturn Module\n":"-- Amiryx Scripting: shared scene API, stable handles and project modules.\nlocal actor = amiryx.create(\"Amiryx Cube\", \"cube\")\nactor:position(0, 1, 0)\n\nfunction on_update(dt)\n    -- actor remains valid when other objects are removed.\nend\n");
        g_TextHistories[i]=TextEditHistory();g_TextHistories[i].Capture(script.Code);
        g_Studio.ActiveScript=int(i);g_Studio.RequestDocument=int(i);g_ObjectHistory.Capture(g_Objects);if(!g_ProjectDirectory.empty())SyncProjectFiles();return;
    }
    AppendConsole("All 32 script slots are in use. Delete an unused script to create another.\n");
}
static void InitializeStudio() {
    auto& main=g_Studio.Scripts[0];main.Open=true;main.Allocated=true;
    std::snprintf(main.Name,sizeof(main.Name),"Main.lua");
    std::snprintf(main.Code,sizeof(main.Code),"%s",g_ScriptBuffer);
}
static bool SceneContains(float x,float y) {
    return g_Studio.SceneActive&&x>=g_Studio.SceneMin.x&&y>=g_Studio.SceneMin.y&&x<g_Studio.SceneMin.x+g_Studio.SceneSize.x&&y<g_Studio.SceneMin.y+g_Studio.SceneSize.y;
}
static void BuildStudioLayout(ImGuiID dockspace,const ImGuiViewport* viewport) {
    if(ImGui::DockBuilderGetNode(dockspace)&&!g_Studio.ResetLayout)return;
    g_Studio.ResetLayout=false;
    ImGui::DockBuilderRemoveNode(dockspace);
    ImGui::DockBuilderAddNode(dockspace,ImGuiDockNodeFlags_DockSpace);
    ImGui::DockBuilderSetNodeSize(dockspace,viewport->WorkSize);
    ImGuiID center=dockspace,left,right,bottom,properties;
    ImGui::DockBuilderSplitNode(center,ImGuiDir_Right,.24f,&right,&center);
    ImGui::DockBuilderSplitNode(center,ImGuiDir_Left,.23f,&left,&center);
    ImGui::DockBuilderSplitNode(center,ImGuiDir_Down,.24f,&bottom,&center);
    ImGui::DockBuilderSplitNode(right,ImGuiDir_Down,.58f,&properties,&right);
    ImGui::DockBuilderDockWindow("Workspace",center);
    ImGui::DockBuilderDockWindow("Explorer",right);
    ImGui::DockBuilderDockWindow("Properties",properties);
    ImGui::DockBuilderDockWindow("Tools",left);
    ImGui::DockBuilderDockWindow("Output",bottom);
    ImGui::DockBuilderDockWindow("API Docs",bottom);
    ImGui::DockBuilderFinish(dockspace);
}
#include "src/editor/editor_animation.h"
#include "src/editor/editor_debug.h"
#include "src/runtime/game_gui.h"
#include "src/editor/editor_gui.h"
static bool g_RequestBuild=false;
static void StudioWindowMenu() {
    if(ImGui::BeginMenu(UiText("Window","Окно###Window"))) {
        ImGui::MenuItem(UiText("GUI Designer","Редактор интерфейса"),nullptr,&g_ShowGUI);
        ImGui::MenuItem(UiText("Animation","Анимация"),nullptr,&g_ShowAnimation);
        ImGui::MenuItem(UiText("Debugger","Отладчик"),nullptr,&g_ShowDebug);
        ImGui::MenuItem(UiText("Explorer","Объекты###Explorer"),nullptr,&g_Studio.ShowExplorer);
        ImGui::MenuItem(UiText("Properties","Свойства###Properties"),nullptr,&g_Studio.ShowProperties);
        ImGui::MenuItem(UiText("Tools","Инструменты"),nullptr,&g_Studio.ShowTools);
        ImGui::MenuItem(UiText("Output","Вывод###Output"),nullptr,&g_Studio.ShowOutput);
        ImGui::MenuItem(UiText("API Docs","Документация API"),nullptr,&g_Studio.ShowDocs);
        if(ImGui::MenuItem(UiText("Reset Layout","Сбросить расположение")))g_Studio.ResetLayout=true;
        ImGui::EndMenu();
    }
}
static void StepSceneHistory(bool redo);
static void StudioMenu(bool compact=false) {
    if(ImGui::MenuItem(UiText("Projects","Проекты")))RequestProjectAction(5);
    if(ImGui::MenuItem(UiText("Save project","Сохранить проект"),"Ctrl+S"))SaveCurrentProject();
    if(ImGui::MenuItem(UiText("Build Game","Собрать игру")))g_RequestBuild=true;
    if(ImGui::MenuItem(UiText("Open recovery","Открыть копию восстановления")))RequestProjectAction(2,ProjectRecoveryPath());
    if(!g_OpenedProject.empty()){
        auto previous=SiblingAssetPath(g_OpenedProject,".pre-1.4.recovery.lunoryx");
        if(ImGui::MenuItem(UiText("Open pre-1.4 recovery","Открыть копию до 1.4"),nullptr,false,AssetExists(previous)))RequestProjectAction(2,previous);
    }
    if(ImGui::BeginMenu(UiText("Edit","Правка###Edit"))) {
        ImGui::BeginDisabled(g_PhysicsRunning);
        if(ImGui::MenuItem(UiText("Undo scene edit","Отменить правку сцены"),"Ctrl+Z"))StepSceneHistory(false);
        if(ImGui::MenuItem(UiText("Redo scene edit","Повторить правку сцены"),"Ctrl+Y"))StepSceneHistory(true);
        ImGui::EndDisabled();ImGui::EndMenu();
    }
    if(ImGui::MenuItem(UiText("Nodes","Узлы")))g_ShowNodes=true;
    if(ImGui::MenuItem("UV"))g_ShowUV=true;
    if(ImGui::MenuItem(UiText("Audio","Звук")))g_ShowAudio=true;
    if(ImGui::MenuItem(UiText("Settings","Настройки")))g_Preferences.ShowSettings=true;
    if(!compact)StudioWindowMenu();
    if(ImGui::BeginMenu(UiText("Scripts","Скрипты###Scripts"))) {
        if(ImGui::MenuItem(UiText("New Script","Новый скрипт")))NewScript();
        if(ImGui::MenuItem(UiText("Run Active Script","Запустить текущий скрипт"),"F5")&&g_Studio.Scripts[g_Studio.ActiveScript].Open)RunStudioScript(size_t(g_Studio.ActiveScript));
        if(ImGui::MenuItem(UiText("Full Screen Editor","Полноэкранный редактор кода"),"F11",&g_Studio.FullscreenCode)&&g_Studio.FullscreenCode)g_Studio.RequestDocument=g_Studio.ActiveScript;
        if(ImGui::MenuItem(UiText("Delete Active Script","Удалить текущий скрипт"))){g_Studio.Scripts[g_Studio.ActiveScript].Allocated=false;g_Studio.Scripts[g_Studio.ActiveScript].Open=false;}
        ImGui::EndMenu();
    }
    if(ImGui::BeginMenu(UiText("Help","Справка###Help"))) {
        ImGui::TextDisabled("%s",StudioBuildInfo());
        ImGui::Separator();
        if(ImGui::MenuItem(UiText("Copy build info","Скопировать сведения о сборке")))ImGui::SetClipboardText(StudioBuildInfo());
        ImGui::EndMenu();
    }
    ImGui::BeginDisabled(g_ModelBusy);
    const char* play=g_PhysicsRunning?UiText("Stop Simulation","Остановить симуляцию"):UiText("Play Simulation","Запустить симуляцию");
    if(compact?ImGui::MenuItem(play):ImGui::Button(play)) {
        if(g_PhysicsRunning)StopSimulation();else StartSimulation();
    }
    ImGui::EndDisabled();
    if(!compact)ImGui::SameLine();
}
static Vec3 CameraVector(Vec3 v,float pitch,float yaw) {
    const float toRad=-PI/180;
    float a=pitch*toRad,c=std::cos(a),s=std::sin(a),y=c*v.y-s*v.z;
    v.z=s*v.y+c*v.z;v.y=y;
    a=yaw*toRad;c=std::cos(a);s=std::sin(a);float x=c*v.x+s*v.z;
    v.z=-s*v.x+c*v.z;v.x=x;return v;
}
#include "src/editor/editor_modeling.h"
#include "src/editor/editor_nodes.h"
#include "src/editor/editor_uv.h"
#include "src/editor/editor_game.h"
#include "src/editor/editor_gizmo.h"
#include "src/editor/editor_selection.h"

static void SceneInteraction(float distance,float pitch,float yaw,const float target[3],float dt) {
    if(g_Selection.Tool!=0||g_AnimationPreview||ImGui::IsMouseDown(1))return;
    auto& io=ImGui::GetIO();
    if(!g_Studio.SceneHovered||g_Modeling.Edit)return;
    Vec3 camera=CameraVector({0,0,distance},pitch,yaw);
    camera.x+=target[0];camera.y+=target[1];camera.z+=target[2];
    float nx=(io.MousePos.x-g_Studio.SceneMin.x)/g_Studio.SceneSize.x*2-1;
    float ny=1-(io.MousePos.y-g_Studio.SceneMin.y)/g_Studio.SceneSize.y*2;
    float tangent=std::tan(g_Preferences.Fov*PI/360),aspect=g_Studio.SceneSize.x/g_Studio.SceneSize.y;
    Vec3 ray=CameraVector({nx*aspect*tangent,ny*tangent,-1},pitch,yaw);
    float length=float(std::sqrt(Dot(ray,ray)));ray.x/=length;ray.y/=length;ray.z/=length;
    if(g_Studio.SculptEnabled&&g_SelectedObjectIndex>=0&&size_t(g_SelectedObjectIndex)<g_Objects.size()&&!g_PhysicsRunning) {
        auto& object=g_Objects[size_t(g_SelectedObjectIndex)];
        if(object.Vertices.empty()){if(!ImGui::IsMouseDown(0)||!MakeEditable(object))return;}
        if(!object.Modifiers.empty()||!object.GeometryNodes.empty())return;
        Vec3 hit;float nearest=10000;
        if(RaycastObject(object,camera,ray,hit,nearest)) {
            g_Studio.BrushHit=TransformPoint(object,hit,g_Studio.BrushWorld);
            const float worldScale=std::max(std::abs(object.Scale[0]),std::max(std::abs(object.Scale[1]),std::abs(object.Scale[2])));
            const float dx=g_Studio.BrushWorld.x-camera.x,dy=g_Studio.BrushWorld.y-camera.y,dz=g_Studio.BrushWorld.z-camera.z;
            const float hitDistance=std::sqrt(dx*dx+dy*dy+dz*dz);
            const float pixels=g_Studio.BrushRadius*worldScale*g_Studio.SceneSize.y/(2*tangent*std::max(.1f,hitDistance));
            auto* overlay=ImGui::GetForegroundDrawList();overlay->PushClipRect(g_Studio.SceneMin,ImVec2(g_Studio.SceneMin.x+g_Studio.SceneSize.x,g_Studio.SceneMin.y+g_Studio.SceneSize.y),true);
            overlay->AddCircle(io.MousePos,std::max(4.f,std::min(500.f,pixels)),IM_COL32(90,225,235,230),48,1.5f);overlay->AddCircleFilled(io.MousePos,2,IM_COL32(255,195,85,255));overlay->PopClipRect();
            if(ImGui::IsMouseClicked(ImGuiMouseButton_Left)){g_SculptUndo=object;g_Studio.HasSculptUndo=true;}
            if(ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
                float strength=g_Studio.BrushStrength*std::min(dt,.05f)*12;
                if(io.KeyShift)strength=-strength;
                if(!SculptBrush(object,hit,g_Studio.BrushRadius,strength,g_Studio.BrushMode,g_Studio.SculptSymmetry))AppendConsole("Sculpt rejected: invalid brush or geometry limit.\n");
            }
        }
    } else if(ImGui::IsMouseClicked(ImGuiMouseButton_Left)&&!ImGuizmo::IsOver()&&!ImGuizmo::IsUsing()) {
        int selected=-1;float nearest=10000;Vec3 hit;
        for(size_t i=0;i<g_Objects.size();++i)if(g_Objects[i].Visible&&RaycastObject(g_Objects[i],camera,ray,hit,nearest))selected=int(i);
        if(selected>=0)SelectObject(selected,io.KeyCtrl||io.KeyShift);
        else if(!io.KeyCtrl&&!io.KeyShift){for(auto& o:g_Objects)o.Selected=false;g_SelectedObjectIndex=-1;}
    }
}
static void RenderWorkspace(float distance,float pitch,float yaw,const float target[3],float dt) {
    const auto* viewport=ImGui::GetMainViewport();
    ImGuiWindowFlags flags=0;
    if(g_Studio.FullscreenCode) {
        ImGui::SetNextWindowDockID(0,ImGuiCond_Always);
        ImGui::SetNextWindowPos(viewport->WorkPos);ImGui::SetNextWindowSize(viewport->WorkSize);
        flags=ImGuiWindowFlags_NoDocking|ImGuiWindowFlags_NoTitleBar|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoResize;
    } else if(g_Studio.WasFullscreen)g_Studio.ResetLayout=true;
    g_Studio.WasFullscreen=g_Studio.FullscreenCode;
    g_Studio.SceneActive=false;g_Studio.BrushHit=false;
    ImGui::SetNextWindowBgAlpha(1.0f);
    // Keep the original English ImGui IDs, including the dock target and tab.
    if(ImGui::Begin(UiText("Workspace","Рабочая область###Workspace"),nullptr,flags)) {
        // Avoid clipping longer labels when a side panel narrows the scene.
        const auto next=[right=ImGui::GetCursorScreenPos().x+ImGui::GetContentRegionAvail().x](float width){
            if(ImGui::GetItemRectMax().x+ImGui::GetStyle().ItemSpacing.x+width<=right)ImGui::SameLine();
        };
        const auto nextLabel=[&](const char* label,bool toggle){
            const auto& style=ImGui::GetStyle();
            const float extra=toggle?ImGui::GetFrameHeight()+style.ItemInnerSpacing.x:2*style.FramePadding.x;
            next(ImGui::CalcTextSize(label,nullptr,true).x+extra);
        };
        if(ImGui::Button(UiText("+ Script","+ Скрипт###+ Script"))) { NewScript(); }
        const auto fullscreen=g_Studio.FullscreenCode
            ? UiText("Restore (F11)","Вернуть (F11)###Restore (F11)")
            : UiText("Full Screen (F11)","Во весь экран (F11)###Full Screen (F11)");
        nextLabel(fullscreen,false);
        if(ImGui::Button(fullscreen)){g_Studio.FullscreenCode=!g_Studio.FullscreenCode;if(g_Studio.FullscreenCode)g_Studio.RequestDocument=g_Studio.ActiveScript;}
        const auto reference=UiText("API Reference","Справка по API###API Reference");
        nextLabel(reference,false);
        if(ImGui::Button(reference)){g_Studio.ShowDocs=true;g_Studio.FullscreenCode=false;}
        if(ImGui::BeginTabBar("StudioDocuments",ImGuiTabBarFlags_Reorderable|ImGuiTabBarFlags_FittingPolicyScroll)) {
            ImGuiTabItemFlags sceneFlags=g_Studio.RequestDocument==-2?ImGuiTabItemFlags_SetSelected:0;
            if(ImGui::BeginTabItem(UiText("Scene","Сцена###Scene"),nullptr,sceneFlags)) {
                if(g_Studio.RequestDocument==-2)g_Studio.RequestDocument=-1;
                ImGui::BeginDisabled(g_PhysicsRunning||g_ModelBusy||g_AnimationPreview);
                const auto modeLabel=g_Modeling.Edit
                    ? UiText("Edit Mode (Tab)","Правка (Tab)###Edit Mode (Tab)")
                    : UiText("Object Mode (Tab)","Объекты (Tab)###Object Mode (Tab)");
                if(ImGui::Button(modeLabel))ToggleModelEdit();
                if(g_Modeling.Edit){
                    next(130);
                    const char* elements[]={UiText("Vertex (1)","Вершина (1)###Vertex (1)"),
                                            UiText("Edge (2)","Ребро (2)###Edge (2)"),
                                            UiText("Face (3)","Грань (3)###Face (3)")};
                    ImGui::SetNextItemWidth(130);
                    if(ImGui::Combo("##elements",&g_Modeling.Mode,elements,3))g_Modeling.Selected.clear();
                }
                const char* selectors[]={UiText("Click","Щелчок###Click"),UiText("Box (B)","Рамка (B)###Box (B)"),
                                         UiText("Circle (C)","Круг (C)###Circle (C)")};
                next(125);ImGui::SetNextItemWidth(125);ImGui::Combo("##selection",&g_Selection.Tool,selectors,3);
                const auto toggle=[&](const char* label,bool* value){nextLabel(label,true);ImGui::Checkbox(label,value);};
                if(g_Modeling.Edit)toggle(UiText("X-ray","Рентген###X-ray"),&g_Selection.XRay);
                ImGui::EndDisabled();
                toggle(UiText("Free Fly","Полёт###Free Fly"),&g_Preferences.FreeFly);
                const char* shading[]={UiText("Wireframe","Каркас###Wireframe"),UiText("Solid","Сплошной###Solid"),
                                       UiText("Material PBR","Материал PBR###Material PBR"),
                                       UiText("Rendered PBR","Рендер PBR###Rendered PBR")};
                ImGui::SetNextItemWidth(160);
                ImGui::Combo(UiText("View shading","Отображение###View shading"),&g_Preferences.ViewportShading,shading,4);
                const char* modes[]={UiText("Select (Q)","Выбор (Q)###Select (Q)"),UiText("Move (W)","Перенос (W)###Move (W)"),
                                     UiText("Rotate (E)","Поворот (E)###Rotate (E)"),UiText("Scale (R)","Масштаб (R)###Scale (R)")};
                for(int mode=0;mode<4;++mode){if(mode)nextLabel(modes[mode],true);if(ImGui::RadioButton(modes[mode],g_Studio.TransformMode==mode)){g_Studio.TransformMode=mode;g_Studio.SculptEnabled=false;}}
                toggle(UiText("Local","Локально###Local"),&g_Studio.LocalTransform);
                toggle(UiText("Snap","Привязка###Snap"),&g_Studio.TransformSnap);
                ImGui::PushTextWrapPos(0);
                const auto hint=g_Studio.SculptEnabled
                    ? UiText("SCULPT: LMB brush | Shift: invert","Скульптинг | ЛКМ: кисть | Shift: инверсия")
                    : g_Preferences.FreeFly
                        ? UiText("RMB + WASD fly | Q/E down/up | Shift fast | B box | C circle | Esc click",
                                 "ПКМ + WASD: полёт | Q/E: вниз/вверх | Shift: быстрее | B: рамка | C: круг | Esc: щелчок")
                        : UiText("RMB orbit | MMB pan | Wheel zoom | Shift add | Ctrl subtract",
                                 "ПКМ: вращение | СКМ: сдвиг | Колесо: масштаб | Shift: добавить | Ctrl: убрать");
                ImGui::TextDisabled("%s",hint);
                ImGui::PopTextWrapPos();
                g_Studio.SceneMin=ImGui::GetCursorScreenPos();g_Studio.SceneSize=ImGui::GetContentRegionAvail();
                if(g_Studio.SceneSize.x<1) { g_Studio.SceneSize.x=1; }
                if(g_Studio.SceneSize.y<1) { g_Studio.SceneSize.y=1; }
                g_Studio.SceneActive=true;
                ImGui::Image(ImTextureID(g_ViewportTarget.Color),g_Studio.SceneSize,ImVec2(0,1),ImVec2(1,0));
                g_Studio.SceneHovered=ImGui::IsItemHovered();
                if(!g_Modeling.Edit)RenderTransformGizmo(distance,pitch,yaw,target);
                UpdateSelectionGesture();SelectObjectsGesture(distance,pitch,yaw,target);
                DrawModelSelection(distance,pitch,yaw,target);
                SceneInteraction(distance,pitch,yaw,target,dt);
                ImGui::EndTabItem();
            }
            for(size_t i=0;i<g_Studio.Scripts.size();++i) {
                auto& doc=g_Studio.Scripts[i];if(!doc.Open)continue;
                ImGui::PushID(int(i));
                ImGuiTabItemFlags tabFlags=g_Studio.RequestDocument==int(i)?ImGuiTabItemFlags_SetSelected:0;
                char tabLabel[96];std::snprintf(tabLabel,sizeof(tabLabel),"%s###Script%d",doc.Name,int(i));
                if(ImGui::BeginTabItem(tabLabel,&doc.Open,tabFlags)) {
                    g_Studio.ActiveScript=int(i);if(g_Studio.RequestDocument==int(i))g_Studio.RequestDocument=-1;
                    if(ImGui::Button(UiText("Run (F5)","Запустить (F5)###Run (F5)"))) { RunStudioScript(i); }
                    ImGui::SameLine();
                    ImGui::SetNextItemWidth(200);ImGui::InputText(UiText("Name","Имя###Name"),doc.Name,sizeof(doc.Name));
                    RenderCodeEditor(i);
                    ImGui::EndTabItem();
                }
                ImGui::PopID();
            }
            ImGui::EndTabBar();
        }
    }
    ImGui::End();
}
static const char* ExplorerPrimitiveRu(MeshType type) {
    switch(type) {
        case MeshType::Pyramid: return "Пирамида";
        case MeshType::Sphere: return "Сфера";
        case MeshType::Cylinder: return "Цилиндр";
        case MeshType::Plane: return "Плоскость";
        default: return "Куб";
    }
}
static void RenderExplorer() {
    if(!g_Studio.ShowExplorer)return;
    if(ImGui::Begin(UiText("Explorer","Объекты###Explorer"),&g_Studio.ShowExplorer)) {
        ImGui::SetNextItemWidth(-1);
        ImGui::InputTextWithHint("##Search",UiText("Filter objects...","Поиск по имени..."),g_OutlinerFilter,sizeof(g_OutlinerFilter));
        if(ImGui::TreeNodeEx(UiText("Workspace","Сцена###Workspace"),ImGuiTreeNodeFlags_DefaultOpen)) {
            for(size_t i=0;i<g_Objects.size();++i) {
                auto& o=g_Objects[i];if(g_OutlinerFilter[0]&&o.Name.find(g_OutlinerFilter)==std::string::npos)continue;
                ImGui::PushID(int(o.Id));
                // Retain the old row ID (including the original 256-byte limit).
                // Only the caption changes. Object names are also used by scripts.
                char key[256],localized[640];
                const char* type=o.Character?"Character":(o.Vertices.empty()?GetMeshTypeName(o.Type):"Mesh");
                std::snprintf(key,sizeof(key),"[%s] %s%s",type,o.Name.c_str(),o.Visible?"":" (hidden)");
                const char* label=key;
                if(g_Preferences.InterfaceLanguage==1) {
                    const char* kind=o.Character?"Персонаж":(!o.Vertices.empty()?"Сетка":ExplorerPrimitiveRu(o.Type));
                    // Keep a final '#' in the name separate from the ID separator.
                    const char* suffix=!o.Visible?" (скрыт)":(!o.Name.empty()&&o.Name.back()=='#'?" ":"");
                    std::snprintf(localized,sizeof(localized),"[%s] %s%s###%s",kind,o.Name.c_str(),suffix,key);
                    label=localized;
                }
                if(ImGui::Selectable(label,o.Selected))SelectObject(int(i),ImGui::GetIO().KeyCtrl||ImGui::GetIO().KeyShift);
                ImGui::PopID();
            }
            ImGui::TreePop();
        }
        if(ImGui::TreeNodeEx(UiText("Scripts","Скрипты###Scripts"),ImGuiTreeNodeFlags_DefaultOpen)) {
            for(size_t i=0;i<g_Studio.Scripts.size();++i)if(g_Studio.Scripts[i].Allocated) {
                ImGui::PushID(int(i));if(ImGui::Selectable(g_Studio.Scripts[i].Name,g_Studio.ActiveScript==int(i)&&!g_Studio.SceneActive)){g_Studio.Scripts[i].Open=true;g_Studio.RequestDocument=int(i);}ImGui::PopID();
            }
            if(ImGui::Button(UiText("Create...","Создать...###Create...")))ImGui::OpenPopup("Create project script");
            if(ImGui::BeginPopup("Create project script")) {
                if(ImGui::MenuItem(UiText("Amiryx script","Скрипт Amiryx###Amiryx script")))NewScript(false);
                if(ImGui::MenuItem(UiText("Amiryx module","Модуль Amiryx###Amiryx module")))NewScript(true);
                ImGui::EndPopup();
            }
            ImGui::PushTextWrapPos(0);
            ImGui::TextDisabled("%s",g_ProjectDirectory.empty()
                ? UiText("Open a project folder to keep script files on disk.","Откройте папку проекта, чтобы сохранять скрипты на диске.")
                : UiText("Scripts are stored in the project scripts/ folder.","Скрипты хранятся в папке scripts/ внутри проекта."));
            ImGui::PopTextWrapPos();
            ImGui::TreePop();
        }
        if(ImGui::Selectable(UiText("Sounds / Audio","Звук###Sounds / Audio")))g_ShowAudio=true;
        if(ImGui::Selectable(UiText("Environment / Skybox","Окружение и небо###Environment / Skybox"))){g_Studio.ShowTools=true;g_Studio.RequestTool=3;}
        if(ImGui::Selectable(UiText("Documentation","Документация###Documentation")))g_Studio.ShowDocs=true;
        ImGui::PushTextWrapPos(0);
        ImGui::TextDisabled("%s",UiText("Ctrl+click: multi-select","Ctrl + щелчок: выбрать несколько объектов"));
        ImGui::PopTextWrapPos();
    }
    ImGui::End();
}
static void EditVector3(const char* label,float values[3],float speed,float low=-1000000,float high=1000000) {
    float edited[3]={values[0],values[1],values[2]};
    if(ImGui::DragFloat3(label,edited,speed,low,high,"%.3f",ImGuiSliderFlags_AlwaysClamp)) {
        bool valid=true;for(float value:edited)valid&=std::isfinite(value)&&value>=low&&value<=high;
        if(valid)std::copy(edited,edited+3,values);
    }
}
static void EditColor(const char* label,float values[3]) {
    float edited[3]={values[0],values[1],values[2]};
    if(ImGui::ColorEdit3(label,edited)) {
        bool valid=true;for(float value:edited)valid&=std::isfinite(value);
        if(valid)for(int k=0;k<3;++k)values[k]=std::max(0.0f,std::min(1.0f,edited[k]));
    }
}
static void EditScalar(const char* label,float& value,float low,float high) {
    float edited=value;if(ImGui::SliderFloat(label,&edited,low,high,"%.3f",ImGuiSliderFlags_AlwaysClamp)&&std::isfinite(edited))value=std::max(low,std::min(high,edited));
}
static void SamePanelLineIfFits(const char* label,bool checkbox=false) {
    const auto& style=ImGui::GetStyle();
    const float extra=checkbox?ImGui::GetFrameHeight()+style.ItemInnerSpacing.x:2*style.FramePadding.x;
    const float right=ImGui::GetCursorScreenPos().x+ImGui::GetContentRegionAvail().x;
    if(ImGui::GetItemRectMax().x+style.ItemSpacing.x+ImGui::CalcTextSize(label,nullptr,true).x+extra<=right)
        ImGui::SameLine();
}
static void RenderProperties(float target[3]) {
    if(!g_Studio.ShowProperties)return;
    if(ImGui::Begin(UiText("Properties","Свойства###Properties"),&g_Studio.ShowProperties)) {
        int index=g_SelectedObjectIndex;
        if(index>=0&&size_t(index)<g_Objects.size()&&!g_AnimationPreview) {
            auto& o=g_Objects[size_t(index)];char name[256];std::snprintf(name,sizeof(name),"%s",o.Name.c_str());
            if(ImGui::InputText(StudioPropertyField("Name","Имя###Name"),name,sizeof(name)))o.Name=name;
            ImGui::PushTextWrapPos(0);
            ImGui::TextDisabled(UiText("Index %d | %s","Индекс %d | %s"),index,o.Character?UiText("Character","Персонаж"):
                                (o.Vertices.empty()?UiText("Primitive","Примитив"):UiText("Editable Mesh","Редактируемая сетка")));
            ImGui::PopTextWrapPos();
            ImGui::Checkbox(UiText("Visible","Видимый###Visible"),&o.Visible);
            const char* wire=UiText("Wireframe","Каркас###Wireframe");
            SamePanelLineIfFits(wire,true);
            ImGui::Checkbox(wire,&o.Wireframe);
            EditVector3(StudioPropertyField("Position","Положение###Position"),o.Position,.05f);
            EditVector3(StudioPropertyField("Rotation (deg)","Поворот (°)###Rotation (deg)"),o.Rotation,.5f,-36000,36000);
            EditVector3(StudioPropertyField("Scale","Масштаб###Scale"),o.Scale,.02f,.01f,100);
            EditColor(StudioPropertyField("Base Color","Основной цвет###Base Color"),o.Color);
            EditScalar(StudioPropertyField("Metallic","Металличность###Metallic"),o.Metallic,0,1);
            EditScalar(StudioPropertyField("Roughness","Шероховатость###Roughness"),o.Roughness,0,1);
            if(ImGui::CollapsingHeader(UiText("Physics / Character","Физика и персонаж###Physics / Character"),ImGuiTreeNodeFlags_DefaultOpen)) {
                ImGui::Checkbox(UiText("Solid collider","Столкновения###Solid collider"),&o.Solid);
                const char* triggers[]={UiText("None","Нет###None"),UiText("Killzone","Гибель###Killzone"),
                                        UiText("Checkpoint","Контрольная точка###Checkpoint"),
                                        UiText("Script trigger","Вызов скрипта###Script trigger")};
                if(ImGui::Combo(StudioPropertyField("Trigger","Тип зоны###Trigger"),&o.Trigger,triggers,4)&&o.Trigger)o.Dynamic=false;
                ImGui::TextWrapped("%s",UiText(
                    "Triggers are non-solid AABB volumes. Killzones respawn dynamic actors; checkpoints update the character spawn. Lua: on_trigger(event, zone, actor).",
                    "Зоны (AABB) не мешают движению. Зона гибели возвращает подвижный объект на старт. Контрольная точка меняет место возрождения персонажа. Lua: on_trigger(event, zone, actor)."));
                ImGui::Checkbox(UiText("Dynamic","Подвижный###Dynamic"),&o.Dynamic);
                if(ImGui::Checkbox(UiText("Character Controller","Игровой персонаж###Character Controller"),&o.Character)&&o.Character){o.Dynamic=true;o.Restitution=0;}
                EditScalar(StudioPropertyField("Mass","Масса###Mass"),o.Mass,.01f,10000);
                EditScalar(StudioPropertyField("Bounce","Отскок###Bounce"),o.Restitution,0,1);
                EditScalar(StudioPropertyField("Friction","Трение###Friction"),o.Friction,0,20);
                EditVector3(StudioPropertyField("Velocity","Скорость###Velocity"),o.Velocity,.1f,-10000,10000);
                if(o.Character){
                    EditScalar(StudioPropertyField("Move Speed","Скорость ходьбы###Move Speed"),o.MoveSpeed,.1f,30);
                    EditScalar(StudioPropertyField("Jump Speed","Скорость прыжка###Jump Speed"),o.JumpSpeed,0,20);
                }
            }
            if(ImGui::CollapsingHeader(UiText("Custom Properties","Доп. свойства###Custom Properties"),ImGuiTreeNodeFlags_DefaultOpen)) {
                for(auto it=o.Properties.begin();it!=o.Properties.end();) {
                    ImGui::PushID(it->first.c_str());auto& value=it->second;
                    if(value.Type!=ObjectProperty::Boolean) {
                        const auto& style=ImGui::GetStyle();
                        const float caption=ImGui::CalcTextSize(it->first.c_str(),nullptr,true).x+style.ItemInnerSpacing.x;
                        const float button=ImGui::CalcTextSize("X").x+2*style.FramePadding.x+style.ItemSpacing.x;
                        const float room=ImGui::GetContentRegionAvail().x-caption-button;
                        ImGui::SetNextItemWidth(std::min(ImGui::CalcItemWidth(),std::max(80.f,room)));
                    }
                    if(value.Type==ObjectProperty::Number) {
                        double number=value.NumberValue;
                        if(ImGui::InputDouble(it->first.c_str(),&number)&&std::isfinite(number)&&std::abs(number)<=std::numeric_limits<float>::max())value.NumberValue=number;
                    }
                    else if(value.Type==ObjectProperty::Boolean)ImGui::Checkbox(it->first.c_str(),&value.BoolValue);
                    else {char text[1025];std::snprintf(text,sizeof(text),"%s",value.TextValue.c_str());if(ImGui::InputText(it->first.c_str(),text,sizeof(text)))value.TextValue=text;}
                    SamePanelLineIfFits("X");bool remove=ImGui::SmallButton("X");ImGui::PopID();
                    if(remove)it=o.Properties.erase(it);else ++it;
                }
                static char propertyName[65]="Health";static int type=0;
                ImGui::InputText(StudioPropertyField("Property Name","Имя свойства###Property Name"),propertyName,sizeof(propertyName));
                const char* types[]={UiText("Number","Число###Number"),UiText("Boolean","Да / нет###Boolean"),UiText("Text","Текст###Text")};
                ImGui::Combo(StudioPropertyField("Type","Тип###Type"),&type,types,3);
                if(ImGui::Button(UiText("Add Property","Добавить свойство###Add Property"))) {
                    ObjectProperty value;value.Type=ObjectProperty::Kind(type);
                    if(!SetProperty(o,propertyName,value))
                        AppendConsole(UiText("Property name must contain 1..64 bytes.\n","Длина имени свойства: от 1 до 64 байт.\n"));
                }
            }
            RenderMaterialTools(o);
            if(!o.Vertices.empty())ImGui::TextWrapped(UiText("%d vertices | %d triangles","Вершин: %d | Треугольников: %d"),int(o.Vertices.size()/3),int(o.Indices.size()/3));
            if(ImGui::Button(UiText("Focus","Навести камеру###Focus"))) { std::copy(o.Position,o.Position+3,target); }
            const char* duplicate=UiText("Duplicate","Создать копию###Duplicate");
            SamePanelLineIfFits(duplicate);
            if(ImGui::Button(duplicate)){int copy=DuplicateObject(g_Objects,index,o.Name+" Copy");SelectObject(copy);}
            const char* remove=UiText("Delete","Удалить###Delete");
            SamePanelLineIfFits(remove);
            if(ImGui::Button(remove)){g_Objects.erase(g_Objects.begin()+index);g_SelectedObjectIndex=-1;}
        } else ImGui::TextWrapped("%s",g_AnimationPreview
            ? UiText("Stop Animation preview to edit properties.","Остановите просмотр анимации, чтобы изменить свойства.")
            : UiText("Select an object in Explorer or click it in the Scene tab.","Выберите объект на панели «Объекты» или щёлкните по нему на вкладке «Сцена»."));
    }
    ImGui::End();
}
static void RenderSurfaceBrushControl() {
    ImGui::BeginDisabled(g_ModelBusy || g_PhysicsRunning || g_AnimationPreview);
    if(ImGui::Checkbox("Enable Surface Brush",&g_Studio.SculptEnabled) && g_Studio.SculptEnabled) {
        // Edit, Box and Circle consume LMB before the surface brush can see it.
        if(g_Modeling.Edit)ToggleModelEdit();
        g_Selection.Tool=0;
        g_Selection.Dragging=g_Selection.Paint=g_Selection.Replace=false;
    }
    ImGui::EndDisabled();
}
static void SpawnPrimitive(MeshType type) {
    g_Objects.emplace_back(GetMeshTypeName(type),type);SelectObject(int(g_Objects.size())-1);
}
// Use real text fields so exact values do not require dragging or a hidden
// modifier. Enter commits the value; Esc leaves the camera unchanged.
static bool EditorCameraNumber(const char* id,const char* label,float& value,float low,float high,const char* format="%.2f") {
    ImGui::TextUnformatted(label);
    ImGui::SetNextItemWidth(-FLT_MIN);
    float edited=value;
    if(!ImGui::InputFloat(id,&edited,0,0,format,ImGuiInputTextFlags_EnterReturnsTrue)||!std::isfinite(edited))
        return false;
    const float bounded=std::max(low,std::min(high,edited));
    if(bounded==value)return false;
    value=bounded;
    return true;
}
static void RenderEditorCameraFields(float& distance,float& pitch,float& yaw,float target[3]) {
    ImGui::TextWrapped("%s",UiText("Type a number and press Enter. Esc cancels.",
                                  "Введи число и нажми Enter. Esc отменяет ввод."));
    EditorCameraNumber("###CameraDistance",UiText("Distance","Расстояние"),distance,.2f,std::max(.2f,g_Preferences.FarClip*.25f));
    EditorCameraNumber("###CameraPitch",UiText("Pitch (degrees)","Наклон (градусы)"),pitch,-89,89);
    if(EditorCameraNumber("###CameraYaw",UiText("Yaw (degrees)","Поворот (градусы)"),yaw,-36000,36000))
        yaw=WrapYaw(yaw);
    ImGui::TextUnformatted(UiText("Camera target: X, Y, Z","Цель камеры: X, Y, Z"));
    ImGui::SetNextItemWidth(-FLT_MIN);
    float edited[3]={target[0],target[1],target[2]};
    if(ImGui::InputFloat3("###CameraTarget",edited,"%.3f",ImGuiInputTextFlags_EnterReturnsTrue)) {
        bool valid=true;
        for(float v:edited)valid&=std::isfinite(v)&&v>=-1000000.f&&v<=1000000.f;
        if(valid)std::copy(edited,edited+3,target);
    }
    bool changed=EditorCameraNumber("###CameraFlySpeed",UiText("Fly speed (units/s)","Скорость полёта (ед./с)"),
                                    g_Preferences.FlySpeed,.1f,1000);
    changed|=EditorCameraNumber("###CameraOrbit",UiText("Turn sensitivity","Скорость вращения"),
                                g_Preferences.OrbitSensitivity,.01f,3,"%.3f");
    changed|=EditorCameraNumber("###CameraPan",UiText("Pan sensitivity","Скорость сдвига"),
                                g_Preferences.PanSensitivity,.0001f,2,"%.4f");
    changed|=EditorCameraNumber("###CameraZoom",UiText("Zoom sensitivity","Скорость приближения"),
                                g_Preferences.ZoomSensitivity,.01f,10,"%.3f");
    if(changed&&!SaveEditorPreferences())
        AppendConsole(UiText("Could not save camera preferences.\n","Не удалось сохранить настройки камеры.\n"));
}
static void RenderTools(float& distance,float& pitch,float& yaw,float target[3]) {
    if(!g_Studio.ShowTools)return;
    if(ImGui::Begin("Tools",&g_Studio.ShowTools)&&ImGui::BeginTabBar("ToolTabs")) {
        const char* labels[]={"Build","Sculpt","Character","Environment"};
        for(int tab=0;tab<4;++tab) {
            ImGuiTabItemFlags flags=g_Studio.RequestTool==tab?ImGuiTabItemFlags_SetSelected:0;
            if(!ImGui::BeginTabItem(labels[tab],nullptr,flags))continue;
            if(g_Studio.RequestTool==tab)g_Studio.RequestTool=-1;
            if(tab==0) {
                for(int type=0;type<5;++type){if(ImGui::Button(GetMeshTypeName(MeshType(type)),ImVec2(-1,0)))SpawnPrimitive(MeshType(type));}
                ImGui::SeparatorText("Triggers");
                for(int kind=1;kind<=3;++kind){const char* names[]={"","Killzone","Checkpoint","Script trigger"};ImGui::PushID(kind);if(ImGui::Button(names[kind],ImVec2(-1,0))){SpawnPrimitive(MeshType::Cube);auto& zone=g_Objects.back();zone.Name=names[kind];zone.Trigger=kind;zone.Solid=false;zone.Scale[0]=zone.Scale[2]=3;zone.Color[0]=kind==1?1.f:.2f;zone.Color[1]=kind==2?1.f:.3f;zone.Color[2]=kind==3?1.f:.2f;}ImGui::PopID();}
                ImGui::Separator();EditScalar("Grid Snap",g_Studio.Snap,.01f,10);
                if(ImGui::Button("Snap Selected"))for(auto& o:g_Objects)if(o.Selected)SnapObject(o,g_Studio.Snap);
                if(ImGui::Button("Join Selected Meshes")) {
                    std::vector<int> selection;for(size_t i=0;i<g_Objects.size();++i)if(g_Objects[i].Selected)selection.push_back(int(i));
                    int merged=MergeObjects(g_Objects,selection,"Joined Mesh");if(merged>=0)SelectObject(merged);else AppendConsole("Join needs plain static meshes. Bake procedural geometry and remove animation, custom properties and textured materials first; duplicate originals if needed.\n");
                }
                RenderModelTools();
                ImGui::TextWrapped("Join bakes transforms and colors into one mesh. It is not a boolean union.");
                if(ImGui::CollapsingHeader(UiText("Camera###CameraTools","Камера###CameraTools"),ImGuiTreeNodeFlags_DefaultOpen))
                    RenderEditorCameraFields(distance,pitch,yaw,target);
            } else if(tab==1) {
                ImGui::BeginDisabled(g_PhysicsRunning);
                RenderSurfaceBrushControl();
                const char* brushes[]={"Inflate / Deflate","Smooth","Flatten Y"};ImGui::Combo("Brush",&g_Studio.BrushMode,brushes,3);
                ImGui::Checkbox("Mirror brush across X",&g_Studio.SculptSymmetry);
                ImGui::SliderFloat("Radius (local)",&g_Studio.BrushRadius,.02f,5);ImGui::SliderFloat("Strength",&g_Studio.BrushStrength,.01f,1);
                int i=g_SelectedObjectIndex;bool valid=i>=0&&size_t(i)<g_Objects.size();
                if(valid&&!g_Objects[size_t(i)].GeometryNodes.empty()){
                  ImGui::TextWrapped("Bake the node result before sculpting. Undo restores the graph.");
                  if(ImGui::Button("Bake geometry nodes")){g_ObjectHistory.Capture(g_Objects);g_Objects[size_t(i)].GeometryNodes.clear();g_ObjectHistory.Capture(g_Objects);}
                }
                bool procedural=valid&&!g_Objects[size_t(i)].GeometryNodes.empty();ImGui::BeginDisabled(!valid||procedural||g_ModelBusy);
                if(ImGui::Button("Convert / Subdivide")) {
                    g_SculptUndo=g_Objects[size_t(i)];g_Studio.HasSculptUndo=true;
                    if(!MakeEditable(g_Objects[size_t(i)],1))AppendConsole("Subdivision rejected: 200,000 vertex limit.\n");
                }
                if(ImGui::Button("Undo Last Stroke")&&g_Studio.HasSculptUndo&&g_Objects[size_t(i)].Id==g_SculptUndo.Id){g_Objects[size_t(i)]=g_SculptUndo;g_Studio.HasSculptUndo=false;}
                ImGui::EndDisabled();ImGui::EndDisabled();
                ImGui::TextWrapped("Select a mesh, subdivide for detail, then brush its surface with LMB. Shift inverts Inflate. Brush size is object-local.");
            } else if(tab==2) {
                if(ImGui::Button("Game / Build settings"))g_ShowBuild=true;
                auto& c=g_Studio.Character;
                ImGui::SliderFloat("Height",&c.Height,1,4);ImGui::SliderFloat("Body Width",&c.Width,.3f,1.5f);ImGui::SliderFloat("Head Size",&c.HeadSize,.15f,std::min(.8f,c.Height*.4f));
                ImGui::ColorEdit3("Outfit",c.BodyColor);ImGui::ColorEdit3("Skin",c.SkinColor);
                if(ImGui::Button("Create Character")){int i=CreateCharacter(g_Objects,"Player",c);if(i>=0)SelectObject(i);else AppendConsole("Invalid character proportions.\n");}
                ImGui::TextWrapped("Press Play Simulation. In the Scene tab use WASD and Space. Adjust movement in Properties. This is an editable mesh, not a skeletal rig.");
            } else {
                const char* skies[]={"Day","Sunset","Night"};int preset=g_SkyPreset;if(ImGui::Combo("Skybox",&preset,skies,3))ApplySkyPreset(preset);
                EditColor("Sky Top",g_SkyTop);EditColor("Horizon",g_SkyBottom);
                EditScalar("Gravity",g_Physics.Gravity,-30,0);ImGui::Checkbox("Ground at Y=0",&g_Physics.Ground);
                ImGui::Checkbox("Grid",&g_ShowGrid);ImGui::Checkbox("World Axes",&g_ShowAxes);ImGui::Checkbox("All Wireframe",&g_GlobalWireframe);
                ImGui::TextWrapped("Procedural sky presets need no external textures. Physics uses axis-aligned collision boxes.");
            }
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
    ImGui::End();
}
static void RenderOutput() {
    if(!g_Studio.ShowOutput)return;
    if(ImGui::Begin(UiText("Output","Вывод###Output"),&g_Studio.ShowOutput)) {
        if(ImGui::Button(UiText("Clear","Очистить###Clear"))) { ClearConsole(); }
        const char* scroll=UiText("Auto-scroll","Автопрокрутка###Auto-scroll");
        SamePanelLineIfFits(scroll,true);
        ImGui::Checkbox(scroll,&g_AutoScrollConsole);
        ImGui::BeginChild("ConsoleScroll",ImVec2(0,0),ImGuiChildFlags_None,ImGuiWindowFlags_AlwaysVerticalScrollbar);
        ImGuiListClipper clipper;clipper.Begin(int(g_ConsoleLines.size()));
        while(clipper.Step())for(int i=clipper.DisplayStart;i<clipper.DisplayEnd;++i)ImGui::TextUnformatted(g_ConsoleLines[size_t(i)].c_str());
        if(g_AutoScrollConsole&&g_ConsoleScrollToBottom){ImGui::SetScrollHereY(1);g_ConsoleScrollToBottom=false;}
        ImGui::EndChild();
    }
    ImGui::End();
}
static void DrawGuideText(const char* text) {
    std::string document(text);std::istringstream lines(document);std::string line;bool code=false;
    while(std::getline(lines,line)){
      if(line.compare(0,3,"```")==0){code=!code;ImGui::Spacing();continue;}
      if(line.empty()){ImGui::Spacing();continue;}
      if(line.compare(0,4,"### ")==0){ImGui::Spacing();ImGui::SeparatorText(line.c_str()+4);}
      else if(code){ImGui::PushStyleColor(ImGuiCol_Text,ImVec4(.65f,.9f,.82f,1));ImGui::TextUnformatted(line.c_str());ImGui::PopStyleColor();}
      else if(line.compare(0,2,"- ")==0){ImGui::Bullet();ImGui::SameLine();ImGui::TextWrapped("%s",line.c_str()+2);}
      else ImGui::TextWrapped("%s",line.c_str());
    }
}
static void RenderDocs() {
    if(!g_Studio.ShowDocs)return;
    ImGui::SetNextWindowSize(ImVec2(980,640),ImGuiCond_FirstUseEver);
    if(ImGui::Begin("API Docs",&g_Studio.ShowDocs)) {
        ImGui::TextColored(ImVec4(.4f,.88f,.84f,1),"AMIRYX  /  CREATOR HANDBOOK");
        ImGui::SameLine();ImGui::TextDisabled("%s",LUNORYX_VERSION);
        const char* languages[]={"English","Русский"};ImGui::SetNextItemWidth(145);ImGui::Combo("Language",&g_Preferences.DocsLanguage,languages,2);
        static int topic=0;static char search[128]="";static bool reference=false;
        ImGui::SameLine();ImGui::Checkbox("API reference (EN)",&reference);
        ImGui::InputTextWithHint("##DocSearch","Search / Поиск",search,sizeof(search));
        ImGui::BeginChild("Topics",ImVec2(245,0),true);
        int language=g_Preferences.DocsLanguage,count=reference?int(sizeof(kApiTopics)/sizeof(kApiTopics[0])):int(sizeof(kStudioGuide)/sizeof(kStudioGuide[0]));topic=std::max(0,std::min(topic,count-1));
        for(int i=0;i<count;++i){const char* title=reference?kApiTopics[i].Title:kStudioGuide[i].Title[language];const char* body=reference?kApiTopics[i].Text:kStudioGuide[i].Body[language];
          if(search[0]&&!std::strstr(title,search)&&!std::strstr(body,search))continue;
          ImGui::PushID(i);if(ImGui::Selectable(title,topic==i))topic=i;ImGui::PopID();
        }ImGui::EndChild();ImGui::SameLine();ImGui::BeginChild("Guide",ImVec2(0,0),true);
        ImGui::TextColored(ImVec4(.4f,.88f,.84f,1),"%s",reference?kApiTopics[topic].Title:kStudioGuide[topic].Title[language]);ImGui::Separator();
        DrawGuideText(reference?kApiTopics[topic].Text:kStudioGuide[topic].Body[language]);ImGui::EndChild();
    }ImGui::End();
}
static void RenderStudio(float& distance,float& pitch,float& yaw,float target[3],float dt) {
    if(g_ObjectHistory.LastCaptureRejected){ImGui::OpenPopup("Undo budget warning");}
    if(ImGui::BeginPopupModal("Undo budget warning",nullptr,ImGuiWindowFlags_AlwaysAutoResize)){ImGui::TextWrapped("%s",g_ObjectHistory.Warning.c_str());if(ImGui::Button("Acknowledge")){g_ObjectHistory.LastCaptureRejected=false;ImGui::CloseCurrentPopup();}ImGui::EndPopup();}
    RenderWorkspace(distance,pitch,yaw,target,dt);
    RenderEditorSettings();
    if(g_RequestBuild){g_ShowBuild=true;g_RequestBuild=false;}RenderBuildWindow();
    RenderAnimationEditor(dt);RenderDebugPanel();RenderGUIEditor();
    RenderUVEditor();
    RenderGeometryNodes();
    if(!g_Studio.FullscreenCode){RenderExplorer();RenderProperties(target);RenderTools(distance,pitch,yaw,target);RenderOutput();RenderDocs();}
}
static void RenderSky() {
    glDisable(GL_DEPTH_TEST);glMatrixMode(GL_PROJECTION);glPushMatrix();glLoadIdentity();glMatrixMode(GL_MODELVIEW);glPushMatrix();glLoadIdentity();
    float top[3],bottom[3];for(int k=0;k<3;++k){top[k]=g_ViewportTarget.HdrActive?std::pow(g_SkyTop[k],2.2f):g_SkyTop[k];bottom[k]=g_ViewportTarget.HdrActive?std::pow(g_SkyBottom[k],2.2f):g_SkyBottom[k];}
    glBegin(GL_QUADS);glColor3fv(bottom);glVertex2f(-1,-1);glVertex2f(1,-1);glColor3fv(top);glVertex2f(1,1);glVertex2f(-1,1);glEnd();
    if(g_SkyPreset==2){glPointSize(2);glBegin(GL_POINTS);glColor3f(.8f,.85f,1);for(int i=0;i<80;++i)glVertex2f(float((i*73)%199)/100-1,float((i*47)%97)/100);glEnd();glPointSize(1);}
    glPopMatrix();glMatrixMode(GL_PROJECTION);glPopMatrix();glMatrixMode(GL_MODELVIEW);glEnable(GL_DEPTH_TEST);
}
static void RenderEditableMesh(const GameObject& object) {
    glBegin(GL_TRIANGLES);
    for(size_t i=0;i<object.Indices.size();i+=3) {
        uint32_t a=object.Indices[i]*3,b=object.Indices[i+1]*3,c=object.Indices[i+2]*3;
        Vec3 u={object.Vertices[b]-object.Vertices[a],object.Vertices[b+1]-object.Vertices[a+1],object.Vertices[b+2]-object.Vertices[a+2]};
        Vec3 v={object.Vertices[c]-object.Vertices[a],object.Vertices[c+1]-object.Vertices[a+1],object.Vertices[c+2]-object.Vertices[a+2]};
        Vec3 normal=Cross(u,v);float length=float(std::sqrt(Dot(normal,normal)));float shade=length>1e-8f?.65f+.3f*std::max(0.0f,normal.y/length):.8f;
        for(int vertex=0;vertex<3;++vertex){uint32_t index=object.Indices[i+vertex]*3;float color[3];for(int k=0;k<3;++k)color[k]=object.Color[k]*(object.VertexColors.empty()?1:object.VertexColors[index+k]);SetShadedColor(color,shade);glVertex3fv(object.Vertices.data()+index);}
    }
    glEnd();
}
