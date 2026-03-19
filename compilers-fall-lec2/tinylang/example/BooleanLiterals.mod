MODULE BooleanLiterals;

VAR flag: BOOLEAN;

BEGIN
  flag := TRUE;
  IF NOT FALSE THEN
    flag := TRUE;
  ELSE
    flag := FALSE;
  END;
END BooleanLiterals.
