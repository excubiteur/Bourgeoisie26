// Bourgeoisie26::Properties: a tutorial
//
// A property is a data member or member function that carries an annotation
// naming it. Properties<T> uses C++26 reflection to collect them into a
// MetaUtils26::TypeList, one element per property name:
//
//     struct Person {
//       [[= GetterSetter<"Age">]] int age;
//     };
//     using Age = Properties<Person>::First;
//     Age::Def::set(person, 42);
//
// There is no registration list to keep in step with the class.
//
// Nearly everything below is checked by static_assert.
//
// Contents
//    1. Annotating members       5. Getter and setter functions
//    2. Listing properties       6. Property information
//    3. Querying                 7. Use in templates
//    4. Reading and writing

import std;
import Bourgeoisie26;

using namespace MetaUtils26;
using namespace Bourgeoisie26;
using std::same_as;

// ===========================================================================
// Properties
// ===========================================================================

// ---------------------------------------------------------------------------
// 1. Annotating members
// ---------------------------------------------------------------------------

struct Person {
  [[= GetterSetter<"Age">]] int age;                // read and write
  [[= Getter<"Score">]] int score;                  // read only
  [[= SetterOnly<"Weight">]] float weight;          // write only
  int height;                                       // not a property
};

// ---------------------------------------------------------------------------
// 2. Listing properties
// ---------------------------------------------------------------------------

// One element per property name, in declaration order
using Props = Properties<Person>;
static_assert(Props::size == 3);

static_assert(std::string_view(Props::First::Name) == "Age");
static_assert(std::string_view(Props::GetItem<1>::Name) == "Score");
static_assert(std::string_view(Props::Last::Name) == "Weight");

// A class without annotations has an empty list
struct Plain {
  int value;
};
static_assert(Properties<Plain>::empty);

// ---------------------------------------------------------------------------
// 3. Querying
// ---------------------------------------------------------------------------

// Def describes access to the property
static_assert(same_as<Props::First::Def::type, int>);
static_assert(Props::First::Def::readable && Props::First::Def::writable);
static_assert(!Props::GetItem<1>::Def::writable);
static_assert(!Props::Last::Def::readable);

// Properties<T> is a TypeList, so all of its operations apply. Type-level
// lambdas take a MetaIdentity<P>.
using Writable = Props::FilterWithCallableReturningMetaBool<
    []<typename P>(MetaIdentity<P>) {
      return MetaBool<P::Def::writable>{};
    }>;
static_assert(Writable::size == 2);

static constexpr auto writableNames =
    []<typename... Ps>(TypeList<Ps...>) {
      return std::array{std::string_view(Ps::Name)...};
    }(Writable{});
static_assert(writableNames[0] == "Age" && writableNames[1] == "Weight");

// ---------------------------------------------------------------------------
// 4. Reading and writing
// ---------------------------------------------------------------------------

void access() {
  Person p{.age = 10, .score = 99, .weight = 70.f, .height = 180};

  Props::First::Def::set(p, 11);
  Props::Last::Def::set(p, 72.f);

  // Runtime code takes the element itself, not a MetaIdentity
  Props::DoForEach([&p]<typename P>(P) {
    if constexpr (P::Def::readable)
      std::println("{} = {}", P::Name, P::Def::get(p));
  });
}

// ---------------------------------------------------------------------------
// 5. Getter and setter functions
// ---------------------------------------------------------------------------

// A Getter and a Setter with the same name form one property
class Account {
  int balance_ = 0;

 public:
  [[= Getter<"Balance">]] int balance() const { return balance_; }
  [[= Setter<"Balance">]] void setBalance(int value) { balance_ = value; }
};

using Balance = Properties<Account>::First;
static_assert(Properties<Account>::size == 1);
static_assert(Balance::Def::readable && Balance::Def::writable);
static_assert(same_as<Balance::Def::type, int>);

void functions() {
  Account account;
  Balance::Def::set(account, 250);
  std::println("{} = {}", Balance::Name, Balance::Def::get(account));
}

// ---------------------------------------------------------------------------
// 6. Property information
// ---------------------------------------------------------------------------

// The second argument attaches any value usable as a template argument
struct Range {
  int min, max;
};

struct Volume {
  [[= GetterSetter<"Level", Range{0, 11}>]] int level;
};

using Level = Properties<Volume>::First;
static_assert(Level::info.min == 0 && Level::info.max == 11);

// Without one, info is a NullPropertyInfo
static_assert(same_as<std::remove_cvref_t<decltype(Props::First::info)>,
                      NullPropertyInfo>);

// ---------------------------------------------------------------------------
// 7. Use in templates
// ---------------------------------------------------------------------------

// One function serves every annotated class
template <typename T>
void print(const T& object) {
  Properties<T>::DoForEach([&object]<typename P>(P) {
    if constexpr (P::Def::readable)
      std::println("{}: {}", P::Name, P::Def::get(object));
  });
}

int main() {
  access();
  functions();
  print(Volume{.level = 5});
}
