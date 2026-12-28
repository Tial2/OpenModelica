\# Goals



the goal is to make an improved, modern version of OMedit (openmodelica editor UI). The foundation work has already been conducted, keep the backend and the functionalities of the UI, read AGENTS.md before starting, read the entire list of tasks before starting. Be sure to make some changes and after you have finished your tasks rebuild the UI with QuickBuild.bat and check the changes you amke to get some feedback and loop until the task is completed correctly

You can modify this file to add tasks if you think are needed or to split up bigger tasks, mark tasks as completed by writing \[x] on an ampty \[] and move them to completed tasks sections below



Completed tasks:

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

Tasks to do:

* \[] Some components still are stretched, enlarged or not the same as the icon, I want all of them to be sized the same as the icon, like the ports should be all the same size basically, not stretched, like the pressure sensors in NM1_rig.mo
* \[] after branching or connecting a port I want to join it to an existing connection and branching from there, please implement this
* \[] dragging straight sections of connections doens't work, fix it
* \[] improve the symbols for arc, trim, and circle on the right they don't seem to fit in the other shapes in terms of style
* \[] improve the select color window
* \[] Changing the medium type during a running simulation is outside the UI change. The existing components use package types fixed at translation. The chamber has no exhaust connector. Introducing a new fluid mixture or exhaust model would require a separate modeling decision.
* \[] right now to show a parameter I can just use %nameoftheparameter, I would like to have a similar power for dynamic variables that are changing over time during a simulation, find a way that is intuitive and preserves the backend modelica implementation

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

