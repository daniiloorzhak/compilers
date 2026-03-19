MODULE ScopeShadowing;

VAR value: INTEGER;

PROCEDURE Inner();
VAR value: BOOLEAN;
BEGIN
  value := TRUE;
END Inner;

BEGIN
  value := 1;
  Inner();
END ScopeShadowing.
