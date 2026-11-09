"""Двухпроходный ассемблер SVM1."""
import argparse
from pathlib import Path
import re
import struct

HEADER = (Path(__file__).resolve().parents[1] / "include/bytecode.h").read_text()
OPS = re.search(r"typedef enum\s*\{([^}]+)OP_COUNT", HEADER)[1]
OPCODE = {name: i for i, name in enumerate(re.findall(r"\w+", OPS))}
LIMIT = {"GET": 2, "SET": 2, "LOAD": 64, "STORE": 64}


def assemble(source):
    labels, lines, pool = {}, [], {}
    for line, raw in enumerate(source.splitlines(), 1):
        text = raw.split("#", 1)[0].strip()
        if not text:
            continue
        if text.endswith(":"):
            name = text[:-1]
            if not name.isidentifier() or name in labels:
                raise ValueError(f"{line}: неверная или повторная метка {name}")
            labels[name] = len(lines)
        else:
            lines.append((line, text.split()))
    if not 0 < len(lines) <= 65535:
        raise ValueError("ожидается от 1 до 65535 команд")

    code = bytearray()
    for line, (op, *args) in lines:
        op = op.upper()
        needs_arg = op in LIMIT or op in ("CONST", "JMP", "JZ")
        if op not in OPCODE or len(args) != int(needs_arg):
            raise ValueError(f"{line}: неверная команда или число аргументов {op}")
        arg = 0
        if op in ("JMP", "JZ"):
            arg = labels.get(args[0], len(lines))
            if arg >= len(lines):
                raise ValueError(f"{line}: нет команды по метке {args[0]}")
        elif needs_arg:
            try:
                arg = int(args[0], 10)
            except ValueError:
                raise ValueError(f"{line}: ожидается целое число") from None
            if op == "CONST":
                if not -(2**31) <= arg < 2**31:
                    raise ValueError(f"{line}: число вне диапазона int32")
                arg = pool.setdefault(arg, len(pool))
            elif not 0 <= arg < LIMIT[op]:
                raise ValueError(f"{line}: неверный индекс")
        code.extend(struct.pack("<BH", OPCODE[op], arg))
    header = struct.pack("<4sHH", b"SVM1", len(pool), len(lines))
    return header + struct.pack(f"<{len(pool)}i", *pool) + code


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("-o", type=Path)
    options = parser.parse_args()
    try:
        data = assemble(options.source.read_text(encoding="utf-8"))
        (options.o or options.source.with_suffix(".bc")).write_bytes(data)
    except (OSError, ValueError) as err:
        parser.error(str(err))
