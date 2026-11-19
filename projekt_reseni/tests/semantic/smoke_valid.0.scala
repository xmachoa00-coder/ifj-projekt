import ifj26.*
def square(n: Int): Int =
  return n * n

@main def main(): Unit =
  var x = 3
  val res: Double = square(x) + 1.5
  if res > 10.0 then
    print(res)
  else
    print(0)