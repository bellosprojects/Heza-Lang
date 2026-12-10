import subprocess
import shutil
from pathlib import Path
import sys
import sysconfig
import importlib.util

BASE_DIR = Path(__file__).parent.resolve()
HSCE_DIR = BASE_DIR / "HSCE"

PYTHON_EXE = sys.executable


def build():
    print(f"Usando interprete: {PYTHON_EXE}")

    print("Compilando modulo C++ (HSCE)...")
    subprocess.run(
        [PYTHON_EXE, "-m", "pip", "install", ".", "--no-build-isolation"],
        cwd=HSCE_DIR,
        check=True,
    )

    print("Generando stubs de autocompletado (.pyi)...")
    subprocess.run(
        [PYTHON_EXE, "-m", "pybind11_stubgen", "HSCE"],
        cwd=HSCE_DIR,
        check=True,
    )

    # --- Localizar el .pyd instalado por pip (vive en site-packages) ---
    spec = importlib.util.find_spec("HSCE")
    if spec is None or spec.origin is None:
        raise RuntimeError(
            "No se pudo localizar el modulo HSCE instalado. "
            "Verifica que `pip install .` termino correctamente."
        )

    pyd_generated = Path(spec.origin)
    pyd_target = BASE_DIR / "src" / "engine" / pyd_generated.name

    pyd_target.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(str(pyd_generated), str(pyd_target))
    print(f".pyd copiado a {pyd_target}")

    # --- Mover el .pyi generado por stubgen ---
    stub_generated = HSCE_DIR / "stubs" / "HSCE.pyi"
    stub_target = BASE_DIR / "src" / "engine" / "HSCE.pyi"

    if stub_generated.exists():
        shutil.move(str(stub_generated), str(stub_target))
        shutil.rmtree(HSCE_DIR / "stubs", ignore_errors=True)
        print("Archivo HSCE.pyi actualizado con exito.")
    else:
        print("Aviso: no se encontro HSCE.pyi en stubs/")


if __name__ == "__main__":
    build()