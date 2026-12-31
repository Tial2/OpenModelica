\# Goals



the goal is to make an improved, modern version of OMedit (openmodelica editor UI). The foundation work has already been conducted, keep the backend and the functionalities of the UI, read AGENTS.md before starting, read the entire list of tasks before starting. Be sure to make some changes and after you have finished your tasks rebuild the UI with QuickBuild.bat and check the changes you amke to get some feedback and loop until the task is completed correctly

You can modify this file to add tasks if you think are needed or to split up bigger tasks, mark tasks as completed by writing \[x] on an ampty \[] and move them to completed tasks sections below



Completed tasks:

* [x] **Animated fluid connections** (high priority) — Open **Results → Diagram Window**. Toggle **Flow arrows** to show the direction and relative speed of recorded mass flow. Zero, missing and ambiguous flows have no arrow.
* [x] **Interactive measurement probes** (high priority) — Right-click a connection or component, search for a recorded value and click **Pin probe**. Drag to move it. Right-click a reading to remove it. See **Help → Quick Start and New Features → Flow and probes**.
* [x] **Simulation comparison** (high priority) — In **Results → Compare runs**, use **Save run as…** to make a named copy before the next simulation. Open two files to inspect changed parameters and overlay selected signals. See **Help → Quick Start and New Features → Compare runs**.
* [x] **Advanced parameter sweeps** (high priority) — Open **Results → New Parametric Plot Window → Parameter sweep**. Search **Output** and choose final value, minimum, maximum, time average, integral, overshoot or settling time. **Preview result** works on saved results. **Run sweep** needs a native local simulation. See **Help → Quick Start and New Features → Parameter sweeps**.
* \[x] Add [CombustionChamber2](OMEdit/EditorOnlyBuild/Examples/CombustionChamber2.mo) and [NM1_rig3](OMEdit/EditorOnlyBuild/Examples/NM1_rig3.mo). Open **Help → Quick Start and New Features → Chamber startup**. The runnable files and the saved result are beside the original rig in `aaa\Nuova cartella`. Keep the original media, CEA file, lookup and sensor classes together.
* \[x] Open **Help → Quick Start and New Features** for illustrated instructions, examples and differences from standard OMEdit. Press Ctrl+F to search. **Save example…** exports the gain, fluid circuit or crank model. Update the [guide](OMEdit/OMEditLIB/Resources/QuickStart/guide.json) for new workflows as described in [OMEdit/AGENTS.md](OMEdit/AGENTS.md).
* \[x] Make the main workspace where the diagram and icon are drawn infinite without a demarcation
* \[x] Components should not be able to be enlarged or stretched normally, keep the size the same as they were build in the icon, text should not try to keep a big font when zooming in and out
* \[x] Make the main workspace/diagram/icon/text fill up more space of the window by default
* \[x] I want by default to search for components and libraries by double clicking on an empty spot like now but when not searching specifically it should show all the libraries like normal
* \[x] make it such that it's easier to change color and shape and thickness to connections by selecting multiple of them and batch changing colors, also use ctrl + left mouse isntead of shift + left mouse to select multiples. make the menu appear on the side of the last selected connection instead of it on the top, use symbols for the options
* \[x] connection editing, dragging, connecting, and moving around is not super natural/intuitive, rework it
* \[x] Icon still doensn't receive the same style change as the diagram when changing, also it's still the old style
* \[x] add in the styles a kicad schemicatic style that has the same feeling and color scheme as kicad schematics (see UI example C:\\Users\\alera\\OneDrive\\Desktop\\Projects\\ModKi UI\\UI examples)
* \[x] double clicking a component now opens the parameters, make it such that double clicking a component opens a window with both parameters and attributes
* \[x] instead of ctrl + left mouse dragging pans the main workspace use shift + left mouse dragging, make a section in the settings to control keybindings if it does not exist yet
* \[x] remove the change look from the right cliking menu on a component
* \[x] at the top on diagram, icon, text and documentation, text should be named code
* \[x] check for any bugs in the code and solve them (like before there was a bug that crashed the program when opening the documentation)
* \[x] remove the two main axes that define the zero in the main workspace, I want a clean infinite canvas with only the grid if toggles on
* \[x] improve also the placement of primitives, like putting lines and other stuff, it's not super intuitive, when making lines if I press esc the last line that I am still drawing should be cancelled
* \[x] rotation and antirotation should be just R and shift+R
* \[x] pressing E when clicked a model open the class
* \[x] add more primitives to the primitive palette, add for example arc, the circle and ellipse should be two different primitives, add a trim function and other stuff I might have missed
* \[x] Define one medium per boundary in the [NM1 rig copy](OMEdit/EditorOnlyBuild/Examples/NM1_rig_BoundaryMedia.mo). The downstream components reuse these types. Keep the original file unchanged and omit a separate exhaust medium.
* \[x] cambia modello/change model button at the top: remove
* \[x] there is some unused space at the bottom of the screen, please move down stuff to fill it
* \[x] When editing text by double clicking make it edit in place instead of opening the properties, the properties window should only be accessible when right clicking to properties. Create a small menu kinda like when clicking components for formatting (like bold, italic, color, size, font, etc), same for lines, connections and other shapes
* \[x] when right cliking on a component remove the show element options
* \[x] make the message on the console for verify all models a bit cleaner and more intutitive, cut long numbers, remove empty error buffer and string prints
* \[x] make the lines in the plots a bit better and a bit less choppy by default (like antialiasing)
* \[x] add the possibility to run parameter sweeps directly from the result tab, specifically in the parametric plot tab
* \[x] change the language to english
* \[x] fix the install libraries menu
* \[x] Open standalone models in the editor, load matching local dependencies and focus an already loaded file without a redefinition warning.
* \[x] Branch from an existing wire using a normal Modelica connection. Keep the compiler and solver unchanged.
* \[x] Propagate the two boundary media through a copy of the rig using its connections. Preserve explicit assignments and keep the chamber inlets separate.
* \[x] Use the icon's initial scale for diagram components, including all three pressure sensors in NM1_rig.
* \[x] Finish a route on an existing wire by clicking or dragging. Allow joins between separate compatible passive branches.
* \[x] Drag straight horizontal and vertical wire segments while keeping both ports attached.
* \[x] Match the Circle, Arc and Trim icons to the other drawing tools.
* \[x] Add swatches, hex entry, a color preview and a full picker to Select color.
* \[x] Select the two feed liquids at the boundaries of a shared-medium copy of the rig.
* \[x] Show recorded variables in labels during diagram playback.
* \[x] Add optional number formats and simple arithmetic to parameter and playback labels.
* \[x] Investigate why OMCompiler/3rdParty and OMSimulator show local changes.

