# Amiryx Studio 1.4.0

Amiryx Studio is a 3D editor and offline game engine. This update focuses on
safer projects and a smoother day-to-day editing workflow.

- **Projects:** reopen saved projects from the launcher, edit their saved
  paths or move an entire project folder on the same disk without
  overwriting an existing project. To move it to another disk, copy the folder and reconnect it.
- **Themes:** Amiryx uses the colors of the logo by default. Choose Graphite
  or Light in Projects or Studio Settings. Your choice is saved and does
  not change your scenes.
- **Editing:** enter camera values directly and adjust camera speed. This
  version includes fixes for selecting and editing geometry and sculpting.
- **Scripting:** find text with Ctrl/Cmd+F in the Lua editor. Lua is the
  supported language; keep a copy of older C# projects before migrating.
- **Offline examples:** use Sky Steps or Gem Trail. The first Gem Trail save
  asks for a new file rather than replacing your open project.
- **Animation:** ten easing curves are available; existing interpolation IDs
  are unchanged. The Russian interface is improved but not fully translated.

Keep a backup before updating an important project. Keep its
`project.lunoryx` manifest, scripts and assets together.

**Downloads:** open `Amiryx.exe` on Windows x64, or keep the entire
`Amiryx.app` bundle intact on macOS 15+ (Apple Silicon and Intel). Publisher
signing status is recorded in the attached audit report. Linux build and
installation instructions are in the [platform guide](../README.md#platforms);
the Ubuntu build artifact is separate from the release assets.

Skeletons, IK, additional physics and other roadmap features are not part of
the supported 1.4.0 scope. See the [validation scope](validation/v1.4.0-stable-scope.md),
[English handbook](en/index.html) or [русское руководство](ru/index.html).

## Кратко по-русски

Список проектов запоминается. Папку проекта можно перенести целиком на том же
диске. Между дисками скопируйте папку и подключите её заново. Добавлены
ручной ввод параметров камеры, настройка скорости, поиск по Lua и исправления
режимов редактирования и скульптинга. При первом сохранении Gem Trail
редактор запрашивает новый файл и не заменяет открытый проект. Перевод
интерфейса пока неполный. В настройках студии можно выбрать фирменную тему
Amiryx, «Графит» или светлую тему; выбранная тема сохраняется.
