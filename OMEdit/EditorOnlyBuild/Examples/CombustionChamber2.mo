model CombustionChamber2 "Fixed-volume chamber with delayed gas generation and a nozzle"
  import SI = Modelica.Units.SI;
  outer Modelica.Fluid.System system;
  replaceable package MediumOx = Modelica.Media.Interfaces.PartialMedium
    "Oxidizer" annotation(choicesAllMatching=true);
  replaceable package MediumFuel = Modelica.Media.Interfaces.PartialMedium
    "Fuel" annotation(choicesAllMatching=true);

  parameter SI.Length L_star(min=Modelica.Constants.small, displayUnit="mm") = 1.5 "Characteristic length";
  parameter SI.Length Dt(min=Modelica.Constants.small, displayUnit="mm") = 0.0183 "Throat diameter";
  final parameter SI.Area At = Modelica.Constants.pi*Dt^2/4;
  parameter SI.Volume V(min=Modelica.Constants.small) = At*L_star "Free gas volume";
  parameter SI.Time tau(min=0, displayUnit="ms") = 0.0004 "Injection to gas generation delay (illustrative)";
  parameter Real eta_cstar(min=Modelica.Constants.small, max=1) = 0.965 "Characteristic velocity efficiency";
  parameter Real Cf(min=0) = 1.5 "Empirical thrust coefficient";
  parameter SI.AbsolutePressure pa = system.p_ambient "Nozzle back pressure";
  parameter SI.AbsolutePressure p_start = pa "Initial air pressure";
  parameter SI.Temperature T_start = system.T_ambient "Initial air temperature";
  parameter Real OF_start(min=0.1, max=5) = 1.6 "Lookup ratio before the first products arrive";

  Modelica.Fluid.Interfaces.FluidPort_a ox_inlet(redeclare package Medium=MediumOx, m_flow(min=0))
    annotation(Placement(transformation(origin={-54,80}, extent={{-10,-10},{10,10}}),
      iconTransformation(origin={-20,100}, extent={{-4,-4},{4,4}})));
  Modelica.Fluid.Interfaces.FluidPort_a fuel_inlet(redeclare package Medium=MediumFuel, m_flow(min=0))
    annotation(Placement(transformation(origin={54,80}, extent={{-10,-10},{10,10}}),
      iconTransformation(origin={20,100}, extent={{-4,-4},{4,4}})));
  // The six numeric columns are p_bar, O/F, T_K, M_g_per_mol, gamma, cstar.
  CEAPropertyLookup cEAPropertyLookup(cSVLookupTable2D(outputColumns={3,5,4,6}))
    annotation(Placement(transformation(extent={{-32,-32},{32,32}})));

  SI.MassFlowRate mdot_ox "Oxidizer entering";
  SI.MassFlowRate mdot_fu "Fuel entering";
  SI.MassFlowRate mdot_in "Total liquid inflow";
  SI.MassFlowRate mdot_burn "Delayed mass converted into gas";
  SI.MassFlowRate mdot_out "Gas leaving the nozzle";
  SI.MassFlowRate mdot_n "Nozzle flow, original signal name";
  SI.Mass m_pending(start=0, fixed=true, nominal=1e-3) "Injected mass awaiting conversion";
  SI.Mass m_gas(start=m_start, fixed=true, nominal=1e-3) "Gas inventory including residual air";
  SI.Mass m_air "Initial air remaining in the chamber";
  SI.Mass m_cc "Total mass in the chamber";
  SI.AbsolutePressure p(start=p_start, displayUnit="bar") "Chamber pressure";
  Real OF "Oxidizer to fuel mass ratio represented in the products";
  SI.Temperature Tc(start=T_start) "Effective gas temperature";
  SI.MolarMass MM "Effective gas molar mass";
  SI.SpecificHeatCapacity R "Specific gas constant";
  Real gamma "Effective heat capacity ratio";
  SI.Velocity cstar(start=1450) "Effective characteristic velocity";
  SI.Force F "Thrust estimate with constant Cf";
  SI.Time Isp "Specific impulse estimate";
  Boolean choked "Sonic throat";
  Boolean tableClamped "Pressure or mixture outside the CEA grid";

