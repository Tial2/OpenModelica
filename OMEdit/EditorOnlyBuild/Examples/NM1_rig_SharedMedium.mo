model NM1_rig_SharedMedium "Feed liquids selected at the boundaries and transported through FluidPorts"
  package Nitrous = N2O;
  package Blend = NM_50_METHANOL_50;
  model OriginalChamber = CombustionChamber;
  model OriginalSensor = PressureSensor;

  type Liquid = enumeration(NitrousOxide "N2O", FuelBlend "NM_50_METHANOL_50");

  package FeedMedium "Two incompressible feed liquids with one independent mass fraction"
    extends Modelica.Media.Interfaces.PartialMedium(
      final mediumName="NM1Feed",
      final substanceNames={"N2O", "NM_50_METHANOL_50"},
      final ThermoStates=Modelica.Media.Interfaces.Choices.IndependentVariables.pTX,
      final singleState=true,
      final reducedX=true,
      final fixedX=false);

    redeclare record extends ThermodynamicState
      AbsolutePressure p;
      Temperature T;
      MassFraction xN2O "Mass fraction of the N2O end member";
    end ThermodynamicState;

    redeclare model extends BaseProperties
    equation
      state = setState_pTX(p, T, X);
      h = specificEnthalpy(state);
      u = specificInternalEnergy(state);
      d = density(state);
      MM = molarMass(state);
      R_s = 0;
      assert(T >= max(Nitrous.T_min, Blend.T_min) and T <= min(Nitrous.T_max, Blend.T_max),
        "Temperature outside the range of the two liquid models.");
    end BaseProperties;

    redeclare function extends setState_pTX
    algorithm
      state := ThermodynamicState(p, T, X[1]);
    end setState_pTX;

    redeclare function extends setState_phX
    protected
      SpecificHeatCapacity a = X[1]*Nitrous.cp_const;
      SpecificHeatCapacity b = (1 - X[1])*Blend.cp_const;
    algorithm
      // Invert the same enthalpy law, retaining each liquid's own zero point.
      state := ThermodynamicState(p, (h + a*Nitrous.T0 + b*Blend.T0)/(a + b), X[1]);
    end setState_phX;

    redeclare function extends pressure
    algorithm
      p := state.p;
    end pressure;

    redeclare function extends temperature
    algorithm
      T := state.T;
    end temperature;

    redeclare function extends density
    algorithm
      d := 1/(state.xN2O/Nitrous.d_const + (1 - state.xN2O)/Blend.d_const);
    end density;

    redeclare function extends dynamicViscosity
    algorithm
      eta := state.xN2O*Nitrous.eta_const + (1 - state.xN2O)*Blend.eta_const;
    end dynamicViscosity;

    redeclare function extends specificEnthalpy
    algorithm
      h := state.xN2O*Nitrous.cp_const*(state.T - Nitrous.T0)
         + (1 - state.xN2O)*Blend.cp_const*(state.T - Blend.T0);
    end specificEnthalpy;

    redeclare function extends specificInternalEnergy
    algorithm
      u := state.xN2O*Nitrous.cv_const*(state.T - Nitrous.T0)
         + (1 - state.xN2O)*Blend.cv_const*(state.T - Blend.T0);
    end specificInternalEnergy;

    redeclare function extends specificHeatCapacityCp
    algorithm
      cp := state.xN2O*Nitrous.cp_const + (1 - state.xN2O)*Blend.cp_const;
    end specificHeatCapacityCp;

    redeclare function extends specificHeatCapacityCv
    algorithm
      cv := state.xN2O*Nitrous.cv_const + (1 - state.xN2O)*Blend.cv_const;
    end specificHeatCapacityCv;

    redeclare function extends molarMass
    algorithm
      MM := 1/(state.xN2O/Nitrous.MM_const + (1 - state.xN2O)/Blend.MM_const);
    end molarMass;
  end FeedMedium;

  model FeedBoundary
    parameter Liquid fluid "Liquid supplied to the connected line"
      annotation(Dialog(group="Feed", enable=not use_X_in));
    extends Modelica.Fluid.Sources.Boundary_pT(
      redeclare final package Medium = FeedMedium,
      final X=if fluid == Liquid.NitrousOxide then {1.0, 0.0} else {0.0, 1.0});
    annotation(Icon(graphics={Text(extent={{-120,-106},{120,-142}}, textString="%fluid")}));
  end FeedBoundary;

  model FeedPipe
    extends Modelica.Fluid.Pipes.StaticPipe(redeclare final package Medium = FeedMedium);
    Medium.MassFraction xN2O = inStream(port_a.Xi_outflow[1]) "Incoming N2O mass fraction";
    Medium.Density rho = Medium.density(flowModel.states[1]) "Inlet density";
  end FeedPipe;

  model FeedOrifice
    extends Modelica.Fluid.Fittings.SimpleGenericOrifice(redeclare final package Medium = FeedMedium);
    Medium.MassFraction xN2O = inStream(port_a.Xi_outflow[1]) "Incoming N2O mass fraction";
  end FeedOrifice;

  model FeedSensor
    extends OriginalSensor(redeclare final package Medium = FeedMedium, port_a(m_flow(min=0, max=0)));
    Medium.MassFraction xN2O = inStream(port_a.Xi_outflow[1]) "N2O mass fraction at the tap";
  end FeedSensor;

  model FeedChamber
    extends OriginalChamber(redeclare final package MediumOx = FeedMedium, redeclare final package MediumFuel = FeedMedium);
    FeedMedium.MassFraction xN2O_ox = inStream(ox_inlet.Xi_outflow[1]) "N2O mass fraction arriving at the oxidizer inlet";
    FeedMedium.MassFraction xN2O_fuel = inStream(fuel_inlet.Xi_outflow[1]) "N2O mass fraction arriving at the fuel inlet";
  equation
    assert(noEvent(xN2O_ox > 1 - 1e-6 and xN2O_fuel < 1e-6),
      "Incoming liquids do not match the original chamber lookup table. Chamber results are outside its scope.",
      AssertionLevel.warning);
  end FeedChamber;

  inner Modelica.Fluid.System system(energyDynamics = Modelica.Fluid.Types.Dynamics.SteadyStateInitial, massDynamics = Modelica.Fluid.Types.Dynamics.SteadyStateInitial, momentumDynamics = Modelica.Fluid.Types.Dynamics.SteadyStateInitial)  annotation(
    Placement(transformation(origin = {-88, 86}, extent = {{-14, -14}, {14, 14}})));
  FeedBoundary boundary(nPorts = 1, p = 4.5e6, T = 273.15, fluid = Liquid.NitrousOxide)  annotation(
    Placement(transformation(origin = {-84, 52}, extent = {{-10, -10}, {10, 10}}, rotation = -90)));
  FeedBoundary boundary1(nPorts = 1, p = 4.5e6, T = 293.15, fluid = Liquid.FuelBlend)  annotation(
    Placement(transformation(origin = {82, 56}, extent = {{-10, -10}, {10, 10}}, rotation = -90)));
  FeedPipe pipe(length = 5, diameter(displayUnit = "mm") = 0.0102)  annotation(
    Placement(transformation(origin = {-68, 20}, extent = {{-12, -10}, {12, 10}})));
  FeedPipe pipe1(length = 5, diameter(displayUnit = "mm") = 0.0102)  annotation(
    Placement(transformation(origin = {40, 20}, extent = {{10, -10}, {-10, 10}})));
  FeedOrifice orifice(diameter (displayUnit = "mm")= 0.001, use_zeta = false, zeta = 1, m_flow_nominal = 0.4, dp_nominal = 5e5)  annotation(
    Placement(transformation(origin = {-16, 2}, extent = {{-10, -10}, {10, 10}}, rotation = -90)));
  FeedOrifice orifice1(diameter (displayUnit = "mm")= 0.001, use_zeta = false, zeta = 1, m_flow_nominal = 0.23, dp_nominal = 5e5)  annotation(
    Placement(transformation(origin = {16, 2}, extent = {{-10, -10}, {10, 10}}, rotation = -90)));
  FeedChamber combustionChamber  annotation(
    Placement(transformation(origin = {2, -54}, extent = {{-30, -30}, {30, 30}})));
  FeedSensor pressureSensor  annotation(
    Placement(transformation(origin = {-67, -35}, extent = {{-17, -17}, {17, 17}})));
  FeedSensor pressureSensor1 annotation(
    Placement(transformation(origin = {67, -13}, extent = {{-17, -17}, {17, 17}})));
  FeedSensor pressureSensor11 annotation(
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
    Documentation(info="<html>
<p>Choose fluid on boundary and boundary1. With use_X_in enabled, provide two mass fractions in the order N2O, fuel blend. They must sum to one.</p>
<p>The pipes have no storage or transport delay. Inspect xN2O in the pipes, orifices, sensors and chamber inlets. Only the two pure liquid selections reproduce the original property models. Intermediate compositions use approximate interpolation without chemical reactions or phase changes.</p>
<p>The original chamber lookup table still assumes the original liquids at their designated inlets.</p>
</html>"),
    uses(Modelica(version = "4.1.0")));
end NM1_rig_SharedMedium;
