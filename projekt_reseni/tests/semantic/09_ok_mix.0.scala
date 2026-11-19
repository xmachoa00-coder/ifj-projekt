import ifj26.*

def twice(n: Int): Int =
  return n * 2

def half() = 5.5

@main def run(): Unit =
  val a = 3
  var b: Double = a
  if a > 1 then
    val a = "shadow"
    print(a)
  else
    ()
  b = half()
  print(toStr(twice(a)))