import ifj26.*

def inferredInt(a: Int, b: Int) =
  val sum = a + b
  sum * 2

def explicitImplicitRet(s: String): String =
  s + "!"

def inferredUnit(x: Int) =
  val y = x + 1

@main def main(): Unit =
  inferredUnit(5)
  print(inferredInt(2, 3))
  print(" ")
  print(explicitImplicitRet("ahoj"))
