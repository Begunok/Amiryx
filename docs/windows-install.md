# Windows x64 preview

1. Open a successful [main branch build](https://github.com/Begunok/Amiryx/actions/workflows/tests.yml?query=branch%3Amain) that has the **amiryx-windows-preview-x64** artifact. GitHub may ask you to sign in.
2. Extract the artifact and then extract **Amiryx-windows-x64.zip**. Run **Amiryx.exe** from the extracted **Amiryx** folder. There is no installer and no need to build the program.
3. For an optional integrity check in PowerShell, compare the result of `Get-FileHash .\Amiryx-windows-x64.zip -Algorithm SHA256` to the included `.sha256` file.

This is a development build, not a stable release. The preview does not use publisher signing. Do not disable your Windows security settings if they block it.

## Предварительная сборка Windows x64

1. Откройте успешную [сборку ветки main](https://github.com/Begunok/Amiryx/actions/workflows/tests.yml?query=branch%3Amain), где есть артефакт **amiryx-windows-preview-x64**. GitHub может попросить войти в аккаунт.
2. Извлеките файлы из артефакта, а затем из **Amiryx-windows-x64.zip**. Запустите **Amiryx.exe** из папки **Amiryx**. Устанавливать или собирать программу не нужно.
3. Если хотите проверить целостность, сравните результат команды PowerShell `Get-FileHash .\Amiryx-windows-x64.zip -Algorithm SHA256` со значением в файле `.sha256`.

Это предварительная сборка без подписи издателя, не стабильный релиз. Не отключайте защиту Windows, если она блокирует запуск.
