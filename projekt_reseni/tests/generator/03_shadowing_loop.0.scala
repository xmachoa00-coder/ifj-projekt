import ifj26.*

@main def main(): Unit =
  val x = 100
  var i = 0
  var sum = 0
  while i < 3 do
    val x = i + 1
    sum = sum + x
    i = i + 1
  print(sum)
  print(" ")
  print(x)
