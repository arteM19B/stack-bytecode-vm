"""Сводка и графики по двум таблицам, записанным bench.py."""
from collections import Counter, defaultdict
from pathlib import Path
from statistics import median
import csv

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.lines import Line2D
import numpy as np

from bench import CASES, MODES, SIZES

OUT = Path("results")
NAMES = ["Короткая жизнь", "Живой список", "Цепочки", "Деревья",
         "Циклы", "Замена ссылок", "Тесная куча", "Смешанная"]
COLORS = ["#1565b4", "#078373", "#ca5426"]
LABELS = ["Mark-and-Sweep", "Copying", "Reference Counting"]
INK = "#162e44"
plt.rcParams.update({"font.size": 11, "text.color": INK, "axes.labelcolor": INK,
                     "xtick.color": INK, "ytick.color": INK, "axes.spines.top": False,
                     "axes.spines.right": False, "axes.spines.left": False,
                     "axes.edgecolor": "#c1cdd9", "axes.axisbelow": True,
                     "grid.color": "#dfe7ed", "xtick.major.size": 0, "ytick.major.size": 0})


def read(name):
    with (OUT / name).open() as f:
        yield from csv.DictReader(f)


groups = defaultdict(list)
hist = defaultdict(Counter)
for row in read("runs.csv"):
    groups[row["case"], row["gc"], int(row["kib"])].append(row)
for row in read("pauses.csv"):
    hist[row["case"], row["gc"], int(row["kib"])][int(row["ns"])] += int(row["count"])


def budget(case):
    return 8 if case == "tight" else 512


def values(case, mode, field, scale=1, kib=None):
    rows = groups[case, mode, kib or budget(case)]
    return [float(r[field]) / scale for r in rows]


def finish(fig, name, title, caption, top=.80):
    fig.suptitle(title, x=.035, y=.97, ha="left", fontsize=18, weight="bold")
    fig.text(.035, .9, caption, fontsize=10.5, color="#456079")
    keys = [Line2D([], [], color=c, marker="o", lw=2) for c in COLORS]
    fig.legend(keys, LABELS, ncol=3, frameon=False, loc="upper left",
               bbox_to_anchor=(.025, .88))
    fig.subplots_adjust(top=top, bottom=.12, left=.19, right=.965, wspace=.27, hspace=.48)
    fig.savefig(OUT / (name + ".png"), dpi=160)
    plt.close(fig)


def compare(name, field, scale, title, unit, caption):
    fig, ax = plt.subplots(figsize=(11, 6.5))
    for j, mode in enumerate(MODES):
        for i, case in enumerate(CASES):
            data = values(case, mode, field, scale)
            if field == "max_ns" and not any(values(case, mode, "pause_count")):
                if j == 0:
                    ax.text(.01, i, "нет событий", va="center", color="#64788f")
                continue
            y = i + .23 * (j - 1)
            lo, mid, hi = np.percentile(data, [25, 50, 75])
            ax.plot([lo, hi], [y, y], color=COLORS[j], lw=3, alpha=.62)
            ax.scatter(mid, y, color=COLORS[j], s=40, zorder=3)
    ax.set_yticks(range(8), NAMES)
    ax.set_ylim(7.5, -.5)
    ax.set_xlim(left=0)
    ax.set_xlabel(unit, labelpad=9)
    ax.grid(axis="x")
    finish(fig, name, title, caption)


def memory():
    fig, axes = plt.subplots(1, 2, figsize=(12, 6.6))
    for ax, field, unit, scale in zip(axes, ["fast_rss_bytes", "peak_heap_bytes"],
                                     ["Пик RSS, МиБ", "Пик занятых слотов, КиБ"], [2**20, 1024]):
        for j, mode in enumerate(MODES):
            data = [median(values(c, mode, field, scale)) for c in CASES]
            ax.barh(np.arange(8) + .23*(j-1), data, .19, color=COLORS[j])
        ax.set_yticks(range(8), NAMES if ax == axes[0] else [""]*8)
        ax.set_ylim(7.5, -.5)
        ax.set_xlabel(unit, labelpad=9)
        ax.grid(axis="x")
    finish(fig, "memory", "Память процесса и заполнение кучи",
           "Медианы пиков. В лимит 512 КиБ (для тесной кучи 8 КиБ) входят оба полупространства Copying.")


