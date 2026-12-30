model CrankFlower "Five-petal drawing arm driven by one constant-speed crank"
  import MB = Modelica.Mechanics.MultiBody;
  import Rot = Modelica.Mechanics.Rotational;
  import SI = Modelica.Units.SI;

  parameter SI.Length linkLength(min=0.08) = 0.25 "Length of each link";
  parameter Modelica.Units.NonSI.AngularVelocity_rpm rpm(min=0.1) = 10 "Crank speed in revolutions per minute";
  parameter SI.Mass penMass(min=0.001) = 0.030 "Mass at the free end";

  inner MB.World world(animateWorld=false, animateGravity=false, nominalLength=0.5)
    annotation(Placement(transformation(origin={16,4},extent={{-10,-10},{10,10}})));
  Rot.Sources.ConstantSpeed motor(w_fixed=Modelica.Units.Conversions.from_rpm(rpm))
    annotation(Placement(transformation(origin={22,56},extent={{-10,-10},{10,10}})));
  Rot.Components.IdealGear transmission(ratio=-1/5)
    "The elbow turns five times backward relative to the crank"
    annotation(Placement(transformation(origin={100,56},extent={{-10,-10},{10,10}})));
  MB.Joints.Revolute shoulder(useAxisFlange=true, n={0,0,1},
    phi(start=0, fixed=true), cylinderLength=0.034, cylinderDiameter=0.052,
    cylinderColor={76,91,117})
    annotation(Placement(transformation(origin={50,4},extent={{-10,-10},{10,10}})));
  MB.Parts.BodyBox crank(r={linkLength,0,0}, width=0.035, height=0.014,
    density=2700, color={46,139,220})
    annotation(Placement(transformation(origin={84,4},extent={{-10,-10},{10,10}})));
  MB.Parts.FixedTranslation spacer(r={0,0,0.05}, width=0.018, color={91,111,135})
    "The two arms fold past each other in separate planes"
    annotation(Placement(transformation(origin={118,4},extent={{-10,-10},{10,10}})));
  MB.Joints.Revolute elbow(useAxisFlange=true, n={0,0,1},
    cylinderLength=0.030, cylinderDiameter=0.041, cylinderColor={76,91,117})
    annotation(Placement(transformation(origin={152,4},extent={{-10,-10},{10,10}})));
  MB.Parts.BodyBox forearm(r={linkLength,0,0}, width=0.024, height=0.012,
    density=2700, color={244,150,56})
    annotation(Placement(transformation(origin={118,-50},extent={{10,-10},{-10,10}})));
  MB.Parts.PointMass pen(m=penMass, sphereDiameter=0.036, sphereColor={230,68,99})
    annotation(Placement(transformation(origin={66,-50},extent={{-10,-10},{10,10}})));

  output SI.Position tipX "Horizontal tip position";
  output SI.Position tipY "Vertical tip position";
  output SI.Position elbowX "Horizontal elbow position";
  output SI.Position elbowY "Vertical elbow position";
  output SI.Torque driveTorque "Torque supplied by the motor";

