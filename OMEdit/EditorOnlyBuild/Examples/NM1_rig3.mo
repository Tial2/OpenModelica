model NM1_rig3 "NM1 with a delayed, fixed-volume chamber"
  replaceable package Fuel = NM_50_METHANOL_50
    constrainedby Modelica.Media.Interfaces.PartialMedium;
  replaceable package Oxidizer = N2O
    constrainedby Modelica.Media.Interfaces.PartialMedium;

  inner Modelica.Fluid.System system(energyDynamics = Modelica.Fluid.Types.Dynamics.SteadyStateInitial, massDynamics = Modelica.Fluid.Types.Dynamics.SteadyStateInitial, momentumDynamics = Modelica.Fluid.Types.Dynamics.SteadyStateInitial)  annotation(
    Placement(transformation(origin = {-88, 86}, extent = {{-14, -14}, {14, 14}})));
  Modelica.Fluid.Sources.FixedBoundary boundary(nPorts = 1, p = 4.5e6, T = 273.15, redeclare package Medium = Oxidizer)  annotation(
    Placement(transformation(origin = {-84, 52}, extent = {{-10, -10}, {10, 10}}, rotation = -90)));
  Modelica.Fluid.Sources.FixedBoundary boundary1(nPorts = 1, p = 4.5e6, T = 293.15, redeclare package Medium = Fuel)  annotation(
    Placement(transformation(origin = {82, 56}, extent = {{-10, -10}, {10, 10}}, rotation = -90)));
  Modelica.Fluid.Pipes.StaticPipe pipe(length = 5, diameter(displayUnit = "mm") = 0.0102, redeclare package Medium = Oxidizer)  annotation(
    Placement(transformation(origin = {-68, 20}, extent = {{-12, -10}, {12, 10}})));
  Modelica.Fluid.Pipes.StaticPipe pipe1(length = 5, diameter(displayUnit = "mm") = 0.0102, redeclare package Medium = Fuel)  annotation(
    Placement(transformation(origin = {40, 20}, extent = {{10, -10}, {-10, 10}})));
  Modelica.Fluid.Fittings.SimpleGenericOrifice orifice(diameter (displayUnit = "mm")= 0.001, use_zeta = false, zeta = 1, m_flow_nominal = 0.4, dp_nominal = 5e5, redeclare package Medium = Oxidizer)  annotation(
    Placement(transformation(origin = {-14, 2}, extent = {{-10, -10}, {10, 10}}, rotation = -90)));
  Modelica.Fluid.Fittings.SimpleGenericOrifice orifice1(diameter (displayUnit = "mm")= 0.001, use_zeta = false, zeta = 1, m_flow_nominal = 0.23, dp_nominal = 5e5, redeclare package Medium = Fuel)  annotation(
    Placement(transformation(origin = {16, 2}, extent = {{-10, -10}, {10, 10}}, rotation = -90)));
  CombustionChamber2 combustionChamber(redeclare package MediumOx = Oxidizer, redeclare package MediumFuel = Fuel)  annotation(
    Placement(transformation(origin = {2, -54}, extent = {{-30, -30}, {30, 30}})));
  PressureSensor pressureSensor(redeclare package Medium = Oxidizer)  annotation(
    Placement(transformation(origin = {-67, -35}, extent = {{-17, -17}, {17, 17}})));
  PressureSensor pressureSensor1(redeclare package Medium = Fuel) annotation(
    Placement(transformation(origin = {67, -13}, extent = {{-17, -17}, {17, 17}})));
  PressureSensor pressureSensor11(redeclare package Medium = Oxidizer) annotation(
    Placement(transformation(origin = {8, 46}, extent = {{-24, -24}, {24, 24}})));
equation
  connect(pipe.port_b, orifice.port_a) annotation(
    Line(points = {{-56, 20}, {-26, 20}, {-26, 12}, {-14, 12}}, color = {0, 127, 255}, thickness = 1));
  connect(pipe1.port_b, orifice1.port_a) annotation(
    Line(points = {{30, 20}, {16, 20}, {16, 12}}, color = {0, 127, 255}, thickness = 1));
  connect(boundary1.ports[1], pipe1.port_a) annotation(
    Line(points = {{82, 46}, {82, 20}, {50, 20}}, color = {0, 127, 255}, thickness = 1));
  connect(boundary.ports[1], pipe.port_a) annotation(
    Line(points = {{-84, 42}, {-84, 20}, {-80, 20}}, color = {0, 127, 255}, thickness = 1));
  connect(orifice.port_b, combustionChamber.ox_inlet) annotation(
    Line(points = {{-14, -8}, {-14, -15}, { -4, -15}, {-4, -24}}, color = {0, 127, 255}, thickness = 1));
  connect(orifice1.port_b, combustionChamber.fuel_inlet) annotation(
    Line(points = {{16, -8}, {8, -8}, {8, -24}}, color = {0, 127, 255}, thickness = 1));
  connect(combustionChamber.ox_inlet, pressureSensor.port_a) annotation(
    Line(points = {{-4, -24}, {-48, -24}, {-48, -45}, {-67, -45}}, color = {0, 127, 255}, thickness = 2));
  connect(pressureSensor1.port_a, orifice1.port_a) annotation(
    Line(points = {{67, -23}, {32, -23}, {32, 12}, {16, 12}}, color = {0, 127, 255}, thickness = 1));
  connect(pressureSensor11.port_a, orifice.port_a) annotation(
    Line(points = {{8, 31}, {8,  34}, {-14, 34}, {-14, 12}}, color = {0, 127, 255}, thickness = 1));
  annotation(
    uses(Modelica(version="4.1.0")),
    experiment(StartTime=0, StopTime=0.3, Interval=0.00005, Tolerance=1e-7),
    __OpenModelica_simulationFlags(s="ida"),
    Diagram(graphics={
      Text(extent={{-100,-63},{-34,-73}}, textString="p = %[combustionChamber.p/1e5:.2f] bar"),
      Text(extent={{-100,-75},{-34,-85}}, textString="Gas = %[combustionChamber.m_gas*1000:.3f] g"),
      Text(extent={{36,-51},{100,-61}}, textString="In = %[combustionChamber.mdot_in:.3f] kg/s"),
      Text(extent={{36,-63},{100,-73}}, textString="Burn = %[combustionChamber.mdot_burn:.3f] kg/s"),
      Text(extent={{36,-75},{100,-85}}, textString="Out = %[combustionChamber.mdot_out:.3f] kg/s")}),
    Documentation(info="<html><h3>NM1 startup</h3>
<p>Keep this file beside CombustionChamber2.mo, the original liquid media, PressureSensor, CEAPropertyLookup and CSVLookupTable2D. The lookup reads the original six-column propellant CSV. Use Modelica 4.1.0.</p>
<p>Run the 0.3 s experiment. Zoom to 0 to 0.015 s. Plot combustionChamber.p in bar, then mdot_in, mdot_burn and mdot_out together. The first 0.4 ms of injection accumulates in m_pending before conversion starts. For example, set the chamber delay tau to zero and compare the pressure onset.</p>
<p>Use Results → Diagram Window for playback in this OMEdit build. Check m_gas, m_cc and tableClamped. The fixed delay is an example, not a measured ignition delay. See CombustionChamber2 for the assumptions.</p></html>"));
end NM1_rig3;
