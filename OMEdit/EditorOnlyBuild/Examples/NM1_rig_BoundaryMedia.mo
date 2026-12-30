model NM1_rig_BoundaryMedia
  model OxidizerBoundary
    extends Modelica.Fluid.Sources.FixedBoundary(redeclare final package Medium = N2O);
    annotation(__OpenModelica_FluidPorts="ports=Medium.OxidizerBoundary.Medium");
  end OxidizerBoundary;

  model FuelBoundary
    extends Modelica.Fluid.Sources.FixedBoundary(redeclare final package Medium = NM_50_METHANOL_50);
    annotation(__OpenModelica_FluidPorts="ports=Medium.FuelBoundary.Medium");
  end FuelBoundary;

  inner Modelica.Fluid.System system(energyDynamics = Modelica.Fluid.Types.Dynamics.SteadyStateInitial, massDynamics = Modelica.Fluid.Types.Dynamics.SteadyStateInitial, momentumDynamics = Modelica.Fluid.Types.Dynamics.SteadyStateInitial)  annotation(
    Placement(transformation(origin = {-88, 86}, extent = {{-14, -14}, {14, 14}})));
  OxidizerBoundary boundary(nPorts = 1, p = 4.5e6, T = 273.15)  annotation(
    Placement(transformation(origin = {-84, 52}, extent = {{-10, -10}, {10, 10}}, rotation = -90)));
  FuelBoundary boundary1(nPorts = 1, p = 4.5e6, T = 293.15)  annotation(
    Placement(transformation(origin = {82, 56}, extent = {{-10, -10}, {10, 10}}, rotation = -90)));
  Modelica.Fluid.Pipes.StaticPipe pipe(length = 5, diameter(displayUnit = "mm") = 0.0102, redeclare package Medium = OxidizerBoundary.Medium)  annotation(
    Placement(transformation(origin = {-68, 20}, extent = {{-12, -10}, {12, 10}})));
  Modelica.Fluid.Pipes.StaticPipe pipe1(length = 5, diameter(displayUnit = "mm") = 0.0102, redeclare package Medium = FuelBoundary.Medium)  annotation(
    Placement(transformation(origin = {40, 20}, extent = {{10, -10}, {-10, 10}})));
  Modelica.Fluid.Fittings.SimpleGenericOrifice orifice(diameter (displayUnit = "mm")= 0.001, use_zeta = false, zeta = 1, m_flow_nominal = 0.4, dp_nominal = 5e5, redeclare package Medium = OxidizerBoundary.Medium)  annotation(
    Placement(transformation(origin = {-16, 2}, extent = {{-10, -10}, {10, 10}}, rotation = -90)));
  Modelica.Fluid.Fittings.SimpleGenericOrifice orifice1(diameter (displayUnit = "mm")= 0.001, use_zeta = false, zeta = 1, m_flow_nominal = 0.23, dp_nominal = 5e5, redeclare package Medium = FuelBoundary.Medium)  annotation(
    Placement(transformation(origin = {16, 2}, extent = {{-10, -10}, {10, 10}}, rotation = -90)));
  CombustionChamber combustionChamber(redeclare package MediumOx = OxidizerBoundary.Medium, redeclare package MediumFuel = FuelBoundary.Medium)  annotation(
    Placement(transformation(origin = {2, -54}, extent = {{-30, -30}, {30, 30}})));
  PressureSensor pressureSensor(redeclare package Medium = OxidizerBoundary.Medium)  annotation(
    Placement(transformation(origin = {-67, -35}, extent = {{-17, -17}, {17, 17}})));
  PressureSensor pressureSensor1(redeclare package Medium = FuelBoundary.Medium) annotation(
    Placement(transformation(origin = {67, -13}, extent = {{-17, -17}, {17, 17}})));
  PressureSensor pressureSensor11(redeclare package Medium = OxidizerBoundary.Medium) annotation(
    Placement(transformation(origin = {8, 48}, extent = {{-24, -24}, {24, 24}})));
equation
  connect(pipe.port_b, orifice.port_a) annotation(
    Line(points = {{-56, 20}, {-18, 20}, {-18, 12}, {-16, 12}}, color = {0, 127, 255}, thickness = 1));
  connect(pipe1.port_b, orifice1.port_a) annotation(
    Line(points = {{30, 20}, {16, 20}, {16, 12}}, color = {0, 127, 255}));
  connect(boundary1.ports[1], pipe1.port_a) annotation(
    Line(points = {{82, 46}, {82, 20}, {50, 20}}, color = {0, 127, 255}, thickness = 1));
  connect(boundary.ports[1], pipe.port_a) annotation(
    Line(points = {{-84, 42}, {-84, 20}, {-80, 20}}, color = {0, 127, 255}, thickness = 1));
  connect(orifice.port_b, combustionChamber.ox_inlet) annotation(
    Line(points = {{-16, -8}, {-16, -15}, { -4, -15}, {-4, -24}}, color = {0, 127, 255}, thickness = 1));
  connect(orifice1.port_b, combustionChamber.fuel_inlet) annotation(
    Line(points = {{16, -8}, {8, -8}, {8, -24}}, color = {0, 127, 255}, thickness = 1));
  connect(combustionChamber.ox_inlet, pressureSensor.port_a) annotation(
    Line(points = {{-4, -24}, {-42, -24}, {-42, -45}, {-67, -45}}, color = {0, 127, 255}, thickness = 1));
  connect(pressureSensor1.port_a, orifice1.port_a) annotation(
    Line(points = {{67, -23}, {32, -23}, {32, 12}, {16, 12}}, color = {0, 127, 255}, thickness = 1));
  connect(pressureSensor11.port_a, orifice.port_a) annotation(
    Line(points = {{8, 34}, {-16, 34}, {-16, 12}}, color = {0, 127, 255}, thickness = 1));
  annotation(
    uses(Modelica(version = "4.1.0")));
end NM1_rig_BoundaryMedia;
