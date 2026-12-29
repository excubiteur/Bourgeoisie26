import std;
import Bourgeoisie26;

struct S {
  [[= Bourgeoisie26::GetterSetter<"x">]] int x;
};
static_assert(Bourgeoisie26::Properties<S>::size == 1);

int main() {}
