import ifj26.*

def sub3(a: Int, b: Int, c: Int): Int =
  return a - b - c

def fact(n: Int): Int =
  if n <= 1 then
    return 1
  else
    return n * fact(n - 1)

@main def main(): Unit =
  print(sub3(10, 3, 2))
  print(" ")
  print(fact(5))
