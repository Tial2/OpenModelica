model QuickStartGain "Try the live label and parameter sweep in OMEdit"
  parameter Real gain = 2 "Multiplier";
  output Real y "Scaled time";
equation
  y = gain * time;
  annotation(
    experiment(StartTime=0, StopTime=1, Interval=0.01),
    Diagram(coordinateSystem(extent={{-100,-65},{100,65}}), graphics={
      Text(extent={{-92,52},{92,36}}, textString="y = gain * time"),
      Rectangle(extent={{-90,26},{-8,-22}}, radius=4, lineColor={59,148,235}, lineThickness=0.7),
      Rectangle(extent={{8,26},{90,-22}}, radius=4, lineColor={33,177,150}, lineThickness=0.7),
      Text(extent={{-85,12},{-13,-8}}, textString="gain = %gain:.2f"),
      Text(extent={{13,12},{85,-8}}, textString="y = %[y:.2f]"),
      Text(extent={{-80,-35},{80,-51}}, textString="Time = %[time:.2f] s")
    }));
end QuickStartGain;
