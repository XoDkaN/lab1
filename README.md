# Лабораторная работа №1 — Генератор Netpbm (PGM P2 / PPM P3)

Консольная утилита на **C++17** для программной генерации растровых изображений в текстовых форматах Netpbm (**PGM P2** — градации серого, **PPM P3** — полноцвет RGB) без использования сторонних графических библиотек.

## Возможности

- Динамический буфер пикселей (`Image`) и графический контекст (`Canvas`).
- Экспорт в **PGM P2** и **PPM P3** через интерфейс `IPNMExporter` (паттерн «Стратегия»), длина строки не превышает 70 символов по спецификации Netpbm.
- ООП-архитектура: `Color`, `Image`, `Canvas`, `IShape`, `Rectangle`, `NestedSquares`, `LineSegment`, `Polygon`, `FloodFill`.
- **Задание 1:** прямоугольник с контуром/заливкой и вложенные квадраты с RGB-интерполяцией (`S_i = S - 2·i·d`, `C_i = lerp(C_start, C_end, t)`).
- **Задание 2:** отрезки — алгоритм Ву (anti-aliasing) и модифицированный Брезенхем для линий толщиной `T >= 1` с вычислением нормали.
- **Задание 3:** нерекурсивный Flood Fill на `std::queue<Point>` с допуском цвета по евклидову расстоянию RGB (`ε`), а также многоугольники `Polygon`.
- **Вариант 2:** процедурная шахматная доска `N×M` с плитами Трюше (сопряжённые дуги или диагональные отрезки, ориентация по `(i·j) mod 2`, дуги растеризуются алгоритмом Ву).
- Валидация ввода и обработка исключений: `std::invalid_argument`, `std::out_of_range`, `std::runtime_error`.

## Требования

- Компилятор с поддержкой **C++17** (MinGW-w64 g++, MSVC, clang++).
- Только стандартная библиотека C++ (`<vector>`, `<cmath>`, `<queue>`, `<fstream>`, `<stdexcept>` и др.).
- Сторонние графические библиотеки (OpenCV, SFML, Cairo, Boost и т.п.) **не используются**.

## Поддержка Windows и UTF-8

В начале `main.cpp` подключён блок для Windows:

```cpp
#if defined(_WIN32)
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#define NOGDI
#include <windows.h>
#include <wincon.h>
#endif
```

- `SetConsoleOutputCP(65001)` и `SetConsoleCP(65001)` вызываются внутри `main()` для корректного отображения кириллицы.
- `NOMINMAX` убирает конфликт макросов `min`/`max` со `std::min`/`std::max`.
- `NOGDI` убирает конфликт GDI-функций `Rectangle` и `Polygon` с одноимёнными классами.

## Сборка

### MinGW-w64 (Windows)

```bash
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -finput-charset=UTF-8 -fexec-charset=UTF-8 main.cpp -o netpbm_gen.exe
```

### MSVC (Developer Command Prompt)

```bat
cl /std:c++17 /utf-8 /EHsc main.cpp
```

### Linux / macOS

```bash
g++ -std=c++17 -Wall -Wextra -Werror -pedantic main.cpp -o netpbm_gen
./netpbm_gen
```

## Запуск

```bash
./netpbm_gen        # Linux / macOS
netpbm_gen.exe      # Windows
```

Если в старом `cmd.exe` кириллица отображается некорректно, выполните:

```bat
chcp 65001
netpbm_gen.exe
```

или запустите программу в **Windows Terminal**.

## Меню программы

```text
=== Графический генератор Netpbm (C++17 Engine) ===
1. Отрисовка прямоугольника и вложенных квадратов
2. Отрезок: алгоритм Ву (Anti-Aliased) / Толстый Брезенхем
3. Алгоритм заливки области (Flood Fill) и многоугольник
4. Вариант 2: Процедурная доска с плитами Трюше
0. Выход из программы
```

При сохранении запрашивается формат:

- `1` — **PPM P3** (`.ppm`),
- `2` — **PGM P2** (`.pgm`).

## Контрольные файлы

После прогона пунктов меню сохраняются:

- `shapes.ppm` / `shapes.pgm` — прямоугольник или вложенные квадраты;
- `line_wu.ppm` / `line_wu.pgm` — сглаженный отрезок Ву или толстый Брезенхем;
- `polygon_fill.ppm` / `polygon_fill.pgm` — многоугольник и заливка;
- `truchet_chess.ppm` / `truchet_chess.pgm` — шахматная доска с плитами Трюше.

Конвертация в PNG для отчёта (ImageMagick / ffmpeg / GIMP):

```bash
magick shapes.ppm shapes.png
magick truchet_chess.ppm truchet_chess.png
```

## Обработка ошибок

- Выход координат за пределы холста при растеризации — безопасное отсечение (`set_pixel_clipped`) либо `std::out_of_range` при строгом доступе (`Image::at`).
- Некорректные размеры, толщина, число вершин, пустой ввод — `std::invalid_argument`.
- Ошибки открытия/записи файла — `std::runtime_error`.
- Исключения перехватываются в `main()` и внутри обработчиков меню: программа выводит сообщение и возвращается в меню без аварийного завершения.

## Структура репозитория

```text
.
├── main.cpp          # исходный код C++17
├── README.md         # этот файл
├── report.typ        # исходник отчёта Typst
├── report.pdf        # собранный отчёт
├── p1.pgm / p1.png   # контрольные файлы
├── p2.pgm / p2.png
├── p3.pgm / p3.png
└── p4.pgm / p4.png
```

## Отчёт

Исходник отчёта в Typst — `report.typ`. Сборка PDF:

```bash
typst compile report.typ
```

Готовый отчёт — `report.pdf`.
