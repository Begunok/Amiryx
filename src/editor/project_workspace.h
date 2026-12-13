#pragma once
#include <filesystem>
#include "recent_filter.h"
#include "project_library.h"
namespace ProjectFS=std::filesystem;
static ProjectFS::path ProjectNativePath(const std::string& value){
#ifdef _WIN32
  return ProjectFS::path(WidePath(value));
#else
  return ProjectFS::u8path(value);
#endif
}
static ProjectLibrary::Paths g_RecentProjects;
static std::string g_ProjectLibraryNote;
static bool g_ProjectLibraryReadable=true;
static std::string RecentProjectsFile(){
  return g_PreferencesPath.empty()?std::string():PathDirectory(g_PreferencesPath)+"/projects.json";
}
static void ProjectLibraryError(const char* english,const char* russian,const std::exception& error) {
  g_ProjectLibraryNote=std::string(UiText(english,russian))+" ("+error.what()+")";
  AppendConsole(g_ProjectLibraryNote+"\n");
}
static void LoadRecentProjects(){
  g_RecentProjects.clear();
  if(g_PlayerMode)return;
  try {
    if(g_PreferencesPath.empty())throw std::runtime_error("SDL profile is unavailable");
    g_RecentProjects=ProjectLibrary::ReadList(RecentProjectsFile());
  }catch(const std::exception& error) {
    g_ProjectLibraryReadable=false;
    ProjectLibraryError("Could not read saved projects","Не удалось прочитать сохранённые проекты",error);
  }
}
static void StoreProjectList(ProjectLibrary::Paths next){
  if(!g_ProjectLibraryReadable)throw std::runtime_error("Existing project list could not be read");
  if(next==g_RecentProjects)return;
  ProjectLibrary::SaveList(RecentProjectsFile(),next);
  g_RecentProjects.swap(next);
  g_ProjectLibraryNote.clear();
}
static void RememberProject(){
  if(g_PlayerMode||g_ProjectDirectory.empty()||g_PreferencesPath.empty())return;
  try{StoreProjectList(ProjectLibrary::ReplacePath(g_RecentProjects,"",g_ProjectDirectory));}
  catch(const std::exception& error){
    ProjectLibraryError("Project opened, but its folder was not saved in the list",
                        "Проект открыт, но сохранить его папку в списке не удалось",error);
  }
}
static void MoveProjectLibraryEntry(const std::string& original,const std::string& input) {
  auto source=ProjectLibrary::ExistingFolder(original);
  if(!ProjectLibrary::SamePath(source,ProjectLibrary::ValidatePath(original)))
    throw std::runtime_error(UiText("Reconnect this entry to a plain project path before moving.",
                                    "Сначала перепривяжите запись к папке без ссылки."));
  auto rawTarget=ProjectLibrary::ValidatePath(input);
  auto parent=CanonicalAssetPath(PathDirectory(rawTarget));
  if(!ProjectLibrary::SamePath(parent,PathDirectory(rawTarget)))
    throw std::runtime_error(UiText("Choose a destination without a symlink or junction.",
                                    "Выберите путь без символической ссылки или точки соединения."));
  auto target=parent+(parent.back()=='/'?"":"/")+rawTarget.substr(rawTarget.find_last_of('/')+1);
  if(!g_ProjectDirectory.empty()&&ProjectLibrary::IsUnder(g_ProjectDirectory,source))
    throw std::runtime_error(UiText("This project is still open. Save it and restart Amiryx before moving.",
                                    "Проект ещё открыт. Сохраните его и перезапустите Amiryx перед переносом."));
  // A manifest alone is not permission to move the editor or its live
  // working directory if somebody mistakenly created a project there.
  const auto working=CanonicalAssetPath(ProjectFS::current_path().u8string());
  std::unique_ptr<char,decltype(&SDL_free)> base(SDL_GetBasePath(),SDL_free);
  if(ProjectLibrary::IsUnder(working,source)||
     (base && ProjectLibrary::IsUnder(CanonicalAssetPath(base.get()),source)))
    throw std::runtime_error(UiText("Cannot move a folder that contains the running editor or its working directory.",
                                    "Нельзя перенести папку, в которой находится запущенный редактор или его рабочая папка."));
  if(!g_ProjectLibraryReadable||g_PreferencesPath.empty()||
     ProjectLibrary::IsUnder(CanonicalAssetPath(PathDirectory(g_PreferencesPath)),source))
    throw std::runtime_error(UiText("Project list settings must be accessible outside the moved folder.",
                                    "Настройки списка должны быть доступны вне переносимой папки."));
  if(ProjectLibrary::IsUnder(target,source)||ProjectLibrary::IsUnder(source,target))
    throw std::runtime_error(UiText("Choose a new folder outside the source folder.",
                                    "Выберите новую папку вне папки проекта."));
  for(const auto& registered:g_RecentProjects)
    if(!ProjectLibrary::SamePath(registered,original) &&
       (ProjectLibrary::IsUnder(registered,source)||ProjectLibrary::IsUnder(registered,target)))
      throw std::runtime_error(UiText("A saved project would overlap this move.",
                                      "Перенос затронет другой сохранённый проект."));
  auto next=ProjectLibrary::ReplacePath(g_RecentProjects,original,target);
  ProjectLibrary::FolderMove move(source,target);
  move.Rename();
  try{StoreProjectList(std::move(next));}
  catch(const std::exception& saveError) {
    try{move.Rename(true);}
    catch(const std::exception&) {
      throw std::runtime_error(std::string(UiText("The folder moved but the project list could not be saved. Reconnect it at ",
                   "Папка перемещена, но список сохранить не удалось. Перепривяжите проект по адресу "))+target);
    }
    throw std::runtime_error(std::string(UiText("The move was rolled back because the list could not be saved: ",
                                                "Перенос отменён: не удалось сохранить список. "))+saveError.what());
  }
}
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
    }
    g_UnfiledExample=false;
    std::snprintf(g_ProjectPath,sizeof(g_ProjectPath),"%s",manifest.c_str());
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
  const float headerHeight=ImGui::GetItemRectSize().y;
  const float pickerWidth=ImGui::GetFontSize()*8.f;
  const float pickerSpace=pickerWidth+ImGui::CalcTextSize(UiText("Theme","Тема")).x+ImGui::GetStyle().ItemInnerSpacing.x;
  if(ImGui::GetItemRectMax().x+pickerSpace+20.f<ImGui::GetWindowPos().x+cardWidth) {
    ImGui::SameLine(ImGui::GetCursorPosX()+ImGui::GetContentRegionAvail().x-pickerSpace);
    ImGui::SetCursorPosY(ImGui::GetCursorPosY()+std::max(0.f,(headerHeight-ImGui::GetFrameHeight())*.5f));
    ImGui::SetNextItemWidth(pickerWidth);
    EditorTheme::Picker();
  }
  ImGui::SeparatorText(UiText("Create a project","Создать проект"));
  static char name[129]="My Project",folder[ProjectLibrary::MaxPath]="";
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
  ImGui::SeparatorText(UiText("Saved projects","Сохранённые проекты"));
  static char query[256]{},entry[ProjectLibrary::MaxPath]{};
  static std::string selected;
  static int action=0;
  auto editList=[&](int mode) {
    action=mode;
    g_ProjectLibraryNote.clear();
    const auto source=mode==1?std::string(folder):selected;
    std::snprintf(entry,sizeof(entry),"%s",source.c_str());
    ImGui::OpenPopup("##project-library");
  };
  ImGui::InputTextWithHint("##recent-filter",UiText("Filter by path","Поиск по пути"),query,sizeof(query));
  ImGui::SameLine();
  if(ImGui::Button(UiText("Clear","Сбросить")))query[0]=0;
  bool matched=false;
  if(ImGui::BeginChild("##saved-paths",ImVec2(0,ImGui::GetTextLineHeightWithSpacing()*3),ImGuiChildFlags_Borders)) {
    for(const auto& recent:g_RecentProjects) {
      if(!RecentPathMatches(recent,query))continue;
      matched=true;
      ImGui::PushID(int(&recent-g_RecentProjects.data()));
      // Untrusted folder names may contain ##. Use them as display text only.
      bool clicked=ImGui::Selectable("##saved-folder",selected==recent,ImGuiSelectableFlags_AllowDoubleClick);
      const ImVec2 label=ImGui::GetItemRectMin();
      ImGui::GetWindowDrawList()->AddText(ImVec2(label.x+4,label.y+2),ImGui::GetColorU32(ImGuiCol_Text),recent.c_str());
      ImGui::PopID();
      if(clicked) {
        selected=recent;
        if(ImGui::IsMouseDoubleClicked(0) && OpenProjectFolder(selected))query[0]=0;
        break;
      }
    }
    if(!matched)ImGui::TextDisabled("%s",query[0]?UiText("No matches","Ничего не найдено"):
      UiText("No saved projects","Нет сохранённых проектов"));
  }
  ImGui::EndChild();
  if(ImGui::Button(UiText("Add existing","Добавить существующий")))editList(1);
  ImGui::SameLine();
  ImGui::BeginDisabled(selected.empty());
  if(ImGui::Button(UiText("Open selected","Открыть выбранный"))&&OpenProjectFolder(selected))query[0]=0;
  ImGui::SameLine();
  if(ImGui::Button(UiText("Reconnect","Перепривязать")))editList(2);
  ImGui::SameLine();
  if(ImGui::Button(UiText("Move files...","Перенести файлы...")))editList(3);
  const char* removeLabel=UiText("Remove from list","Убрать из списка");
  const float required=ImGui::GetStyle().ItemSpacing.x+2*ImGui::GetStyle().FramePadding.x+ImGui::CalcTextSize(removeLabel).x;
  if(ImGui::GetItemRectMax().x+required<=ImGui::GetCursorScreenPos().x+ImGui::GetContentRegionAvail().x)ImGui::SameLine();
  if(ImGui::Button(removeLabel))editList(4);
  ImGui::EndDisabled();
  ImGui::SetNextWindowSize(ImVec2(620,0),ImGuiCond_Appearing);
  if(ImGui::BeginPopupModal("##project-library",nullptr,ImGuiWindowFlags_AlwaysAutoResize)) {
    if(action==1)ImGui::TextUnformatted(UiText("Add an existing project folder","Добавить существующую папку проекта"));
    if(action==2)ImGui::TextWrapped("%s",UiText("Point this entry to a folder where the project already exists. No files will move.",
                                               "Укажите папку, в которой проект уже находится. Файлы не перемещаются."));
    if(action==3)ImGui::TextWrapped("%s",UiText("Move the entire folder. Close the project first, and enter a new folder path that does not exist on the same disk.",
                                               "Переносится вся папка. Сначала закройте проект и укажите новый, ещё не существующий путь на том же диске."));
    if(action==4)ImGui::TextWrapped("%s",UiText("Remove this entry? Project files stay on disk.",
                                               "Убрать эту запись? Файлы проекта останутся на диске."));
    if(action!=1)ImGui::TextWrapped("%s",selected.c_str());
    if(action!=4) {
      ImGui::SetNextItemWidth(400);
      ImGui::InputTextWithHint("##saved-folder-entry",UiText("Full folder path","Полный путь к папке"),entry,sizeof(entry));
      if(action!=3) {
        ImGui::SameLine();
        if(ImGui::Button(UiText("Browse...","Обзор..."))) {
          auto file=ChooseProjectDirectory();
          if(!file.empty())std::snprintf(entry,sizeof(entry),"%s",file.c_str());
        }
      }
    }
    if(!g_ProjectLibraryNote.empty())ImGui::TextWrapped("%s",g_ProjectLibraryNote.c_str());
    if(ImGui::Button(UiText("Apply","Применить"))) {
      try {
        if(action==4) {
          StoreProjectList(ProjectLibrary::ReplacePath(g_RecentProjects,selected,""));
          selected.clear();
        }else if(action==3) {
          MoveProjectLibraryEntry(selected,entry);
          selected=ProjectLibrary::ValidatePath(entry);
        }else {
          auto replacement=ProjectLibrary::ExistingFolder(entry);
          StoreProjectList(ProjectLibrary::ReplacePath(g_RecentProjects,action==1?"":selected,replacement));
          selected=std::move(replacement);
        }
        query[0]=0;
        ImGui::CloseCurrentPopup();
      }catch(const std::exception& error) {
        ProjectLibraryError("Could not update this project","Не удалось обновить этот проект",error);
      }
    }
    ImGui::SameLine();
    if(ImGui::Button(UiText("Cancel","Отмена")))ImGui::CloseCurrentPopup();
    ImGui::EndPopup();
  }
  if(!g_ProjectLibraryNote.empty())ImGui::TextWrapped("%s",g_ProjectLibraryNote.c_str());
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
