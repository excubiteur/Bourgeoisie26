// Properties<T>: C++26 reflection over annotated members.
//
//   GetterSetter<"n">, Getter<"n">, Setter<"n">, SetterOnly<"n">
//       annotations that mark a member as a property. Setter needs a
//       matching Getter; use SetterOnly for a write-only property
//   Properties<T>
//       a MetaUtils26::TypeList with one element P per property name, where
//       P::Name is the name and P::Def reads and writes it
//       (get, set, readable, writable)

import std;
import Bourgeoisie26;

using namespace MetaUtils26;
using namespace Bourgeoisie26;

// ---------------------------------------------------------------------------
// Querying annotated members
// ---------------------------------------------------------------------------

struct Person {
  [[= GetterSetter<"Age">]] int age;
  [[= Getter<"Score">]] int score;
  int height;  // unannotated, so not in the list
  [[= SetterOnly<"Weight">]] float weight;
};

// One entry per property name, in declaration order
using Props = Properties<Person>;
static_assert(Props::size == 3);

// Keep only the writable ones, then collect their names
using Writable = Props::FilterWithCallableReturningMetaBool<
    []<typename P>(P) {
      return MetaBool<P::Def::writable>{};
    }>;
static_assert(Writable::size == 2);

static constexpr auto writableNames =
    []<typename... Ps>(TypeList<Ps...>) {
      return std::array{std::string_view(Ps::Name)...};
    }(Writable{});
static_assert(writableNames[0] == "Age" && writableNames[1] == "Weight");

void members() {
  Person p{.age = 10, .score = 99, .height = 180, .weight = 70.f};

  // Def::get reads a property; write-only ones are skipped
  Props::DoForEach([&p]<typename P>(P) {
    if constexpr (P::Def::readable)
      std::println("{} = {}", P::Name, P::Def::get(p));
  });
}

int main() { members(); }
