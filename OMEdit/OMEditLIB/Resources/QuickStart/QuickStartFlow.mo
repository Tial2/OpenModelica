model QuickStartFlow "Try fluid colors and automatic medium assignment in OMEdit"
  package Water = Modelica.Media.Water.StandardWater;
  inner Modelica.Fluid.System system
    annotation(Placement(transformation(extent={{-90,60},{-70,80}})));
  Modelica.Fluid.Sources.FixedBoundary source(nPorts=1, p=450000, T=293.15, redeclare package Medium=Water)
    annotation(Placement(transformation(extent={{-80,-10},{-60,10}})));
  Modelica.Fluid.Pipes.StaticPipe pipe(length=1, diameter=0.02, redeclare package Medium=Water)
    annotation(Placement(transformation(extent={{-10,-10},{10,10}})));
  Modelica.Fluid.Sensors.Pressure sensor(redeclare package Medium=Water)
    annotation(Placement(transformation(extent={{60,0},{80,20}})));
equation
  connect(source.ports[1], pipe.port_a)
    annotation(Line(points={{-60,0},{-10,0}}, color={0,127,255}, thickness=0.75));
  connect(pipe.port_b, sensor.port)
    annotation(Line(points={{10,0},{70,0}}, color={0,127,255}, thickness=0.75));
  annotation(
    uses(Modelica(version="4.1.0")),
    __OpenModelica_AutoMedia="pipe.Medium=Water,sensor.Medium=Water",
    Diagram(graphics={
      Text(extent={{-75,-30},{75,-49}}, textString="Pressure = %[sensor.p/100000:.2f] bar")
    }));
end QuickStartFlow;
