#pragma once
#include "extensions/text-editor/TextEditor.h"
#include "imgui_internal.h"

// Editor state is local to the document slot, never serialized with a project.
namespace {
struct ScriptEditorTab {
    std::unique_ptr<TextEditor> Editor;
    int Theme=-1;
    std::string Previous;
    char Query[256]={};
    bool FindOpen=false,Recount=false;
    int Current=0,Count=0;
    TextEditor::Coordinates Anchor;
};
} // namespace
static std::array<ScriptEditorTab,kScriptSlots> g_ScriptEditors;
static void ResetScriptEditors() {
    for(auto& tab:g_ScriptEditors)tab=ScriptEditorTab{};
}

static std::string ScriptEditorText(const TextEditor& editor) {
    // GetText() reads through the one-past-last line and adds a sentinel LF.
    // Never add an actual line break just by opening or searching a document.
    auto text=editor.GetText();
    if(!text.empty()&&text.back()=='\n')text.pop_back();
    return text;
}

enum class CodeFind { Count, FromAnchor, Forward, Backward };
static void FindInScript(ScriptEditorTab& tab,CodeFind action) {
    auto& editor=*tab.Editor;
    using Point=TextEditor::Coordinates;
    struct Hit { Point Begin,End; };
    const auto cursor=editor.GetCursorPosition();
    if(action==CodeFind::FromAnchor && tab.Current)editor.SetSelection(cursor,cursor);
    tab.Count=tab.Current=0;
    tab.Recount=false;
    if(!tab.Query[0])return;
    const auto source=ScriptEditorText(editor);
    const size_t length=std::strlen(tab.Query);
    const int stop=std::max(1,editor.GetTabSize());
    std::vector<Hit> hits;
    // Advance once through the bounded UTF-8 document. TextEditor columns
    // count code points, not bytes, and tabs advance to the next tab stop.
    size_t offset=0;
    Point point;
    const auto advance=[&](size_t end) {
        while(offset<end) {
            const unsigned char c=source[offset++];
            if(c=='\n'){++point.mLine;point.mColumn=0;}
            else if(c=='\t')point.mColumn+=stop-point.mColumn%stop;
            else if((c&0xc0)!=0x80)++point.mColumn;
        }
        return point;
    };
    while(offset<source.size()) {
        const auto found=source.find(tab.Query,offset);
        if(found==std::string::npos)break;
        const auto begin=advance(found);
        hits.push_back({begin,advance(found+length)});
    }
    tab.Count=int(hits.size());
    if(hits.empty())return;
    int index=0;
    if(action==CodeFind::Count) {
        if(editor.HasSelection()&&editor.GetSelectedText()==tab.Query)
            for(const auto& hit:hits){++index;if(hit.End==cursor){tab.Current=index;break;}}
        return;
    }
    if(action==CodeFind::Backward) {
        index=tab.Count-1;
        while(index>=0 && hits[size_t(index)].End>=cursor)--index;
        if(index<0)index=tab.Count-1;
    } else {
        const auto start=action==CodeFind::FromAnchor?tab.Anchor:cursor;
        while(index<tab.Count && hits[size_t(index)].Begin<start)++index;
        if(index==tab.Count)index=0;
    }
    const auto& hit=hits[size_t(index)];
    editor.SetSelection(hit.Begin,hit.End);
    editor.SetCursorPosition(hit.End);
    tab.Current=index+1;
}

