# Build only OMEdit on Windows

[build.ps1](build.ps1) compiles OMEdit and OMPlot of this repository. It uses the compiler
and the libraries of an OpenModelica nightly build that is already on your computer.
Thus you do not have to build the full OpenModelica.

## Local Windows shortcuts

Close the local OMEdit window before rebuilding. Run one build at a time.

| Double-click | When to use it |
| --- | --- |
| [Build-OMEdit.bat](Build-OMEdit.bat) | First build, after changing Qt or the nightly installation, or to restore missing build files. This reuses existing objects when possible. |
| [QuickBuild-OMEdit.bat](QuickBuild-OMEdit.bat) | After routine OMEdit or OMPlot changes, including C++ files, headers and embedded icons. Ninja rebuilds affected targets and the script updates the editor and plot library. |
| [Run-OMEdit.bat](Run-OMEdit.bat) | Launch the last successful build without compiling. |

These shortcuts share `%TEMP%\OMEdit-UI3\OpenModelica\bin\OMEdit.exe`. If Windows clears the build folder, run `Build-OMEdit.bat` again. The Qt and nightly paths are in `Build-OMEdit.bat`. After compiler interface changes, run `.\Build-OMEdit.bat -Regenerate` from PowerShell in this folder.

The manual PowerShell commands below use the default output directory instead.

## 1 Install the tools

- 64-bit Windows, and approximately 20 GB of free disk space.
- [Git for Windows](https://gitforwindows.org/).
- [Visual Studio 2022](https://visualstudio.microsoft.com/downloads/) or its Build Tools,
  with the workload "Desktop development with C++". The workload includes CMake and Ninja.
- [rustup](https://rustup.rs), with the default host `x86_64-pc-windows-msvc`. The script
  installs the Rust version that it needs.
- Qt 6.12.1 for MSVC 2022 64-bit (`msvc2022_64`), with Qt WebEngine and the modules below.
  Use the [Qt installer](https://www.qt.io/download-qt-installer), or Python and aqtinstall:

  ```powershell
  py -m venv C:\aqt
  C:\aqt\Scripts\pip install "aqtinstall @ git+https://github.com/miurahr/aqtinstall.git@4c759852b1108cc801d8e24979136b895b5155d4"
  C:\aqt\Scripts\aqt install-qt windows desktop 6.12.1 win64_msvc2022_64 -O C:\Qt -m qt5compat qtwebchannel qtwebengine qtwebsockets qtpositioning qthttpserver qtquick3d qtquicktimeline qtshadertools
  ```

- An OpenModelica 2.0.0 nightly build (`x86_64-windows`) from
  <https://build.openmodelica.org/omc/builds/windows/latest/>. Install the `.exe`, or
  unpack the `.msi` without an installation:

  ```powershell
  msiexec /a C:\Downloads\OpenModelica-nightly.msi /qn TARGETDIR=C:\om-nightly
  ```

## 2 Get the source code

Only three of the submodules are necessary:

```powershell
git clone -c core.longpaths=true https://github.com/Tial2/OpenModelica.git C:\OpenModelica-src
cd C:\OpenModelica-src
git submodule update --init OMCompiler/3rdParty OMEdit/OMEditLIB/Resources/crml-diagram
git -C OMCompiler/3rdParty submodule update --init fmi-library
```

## 3 Build

Set the two paths to your directories. The directory of OpenModelica is the one that
contains `bin\omc.exe`. Its name contains the version of the nightly build.

```powershell
powershell -ExecutionPolicy Bypass -File OMEdit\EditorOnlyBuild\build.ps1 -OpenModelica "C:\om-nightly\OpenModelica2.0.0-dev-353-gea6b1f098b" -Qt C:\Qt\6.12.1\msvc2022_64
```

The script writes into `C:\omedit-build`; use `-Output` to change this. If the computer
does not have sufficient memory, use fewer parallel jobs, for example `-Jobs 4`.

## 4 Start OMEdit

```powershell
C:\omedit-build\OpenModelica\bin\OMEdit.exe
```

This is a copy of the nightly build with the new OMEdit. Your installed OpenModelica stays
the same. After a change in OMEdit or OMPlot, run the script again. It compiles only what
changed. After a change in OMCompiler, add `-Regenerate`.

## What was tested

The steps 2 to 4 were done on Windows 11 on 2026-12-25, from a new clone, with these versions:

- OpenModelica nightly build `v2.0.0-dev-353-gea6b1f098b`, from the unpacked `.msi`
- Qt 6.12.1, Build Tools for Visual Studio 2022 (MSVC 19.44), Rust `nightly-2026-05-31`

OMEdit started, opened a model and simulated it. The build took approximately one hour, with
other programs running.

Not tested:

- The installation of the tools on a new computer, and Qt from the Qt installer or aqtinstall.
- Other nightly builds. The page keeps only the builds of the last days. If the link step
  fails with "unresolved external symbol", the nightly build does not match this source code.
