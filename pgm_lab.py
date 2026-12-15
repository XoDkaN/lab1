import sys


def read_int(prompt, min_value=None, max_value=None):
    while True:
        s = input(prompt).strip()
        try:
            v = int(s)
        except ValueError:
            print("  Ошибка: введите целое число.")
            continue
        if min_value is not None and v < min_value:
            print(f"  Ошибка: значение должно быть >= {min_value}.")
            continue
        if max_value is not None and v > max_value:
            print(f"  Ошибка: значение должно быть <= {max_value}.")
            continue
        return v


def read_name(prompt):
    while True:
        s = input(prompt).strip()
        if s:
            return s
        print("  Ошибка: имя файла не может быть пустым.")


def set_pixel(pix, w, h, x, y, v):
    if 0 <= x < w and 0 <= y < h:
        pix[y][x] = v


def draw_line(pix, w, h, x0, y0, x1, y1, v):
    dx = abs(x1 - x0)
    dy = abs(y1 - y0)
    sx = 1 if x0 < x1 else -1
    sy = 1 if y0 < y1 else -1
    err = dx - dy
    while True:
        set_pixel(pix, w, h, x0, y0, v)
        if x0 == x1 and y0 == y1:
            break
        e2 = 2 * err
        if e2 > -dy:
            err -= dy
            x0 += sx
        if e2 < dx:
            err += dx
            y0 += sy


def pgm(w, h, pix, name):
    with open(name, "w", encoding="ascii") as f:
        f.write("P2\n")
        f.write(f"{w} {h}\n")
        f.write("255\n")
        for row in pix:
            f.write(" ".join(str(p) for p in row) + "\n")



def interface():
    print("""
=== Генератор PGM P2 ===
1. Квадрат по центру и стороне
2. Вложенные квадраты
3. Отрезок по двум точкам
4. Вариант 2 — шахматная доска
0. Выход
""")


def read_common_params(with_shape_params=True):
    w = read_int("Ширина изображения: ", 1)
    h = read_int("Высота изображения: ", 1)
    if with_shape_params:
        cx = read_int("Центр cx: ")
        cy = read_int("Центр cy: ")
        side = read_int("Сторона: ", 1)
        v_shape = read_int("Яркость фигуры (0..255): ", 0, 255)
        v_bg = read_int("Яркость фона (0..255): ", 0, 255)
        name = read_name("Имя выходного файла: ")
        return w, h, cx, cy, side, v_shape, v_bg, name
    else:
        v_bg = read_int("Яркость фона (0..255): ", 0, 255)
        name = read_name("Имя выходного файла: ")
        return w, h, v_bg, name



def Square():
    w, h, cx, cy, side, v_shape, v_bg, name = read_common_params(True)

    pix = [[v_bg] * w for _ in range(h)]

    x0 = cx - side // 2
    y0 = cy - side // 2
    x1 = x0 + side - 1
    y1 = y0 + side - 1

    draw_line(pix, w, h, x0, y0, x1, y0, v_shape) 
    draw_line(pix, w, h, x0, y1, x1, y1, v_shape)  
    draw_line(pix, w, h, x0, y0, x0, y1, v_shape)  
    draw_line(pix, w, h, x1, y0, x1, y1, v_shape)  

    pgm(w, h, pix, name)
    print(f"Сохранено: {name}")


def Square_in():
    w = read_int("Ширина изображения: ", 1)
    h = read_int("Высота изображения: ", 1)
    cx = read_int("Центр cx: ")
    cy = read_int("Центр cy: ")
    side = read_int("Внешняя сторона: ", 1)
    n = read_int("Количество квадратов N: ", 1)
    d = read_int("Шаг вложенности d (>=1): ", 1)
    v_start = read_int("Начальная яркость v_start (0..255): ", 0, 255)
    v_end = read_int("Конечная яркость v_end (0..255): ", 0, 255)
    v_bg = read_int("Яркость фона (0..255): ", 0, 255)
    name = read_name("Имя выходного файла: ")

    pix = [[v_bg] * w for _ in range(h)]

    for i in range(n):
        side_i = side - 2 * i * d
        if side_i <= 0:
            break
        if n > 1:
            t = i / (n - 1)
        else:
            t = 0.0
        v_i = round(v_start + (v_end - v_start) * t)

        x0 = cx - side_i // 2
        y0 = cy - side_i // 2
        x1 = x0 + side_i - 1
        y1 = y0 + side_i - 1

        draw_line(pix, w, h, x0, y0, x1, y0, v_i)
        draw_line(pix, w, h, x0, y1, x1, y1, v_i)
        draw_line(pix, w, h, x0, y0, x0, y1, v_i)
        draw_line(pix, w, h, x1, y0, x1, y1, v_i)

    pgm(w, h, pix, name)
    print(f"Сохранено: {name}")


def Otrezok():
    w = read_int("Ширина изображения: ", 1)
    h = read_int("Высота изображения: ", 1)
    x0 = read_int("x1: ")
    y0 = read_int("y1: ")
    x1 = read_int("x2: ")
    y1 = read_int("y2: ")
    v_line = read_int("Яркость линии (0..255): ", 0, 255)
    v_bg = read_int("Яркость фона (0..255): ", 0, 255)
    name = read_name("Имя выходного файла: ")

    pix = [[v_bg] * w for _ in range(h)]
    draw_line(pix, w, h, x0, y0, x1, y1, v_line)
    pgm(w, h, pix, name)
    print(f"Сохранено: {name}")


def read_bool(prompt):
    while True:
        s = input(prompt).strip().lower()
        if s in ("да", "д", "y", "yes", "1"):
            return True
        if s in ("нет", "н", "n", "no", "0"):
            return False
        print("  Ошибка: введите 'да' или 'нет'.")


def Chess():
    w = read_int("Ширина изображения: ", 1)
    h = read_int("Высота изображения: ", 1)
    cell = read_int("Размер клетки: ", 1)
    v0 = read_int("Яркость клетки v0 (0..255): ", 0, 255)   
    v1 = read_int("Яркость клетки v1 (0..255): ", 0, 255)
    invert = read_bool("Инвертировать доску (да/нет): ")
    name = read_name("Имя выходного файла: ")

    if invert:
        v0, v1 = v1, v0

    pix = [[0] * w for _ in range(h)]
    for y in range(h):
        for x in range(w):
            if ((x // cell) + (y // cell)) % 2 == 0:
                pix[y][x] = v0   
            else:
                pix[y][x] = v1

    pgm(w, h, pix, name)
    print(f"Сохранено: {name}")



def main():
    while True:
        interface()
        try:
            act = int(input("Действие: ").strip())
        except ValueError:
            print("Ошибка: введите число.")
            continue

        if act == 1:
            Square()
        elif act == 2:
            Square_in()
        elif act == 3:
            Otrezok()
        elif act == 4:
            Chess()
        elif act == 0:
            print("Выход.")
            sys.exit(0)
        else:
            print("Нет такого пункта.")


if __name__ == "__main__":
    main()