static void RenderCodeEditor(size_t slot) {
    auto& doc=StudioScripts()[slot];
    auto& tab=g_ScriptEditors[slot];
    if(!tab.Editor || tab.Previous!=doc.Code) {
        tab=ScriptEditorTab{};
        tab.Editor=std::make_unique<TextEditor>();
        tab.Editor->SetLanguageDefinition(TextEditor::LanguageDefinition::Lua());
        tab.Editor->SetShowWhitespaces(false);
        tab.Editor->SetText(doc.Code);
        tab.Previous=doc.Code;
    }
    auto& editor=*tab.Editor;
    if(tab.Theme!=g_Preferences.Theme) {
        editor.SetPalette(EditorTheme::ScriptPalette());
        tab.Theme=g_Preferences.Theme;
    }
    auto& io=ImGui::GetIO();
    const auto queryID=ImGui::GetID("##CodeFind");
    const bool inQuery=tab.FindOpen && ImGui::GetActiveID()==queryID;
    const bool focused=ImGui::IsWindowFocused(ImGuiFocusedFlags_ChildWindows) && !io.AppFocusLost &&
                       (!ImGui::GetActiveID()||inQuery) &&
                       !ImGui::IsPopupOpen(nullptr,ImGuiPopupFlags_AnyPopup);
    // ImGui maps Command to logical Ctrl on macOS. Exclude AltGr/modifier
    // combinations so that ordinary text-entry chords are left alone.
    const bool shortcut=focused && io.KeyMods==ImGuiMod_Ctrl;
    const bool nextKey=focused && (io.KeyMods==0 || io.KeyMods==ImGuiMod_Shift) && ImGui::IsKeyPressed(ImGuiKey_F3,false);
    const bool goKey=focused && (io.KeyMods==ImGuiMod_Ctrl || io.KeyMods==(ImGuiMod_Ctrl|ImGuiMod_Shift)) &&
                     ImGui::IsKeyPressed(ImGuiKey_G,false);
    int direction=nextKey||goKey?(io.KeyShift?-1:1):0;
    bool close=focused && tab.FindOpen && !io.KeyMods && ImGui::IsKeyPressed(ImGuiKey_Escape,false);
    bool buttonEdit=false;
    if(ImGui::Button(UiText("Undo code","Отменить###Undo code"))){editor.Undo();buttonEdit=true;}
    ImGui::SameLine();
    if(ImGui::Button(UiText("Redo code","Повторить###Redo code"))){editor.Redo();buttonEdit=true;}
    ImGui::SameLine();
    const auto label=io.ConfigMacOSXBehaviors?UiText("Find (Cmd+F)###Find","Найти (Cmd+F)###Find"):
                                            UiText("Find (Ctrl+F)###Find","Найти (Ctrl+F)###Find");
    const bool open=ImGui::Button(label)||(shortcut && ImGui::IsKeyPressed(ImGuiKey_F,false))||(direction&&!tab.Query[0]);
    ImGui::SetItemTooltip("%s",UiText("Literal, case-sensitive search in this script. Enter / F3: next. Shift: previous.",
                                      "Точный поиск с учётом регистра в этом скрипте. Enter / F3: далее. С Shift: назад."));
    const auto cursor=editor.GetCursorPosition();
    if(ImGui::GetContentRegionAvail().x>370)ImGui::SameLine();
    ImGui::TextDisabled("Amiryx Scripting / Lua 5.4  |  %d:%d  |  UTF-8",cursor.mLine+1,cursor.mColumn+1);
    ImGui::SetItemTooltip("%s",UiText("Tab: indent | Ctrl+S: save project","Tab: отступ | Ctrl+S: сохранить проект"));
    if(open) {
        tab.FindOpen=true;
        tab.Anchor=cursor;
        if(inQuery) {
            if(auto* state=ImGui::GetInputTextState(queryID))state->SelectAll();
        } else {
            const auto selected=editor.GetSelectedText();
            if(!selected.empty() && selected.size()<sizeof(tab.Query) && selected.find_first_of("\r\n")==std::string::npos)
                std::memcpy(tab.Query,selected.c_str(),selected.size()+1);
            tab.Recount=true;
        }
    }
    if(direction)tab.FindOpen=true;
    bool pauseCode=open||close||inQuery||direction!=0;
    if(tab.FindOpen&&!close) {
        if(open&&!inQuery)ImGui::SetKeyboardFocusHere();
        const std::string before=tab.Query;
        ImGui::SetNextItemWidth(std::max(90.f,ImGui::GetContentRegionAvail().x-340.f));
        const bool entered=ImGui::InputTextWithHint("##CodeFind",UiText("Find in this script","Найти в этом скрипте"),
            tab.Query,sizeof(tab.Query),ImGuiInputTextFlags_EnterReturnsTrue|ImGuiInputTextFlags_AutoSelectAll);
        pauseCode|=ImGui::IsItemActive()||entered;
        if(entered){
            direction=io.KeyShift?-1:1;
            ImGui::SetKeyboardFocusHere(-1);
        }
        if(ImGui::GetContentRegionAvail().x>=435)ImGui::SameLine();
        if(ImGui::Button(UiText("Previous","Назад###Previous")))direction=-1;
        ImGui::SetItemTooltip("Shift+Enter / Shift+F3");
        ImGui::SameLine();
        if(ImGui::Button(UiText("Next","Далее###Next")))direction=1;
        ImGui::SetItemTooltip("Enter / F3");
        ImGui::SameLine();
        if(ImGui::Button(UiText("Close (Esc)","Закрыть (Esc)###Close (Esc)")))close=true;
        if(before!=tab.Query)FindInScript(tab,CodeFind::FromAnchor);
        else if(direction)FindInScript(tab,direction<0?CodeFind::Backward:CodeFind::Forward);
        else if(tab.Recount)FindInScript(tab,CodeFind::Count);
        if(tab.Query[0]) {
            if(ImGui::GetContentRegionAvail().x>=435)ImGui::SameLine();
            if(!tab.Count)ImGui::TextDisabled("%s",UiText("Not found","Не найдено"));
            else if(tab.Current)ImGui::TextDisabled("%d / %d",tab.Current,tab.Count);
            else ImGui::TextDisabled(UiText("Matches: %d","Найдено: %d"),tab.Count);
        }
    }
    if(close) {
        tab.FindOpen=false;
        if(ImGui::GetActiveID()==queryID)ImGui::ClearActiveID();
        ImGui::SetNextWindowFocus();
    }
    editor.SetHandleKeyboardInputs(!pauseCode && !close);
    if(g_CodeFont)ImGui::PushFont(g_CodeFont);
    editor.Render("Source",ImVec2(-1,-1),true);
    if(g_CodeFont)ImGui::PopFont();
    editor.SetHandleKeyboardInputs(true);
    if(editor.IsCursorPositionChanged())tab.Recount=true;
    if(!buttonEdit&&!editor.IsTextChanged())return;
    auto text=ScriptEditorText(editor);
    if(text.size()>=sizeof(doc.Code)) {
        editor.Undo();
        AppendConsole("Script exceeds the 65535-byte document limit. Split the code into modules.\n");
        text=ScriptEditorText(editor);
        if(text.size()>=sizeof(doc.Code)){tab=ScriptEditorTab{};return;}
    }
    if(text!=doc.Code)std::memcpy(doc.Code,text.c_str(),text.size()+1);
    tab.Previous=doc.Code;
    tab.Recount=true;
}
