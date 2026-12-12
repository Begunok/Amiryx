# Sky Steps · Offline tutorial / Урок без интернета

## English

1. Open **Projects**, enter a name and choose a new or empty local folder. Select **Sky Steps / Создать платформер** instead of **Create project**. The editor generates five platforms, a player, a fall reset and a local startup script. No downloads or C# worker are needed.
2. Press **Play**. Move with WASD, jump with Space and reach the gold platform. R restarts the course. Falling below the course resets the player.
3. Press **Stop**. In the scene, select **Step 2** and change its X position to 0.25. In the entry script, edit the first HUD message. Keep the names Player and Finish: the script uses both.
4. Save with **Ctrl+S** and reopen via **Projects → Open folder**. Check the offset and play again to see the new message.
5. Stop, open **Build Game**, choose a fresh output location outside the project and select **Build standalone game**. Use the normal local package authentication key; never place the signing key in your project or distribution.

## Русский

1. В **Projects** укажите имя и новую или пустую локальную папку. Вместо **Create project** нажмите **Sky Steps / Создать платформер**. Редактор создаст пять платформ, персонажа, зону возврата при падении и стартовый скрипт. Скачивать ресурсы или запускать C# не нужно.
2. Нажмите **Play**. Двигайтесь клавишами WASD, прыгайте пробелом и доберитесь до золотой платформы. R начинает уровень заново. При падении персонаж вернётся на старт.
3. Нажмите **Stop**. Выберите **Step 2** и задайте позицию X равной 0.25. В стартовом скрипте измените первое сообщение на экране. Не переименовывайте Player и Finish: скрипт ищет их по имени.
4. Сохраните проект через **Ctrl+S**, откройте его снова через **Projects → Open folder**. Проверьте смещение платформы и запустите игру, чтобы увидеть новый текст.
5. Остановите игру, откройте **Build Game**, укажите новый путь вне папки проекта и нажмите **Build standalone game**. Используйте обычную локальную настройку аутентификации пакетов. Не помещайте ключ аутентификации в проект или готовую сборку.
