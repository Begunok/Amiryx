# Sky Steps · Offline tutorial / Урок без интернета

## English

1. In **Projects**, enter a name and a new or empty local folder. Select **Sky Steps**, not **Create project**. Five platforms, a player, a fall reset and a startup script are created locally. No downloads are needed.
2. Open **Scene** and press **F6** (**Play Simulation**). Use WASD to move. From the centre of the first platform, hold **W** and tap **Space**. Release W over the next platform and wait to land before jumping again. Reach the gold platform in four jumps. Look for **Sky Steps complete!** and press **R** to restart. Walking off the side returns you to the start.
3. Press **F6** again (**Stop Simulation**). Select **Step 2** and change its X position to 0.25. In `Main.amiryx`, change the first message inside `hud_text('…')`. Keep the names Player and Finish: the script looks them up.
4. Press **Ctrl+S**. Use **Projects → Open folder** to reopen the project. Check the offset and start the simulation in **Scene** again to see your new message.
5. Stop, open **Build Game**, and choose a fresh output path outside the project. Set **External package key file** to a local key path. For a new key, choose an unused path and click **Create new key at this path** before building. Select **Build standalone game**. The player needs the same external key. Keep it out of the project and distribution.

## Русский

1. В окне **Проекты** укажите имя и новую или пустую папку. Нажмите **Sky Steps: создать платформер**, а не **Создать проект**. Редактор создаст пять платформ, персонажа, зону возврата при падении и стартовый скрипт. Ничего скачивать не нужно.
2. Откройте вкладку **Сцена** и нажмите **F6** (**Запустить симуляцию**). Двигайтесь клавишами WASD. Из центра первой платформы зажмите **W** и нажмите **Пробел**. Отпустите W над следующей платформой и дождитесь приземления. За четыре прыжка доберитесь до золотой платформы. После сообщения **Sky Steps complete!** нажмите **R**, чтобы начать заново. Если шагнуть в сторону и упасть, персонаж вернётся на старт.
3. Ещё раз нажмите **F6** (**Остановить симуляцию**). Выберите **Step 2** и задайте координату X равной 0.25. В `Main.amiryx` измените первое сообщение внутри `hud_text('…')`. Не переименовывайте Player и Finish: скрипт ищет их по имени.
4. Нажмите **Ctrl+S**, затем **Проекты → Открыть папку**. Проверьте положение платформы и снова запустите симуляцию на вкладке **Сцена**. Должен появиться ваш текст.
5. Остановите симуляцию, откройте **Собрать игру** и задайте новый путь вне папки проекта. В **External package key file** укажите путь к локальному ключу. Чтобы создать новый ключ, укажите незанятый путь и нажмите **Create new key at this path**. Затем нажмите **Build standalone game**. Для запуска игры нужен тот же внешний ключ. Не помещайте его в проект или архив с игрой.
