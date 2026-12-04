# Crypt Synth: синт для dungeon synth / black metal (VST3) by Claude

## Как получить .vst3 для Windows (без установки Visual Studio)
1. Создай репозиторий на github.com и залей туда всё содержимое этой папки.
2. Вкладка Actions -> "Build Windows VST3" -> дождись зелёной галочки (5-10 минут).
3. Внизу страницы запуска скачай артефакт CryptSynth-VST3 и распакуй.
4. Папку "Crypt Synth.vst3" целиком положи в C:\Program Files\Common Files\VST3\
5. Waveform Free: Settings -> Plugins -> Rescan, потом добавь "Crypt Synth" как инструмент на MIDI-дорожку.

## Сборка локально
Нужны CMake и Visual Studio (C++ workload):
    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release --target CryptSynth_VST3

## Что внутри
- 2 осциллятора (Saw / Square / Triangle / Organ / Pulse 25%), октава и расстройка второго, саб
- Унисон до 5 голосов со стерео-разбросом
- ADSR (огибающая также двигает срез фильтра), фильтр с резонансом
- Choir: форманты гласных U-O-A
- Лоу-фай: bitcrush, делитель частоты, шипение ленты, "плавание" ленты (wobble), drive
- Chorus и большая реверберация
- 7 пресетов (переключаются как программы в хосте)
