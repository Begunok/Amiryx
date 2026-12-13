#pragma once
#include <filesystem>
#include "recent_filter.h"
namespace ProjectFS=std::filesystem;
static ProjectFS::path ProjectNativePath(const std::string& value){
#ifdef _WIN32
  return ProjectFS::path(WidePath(value));
#else
  return ProjectFS::u8path(value);
#endif
}
static std::vector<std::string> g_RecentProjects;
static std::string RecentProjectsFile(){return PathDirectory(g_PreferencesPath)+"/projects.json";}
static void LoadRecentProjects(){try{auto bytes=ReadAssetFile(RecentProjectsFile(),65536);auto list=nlohmann::json::parse(bytes);if(!list.is_array()||list.size()>20)return;for(const auto& value:list){auto path=value.get<std::string>();CheckLocalAssetPath(path);if(path.size()<8192)g_RecentProjects.push_back(path);}}catch(const std::exception&){} }
static void RememberProject(){if(g_ProjectDirectory.empty()||g_PreferencesPath.empty())return;g_RecentProjects.erase(std::remove(g_RecentProjects.begin(),g_RecentProjects.end(),g_ProjectDirectory),g_RecentProjects.end());g_RecentProjects.insert(g_RecentProjects.begin(),g_ProjectDirectory);if(g_RecentProjects.size()>20)g_RecentProjects.resize(20);try{auto text=nlohmann::json(g_RecentProjects).dump();WriteAssetFileAtomic(RecentProjectsFile(),text.data(),text.size());}catch(const std::exception&){} }
static std::string StoredAsset(const std::vector<unsigned char>& bytes,const std::string& suffix){if(bytes.empty())return {};auto stem="assets/"+std::to_string(GamePackage::CRC(bytes.data(),bytes.size()))+"-"+std::to_string(bytes.size());std::string relative=stem+suffix;for(int collision=0;;++collision){auto path=ConfinedAssetPath(relative,g_ProjectDirectory);if(!AssetExists(path)){WriteAssetFileAtomic(path,bytes.data(),bytes.size());return path;}if(ReadAssetFile(path,16*1024*1024)==bytes)return path;relative=stem+"-"+std::to_string(collision+1)+suffix;}}
static bool SyncProjectFiles(){
  if(g_ProjectDirectory.empty())return true;
  try{CheckUniqueScriptNames(g_Studio.Scripts);ProjectMigration::EnsureBackup(g_OpenedProject.empty()?g_ProjectDirectory+"/project.lunoryx":g_OpenedProject);CreateAssetDirectories(g_ProjectDirectory,"scripts");CreateAssetDirectories(g_ProjectDirectory,"assets");
    for(const auto& doc:g_Studio.Scripts)if(doc.Allocated){std::string name=doc.Name;if(name.empty()||name.find("..")!=std::string::npos||name.find(':')!=std::string::npos||name.find('\\')!=std::string::npos||AbsolutePath(name))throw std::runtime_error("Script names must be safe project-relative paths");auto parent=PathDirectory(name);if(parent!=".")CreateAssetDirectories(g_ProjectDirectory,"scripts/"+parent);auto destination=ConfinedAssetPath("scripts/"+name,g_ProjectDirectory);WriteAssetFileAtomic(destination,doc.Code,std::strlen(doc.Code));}
    for(auto& object:g_Objects)for(auto& material:object.Materials)if(!material.Image.empty()||!material.Texture.empty()){auto bytes=MaterialImageBytes(material);material.Texture=StoredAsset(bytes,".image");material.Image.clear();}
    for(auto& sound:g_Sounds)if(!sound.Data.empty()||!sound.Path.empty()){auto bytes=sound.Data.empty()?ReadAssetFile(sound.Path,16*1024*1024):sound.Data;sound.Path=StoredAsset(bytes,".audio");sound.Data.clear();}
    if(!g_Game.IconData.empty()||!g_Game.IconPath.empty()){auto bytes=g_Game.IconData.empty()?ReadGameIcon(g_Game.IconPath):ValidateGameIcon(g_Game.IconData);g_Game.IconPath=StoredAsset(bytes,".png");g_Game.IconData.clear();}
    return true;
  }catch(const std::exception& error){AppendConsole(std::string("Project files: ")+error.what()+"\n");return false;}
}
#include "src/examples/sky_steps.h"
static bool CreateProjectFolder(const std::string& name,const std::string& folder,bool skySteps){
  try{if(name.empty()||name.size()>128||name.find('\0')!=std::string::npos)throw std::runtime_error("Choose a project name");CheckLocalAssetPath(folder);auto root=AbsoluteAssetPath(folder);ProjectFS::create_directories(ProjectNativePath(root));root=CanonicalAssetPath(root);auto manifest=ConfinedAssetPath("project.lunoryx",root);if(AssetExists(manifest))throw std::runtime_error("This folder already contains a project; open it instead");
    if(skySteps && !ProjectFS::is_empty(ProjectNativePath(root)))
      throw std::runtime_error("Sky Steps requires an empty project folder");
    if(g_PhysicsRunning)StopSimulation();
    if(skySteps)StopAnimationPreview();
    ResetScriptEditors();
    UnloadAllStudioSounds();ClearStudioTextures();g_Objects.clear();g_Sounds.clear();g_Game=StudioGameSettings();for(auto& doc:g_Studio.Scripts)doc=ScriptDocument();auto& main=g_Studio.Scripts[0];main.Allocated=main.Open=true;std::snprintf(main.Name,sizeof(main.Name),"Main.amiryx");std::snprintf(main.Code,sizeof(main.Code),"-- Amiryx Scripting project entry\nfunction on_update(dt)\nend\n");
    // Format source strings contain real newlines on disk.
    std::string source=main.Code;for(size_t at=0;(at=source.find("\\n",at))!=std::string::npos;)source.replace(at,2,"\n");std::snprintf(main.Code,sizeof(main.Code),"%s",source.c_str());
    if(skySteps){
      PopulateSkySteps(main);
      g_Modeling.Edit=false;
      g_ShowUV=false;
      std::snprintf(g_ProjectPath,sizeof(g_ProjectPath),"%s",manifest.c_str());
    }
    g_ProjectDirectory=root;ScriptAssetRoot()=root;g_ProjectName=name;g_OpenedProject=manifest;g_ShowProjectPicker=false;g_Studio.ActiveScript=0;g_Studio.RequestDocument=-2;g_ObjectHistory.Clear();InitLuaState();if(!SaveStudioProject(manifest))throw std::runtime_error("Cannot save new project");g_ObjectHistory.Capture(g_Objects);RememberProject();return true;
  }catch(const std::exception& error){AppendConsole(std::string("Create project: ")+error.what()+"\n");return false;}
}
static bool OpenProjectFolder(const std::string& folder){try{auto root=CanonicalAssetPath(folder);auto manifest=ConfinedAssetPath("project.lunoryx",root);if(!LoadStudioProject(manifest))return false;g_ProjectDirectory=root;if(g_ProjectName.empty())g_ProjectName=ProjectFS::path(ProjectNativePath(root)).filename().u8string();g_ShowProjectPicker=false;RememberProject();return true;}catch(const std::exception& error){AppendConsole(std::string("Open project: ")+error.what()+"\n");return false;}}
static std::string ChooseProjectDirectory(){return ChooseNativePath(false,true);}
static void RenderProjectLauncher(float topBar){
  if(g_PlayerMode)return;
  if(!g_ShowProjectPicker)return;
  auto viewport=ImGui::GetMainViewport();ImGui::SetNextWindowPos(ImVec2(viewport->WorkPos.x,viewport->WorkPos.y+topBar));ImGui::SetNextWindowSize(ImVec2(viewport->WorkSize.x,std::max(1.f,viewport->WorkSize.y-topBar)));ImGui::Begin("Projects",nullptr,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoDocking);
  const float cardWidth=std::min(760.f,std::max(1.f,viewport->WorkSize.x-48.f));
  const float cardHeight=std::min(510.f,std::max(1.f,viewport->WorkSize.y-topBar-48.f));
  ImGui::SetCursorPos(ImVec2(std::max(24.f,(viewport->WorkSize.x-cardWidth)*.5f),std::max(24.f,(viewport->WorkSize.y-cardHeight)*.5f-topBar)));
  ImGui::BeginChild("Project home",ImVec2(cardWidth,cardHeight),ImGuiChildFlags_Borders);
  const char* subtitle=g_Preferences.InterfaceLanguage<0?"Projects / Проекты":UiText("Projects","Проекты");
  if(g_LogoTexture) {
    const float top=ImGui::GetCursorPosY();
    constexpr float logoSize=56.f;
    ImGui::Image(ImTextureID(g_LogoTexture),ImVec2(logoSize,logoSize));
    ImGui::SameLine();
    const float textHeight=ImGui::GetTextLineHeight()+ImGui::GetTextLineHeightWithSpacing();
    ImGui::SetCursorPosY(top+std::max(0.f,(logoSize-textHeight)*.5f));
  }
  ImGui::BeginGroup();
  ImGui::TextUnformatted(LUNORYX_NAME " Studio");
  ImGui::TextUnformatted(subtitle);
  ImGui::EndGroup();
  auto selectLanguage=[](int language) {
    if(!ChooseInterfaceLanguage(language))
      AppendConsole(UiText("Language changed for this session; settings could not be saved.\n",
                           "Язык изменён на этот сеанс: не удалось сохранить настройки.\n"));
  };
  if(g_Preferences.InterfaceLanguage<0) {
    ImGui::SeparatorText("Language / Язык");
    ImGui::TextWrapped("Choose your language. You can change it later.\nВыберите язык. Позже его можно изменить.");
    if(ImGui::Button("English",ImVec2(120,0)))selectLanguage(0);
    ImGui::SameLine();
    if(ImGui::Button("Русский",ImVec2(120,0)))selectLanguage(1);
    ImGui::EndChild();ImGui::End();return;
  }
  ImGui::SeparatorText(UiText("Create a project","Создать проект"));
  static char name[129]="My Project",folder[2048]="";
  ImGui::InputText(UiText("Name###ProjectName","Имя###ProjectName"),name,sizeof(name));
  ImGui::InputText(UiText("Folder###ProjectFolder","Папка###ProjectFolder"),folder,sizeof(folder));
  ImGui::SameLine();
  if(ImGui::Button(UiText("Browse...","Обзор..."))) {
    auto chosen=ChooseProjectDirectory();
    if(!chosen.empty())std::snprintf(folder,sizeof(folder),"%s",chosen.c_str());
  }
  if(ImGui::Button(UiText("Create project","Создать проект"))) {
    if(folder[0])CreateProjectFolder(name,folder);
    else AppendConsole(UiText("Choose the project folder first.\n","Сначала выберите папку проекта.\n"));
  }
  ImGui::SameLine();
  if(ImGui::Button(UiText("Open folder","Открыть папку"))) {
    auto chosen=folder[0]?std::string(folder):ChooseProjectDirectory();
    if(!chosen.empty())OpenProjectFolder(chosen);
  }
  if(ImGui::Button(UiText("Sky Steps","Sky Steps: создать платформер"))) {
    if(folder[0])CreateProjectFolder(name,folder,true);
    else AppendConsole(UiText("Choose an empty project folder first.\n","Сначала выберите пустую папку проекта.\n"));
  }
  ImGui::SameLine();
  ImGui::TextDisabled("%s",UiText("Offline | WASD + Space | R: restart","Без сети | WASD + пробел | R: заново"));
  ImGui::SeparatorText(UiText("Recent projects","Недавние проекты"));
  static char query[256]{};
  ImGui::InputTextWithHint("##recent-filter",UiText("Filter by path","Поиск по пути"),query,sizeof(query));
  ImGui::SameLine();
  if(ImGui::Button(UiText("Clear","Сбросить")))query[0]=0;
  bool matched=false;
  for(const auto& recent:g_RecentProjects) {
    if(!RecentPathMatches(recent,query))continue;
    matched=true;
    if(ImGui::Selectable(recent.c_str())) {
      if(OpenProjectFolder(recent))query[0]=0;
      break;
    }
  }
  if(!matched && query[0])ImGui::TextDisabled("%s",UiText("No matches","Ничего не найдено"));
  ImGui::Separator();
  ImGui::TextWrapped("%s",UiText("Each project folder stores its scene, scripts, assets and recovery snapshots.\nUse Amiryx Scripting (Lua 5.4) for scripts and project modules.",
                                  "В папке проекта хранятся сцены, скрипты, ресурсы и копии для восстановления.\nДля скриптов и модулей используйте Amiryx Scripting (Lua 5.4)."));
  ImGui::TextWrapped("%s",g_ConsoleOutput.substr(g_ConsoleOutput.size()>900?g_ConsoleOutput.size()-900:0).c_str());
  if(ImGui::Button(UiText("Exit","Выход")))RequestProjectAction(1);
  ImGui::SameLine();
  if(ImGui::Button(UiText("Language","Язык")))ImGui::OpenPopup("##launcher-language");
  if(ImGui::BeginPopup("##launcher-language")) {
    if(ImGui::MenuItem("English",nullptr,g_Preferences.InterfaceLanguage==0))selectLanguage(0);
    if(ImGui::MenuItem("Русский",nullptr,g_Preferences.InterfaceLanguage==1))selectLanguage(1);
    ImGui::EndPopup();
  }
  ImGui::EndChild();ImGui::End();
}
