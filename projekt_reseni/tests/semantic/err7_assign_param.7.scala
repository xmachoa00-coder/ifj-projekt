import ifj26.*

def foo(a: Int): Int =
  a = 99
  return a

@main def main(): Unit =
  print(foo(1))