Tasks to do:

### Medium priority

* [ ] **Synchronized plots and diagrams** — Move a time cursor on a plot to set the playback time and show the same instant in the diagram.
* [ ] **Visual expression editor** — Search variables, choose units and formatting and preview diagram labels without typing placeholder syntax.
* [ ] **Project parameter manager** — Edit shared parameters in one table with units, descriptions and dependencies.
* [ ] **Automatic diagram alignment** — Add alignment guides, equal spacing, magnetic snapping and automatic wire routing.

## Implementation notes and verification

### Simulation comparison

* **Save run as…** makes a separate result file and refuses to replace an existing file. **Open…** can reopen the named file in a later session. The parameter table uses recorded metadata and marks missing entries separately. Signal names and recorded units must match. A solid line identifies A and a dashed line identifies B. Different units get separate plots and each run keeps its own time samples.
* In the QuickBuild editor, a named copy of the fine-step NM1 run matched its source checksum and had zero parameter differences. Comparing the copy to the zero-delay run found 171 shared signals and one change, `combustionChamber.tau` from 0.0004 s to 0 s. Overlaid chamber pressure, inlet flow and burn rate across the two runs. Selecting the same file twice disabled the overlay.

### Parameter sweep metrics

* **Preview result** and **Run sweep** use the same calculation. The time average and integral weight the actual time intervals. Overshoot uses the change from first to last sample and is undefined for zero change. Settling time uses a band around the last sample with a tolerance of 2% of the absolute change.
* On `NM1_rig3_res.mat`, all seven previews of `combustionChamber.p` matched an independent reading of 6,005 samples. Final pressure was 3,795,451.6 Pa, minimum 101,325 Pa, maximum 3,874,376.3 Pa, average 3,783,806.2 Pa, integral 1,135,141.9 Pa·s, overshoot 2.13649% and settling time 0.00295 s.
* Built only the UI via QuickBuild. Checked the saved-result preview, diagram playback and illustrated Help pages in OMEdit. Added regression cases to Diagram and VariablesBrowser. The separate test executables and a fresh multi-run simulation were not run.

