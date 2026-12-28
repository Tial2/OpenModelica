# OMEdit UI handoff

Continue the existing local project on `modern-ui`. The current checkpoint is
`2607981a92`. Read `AGENTS.md`, `OMEdit/AGENTS.md`, `CONTRIBUTING.md` and the
entire working copy of `tasks.md`. The user added English and the Install
Libraries menu after that commit. Preserve those edits. The task list still
includes items already implemented. Check them against the UI and move verified
work to Completed. Ask the user about unclear feature decisions or access.

## Run and rebuild

Use the scripts under `OMEdit/EditorOnlyBuild`. Close the local test editor
before rebuilding. `QuickBuild-OMEdit.bat` is for ordinary UI edits.
`Build-OMEdit.bat` prepares a missing build. `Run-OMEdit.bat` launches
`%TEMP%\OMEdit-UI3\OpenModelica\bin\OMEdit.exe`. The final QuickBuild succeeded.
The installed compiler and the older build in `C:\omedit-build` are separate.

## Verified

- The Qt test `Diagram::canvasTools` passed for Ctrl selection, Shift pan,
  trim and undo, Escape cancelling a pending line, the Code label and opening
  Documentation. The local DocumentationViewer test passed with graphics
  warnings in offscreen mode. Logs are under `%TEMP%\OMEdit-UI3`.
- `OMEdit/EditorOnlyBuild/Examples/NM1_rig_BoundaryMedia.mo` passed
  `checkModel` with Modelica 4.1.0 and 208 equations and variables. This was
  a structural check only. The original model is untouched. The test script
  and extracted standard library are in `%TEMP%\omedit-rig-validation`.
- The user chose one medium per boundary and no exhaust medium. Boundary
  classes supply the types at translation time. Direct access through a
  boundary instance failed. The fuel sensor uses the fuel boundary in the copy.
- Trim starts at the clicked end and stops at the nearest crossing of drawn
  straight lines. Physical connections are excluded.

## Continue here

1. Exercise the new controls in the actual desktop UI. Check inline text
   editing, the combined component dialog (OK saves the active tab only),
   connection drag and batch edits, circle and arc placement, library browsing,
   adjustable shortcuts, Icon styling, the KiCad preset and bottom spacing.
   The canvas has a large finite scroll range. Test saved models after reopening.
2. Move the connection formatting controls beside the most recently selected
   wire and use icons. Verify that custom colors stay visible under each style.
   The relevant files are `Modeling/CanvasTools.cpp` and
   `Modeling/ModelWidgetContainer.cpp` under `OMEdit/OMEditLIB`.
3. Check the console summary, plot antialiasing, parameter sweeps in the
   parametric plot tab, English UI and the library installation menu.
4. Wire branching was deferred with the user's stated preference for
   preserving solver semantics. A junction needs reliable endpoint identity
   through rerouting, deletion, undo and save/reload.

Keep the backend unchanged. Rebuild and test each group of changes.
