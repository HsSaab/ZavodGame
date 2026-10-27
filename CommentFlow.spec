# Build on Windows x64: uv run --frozen --extra media --extra dev pyinstaller --clean --noconfirm CommentFlow.spec
from pathlib import Path
from PyInstaller.utils.hooks import collect_all, collect_submodules, copy_metadata

root = Path(SPECPATH)
datas = []
binaries = []
hiddenimports = ["keyring.backends.Windows"]
# Whisper is loaded lazily. Its VAD assets and the native CPU/GPU libraries must
# be collected explicitly; no downloaded model weights are included.
for package in ("faster_whisper", "ctranslate2", "tokenizers", "av", "onnxruntime"):
    package_datas, package_binaries, package_hidden = collect_all(package)
    datas += package_datas
    binaries += package_binaries
    hiddenimports += package_hidden
hiddenimports += collect_submodules("keyring.backends")
for distribution in ("commentflow-ai", "keyring", "faster-whisper", "ctranslate2", "openai"):
    datas += copy_metadata(distribution)

a = Analysis(
    [str(root / "scripts" / "launch.py")],
    pathex=[str(root)],
    binaries=binaries,
    datas=datas,
    hiddenimports=hiddenimports,
    hookspath=[],
    hooksconfig={},
    runtime_hooks=[],
    excludes=["tkinter", "PyQt5", "PyQt6", "torch", "tensorflow", "matplotlib"],
    noarchive=False,
    optimize=0,
)
pyz = PYZ(a.pure)
exe = EXE(
    pyz,
    a.scripts,
    [],
    exclude_binaries=True,
    name="CommentFlow AI",
    debug=False,
    bootloader_ignore_signals=False,
    strip=False,
    upx=False,
    console=False,
    disable_windowed_traceback=False,
)
coll = COLLECT(exe, a.binaries, a.datas, strip=False, upx=False, name="CommentFlow AI")
