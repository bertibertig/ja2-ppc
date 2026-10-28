#!/usr/bin/env python3
"""Keep retro68/ja2_ppc_unported.c in step with the ported files.

After original files are added to JA2_GAME_SOURCES in retro68/CMakeLists.txt,
the link either misses symbols (the new files call modules not ported yet)
or defines them twice (a stand-in's file is now ported). This tool links the
host build (tools/host_run.sh), then

- removes every stand-in whose symbol a ported file now defines, and
- adds a stand-in for every missing symbol to the group of its original
  file: functions with the original signature that log "not ported yet"
  and return 0/NULL, variables with their original definition and
  initializer.

It repeats until the link is clean. Stand-ins that need a different result
than 0 are edited by hand afterwards; the tool keeps hand-written entries.

    tools/update_unported.py [--dry-run]

The original file of a symbol comes from an index built by compiling every
original source under ../ja2-master/ja2/Build on the host (cached in
$SGP_HOST_BUILD/unported-index.tsv; delete it after changing headers) and,
for files that do not compile, from their source text.
"""

import collections
import concurrent.futures
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PORT = os.path.join(ROOT, "retro68")
ORIGINAL = os.path.join(os.path.dirname(ROOT), "ja2-master", "ja2", "Build")
UNPORTED = os.path.join(PORT, "ja2_ppc_unported.c")
OUT = os.environ.get("SGP_HOST_BUILD", os.path.join(os.environ.get("TMPDIR", "/tmp"), "ja2-host"))
SEPARATOR = "\n\n// " + "-" * 75 + "\n// "

# The flags of tools/host_run.sh, plus implicit declarations as warnings
# (the index only needs the defined symbols).
FLAGS = ["-m32", "-O0", "-std=gnu99", "-fshort-wchar", "-fcommon", "-finput-charset=ISO-8859-1", "-w",
         "-Wno-error=implicit-int", "-Wno-error=incompatible-pointer-types", "-Wno-error=int-conversion",
         "-Wno-error=return-mismatch", "-Wno-error=implicit-function-declaration",
         "-DJA2", "-DJA2_PPC", "-DJA2_LANGUAGE_GERMAN", "-DJA2_DEBUG_BUILD", "-DPRECOMPILEDHEADERS"]


def includes():
    result = []
    for directory in ("Standard Gaming Platform", "", "Utils", "TileEngine", "Tactical", "Strategic",
                      "TacticalAI", "Laptop", "Editor"):
        result += ["-iquote", os.path.join(PORT, directory)]
    return result + ["-iquote", os.path.join(OUT, "case"), "-iquote", os.path.join(PORT, "win32-include"),
                     "-idirafter", os.path.join(PORT, "win32-include")]


def original_sources():
    for root, _, files in os.walk(ORIGINAL):
        if "Editor" in root:
            continue
        for name in files:
            if name.lower().endswith(".c"):
                yield os.path.relpath(os.path.join(root, name), ORIGINAL)


def index_one(relative):
    obj = os.path.join(OUT, "unported-index", relative.replace("/", "_").replace(" ", "_") + ".o")
    compiled = subprocess.run(["gcc", *FLAGS, *includes(), "-x", "c", "-c", os.path.join(ORIGINAL, relative),
                               "-o", obj], capture_output=True)
    if compiled.returncode != 0:
        return relative, None
    symbols = subprocess.run(["nm", "--defined-only", obj], capture_output=True, text=True).stdout
    return relative, [line.split()[2] for line in symbols.splitlines()
                      if len(line.split()) == 3 and line.split()[1] in "TDBCR"]


def load_index():
    path = os.path.join(OUT, "unported-index.tsv")
    if not os.path.exists(path):
        os.makedirs(os.path.join(OUT, "unported-index"), exist_ok=True)
        subprocess.run([sys.executable, os.path.join(ROOT, "tools", "gen_case_includes.py"),
                        os.path.join(OUT, "case"), PORT], check=True, capture_output=True)
        with concurrent.futures.ThreadPoolExecutor(os.cpu_count()) as pool, open(path, "w") as out:
            for relative, symbols in pool.map(index_one, sorted(original_sources())):
                if symbols is None:
                    out.write("!\t%s\n" % relative)
                for symbol in symbols or []:
                    out.write("%s\t%s\n" % (symbol, relative))
    index, failed = collections.defaultdict(set), []
    for line in open(path):
        symbol, relative = line.rstrip("\n").split("\t", 1)
        if symbol == "!":
            failed.append(relative)
        else:
            index[symbol].add(relative)
    return index, failed


SOURCE_CACHE = {}


def source(relative):
    if relative not in SOURCE_CACHE:
        SOURCE_CACHE[relative] = open(os.path.join(ORIGINAL, relative), encoding="latin-1").read()
    return SOURCE_CACHE[relative]


def strip_comments(text):
    return re.sub(r"//[^\n]*|/\*.*?\*/", "", text, flags=re.S)


