#!/usr/bin/env python3
"""
copy_engine_binaries.py

Copia los .dll y .lib generados por DogEngine hacia:
  - HelloTriangle (dll), según la configuración (Development / Release)
  - Externals/lib (lib)
"""

import argparse
import shutil
import sys
from pathlib import Path

ENGINE_BUILD = Path("DogEngine/build/x64")
APP_BUILD = Path("Apps/HelloTriangle/build/x64")
LIB_DEST = Path("Externals/lib")

CONFIGS = ["Development", "Release"]


def copy_files(files, dest_dir: Path, dry_run: bool, already_copied: set | None = None):
    """Copia una lista de archivos a dest_dir. Devuelve la cantidad copiada."""
    if not files:
        return 0

    if not dry_run:
        dest_dir.mkdir(parents=True, exist_ok=True)

    count = 0
    for src in files:
        dst = dest_dir / src.name

        if already_copied is not None:
            if dst in already_copied:
                print(f"  [AVISO] {dst.name} ya fue copiado en esta ejecución; "
                      f"se sobrescribe con la versión de {src.parent.name}")
            already_copied.add(dst)

        print(f"  {src}  ->  {dst}")
        if not dry_run:
            shutil.copy2(src, dst)
        count += 1
    return count


def main():
    parser = argparse.ArgumentParser(description="Copia DLLs y LIBs del motor.")
    parser.add_argument("--root", type=Path, default=Path.cwd(),
                        help="Carpeta raíz que contiene 'Dog Game Engine' (default: directorio actual)")
    parser.add_argument("--config", choices=CONFIGS + ["all"], default="all",
                        help="Configuración a copiar (default: all)")
    parser.add_argument("--dry-run", action="store_true",
                        help="Solo muestra lo que se copiaría, sin copiar")
    args = parser.parse_args()

    root = args.root.resolve()
    configs = CONFIGS if args.config == "all" else [args.config]

    total_dll = total_lib = 0
    errors = 0
    lib_copied = set()

    for cfg in configs:
        src_dir = root / ENGINE_BUILD / cfg
        print(f"\n=== {cfg} ===")

        if not src_dir.is_dir():
            print(f"  error: no existe la carpeta origen: {src_dir}")
            errors += 1
            continue

        dlls = sorted(src_dir.glob("*.dll"))
        libs = sorted(src_dir.glob("*.lib"))

        if not dlls:
            print("  [AVISO] No se encontraron archivos .dll")
        if not libs:
            print("  [AVISO] No se encontraron archivos .lib")

        try:
            print("DLL:")
            total_dll += copy_files(dlls, root / APP_BUILD / cfg, args.dry_run)

            print("LIB:")
            total_lib += copy_files(libs, root / LIB_DEST, args.dry_run, lib_copied)
        except OSError as e:
            # Típico: la DLL está bloqueada porque HelloTriangle está en ejecución
            print(f"  error: {e}")
            errors += 1

    print(f"\nListo{' (dry-run)' if args.dry_run else ''}: "
          f"{total_dll} dll, {total_lib} lib, {errors} errores.")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())