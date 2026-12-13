#pragma once
#include "extensions/text-editor/TextEditor.h"

namespace EditorTheme {
// Readable RGB literals, independent of the renderer's channel packing.
static ImVec4 Color(unsigned amiryx, unsigned graphite, unsigned light, float alpha=1.f) {
    const unsigned rgb = g_Preferences.Theme==Graphite ? graphite :
                         g_Preferences.Theme==Light ? light : amiryx;
    return {float(rgb>>16)/255.f,float((rgb>>8)&255)/255.f,float(rgb&255)/255.f,alpha};
}
static ImVec4 Ink()     { return Color(0xf1f6fc,0xf1f2f5,0x172636); }
static ImVec4 Muted()   { return Color(0xadc2d4,0xb6bdc9,0x506075); }
static ImVec4 Accent()  { return Color(0x61dbff,0xa6cfff,0x005e96); }
static ImVec4 Success() { return Color(0x70e2ae,0x86deb0,0x086343); }
static ImVec4 Warning() { return Color(0xffcf6c,0xf6ce88,0x794800); }
static ImVec4 Error()   { return Color(0xff998f,0xffa4a4,0xa22538); }

// Called between frames, never while a dialog has pushed temporary colors.
static void Apply() {
    ImGui::StyleColorsDark();
    auto& c=ImGui::GetStyle().Colors;
    const auto bar=Color(0x08172b,0x17191e,0xe5edf5);
    const auto panel=Color(0x0e2438,0x212329,0xf7f9fc);
    const auto surface=Color(0x132f45,0x2a2d35,0xffffff);
    const auto field=Color(0x193b51,0x343842,0xe4ebf3);
    const auto normal=Color(0x15455a,0x3b414d,0xd4e5f2);
    const auto hover=Color(0x19566e,0x454e5e,0xc0ddf3);
    const auto active=Color(0x155c76,0x4c596b,0xa9d2ee);
    const auto border=Color(0x31546a,0x4a505c,0xafbfd0);
    const auto accent=Accent();
    c[ImGuiCol_Text]=Ink();
    c[ImGuiCol_TextDisabled]=Muted();
    c[ImGuiCol_WindowBg]=panel;
    c[ImGuiCol_ChildBg]=ImVec4(0,0,0,0);
    c[ImGuiCol_PopupBg]=surface;
    c[ImGuiCol_MenuBarBg]=c[ImGuiCol_TitleBg]=c[ImGuiCol_TitleBgCollapsed]=bar;
    c[ImGuiCol_TitleBgActive]=normal;
    c[ImGuiCol_DockingEmptyBg]=bar;
    c[ImGuiCol_TableHeaderBg]=c[ImGuiCol_FrameBg]=field;
    c[ImGuiCol_TableRowBgAlt]=Color(0xccedff,0xffffff,0x0a3b6b,.04f);
    c[ImGuiCol_TableBorderStrong]=c[ImGuiCol_TableBorderLight]=border;
    c[ImGuiCol_Border]=c[ImGuiCol_Separator]=c[ImGuiCol_TreeLines]=border;
    c[ImGuiCol_Button]=c[ImGuiCol_Header]=normal;
    c[ImGuiCol_ButtonHovered]=c[ImGuiCol_HeaderHovered]=c[ImGuiCol_FrameBgHovered]=hover;
    c[ImGuiCol_ButtonActive]=c[ImGuiCol_HeaderActive]=c[ImGuiCol_FrameBgActive]=active;
    c[ImGuiCol_SeparatorHovered]=c[ImGuiCol_SeparatorActive]=accent;
    c[ImGuiCol_TabDimmed]=bar;
    c[ImGuiCol_Tab]=surface;
    c[ImGuiCol_TabDimmedSelected]=field;
    c[ImGuiCol_TabSelected]=normal;
    c[ImGuiCol_TabHovered]=hover;
    c[ImGuiCol_TabSelectedOverline]=c[ImGuiCol_TabDimmedSelectedOverline]=accent;
    c[ImGuiCol_CheckMark]=c[ImGuiCol_InputTextCursor]=c[ImGuiCol_TextLink]=accent;
    c[ImGuiCol_CheckboxSelectedBg]=field;
    c[ImGuiCol_TextSelectedBg]=active;
    // A slider's value may be drawn directly over the grab.
    c[ImGuiCol_SliderGrab]=Color(0x216482,0x51637e,0x8dbadb);
    c[ImGuiCol_SliderGrabActive]=Color(0x227193,0x596e89,0x78b0d7);
    c[ImGuiCol_ScrollbarGrabHovered]=Color(0x4cacc9,0x91accb,0x32709c);
    c[ImGuiCol_ScrollbarGrabActive]=accent;
    c[ImGuiCol_ScrollbarBg]=bar;
    c[ImGuiCol_ScrollbarGrab]=Color(0x416782,0x606a79,0x778da3);
    c[ImGuiCol_ResizeGrip]=border;
    c[ImGuiCol_ResizeGripHovered]=c[ImGuiCol_ResizeGripActive]=accent;
    c[ImGuiCol_DockingPreview]=ImVec4(accent.x,accent.y,accent.z,.35f);
    c[ImGuiCol_DragDropTargetBg]=ImVec4(accent.x,accent.y,accent.z,.14f);
    c[ImGuiCol_DragDropTarget]=c[ImGuiCol_NavCursor]=c[ImGuiCol_NavWindowingHighlight]=accent;
    c[ImGuiCol_PlotHistogram]=c[ImGuiCol_PlotLines]=accent;
    c[ImGuiCol_PlotHistogramHovered]=c[ImGuiCol_PlotLinesHovered]=c[ImGuiCol_UnsavedMarker]=Warning();
    c[ImGuiCol_NavWindowingDimBg]=c[ImGuiCol_ModalWindowDimBg]=
        Color(0x020b19,0x090b0f,0x14283c,g_Preferences.Theme==Light?.34f:.65f);
}

static TextEditor::Palette ScriptPalette() {
    using Index=TextEditor::PaletteIndex;
    TextEditor::Palette p{};
    p.fill(ImGui::ColorConvertFloat4ToU32(Ink()));
    auto put=[&](Index index,ImVec4 value){p[size_t(index)]=ImGui::ColorConvertFloat4ToU32(value);};
    put(Index::Keyword,Accent());
    put(Index::Number,Color(0xc9b3ff,0xd0b8ff,0x63359a));
    put(Index::String,Color(0x8be8df,0xb3ded0,0x006050));
    put(Index::CharLiteral,Color(0x8be8df,0xb3ded0,0x006050));
    put(Index::KnownIdentifier,Color(0x95c6ff,0xaaccff,0x164981));
    put(Index::Comment,Muted());
    put(Index::MultiLineComment,Muted());
    put(Index::LineNumber,Muted());
    put(Index::Background,Color(0x091b2b,0x181b20,0xffffff));
    put(Index::Cursor,Accent());
    put(Index::Selection,Color(0x204664,0x374555,0xcbe5fa));
    put(Index::ErrorMarker,Color(0xff5555,0xff6666,0xc8273e,.18f));
    put(Index::Breakpoint,Color(0xffcf6c,0xf6ce88,0xeeaa00,.16f));
    put(Index::CurrentLineFill,Color(0x58bce9,0xc1dbff,0x2c8bc3,.08f));
    put(Index::CurrentLineFillInactive,Color(0x58bce9,0xc1dbff,0x2c8bc3,.04f));
    put(Index::CurrentLineEdge,Color(0x58bce9,0xc1dbff,0x2c8bc3,.20f));
    return p;
}

static void Picker() {
    const char* labels[] = {UiText("Graphite","Графит"),UiText("Light","Светлая"),"Amiryx"};
    if(!ImGui::BeginCombo(UiText("Theme###EditorTheme","Тема###EditorTheme"),labels[g_Preferences.Theme]))return;
    for(int id : {Amiryx,Graphite,Light}) {
        const bool current=g_Preferences.Theme==id;
        ImGui::PushID(id);
        if(ImGui::Selectable(labels[id],current) && !current) {
            g_Preferences.Theme=id;
            if(!SaveEditorPreferences())
                AppendConsole(UiText("Theme changed for this session; settings could not be saved.\n",
                                     "Тема выбрана на этот сеанс: не удалось сохранить настройки.\n"));
        }
        if(current)ImGui::SetItemDefaultFocus();
        ImGui::PopID();
    }
    ImGui::EndCombo();
}
} // namespace EditorTheme