### Diagram playback

* With the saved `NM1_rig3_res.mat`, both feed lines pointed toward the chamber and the zero-flow pressure sensor branches stayed clear. The pressure probe rose from 1.0132 bar to 38.744 bar at 0.0027 s, then read 37.955 bar at 0.3 s. The left inlet probe read 0.38935 kg/s at the pressure peak.
* The readings use the active result. They leave the source model unchanged. A measured endpoint can supply the flow of a single wire. A port shared by several connections reports the combined flow, so arrows require an unambiguous reading at the other end.

### NM1 chamber simulation

* The default experiment uses IDA for 0.3 s with 50 µs output intervals. Press Ctrl+Shift+O to load `NM1_rig3_res.mat` and inspect the first 8 ms. The illustrative 0.4 ms delay starts with an empty liquid inventory and ambient air. A zero-delay run starts gas generation immediately.
* The six numeric CSV columns differ from the header. The new chamber maps column 4 to molar mass in g/mol and 5 to gamma. The fuel-side pressure sensor in the copy uses Fuel.
* The default run peaked at 38.744 bar at 2.7 ms and settled to 37.955 bar with 1.620 g of gas. A second run with 10 µs output intervals and tighter tolerance peaked at 38.742 bar. The [result check](OMEdit/EditorOnlyBuild/Examples/CheckNM1_rig3.mos) reads the default MAT file from its working directory and checks the delay, mass inventory, pressure and steady flows.

### Formatting diagram and icon labels

| Label | Display |
|---|---|
| `%gain`, `%[p]` | Existing parameter display or recorded value |
| `%gain:.2f` | Parameter with two decimal places |
| `%{diameter*1000:.1f} mm` | Parameter converted from metres to millimetres |
| `Pressure = %[p/100000:.2f] bar` | Pressure converted from Pa to bar inside a component |
| `%[pressureSensor.p/100000:.2f] bar` | Same pressure on the parent diagram |
| `%[(T-273.15):.1f] °C` | Temperature converted from kelvin |
| `%[fraction*100:.1f]%%` | Percentage followed by a literal percent sign |

Use braces for parameter calculations and square brackets for playback. Expressions accept numeric references, decimal or scientific constants, parentheses, unary signs and `+`, `-`, `*`, `/`, `^`. The optional formats `:.2f`, `:.2e` and `:.3g` select fixed decimals, scientific notation and significant digits. Precision can range from 0 to 16. Formatted labels and calculations use raw numeric values. Add any unit text yourself. Plain parameters keep their existing automatic display units. Invalid calculations such as division by zero show the expression in brackets.

Verified with QuickBuild in the diagram, a nested component icon, the inline editor and Results → Diagram Window using saved results. At 0.498 s, `%[time:.2f]` showed `0.50` and `%[y/6*100:.1f]%%` showed `49.8%`. Saving the temporary test model preserved the expressions. Added a numeric label regression test to the Diagram suite. The separate test target was not compiled.

### Scope and verification on 28 December 2026

