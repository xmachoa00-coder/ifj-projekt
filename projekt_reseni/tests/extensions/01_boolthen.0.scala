import ifj26.*

def check(a: Boolean, b: Boolean): Boolean =
  return !a && (b || false)

@main def main(): Unit =
  val t: Boolean = true
  val f = false
  if check(f, t) then
    print("ok1")
  if !t || f then
    print("bad")
  if 1 < 2 && 3 == 3 then
    print("ok2")
