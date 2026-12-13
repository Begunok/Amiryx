# Install the Linux preview

The binary package targets **Ubuntu 24.04 LTS, x86-64**. No compiler, Rust or build tools are needed. Fedora, Arch, Debian and ARM systems are not covered by this package.

1. Open a successful [Build and tests run for main](https://github.com/Begunok/Amiryx/actions/workflows/tests.yml?query=branch%3Amain) and download the **amiryx-linux-ubuntu-24.04-amd64** artifact. GitHub may ask you to sign in. Extract the download and open a terminal in the extracted folder.
2. Run:

   ```bash
   sha256sum -c Amiryx-Ubuntu-24.04-amd64.deb.sha256
   sudo apt install ./Amiryx-Ubuntu-24.04-amd64.deb
   ```

Open **Amiryx Studio** from the app menu. You can also run `amiryx-studio` from a terminal. To uninstall, run `sudo apt remove amiryx-studio`. This is a development build, not a published stable release.

## Установка предварительной сборки

Готовый пакет предназначен для **Ubuntu 24.04 LTS, x86-64**. Компилятор, Rust и инструменты сборки не нужны. Для Fedora, Arch, Debian и ARM этот пакет не проверен.

1. Откройте успешный [запуск Build and tests для main](https://github.com/Begunok/Amiryx/actions/workflows/tests.yml?query=branch%3Amain) и скачайте **amiryx-linux-ubuntu-24.04-amd64**. GitHub может попросить войти в аккаунт. Распакуйте скачанный архив и откройте терминал в распакованной папке.
2. Выполните:

   ```bash
   sha256sum -c Amiryx-Ubuntu-24.04-amd64.deb.sha256
   sudo apt install ./Amiryx-Ubuntu-24.04-amd64.deb
   ```

Откройте **Amiryx Studio** в меню приложений или запустите `amiryx-studio` из терминала. Для удаления: `sudo apt remove amiryx-studio`. Это тестовая, а не стабильная сборка.
