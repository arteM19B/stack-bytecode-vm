"""Повторные измерения в отдельных процессах с проверкой результатов."""
import argparse
import csv
from pathlib import Path
import random
import subprocess
import tempfile

MODES = ("mark-sweep", "copying", "ref-counting")
CASES = {"short": 400000, "long": 353500, "list": 250000, "tree": 204700,
         "cycles": 168000, "mutation": 3, "tight": 200064, "mixed": 512001}
SIZES = (64, 128, 256, 512, 1024, 2048)


def trial(case, kib, mode, tmp):
    cmd = ["./vm", f"--gc={mode}", f"--heap-size={kib*1024}", f"benchmarks/{case}.bc"]
    summary, hist = tmp / "summary.csv", tmp / "hist.csv"
    fast = subprocess.run(cmd + ["--time-only"], capture_output=True, text=True, check=True)
    ns, rss = map(int, fast.stderr.strip().split(","))
    detail = subprocess.check_output(cmd + [f"--csv={summary}", f"--pauses={hist}"], text=True)
    expected = {"long": "<object>", "tight": "<object>", "mutation": "true"}.get(case, "0")
    if fast.stdout != detail or detail.strip() != expected:
        raise ValueError(f"{case}: неверный результат")
    row = next(csv.DictReader(summary.read_text().splitlines()))
    bins = list(csv.DictReader(hist.read_text().splitlines()))
    if (int(row["created"]) != CASES[case] or
            sum(int(b["count"]) for b in bins) != int(row["pause_count"]) or
            int(row["reserved_bytes"]) > kib * 1024):
        raise ValueError(f"{case}: неверная статистика")
    row.update(fast_ns=ns, fast_rss_bytes=rss, fast_ips=round(1e9*int(row["instructions"])/ns, 3))
    return row, bins


def save(name, rows):
    with Path("results", name).open("w", newline="") as f:
        writer = csv.DictWriter(f, fieldnames=rows[0], lineterminator="\n")
        writer.writeheader()
        writer.writerows(rows)


def bench(repeats):
    jobs = [(case, 8 if case == "tight" else 512, mode) for case in CASES for mode in MODES]
    jobs += [("mixed", k, m) for k in SIZES if k != 512 for m in MODES]
    rng = random.Random(2026)
    rows, pauses, counts = [], [], {}
    with tempfile.TemporaryDirectory() as tmp:
        for i in range(repeats + 1):
            rng.shuffle(jobs)
            for case, kib, mode in jobs:
                data, bins = trial(case, kib, mode, Path(tmp))
                if counts.setdefault(case, data["instructions"]) != data["instructions"]:
                    raise ValueError(f"{case}: различается число команд")
                if i:
                    key = dict(case=case, kib=kib, repeat=i)
                    rows.append({**key, **data})
                    pauses.extend({**key, "gc": mode, **b} for b in bins)
            print(f"Серия {i}/{repeats} завершена", flush=True)
    Path("results").mkdir(exist_ok=True)
    save("runs.csv", rows)
    save("pauses.csv", pauses)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--repeats", type=int, default=7)
    options = parser.parse_args()
    if options.repeats < 1:
        parser.error("нужно хотя бы одно измерение")
    bench(options.repeats)
