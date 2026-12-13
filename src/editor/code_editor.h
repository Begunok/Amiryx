#pragma once
#include "extensions/text-editor/TextEditor.h"

static void RenderCodeEditor(size_t slot) {
    static std::array<std::unique_ptr<TextEditor>, kScriptSlots> editors;
    static std::array<std::string, kScriptSlots> previous;
    auto& doc = StudioScripts()[slot];
    auto& editor = editors[slot];
    if (!editor) {
        editor.reset(new TextEditor);
        editor->SetLanguageDefinition(TextEditor::LanguageDefinition::Lua());
        editor->SetShowWhitespaces(false);
    }
    if (previous[slot] != doc.Code) editor->SetText(doc.Code);
    if (ImGui::Button("Undo code")) editor->Undo();
    ImGui::SameLine();
    if (ImGui::Button("Redo code")) editor->Redo();
    ImGui::SameLine();
    auto cursor = editor->GetCursorPosition();
    ImGui::TextDisabled("%s | %d:%d | UTF-8 | Tab indent | Ctrl+S save",
                       "Amiryx Scripting / Lua 5.4", cursor.mLine+1, cursor.mColumn+1);
    if (g_CodeFont) ImGui::PushFont(g_CodeFont);
    editor->Render("Source", ImVec2(-1,-1), true);
    if (g_CodeFont) ImGui::PopFont();
    auto text = editor->GetText();
    if (text.size() >= sizeof(doc.Code)) {
        editor->Undo();
        AppendConsole("Script exceeds the 65535-byte document limit. Split the code into modules.\n");
        text = editor->GetText();
        if (text.size() >= sizeof(doc.Code)) { editor->SetText(doc.Code); text = doc.Code; }
    }
    if (text != doc.Code) std::snprintf(doc.Code, sizeof(doc.Code), "%s", text.c_str());
    previous[slot] = doc.Code;
}
