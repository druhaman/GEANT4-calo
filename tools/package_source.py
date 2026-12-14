#!/usr/bin/env python3
"""Упаковать исходники без локальной сборки, настроек и результатов."""
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED


def main():
    root = Path(__file__).resolve().parents[1]
    # Явный состав: новые результаты/кэши/личные файлы случайно не попадут в ZIP.
    files = [root / name for name in (
        ".gitattributes", ".gitignore", "CMakeLists.txt", "calo.cc",
        "README.md", "GUIDE_RU.md", "launch_commands.txt", "requirements.txt",
        "env.local.sh.example", "setup_env.sh", "build.sh", "run.sh", "run_all.sh", "run_task1.sh",
        "analysis/analyze.py", "tools/package_source.py",
    )]
    for folder, pattern in (("src", "*.cc"), ("include", "*.hh"), ("macros", "*.mac")):
        files.extend(sorted((root / folder).glob(pattern)))
    missing = [str(path.relative_to(root)) for path in files if not path.is_file()]
    if missing:
        raise SystemExit("Не найдены файлы: " + ", ".join(missing))
    destination = root / "dist" / "SamplingCalo-source.zip"
    destination.parent.mkdir(exist_ok=True)
    temporary = destination.with_suffix(".zip.tmp")
    with ZipFile(temporary, "w", compression=ZIP_DEFLATED) as archive:
        for path in sorted(files):
            content = path.read_bytes().replace(b"\r\n", b"\n")
            archive.writestr("SamplingCalo/" + path.relative_to(root).as_posix(), content)
    temporary.replace(destination)
    print(f"Готово: {destination} ({len(files)} файлов)")


if __name__ == "__main__":
    main()
