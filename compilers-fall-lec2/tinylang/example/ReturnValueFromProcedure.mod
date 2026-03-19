MODULE ReturnValueFromProcedure;

PROCEDURE PrintAnswer();
BEGIN
  RETURN 10;
END PrintAnswer;

BEGIN
  PrintAnswer();
END ReturnValueFromProcedure.
