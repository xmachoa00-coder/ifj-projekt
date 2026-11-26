import ifj26.*

@main def main(): Unit =
  val t = true
  val f = false
  if !f && (f || t) then
    print("1")
  else
    print("0")

  val x = 5
  if x < 0 then
    print("neg")
  else if x == 5 then
    print("five")
  else
    print("other")
