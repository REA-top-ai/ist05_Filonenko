# Изучение языков

Настольная программа для запоминания иностранных слов по карточкам. Пользователь сам собирает словарь, а программа по алгоритму интервального повторения SM-2 показывает слова тогда, когда их пора повторить. Интернет, учётная запись и ИИ не нужны, все данные хранятся на компьютере.

## Возможности

- Восемь языков: английский, испанский, французский, японский, китайский, немецкий, корейский, португальский. У каждого свой цвет.
- Карточки с переводом, произношением, примером, заметками и уровнем A1–C2.
- Переворот карточки и оценки «Снова», «Трудно», «Хорошо», «Легко».
- Колоды: одно слово может входить в несколько колод.
- Поиск, редактирование, удаление, предупреждение о дубликатах.
- Озвучка системным голосом (если он установлен для языка).
- Главная панель: дневная цель, серия дней, графики за 7 и 30 дней.
- Импорт и экспорт CSV, резервная копия и восстановление.

Технологии: C++20, Qt 6 (Qt Quick), SQLite, CMake.

## Запуск

### Ubuntu 24.04 и новее

    sudo apt update
    sudo apt install git cmake g++ make qt6-base-dev qt6-declarative-dev qt6-speech-dev \
      qt6-speech-speechd-plugin qt6-translations-l10n libqt6sql6-sqlite fonts-noto-cjk \
      qml6-module-qtquick qml6-module-qtquick-controls qml6-module-qtquick-layouts \
      qml6-module-qtquick-templates qml6-module-qtquick-window qml6-module-qtqml-workerscript

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build -j4
    ./build/app

### macOS

    brew install cmake qt
    cmake -S . -B build -DCMAKE_PREFIX_PATH="$(brew --prefix qt)"
    cmake --build build -j4
    ./build/app

### Windows (сборка не проверялась)

Установите Visual Studio 2022 (C++), CMake и Qt 6 с модулем Qt Speech. Замените `6.x.x` на свою версию:

    cmake -S . -B build -DCMAKE_PREFIX_PATH=C:\Qt\6.x.x\msvc2022_64
    cmake --build build --config Release
    C:\Qt\6.x.x\msvc2022_64\bin\windeployqt --qmldir qml build\Release\app.exe
    build\Release\app.exe

## Как пользоваться

1. Выберите язык в списке слева.
2. Откройте «Добавить слово» и заполните слово и перевод.
3. В «Повторении» переверните карточку (щелчок или пробел) и оцените ответ.

Слово с оценкой «Снова» вернётся в том же занятии. После успешных ответов интервал растёт: 1 день, 6 дней и дальше больше.

## Данные и CSV

База `data.sqlite` лежит в папке данных приложения `LanguageLearning/Language Learning App`
(Linux: `~/.local/share`, macOS: `~/Library/Application Support`, Windows: `%APPDATA%`).

Столбцы CSV: `word, translation, pronunciation, part_of_speech, example_sentence, example_translation, explanation, language, level, notes`.
Обязательны `word`, `translation`, `language` (`en`, `es`, `fr`, `ja`, `zh`, `de`, `ko`, `pt`).

## Тесты

    ctest --test-dir build --output-on-failure

## Структура

    src/database  база данных, CSV, резервные копии
    src/learning  алгоритм SM-2
    src/services  озвучка
    src/ui        связь интерфейса с логикой
    qml           интерфейс
    tests         автотесты
