\# Goals



the goal is to make an improved, modern version of OMedit (openmodelica editor UI). The foundation work has already been conducted, keep the backend and the functionalities of the UI, read AGENTS.md before starting, read the entire list of tasks before starting. Be sure to make some changes and after you have finished your tasks rebuild the UI with QuickBuild.bat and check the changes you amke to get some feedback and loop until the task is completed correctly

You can modify this file to add tasks if you think are needed or to split up bigger tasks, mark tasks as completed and move them to completed tasks



Completed tasks



Tasks to do:



* \[] Make the main workspace where the diagram and icon are drawn infinite without a demarcation
* \[] Components should not be able to be enlarged or stretched normally, keep the size the same as they were build in the icon, text should not try to keep a big font when zooming in and out
* \[] Make the main workspace/diagram/icon/text fill up more space of the window by default
* \[] I want by default to search for components and libraries by double clicking on an empty spot like now but when not searching specifically it should show all the libraries like normal
* \[] make it such that it's easier to change color and shape and thickness to connections by selecting multiple of them and batch changing colors, also use ctrl + left mouse isntead of shift + left mouse to select multiples. make the menu appear on the side of the last selected connection instead of it on the top, use symbols for the options
* \[] connection editing, dragging, connecting, and moving around is not super natural/intuitive, rework it
* \[] I also want to be able to branch off connections from other connections instead of only input and output pins, this needs to conserve the way the software compiles the model and solves it, so if you think this is not feasible, difficult or it will introduce fragilities or bug don't do it and let me know
* \[] Icon still doensn't receive the same style change as the diagram when changing, also it's still the old style
* \[] add in the styles a kicad schemicatic style that has the same feeling and color scheme as kicad schematics (see UI example C:\\Users\\alera\\OneDrive\\Desktop\\Projects\\ModKi UI\\UI examples)
* \[] double clicking a component now opens the parameters, make it such that double clicking a component opens a window with both parameters and attributes
* \[] instead of ctrl + left mouse dragging pans the main workspace use shift + left mouse dragging, make a section in the settings to control keybindings if it does not exist yet
* \[] remove the change look from the right cliking menu on a component
* \[] at the top on diagram, icon, text and documentation, text should be named code
* \[] check for any bugs in the code and solve them (like before there was a bug that crashed the program when opening the documentation)
* \[] remove the two main axes that define the zero in the main workspace, I want a clean infinite canvas with only the grid if toggles on
* \[] improve also the placement of primitives, like putting lines and other stuff, it's not super intuitive, when making lines if I press esc the last line that I am still drawing should be cancelled
* \[] rotation and antirotation should be just R and shift+R
* \[] pressing E when clicked a model open the class
* \[] add more primitives to the primitive palette, add for example arc, the circle and ellipse should be two different primitives, add a trim function and other stuff I might have missed
* \[] I want to be able to define the fluids in only one point along the graph, the fluid themselves (as an object basically) flow downstream and are used by the components that bet in dynamically without specifying the fluid for each one - if the component don't overwrite them on purpose, like in combustion chamber they should be overridden to combustion gases), please check out NM1\_rig.mo in this folder C:\\Users\\alera\\OneDrive\\Desktop\\aaa\\Nuova cartella and try to make it happen on a copy of the file
* \[] cambia modello/change model button at the top: remove
* \[] there is some unused space at the bottom of the screen, please move down stuff to fill it
* \[] When editing text by double clicking make it edit in place instead of opening the properties, the properties window should only be accessible when right clicking to properties. Create a small menu kinda like when clicking components for formatting (like bold, italic, color, size, font, etc), same for lines, connections and other shapes
* \[] when right cliking on a component remove the show element options
* \[] make the message on the console for verify all models a bit cleaner and more intutitive, cut long numbers, remove empty error buffer and string prints
* \[] make the lines in the plots a bit better and a bit less choppy by default (like antialiasing)
* \[] add the possibility to run parameter sweeps directly from the result tab, specifically in the parametric plot tab