* Rebuilt the desktop UI with QuickBuild only. In the shared rig, all three pressure sensors display at the same size. Existing placements retain their stored dimensions. Diagram components use the icon coordinate system's initial scale and keep their orientation. Individual port graphics still follow the icon design.
* Drag a straight wire sideways or click an input and finish on a straight wire. Use **Branch from here** to start from a wire. Choose a single segment away from bends and crossings. Taps require scalar connectors. Joining two driven signals or connecting a net to itself is blocked. Routes remain separate Modelica annotations.
* On a temporary model, dragged a straight connection and a vertical branch, chose orange (#ff9633), joined a free input by dragging, undid the join and repeated it by clicking. The saved code contained both the original connection and `connect(a.y, c.u)`. Joined two separate passive wires, verified undo and checked offset junctions on a second circuit. Extended the Diagram regression source. The separate Qt test target was not built.
* Use `%[pressureSensor.p]` on a diagram, `%[p]` inside a sensor icon or `%[time]` for playback time. In Results → Diagram Window, play or scrub the time slider. The editor reads recorded numeric values in result units and leaves the saved text intact. Missing values display as bracketed names. Standard `%parameter` and DynamicSelect remain available. Manually opened result files without model metadata must be active and named `<model>_res.mat` for the diagram to recognize them. Verified a saved example at (time, y) = (0, 0), (0.498, 2.988) and (1, 6). No live solver connection was added. Fixed and retested a crash on exit from the Results diagram caused by a toolbar callback reading deleted settings.
* Open [NM1_rig_SharedMedium.mo](OMEdit/EditorOnlyBuild/Examples/NM1_rig_SharedMedium.mo) from the copy beside the original in `aaa\Nuova cartella` so OMEdit can load the sibling classes. Double-click `boundary` or `boundary1` and set **Feed → fluid**. The first liquid is N2O and the second is NM_50_METHANOL_50. For changing composition, enable `use_X_in` and supply two mass fractions in that order summing to one. The shared package is fixed and its composition travels via FluidPort streams. Inspect `xN2O` in the pipes, orifices and sensors, and `xN2O_ox` and `xN2O_fuel` at the chamber. New components need to use the same shared medium.
* The original and reversed selections each checked at 252 equations and variables. A time-varying input checked at 257. Verified pure-liquid properties and enthalpy/temperature round trips. No simulation was compiled or run for this copy. Intermediate properties are approximate. The static pipes have no transport delay. The original chamber lookup table assumes the original fluid pairing. No reaction model, phase change or exhaust connector was added.
* Git recorded a checkout of `OMCompiler/3rdParty` from the pinned `20d15e73` to `master` (`0a1c4ea4`) at 12:21 local time. `OMSimulator` stayed at `6064f024`. Three ColPack examples and 42 nested SUNDIALS answer files per checkout appear missing. Their full paths are 260–281 characters, consistent with a Windows checkout path limit. No backend files or submodule revisions were changed in this pass.

### Scope and verification on 27 December 2026

* Built the desktop editor with [QuickBuild-OMEdit.bat](OMEdit/EditorOnlyBuild/QuickBuild-OMEdit.bat) and reopened it. [Run-OMEdit.bat](OMEdit/EditorOnlyBuild/Run-OMEdit.bat) starts this copy. The compiler and solver are unchanged.
* The canvas recenters its scroll range as you pan. General → Canvas keybindings controls Shift-drag, R, Shift+R and E. The Parameters and Attributes dialog applies the active tab when you press OK.
* Verified both drag-to-connect and click-to-connect on a temporary model. Both produced normal Modelica connection equations. A single width change saved 1.5 mm on two selected wires. Saved text, a circle, an open arc and a custom wire color survived reopening. Black and connector-default colors follow the selected style. Trim works on straight drawing lines only.
* Verified Documentation, KiCad schematic styling in Diagram and Icon, Check All Models, the collapsed Messages row, and English after restart. Install Libraries showed a populated list on first opening and handled searches with no matches. No library was installed.
* After a local native simulation, choose Results → New Parametric Plot Window → Parameter sweep. Select an editable scalar Real parameter and a recorded Real output. The curve shows the final output per run and stays in memory. In the demo, five runs from gain 2 to 4 gave final y from 6 to 12. The baseline MAT file kept its checksum and the curve survived re-simulation.
* The previous handoff reports passing Qt checks for Ctrl-selection, Shift-pan, Escape, Trim, undo and Documentation. The extended Diagram regression test was added to the source. Only the editor QuickBuild was run in this pass.

### Connection and fluid checks

* Select a horizontal or vertical segment and click **Branch from here** at the top of the wire toolbar. Click a free, compatible scalar connector to finish. Esc cancels. Curved wires, arrays and expandable connectors are excluded. Each branch has its own editable route and a real endpoint. Shared sections can separate on rerouting.
* In the desktop editor, tested a reversed signal equation, a blocked occupied input, Esc, undo, redo, save and reopen. Moving the source moved both connections. Deleting the original leg left the other one attached. A second branch started on a vertical segment and accepted a manual bend.
* **Simulation → Propagate Fluid Media** follows direct connections between standard Modelica.Fluid ports, including numbered boundary ports. It fills missing package references on the current model after a preview. An explicit assignment starts a circuit. Conflicting assignments skip that circuit. Use the command again for new components. Applied changes form one undo step.
* Created `NM1_rig_AutoMedia.mo` beside the original `NM1_rig.mo` in `aaa\Nuova cartella`. Edit the `Fuel` and `Oxidizer` packages at the top of the copy to change the fluids. The editor filled nine references from two boundaries. The fuel-side pressure sensor now uses Fuel. Reopening the copy and running Check Model with Modelica 4.1.0 reported 208 equations and 208 variables. The original ten files kept their checksums.
* Rebuilt only the UI with QuickBuild. Added Diagram regression tests for branching and medium propagation. The separate test target and simulations were not run in this pass.

### Live media and circuit colors

* [x] Open **Simulation → Fluid Circuits and Colors** or click the droplet beside Check. Click a swatch to change that fluid across open diagrams. The desktop editor remembers the palette. Turning coloring off restores the original wire appearance. Color changes leave the Modelica line annotations unchanged.
* [x] A fixed or explicit assignment defines a circuit. Check **Automatic** to follow the circuit and uncheck it to pin the current assignment. A disconnected automatic component retains its last package and reports **No source**. Connect it to another circuit to replace that package. Existing unmarked assignments remain explicit.
* [x] The editor checks a new fluid connection before adding it. Cancel a conflict or keep it unresolved and inspect the red circuit. **Apply and highlight** selects the circuit's connections. Use **Simulation → Propagate Fluid Media** to review missing or stale assignments after editing source code or turning off live propagation.
* [x] The model annotation `__OpenModelica_AutoMedia` records generated assignments. Simple local aliases are resolved for comparison. Component arrays share one package through `redeclare each`. Subsystems need a public connector and a forwarded replaceable package. Derived FluidPort connectors are recognized. Symbolic indices, arbitrary package expressions and hidden internal connections are outside this workflow.
* [x] In the two example copies beside the original rig, the ordinary model tracks nine assignments and the shared model labels the feeds separately. The shared example declares fixed port groups, boundary choices and expected inlet fluids with `__OpenModelica_FluidPorts`, `__OpenModelica_FluidSelector` and `__OpenModelica_ExpectedFluids`. Variable mixtures keep their original wire colors.
* [x] In the shared model, use `allowMixtures` at each boundary and `strictInlets` at the chamber. Inspect `flowing` before reading `xN2O`. Redeclare a static pipe as `StoredFeedPipe` for finite volumes. Set `initialLiquid` and `T_start`, then inspect `storedXN2O`. The chamber rejects reverse flow. The original property and lookup table limitations still apply.
* Checked the updated AutoMedia model (208 equations), static shared model (256), two stored pipes (736), reversed boundary selections (256) and a varying input (259). These are structural checks. No dynamic simulation or separate test executable was built. QuickBuild desktop checks covered conflict cancellation, automatic assignment, deletion, reconnection, undo, redo, pinning, circuit selection and saved palette colors.

