# Modifications

This is a modified version of [OpenModelica](https://github.com/OpenModelica/OpenModelica).
It is not an official release of the Open Source Modelica Consortium (OSMC).

- Modified by: [Tial2](https://github.com/Tial2), with the help of an AI coding agent
- Based on: OpenModelica commit `98c9d8f991`
- License: GNU AGPL version 3, see [OSMC-USAGE-MODE.txt](OSMC-USAGE-MODE.txt)

| Date                     | Modified parts     | Change                                                                 |
| ------------------------ | ------------------ | ---------------------------------------------------------------------- |
| 2026-12-23 to 2026-12-24 | `OMEdit/`          | New user interface, icons, block styles, command search, property inspector and translation files |
| 2026-12-23 to 2026-12-24 | `OMPlot/`          | New look of the plots, the plot toolbar and its icons                  |
| 2026-12-24               | `README.md`, `doc/images/modern-ui/` | Presentation of the new interface                    |
| 2026-12-25               | `OMEdit/EditorOnlyBuild/`, `README.md` | Script and instructions to build only OMEdit on Windows |
| 2026-12-25               | `.gitmodules`      | The submodules come from the original project                          |
| 2026-12-25               | `AGPL-3.0.txt`, `OSMC-USAGE-MODE.txt`, `MODIFICATIONS.md` | License information           |

The compiler and the simulation runtimes are not modified.

This command lists every modified file:

```bash
git diff --stat 98c9d8f991 HEAD
```