protected
  constant SI.SpecificHeatCapacity R_air = 287.05;
  constant Real gamma_air = 1.4;
  final parameter SI.Mass m_start = p_start*V/(R_air*T_start);
  final parameter SI.Time t0(fixed=false) "Start of injection history";
  SI.MassFlowRate oxDelayed;
  SI.MassFlowRate fuDelayed;
  SI.MassFlowRate oxBurn;
  SI.MassFlowRate fuBurn;
  SI.Mass oxProducts(start=0, fixed=true, nominal=1e-3) "Oxidizer contribution to retained products";
  SI.Mass fuProducts;
  Real turnovers(start=0, fixed=true) "Cumulative well-mixed gas exchanges";
  Real airFraction;
  SI.SpecificHeatCapacity R_hot(start=360);
  SI.Temperature T_hot(start=2700);
  Real gamma_hot(start=1.2);
  Real pr "Back to chamber pressure ratio";
  Real prCritical;
  Real discharge "Fraction of choked mass flow";
  SI.Velocity cstarIdeal;

  function sonicFactor
    input Real k;
    output Real phi;
  algorithm
    phi := sqrt(k)*(2/(k+1))^((k+1)/(2*(k-1)));
  end sonicFactor;

initial equation
  t0 = time;
  assert(p_start >= pa and pa > 0 and T_start > 0 and V > 0 and Dt > 0 and eta_cstar > 0 and tau >= 0,
    "Check the initial pressure, back pressure, temperature, geometry, efficiency and delay.");
