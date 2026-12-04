# Crypt Synth + Crypt Drums (VST3)

Два плагина для dungeon synth / black metal:
- **Crypt Synth** - синтезатор (пэды, хор, орган, лютня, стена из пилы, лоу-фай)
- **Crypt Drums** - синтезированная драм-машина без сэмплов

## Получить .vst3 для Windows
1. Залей всё содержимое в репозиторий GitHub (папки Source, Drums, Tests, файл CMakeLists.txt, .github/workflows/build.yml).
2. Вкладка Actions -> дождись зелёной галочки -> внизу скачай артефакт Crypt-VST3.
3. Папки "Crypt Synth.vst3" и "Crypt Drums.vst3" положи в C:\Program Files\Common Files\VST3\
4. Waveform Free: Settings -> Plugins -> Rescan.

## Интерфейс
Тёмно-фэнтезийное окно с ручками-камнями. Клик по числу под ручкой даёт ввести значение с клавиатуры (Enter, чтобы применить). Двойной клик по ручке возвращает значение по умолчанию. Список пресетов вверху справа.
У Crypt Synth 13 пресетов, у Crypt Drums 6.

## Раскладка нот Crypt Drums (General MIDI)
- 36 (35) бочка | 38 (37, 39, 40) малый
- 42 (44) закрытый хэт | 46 открытый хэт (закрытый его глушит)
- 41/43 том низкий | 45/47 том средний | 48/50 том высокий
- 49 (52, 55, 57) крэш | 51 (53, 59) райд
Названия октав в разных DAW отличаются на единицу, ориентируйся на номера нот.

## Локальная сборка
    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release --target CryptSynth_VST3 CryptDrums_VST3
Проверочный рендер демо-файлов: добавь -DCRYPT_BUILD_TESTS=ON и собери цель CryptRender.
