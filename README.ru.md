<p align="center">
  <img src="assets/amiryx-logo.png" width="180" alt="Логотип Amiryx Studio" />
</p>

<h1 align="center">Amiryx Studio</h1>

<p align="center">
  <a href="docs/release-notes-v1.4.0.md"><img src="https://img.shields.io/badge/version-1.4.0%20dev-blue" alt="Версия 1.4.0 в разработке" /></a>
  <a href="#platforms"><img src="https://img.shields.io/badge/platforms-Windows%20%7C%20Linux%20%7C%20macOS-555" alt="Windows, Linux, macOS" /></a>
  <a href="https://github.com/Begunok/Amiryx/releases"><img src="https://img.shields.io/github/v/release/Begunok/Amiryx?label=release" alt="Последний опубликованный релиз" /></a>
  <a href="https://github.com/Begunok/Amiryx/actions/workflows/tests.yml?query=branch%3Amain"><img src="https://github.com/Begunok/Amiryx/actions/workflows/tests.yml/badge.svg?branch=main" alt="Сборка и тесты main" /></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-GPL--3.0--only-blue" alt="GPL-3.0-only" /></a>
</p>

<p align="center"><a href="README.md">English</a> · <a href="README.ru.md">Русский</a></p>

Amiryx Studio — открытый 3D-редактор и игровой движок. Создавайте сцены и модели, анимируйте объекты, пишите скрипты на Lua и собирайте самостоятельные игры в одном редакторе.

**1.4.0 в разработке.** На странице релизов доступна последняя *опубликованная* сборка, которая может ещё называться Lunoryx. Для текущего кода Amiryx в `main` смотрите [проверки сборки](https://github.com/Begunok/Amiryx/actions/workflows/tests.yml?query=branch%3Amain), [заметки о версии](docs/release-notes-v1.4.0.md) и [список условий выпуска](docs/ru/MAJOR-UPDATE.md).

<a id="platforms"></a>
## Платформы

<table align="center">
<tr>
<td align="center"><img src="assets/platforms/windows.svg" height="65" alt="Windows" /><br/><strong>Windows x64</strong><br/><a href="https://github.com/Begunok/Amiryx/releases/latest">Скачать</a> · <a href="docs/windows-install.md">Предварительная сборка для Windows</a></td>
<td align="center"><img src="assets/platforms/linux.png" height="65" alt="Linux" /><br/><strong>Linux</strong><br/><a href="docs/linux-install.md#установка-предварительной-сборки">Установка на Ubuntu</a> · <a href="#build-linux">Исходники</a></td>
<td align="center"><img src="assets/platforms/macos.png" height="65" alt="macOS" /><br/><strong>macOS 15+</strong><br/><a href="https://github.com/Begunok/Amiryx/releases/latest">Скачать</a> · <a href="docs/ru/INSTALL-MACOS.txt">Установка macOS</a></td>
</tr>
</table>

## Первый проект

1. Откройте **Projects** и создайте проект в новой локальной папке. Для первого запуска можно выбрать готовый платформер **Sky Steps**.
2. Добавьте сетку через **Tools → Build**. **Tab** открывает редактирование; **1 / 2 / 3** переключают вершины, рёбра и грани.
3. Измените `Main.amiryx`. **F5** запускает активный скрипт, **F6** включает и останавливает Play. **Ctrl+S** сохраняет сцену.
4. В **Tools → Game / Build** соберите отдельную игру. Для проверки запустите её из другой папки без исходного проекта.

## Возможности

- **Моделинг:** инверсия и выделение границ, общий отступ для граней, привязка, пропорциональное движение, разрез по петле, нож, фаска и цвета вершин. [Список инструментов и ограничения](docs/validation/amiryx-modeling-roadmap.md).
- **Игровые сцены:** объектная анимация, управление персонажем, триггеры, звук, интерфейс игры и [урок Sky Steps](docs/sky-steps.md).
- **Скрипты и экспорт:** [Amiryx Scripting](docs/ru/SCRIPTING.md) использует Lua 5.4. Новые скрипты получают расширение `.amiryx`, старые `.lua` и `.luaryx` сохраняют имена. Проекты с C# требуют переноса на Lua без перезаписи исходников. GLB экспортирует статические модели; сборщик игры включает сцену, скрипты и ресурсы. [Игровые пакеты и ключи](docs/ru/PACKAGE-AUTH.md).

<a id="build-linux"></a>
## Сборка на Linux

Нужны компилятор C++17, Make, CMake, пакеты разработки SDL2 и Lua 5.4, заголовки OpenGL и Rust из `rust-toolchain.toml`.

```sh
bash tools/prepare_modeling.sh
make -j2
./engine
```

Базовые проверки: `make test test-integration test-physics test-rust`. Рендер использует OpenGL 2.1 compatibility. Требования и управление описаны в [русском руководстве](docs/ru/README.md) и [английском руководстве](docs/en/README.md).

[Сообщить об ошибке](https://github.com/Begunok/Amiryx/issues) · [Как внести вклад](CONTRIBUTING.md) · [Лицензия](LICENSE) · [Источники значков](assets/platforms/README.md)
