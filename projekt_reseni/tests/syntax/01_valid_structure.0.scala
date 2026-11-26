import ifj26.*

def add(a: Int, b: Int): Int =
  val res = a + b
  return res

def loopTest(n: Int): Unit =
  var i = 0
  while i < n do
    if i == 0 then
      print("zero")
    else if i == 1 then
      print("one")
    else
      print("more")
    i = i + 1

@main def main(): Unit =
  val x = add(2, 3)
  loopTest(x)