equation
  connect(motor.flange, shoulder.axis)
    annotation(Line(points={{32,56},{50,56},{50,14}},color={66,139,223},thickness=0.5));
  connect(motor.flange, transmission.flange_a)
    annotation(Line(points={{32,56},{90,56}},color={66,139,223},thickness=0.5));
  connect(transmission.flange_b, elbow.axis)
    annotation(Line(points={{110,56},{152,56},{152,14}},color={235,147,53},thickness=0.5));
  connect(world.frame_b, shoulder.frame_a)
    annotation(Line(points={{26,4},{40,4}},color={120,140,165},thickness=0.5));
  connect(shoulder.frame_b, crank.frame_a)
    annotation(Line(points={{60,4},{74,4}},color={120,140,165},thickness=0.5));
  connect(crank.frame_b, spacer.frame_a)
    annotation(Line(points={{94,4},{108,4}},color={120,140,165},thickness=0.5));
  connect(spacer.frame_b, elbow.frame_a)
    annotation(Line(points={{128,4},{142,4}},color={120,140,165},thickness=0.5));
  connect(elbow.frame_b, forearm.frame_a)
    annotation(Line(points={{162,4},{168,4},{168,-50},{128,-50}},color={120,140,165},thickness=0.5));
  connect(forearm.frame_b, pen.frame_a)
    annotation(Line(points={{108,-50},{66,-50}},color={120,140,165},thickness=0.5));

  tipX = pen.frame_a.r_0[1];
  tipY = pen.frame_a.r_0[2];
  elbowX = elbow.frame_a.r_0[1];
  elbowY = elbow.frame_a.r_0[2];
  driveTorque = -motor.flange.tau;

  annotation(
    uses(Modelica(version="4.1.0")),
    experiment(StartTime=0, StopTime=6, Interval=0.01, Tolerance=1e-7),
    Documentation(info="<html>
<h4>One motor, two hinges, five petals</h4>
<p>The shoulder turns counterclockwise. An ideal transmission sets the elbow angle relative to the crank to -5 times the shoulder angle. The outer link therefore rotates at -4 times the crank speed in the world frame. A spacer keeps the links in separate planes when the pen passes over the shoulder.</p>
<p>The motor imposes speed from the start. The model includes rigid aluminium links, a point mass and gravity. The transmission has no backlash, friction or inertia. There is no contact with a drawing surface.</p>
<p>Simulate, then select Results &rarr; Diagram Window and press Play. The thin line is the reference path, scaled to the link length. Plot tipX against tipY in a parametric plot to see the actual path in metres. The multibody components also define 3D animation shapes.</p>
<p>One cycle takes 60/rpm seconds. Set the stop time to this value after changing rpm. The reach is twice linkLength. Plot driveTorque for the torque required to maintain the selected speed.</p>
</html>"),
    Diagram(coordinateSystem(extent={{-172,-100},{172,100}}), graphics={
      Text(extent={{-161,97},{-3,83}},textString="PEN TRAJECTORY",textColor={122,147,178}),
      Text(extent={{4,97},{168,83}},textString="CRANK DRIVE",textColor={122,147,178}),
      Line(points={{-1,86},{-1,-86}},color={104,126,150},thickness=0.2),
      Line(points={
          {-14,0},{-14.44,-3.98},{-15.77,-7.84},{-17.94,-11.44},{-20.91,-14.67},{-24.61,-17.41},
          {-28.95,-19.57},{-33.84,-21.07},{-39.16,-21.83},{-44.78,-21.81},{-50.59,-20.99},{-56.44,-19.35},
          {-62.21,-16.9},{-67.77,-13.68},{-72.99,-9.74},{-77.77,-5.15},{-82,0},{-85.59,5.61},
          {-88.48,11.57},{-90.61,17.76},{-91.96,24.04},{-92.5,30.29},{-92.25,36.36},{-91.25,42.14},
          {-89.52,47.49},{-87.15,52.31},{-84.22,56.5},{-80.82,59.96},{-77.07,62.63},{-73.08,64.46},
          {-68.99,65.41},{-64.91,65.48},{-60.99,64.67},{-57.34,63.02},{-54.08,60.57},{-51.33,57.39},
          {-49.17,53.57},{-47.71,49.2},{-47,44.4},{-47.08,39.29},{-48,34},{-49.75,28.66},
          {-52.33,23.39},{-55.7,18.33},{-59.81,13.6},{-64.59,9.31},{-69.95,5.55},{-75.79,2.43},
          {-82,0},{-88.45,-1.68},{-95.01,-2.59},{-101.55,-2.7},{-107.94,-2.04},{-114.05,-0.63},
          {-119.75,1.48},{-124.93,4.23},{-129.49,7.52},{-133.34,11.27},{-136.42,15.35},{-138.66,19.65},
          {-140.04,24.04},{-140.55,28.4},{-140.19,32.59},{-138.99,36.48},{-137.01,39.97},{-134.31,42.93},
          {-130.97,45.27},{-127.1,46.91},{-122.8,47.77},{-118.2,47.82},{-113.41,47.01},{-108.58,45.35},
          {-103.83,42.84},{-99.29,39.52},{-95.08,35.44},{-91.31,30.67},{-88.07,25.3},{-85.47,19.43},
          {-83.56,13.17},{-82.39,6.65},{-82,0},{-82.39,-6.65},{-83.56,-13.17},{-85.47,-19.43},
          {-88.07,-25.3},{-91.31,-30.67},{-95.08,-35.44},{-99.29,-39.52},{-103.83,-42.84},{-108.58,-45.35},
          {-113.41,-47.01},{-118.2,-47.82},{-122.8,-47.77},{-127.1,-46.91},{-130.97,-45.27},{-134.31,-42.93},
          {-137.01,-39.97},{-138.99,-36.48},{-140.19,-32.59},{-140.55,-28.4},{-140.04,-24.04},{-138.66,-19.65},
          {-136.42,-15.35},{-133.34,-11.27},{-129.49,-7.52},{-124.93,-4.23},{-119.75,-1.48},{-114.05,0.63},
          {-107.94,2.04},{-101.55,2.7},{-95.01,2.59},{-88.45,1.68},{-82,0},{-75.79,-2.43},
          {-69.95,-5.55},{-64.59,-9.31},{-59.81,-13.6},{-55.7,-18.33},{-52.33,-23.39},{-49.75,-28.66},
          {-48,-34},{-47.08,-39.29},{-47,-44.4},{-47.71,-49.2},{-49.17,-53.57},{-51.33,-57.39},
          {-54.08,-60.57},{-57.34,-63.02},{-60.99,-64.67},{-64.91,-65.48},{-68.99,-65.41},{-73.08,-64.46},
          {-77.07,-62.63},{-80.82,-59.96},{-84.22,-56.5},{-87.15,-52.31},{-89.52,-47.49},{-91.25,-42.14},
          {-92.25,-36.36},{-92.5,-30.29},{-91.96,-24.04},{-90.61,-17.76},{-88.48,-11.57},{-85.59,-5.61},
          {-82,0},{-77.77,5.15},{-72.99,9.74},{-67.77,13.68},{-62.21,16.9},{-56.44,19.35},
          {-50.59,20.99},{-44.78,21.81},{-39.16,21.83},{-33.84,21.07},{-28.95,19.57},{-24.61,17.41},
          {-20.91,14.67},{-17.94,11.44},{-15.77,7.84},{-14.44,3.98},{-14,0}}, color={32,174,157},thickness=0.65),
      Rectangle(origin={-82,0},extent={{0,2.4},{34,-2.4}},
        rotation=DynamicSelect(0,atan2(elbowY,elbowX)*180/Modelica.Constants.pi),
        lineColor={46,139,220},fillColor={46,139,220},fillPattern=FillPattern.Solid),
      Ellipse(origin={-82,0},extent={{-5,5},{5,-5}},lineColor={46,139,220},lineThickness=1,fillPattern=FillPattern.Solid,fillColor={39,54,76}),
      Ellipse(origin={-82,0},extent={{-1.6,1.6},{1.6,-1.6}},lineColor={187,210,239},fillPattern=FillPattern.Solid,fillColor={187,210,239}),
      Rectangle(origin=DynamicSelect({-48,0},{-82+34*elbowX/linkLength,34*elbowY/linkLength}),extent={{0,1.8},{34,-1.8}},
        rotation=DynamicSelect(0,atan2(tipY-elbowY,tipX-elbowX)*180/Modelica.Constants.pi),
        lineColor={244,150,56},fillColor={244,150,56},fillPattern=FillPattern.Solid),
      Ellipse(origin=DynamicSelect({-48,0},{-82+34*elbowX/linkLength,34*elbowY/linkLength}),
        extent={{-4,4},{4,-4}},lineColor={244,150,56},lineThickness=0.8,fillPattern=FillPattern.Solid,fillColor={39,54,76}),
      Ellipse(origin=DynamicSelect({-14,0},{-82+34*tipX/linkLength,34*tipY/linkLength}),
        extent={{-3.5,3.5},{3.5,-3.5}},lineColor={255,226,218},lineThickness=0.5,fillPattern=FillPattern.Solid,fillColor={230,68,99}),
      Text(extent={{-160,-77},{-4,-91}},textString="X  %[tipX*1000:.1f] mm     Y  %[tipY*1000:.1f] mm"),
      Text(extent={{6,-77},{167,-91}},textString="%rpm:.3g rpm     |     %{60/rpm:.2f} s per turn")
    }));
end CrankFlower;