equation
  ox_inlet.p = p;
  fuel_inlet.p = p;
  ox_inlet.h_outflow = MediumOx.h_default;
  ox_inlet.Xi_outflow = MediumOx.X_default[1:MediumOx.nXi];
  ox_inlet.C_outflow = zeros(MediumOx.nC);
  fuel_inlet.h_outflow = MediumFuel.h_default;
  fuel_inlet.Xi_outflow = MediumFuel.X_default[1:MediumFuel.nXi];
  fuel_inlet.C_outflow = zeros(MediumFuel.nC);
  mdot_ox = ox_inlet.m_flow;
  mdot_fu = fuel_inlet.m_flow;
  assert(noEvent(min(mdot_ox, mdot_fu) >= -system.m_flow_small),
    "Reverse flow into a feed line is outside the chamber model.");
  mdot_in = mdot_ox + mdot_fu;

  // delay() repeats its initial input before enough history exists. The chamber starts empty of liquid.
  oxDelayed = if tau > 0 then delay(mdot_ox,tau) else mdot_ox;
  fuDelayed = if tau > 0 then delay(mdot_fu,tau) else mdot_fu;
  oxBurn = if time < t0 + tau then 0 else oxDelayed;
  fuBurn = if time < t0 + tau then 0 else fuDelayed;
  mdot_burn = oxBurn + fuBurn;
  der(m_pending) = mdot_in - mdot_burn;
  der(m_gas) = mdot_burn - mdot_out;
  m_cc = m_gas + m_pending;
  assert(noEvent(m_gas > 0), "Non-positive chamber gas inventory.");

  // Integrate the logarithm of the remaining air fraction to preserve positivity during washout.
  der(turnovers) = mdot_out/m_gas;
  m_air = m_start*exp(-turnovers);
  airFraction = noEvent(min(1,m_air/m_gas));
  der(oxProducts) = oxBurn - oxProducts/m_gas*mdot_out;
  fuProducts = m_gas - m_air - oxProducts;
  OF = noEvent(if fuProducts > 1e-10 then oxProducts/fuProducts else OF_start);
  assert(noEvent(mdot_burn <= system.m_flow_small or (oxBurn > 0 and fuBurn > 0)),
    "The bipropellant CEA table cannot model single-liquid injection.");
  tableClamped = noEvent(p < 1e5 or p > 50e5 or OF < 0.1 or OF > 5);
  cEAPropertyLookup.p_bar = noEvent(max(1,min(50,p/1e5)));
  cEAPropertyLookup.OF = noEvent(max(0.1,min(5,OF)));
  T_hot = eta_cstar^2*cEAPropertyLookup.T_K;
  gamma_hot = cEAPropertyLookup.gamma;
  R_hot = Modelica.Constants.R*1000/cEAPropertyLookup.MM;
  assert(noEvent(gamma_hot > 1 and gamma_hot < 2 and cEAPropertyLookup.MM > 2 and T_hot > 0),
    "Check the CEA table columns and molar mass units.");

  // Sum the partial pressures of the residual air and equilibrium products.
  R = airFraction*R_air + (1-airFraction)*R_hot;
  MM = Modelica.Constants.R/R;
  Tc = (airFraction*R_air*T_start + (1-airFraction)*R_hot*T_hot)/R;
  p = m_gas*R*Tc/V;
  gamma = 1 + R/(airFraction*R_air/(gamma_air-1) + (1-airFraction)*R_hot/(gamma_hot-1));
  cstarIdeal = sqrt(R*Tc)/sonicFactor(gamma);
  cstar = cstarIdeal*(airFraction + (1-airFraction)*eta_cstar*cEAPropertyLookup.cstar_m_s*
    sonicFactor(gamma_hot)/sqrt(R_hot*T_hot));

  pr = pa/p;
  prCritical = (2/(gamma+1))^(gamma/(gamma-1));
  choked = pr <= prCritical;
  discharge = noEvent(if pr >= 1 then 0 else if pr <= prCritical then 1 else
    sqrt(max(0,2*gamma/(gamma-1)*(pr^(2/gamma)-pr^((gamma+1)/gamma))))/sonicFactor(gamma));
  mdot_out = At*p/cstar*discharge;
  mdot_n = mdot_out;
  F = Cf*cstar*mdot_out;
  Isp = noEvent(if mdot_out > 0 then Cf*cstar/Modelica.Constants.g_n else 0);

  annotation(
    uses(Modelica(version="4.1.0")),
    Icon(graphics={
      Line(points={{-60,-100},{-16,0},{-36,20},{-36,100},{36,100},{36,20},{16,0},{60,-100},{-60,-100}},thickness=1),
      Text(extent={{-34,96},{-6,76}},textString="Ox"),
      Text(extent={{5,96},{35,76}},textString="Fuel"),
      Text(extent={{-34,68},{34,40}},textString="CC2"),
      Text(extent={{-108,-106},{108,-134}},textString="Dt = %{Dt*1000:.1f} mm")}),
    Documentation(info="<html><h3>Delayed chamber</h3>
<p>Use this component in NM1_rig3. Set <b>tau</b> in seconds (displayed in ms) to shift both injection histories by a fixed time. The default 0.4 ms is illustrative. Set zero for immediate conversion.</p>
<p>The chamber starts with air at p_start and T_start. Incoming liquid waits in m_pending. Its delayed conversion adds to m_gas, and a well-mixed nozzle removes mdot_out. The total inventory m_cc changes by mdot_in minus mdot_out. Pressure follows p V = m_gas R Tc.</p>
<p>The lookup uses chamber pressure and the retained products' O/F. Air and products contribute separate ideal-gas partial pressures. The hot limit uses the original efficiency and CEA c-star. Discharge drops to zero at ambient pressure.</p>
<p>Assumptions include complete conversion, negligible liquid volume, fixed air temperature, equilibrium products and constant thrust coefficient. There is no separate energy balance or ignition chemistry. The CEA file covers 1 to 50 bar and O/F 0.1 to 5. Check tableClamped. Reverse flow and sustained single-feed operation are unsupported.</p></html>"));
end CombustionChamber2;