def distribution():
    fig, axes = plt.subplots(2, 2, figsize=(11, 8))
    for ax, case in zip(axes.flat, ("short", "list", "mixed", "tight")):
        for j, mode in enumerate(MODES):
            bins = hist[case, mode, budget(case)]
            x = sorted(bins)
            y = np.cumsum([bins[t] for t in x])
            ax.step([0] + x + [1000000], [0] + list(100*y/y[-1]) + [100],
                    where="post", lw=2, color=COLORS[j], alpha=.87)
        ax.set_xscale("symlog", linthresh=40)
        ax.set_xticks([0, 40, 1000, 10000, 100000], ["0", "40", "1 000", "10 000", "100 000"])
        ax.set_xlim(-2, 120000)
        ax.set_ylim(-4, 105)
        ax.grid()
        ax.set_title(NAMES[list(CASES).index(case)], loc="left", fontsize=12)
        ax.set_xlabel("Длительность, нс")
        ax.set_ylabel("Доля ≤ t, %")
    finish(fig, "distribution", "Распределение длительности пауз",
           "Все события серии. До 40 нс шкала линейная, далее логарифмическая. Для RC показаны освобождения.", .785)


def scaling():
    fig, ax = plt.subplots(figsize=(11, 6))
    for j, mode in enumerate(MODES):
        data = [values("mixed", mode, "fast_ips", 1e6, k) for k in SIZES]
        low, mid, high = np.percentile(data, [25, 50, 75], axis=1)
        ax.fill_between(range(len(SIZES)), low, high, color=COLORS[j], alpha=.12)
        ax.plot(mid, color=COLORS[j], marker="o", lw=2.5)
    ax.set_xticks(range(len(SIZES)), SIZES)
    ax.set_ylabel("Млн команд/с", labelpad=10)
    ax.set_xlabel("Общий лимит кучи, КиБ", labelpad=8)
    ax.grid()
    finish(fig, "scaling", "Как размер кучи влияет на скорость",
           "Смешанная нагрузка. Линии показывают медиану, закрашенная область — интервал от 25-го до 75-го перцентиля.")


def summary():
    lines = ["# Медианы по запускам", "",
             "Время и скорость взяты из быстрых запусков, остальные показатели из подробных. "
             "Пауза для RC включает освобождение одного объекта или цепочки. "
             "Прочерк означает отсутствие событий. Все длительности пауз указаны в микросекундах.", "",
             "| Нагрузка | Режим | мс | млн команд/с | Событий | p50 | p95 | p99 | max | Остаток, КиБ |",
             "|---|---|---:|---:|---:|---:|---:|---:|---:|---:|"]
    for case in CASES:
        for mode in MODES:
            def med(key, scale=1):
                return median(values(case, mode, key, scale))
            n = int(med("pause_count"))
            times = [f"{med(k, 1000):.3f}" if n else "—"
                     for k in ("median_ns", "p95_ns", "p99_ns", "max_ns")]
            cells = [case, mode, f"{med('fast_ns', 1e6):.3f}", f"{med('fast_ips', 1e6):.1f}",
                     str(n), *times, f"{med('used_bytes', 1024):.2f}"]
            lines.append("| " + " | ".join(cells) + " |")
    (OUT / "summary.md").write_text("\n".join(lines) + "\n", encoding="utf-8")


caption = "Точка обозначает медиану, отрезок — интервал от 25-го до 75-го перцентиля."
compare("time", "fast_ns", 1e6, "Время выполнения программы", "Время, мс", caption)
compare("throughput", "fast_ips", 1e6, "Пропускная способность VM", "Млн команд/с", caption)
compare("max", "max_ns", 1000, "Максимальная пауза за запуск", "Длительность, мкс",
        "Медиана и межквартильный размах максимумов. Для RC измерено синхронное освобождение объектов.")
memory()
distribution()
scaling()
summary()
