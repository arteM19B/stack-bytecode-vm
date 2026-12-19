"""Пошаговое сравнение сборщиков на одной программе с циклами."""
import argparse
import csv
from pathlib import Path
import subprocess

NAMES = {
    "mark-sweep": "Mark-and-Sweep",
    "copying": "Copying",
    "ref-counting": "Reference Counting",
}
WHY = {
    "mark-sweep": "Без внешних ссылок пары A ↔ B не помечены. Очистка вернула их слоты.",
    "copying": "Из корней нет пути к A ↔ B. Сборщик не переносит эти пары.",
    "ref-counting": "В паре A ↔ B каждый объект удерживает другой. Оба счётчика равны 1.",
}
OUT = Path("build/demo")
PROGRAM = Path("benchmarks/cycles.bc")
HEAP_KIB = 512


def number(n):
    return f"{n:,}".replace(",", " ")


def path(mode):
    return OUT / f"{mode}.csv"


def read(mode):
    with path(mode).open() as f:
        row = next(csv.DictReader(f))
    if row["gc"] != mode or row["status"] != "ok":
        raise ValueError(f"Ошибка измерения {mode}")
    return row


def counts(row):
    created, freed = int(row["created"]), int(row["freed"])
    return created, freed, created - freed


def run(mode):
    # Начало новой серии. Не смешиваем предыдущие измерения с текущими.
    modes = list(NAMES)
    for key in modes[modes.index(mode):]:
        path(key).unlink(missing_ok=True)
    subprocess.run(["./vm", f"--gc={mode}", f"--heap-size={HEAP_KIB * 1024}",
                    f"--csv={path(mode)}", str(PROGRAM)], check=True,
                   stdout=subprocess.DEVNULL)
    row = read(mode)
    created, freed, left = counts(row)
    print(f"{NAMES[mode]}  ·  {PROGRAM.name}  ·  куча {HEAP_KIB} КиБ")
    if mode == "mark-sweep":
        print("4 000 пар A ↔ B и 40 временных объектов на пару. Удаляем внешние ссылки.")
        print(f"Создано: 4 000 × (2 + 40) = {number(created)} объектов.")
    if mode == "ref-counting":
        print(f"Каскадов освобождения: {number(int(row['cascades']))}.")
    else:
        print(f"Сборок мусора: {row['collections']}.")
    print(WHY[mode])
    print(f"Создано − освобождено = осталось: {number(created)} − {number(freed)} = {number(left)}")
    if left:
        print(f"В куче: {number(left)} × {row['object_bytes']} байт = "
              f"{int(row['used_bytes']) / 1024:g} КиБ.")


def summary():
    fmt = "{:<20}{:>11}{:>15}{:>12}"
    print("\n" + fmt.format("Алгоритм", "Создано", "Освобождено", "Осталось"))
    print("─" * 58)
    for mode, name in NAMES.items():
        print(fmt.format(name, *map(number, counts(read(mode)))))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mode", choices=NAMES, nargs="?")
    mode = parser.parse_args().mode
    OUT.mkdir(parents=True, exist_ok=True)
    for key in ([mode] if mode else NAMES):
        run(key)
    if all(path(key).is_file() for key in NAMES):
        summary()
