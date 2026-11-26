import ifj26.*

def nop(): Unit =
  val a = 1

@main def main(): Unit =
  nop()
  val a = ((1 + 2) * (3 - 4)) / 5
  val b = -a
  val c = !(1 < 2 && 3 >= 3 || 4 != 5)
  if c then
    print(b)
