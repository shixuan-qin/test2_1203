# -*- mode: python ; coding: utf-8 -*-


a = Analysis(
    ['ChipsBankUWBTool.py'],
    pathex=[],
    binaries=[],
    datas=[('./icon', 'icon'), ('./UserManual', 'UserManual')],
    hiddenimports=['tkinter', 'ttkbootstrap', 'serial', 'PIL', 'matplotlib', 'crcmod', 'pywinstyles', 'tkinterdnd2', 'matplotlib.backends.backend_tkagg', 'ttkbootstrap.dialogs', 'ttkbootstrap.tooltip', 'ttkbootstrap.scrolled', 'ttkbootstrap.constants', 'queue', 'configparser', 'threading', 'serial.tools.list_ports', 'matplotlib.backends._backend_tk', 'matplotlib.backends.backend_agg'],
    hookspath=[],
    hooksconfig={},
    runtime_hooks=[],
    excludes=[],
    noarchive=False,
    optimize=0,
)
pyz = PYZ(a.pure)

exe = EXE(
    pyz,
    a.scripts,
    a.binaries,
    a.datas,
    [],
    name='ChipsBankUWBTool',
    debug=False,
    bootloader_ignore_signals=False,
    strip=False,
    upx=True,
    upx_exclude=[],
    runtime_tmpdir=None,
    console=False,
    disable_windowed_traceback=False,
    argv_emulation=False,
    target_arch=None,
    codesign_identity=None,
    entitlements_file=None,
    icon=['icon\\logo_black.png'],
)