def definition(symbol, files):
    """(file, 'func' signature | 'var' definition) of symbol in the original."""
    for relative in files:
        text = source(relative)
        for match in re.finditer(r"^([A-Za-z_][\w \t\*]*?[\s\*])" + symbol + r"\s*\(", text, re.M):
            if re.search(r"\b(static|extern|return|else|typedef)\b", match.group(1)):
                continue
            end, depth = match.end(), 1
            while depth:
                depth += (text[end] == "(") - (text[end] == ")")
                end += 1
            if strip_comments(text[end:end + 400]).lstrip().startswith("{"):
                return relative, "func", re.sub(r"\s+", " ", match.group(1).strip() + " " + symbol + text[match.end() - 1:end])
        for match in re.finditer(r"^([A-Za-z_][\w \t\*]*?[\s\*])" + symbol + r"\b(\s*\[[^\]]*\])*\s*(=|;)", text, re.M):
            prefix = match.group(1)
            if re.search(r"\b(static|return|typedef)\b", prefix) or "(" in prefix:
                continue
            # "extern T x = 0;" is a definition (MSVC accepted it).
            if "extern" in prefix and match.group(3) != "=":
                continue
            end = match.end() - 1
            depth = 0
            while True:
                char = text[end]
                depth += (char in "{(") - (char in "})")
                if char == ";" and depth == 0:
                    break
                end += 1
            line = re.sub(r"^extern\s+", "", text[match.start():end + 1].strip())
            return relative, "var", line
    return None, None, None


def stand_in(symbol, relative, kind, text):
    if kind == "var":
        return text
    prefix = text[:text.index(symbol)].strip()
    call = 'NOT_PORTED( "%s", "%s" );' % (symbol, relative)
    if prefix != "void":
        call += " return( NULL );" if "*" in prefix else " return( 0 );"
    return "%s { %s }" % (text, call)


def split_items(body):
    items, current, depth = [], [], 0
    for line in body.split("\n"):
        if not line.strip() and depth == 0:
            if current:
                items.append(current)
                current = []
            continue
        current.append(line)
        depth += line.count("{") - line.count("}")
        if depth == 0 and not line.lstrip().startswith(("//", "#")) and line.rstrip().endswith((";", "}")):
            items.append(current)
            current = []
    if current:
        items.append(current)
    return items


def item_name(item):
    code = " ".join(line for line in item if not line.strip().startswith("//"))
    if code.lstrip().startswith("UNPORTED_SCREEN"):
        return None
    match = re.search(r"([A-Za-z_]\w*)\s*(\(|\[|=|;)", code)
    return match.group(1) if match else None


def link():
    env = dict(os.environ, LC_ALL="C", SGP_HOST_FRAMES="1", SGP_HOST_BUILD=OUT)
    result = subprocess.run([os.path.join(ROOT, "tools", "host_run.sh")], env=env, capture_output=True, text=True)
    log = result.stdout + result.stderr
    errors = [line for line in log.splitlines() if " error: " in line and "ld returned" not in line]
    if errors:
        sys.exit("compile errors:\n" + "\n".join(errors[:20]))
    undefined = sorted(set(re.findall(r"undefined reference to `([A-Za-z_]\w*)'", log)))
    duplicate = sorted(set(re.findall(r"multiple definition of `([A-Za-z_]\w*)'", log)))
    return undefined, duplicate


def update(undefined, duplicate, index, failed, dry_run):
    text = open(UNPORTED, encoding="latin-1").read()
    parts = text.split(SEPARATOR)
    groups = collections.OrderedDict(part.split("\n", 1) for part in parts[1:])
    for name in list(groups):
        if not name.lower().endswith(".c"):
            continue
        kept = [item for item in split_items(groups[name]) if item_name(item) not in duplicate]
        lines = []
        for item in kept:
            if len(item) > 1 and lines:
                lines.append("")
            lines.append("\n".join(item))
            if len(item) > 1:
                lines.append("")
        groups[name] = "\n".join(lines).strip("\n")
        if not groups[name]:
            del groups[name]
    missing = []
    for symbol in undefined:
        relative, kind, found = definition(symbol, sorted(index.get(symbol, ())) or failed)
        if not relative:
            missing.append(symbol)
            continue
        groups[relative] = (groups.get(relative, "") + "\n" + stand_in(symbol, relative, kind, found)).strip("\n")
    output = parts[0].rstrip("\n")
    for name in sorted(groups, key=lambda name: (name.lower().endswith(".c"), name)):
        output += SEPARATOR + name + "\n\n" + groups[name].strip("\n")
    if not dry_run:
        open(UNPORTED, "w", encoding="latin-1").write(output + "\n")
    return missing


def main():
    dry_run = "--dry-run" in sys.argv
    index, failed = load_index()
    for _ in range(5):
        undefined, duplicate = link()
        print("undefined %d, defined twice %d" % (len(undefined), len(duplicate)))
        if not undefined and not duplicate:
            return
        missing = update(undefined, duplicate, index, failed, dry_run)
        if missing:
            sys.exit("no original definition found for: " + " ".join(missing))
        if dry_run:
            print("undefined:", " ".join(undefined))
            print("defined twice:", " ".join(duplicate))
            return
    sys.exit("the link did not settle")


if __name__ == "__main__":
    main()
