// Unit tests for examples/PropertiesTutorial.cpp, one suite per tutorial
// section.

import Bourgeoisie26;
import TestSupport;

using namespace MetaUtils26;
using namespace Bourgeoisie26;
using namespace boost::ut;
using TestSupport::ExpectType;

namespace {

struct Person {
  [[= GetterSetter<"Age">]] int age;
  [[= Getter<"Score">]] int score;
  [[= SetterOnly<"Weight">]] float weight;
  int height;
};

using Props = Properties<Person>;
using Age = Props::GetItem<0>;
using Score = Props::GetItem<1>;
using Weight = Props::GetItem<2>;

template <typename P>
std::string_view nameOf() {
  return P::Name;
}

// ---------------------------------------------------------------------------
// 1. Annotating members
// ---------------------------------------------------------------------------

struct Base {
  [[= GetterSetter<"Inherited">]] int inherited;
};
struct Derived : Base {
  [[= GetterSetter<"Own">]] int own;
};

class Secret {
  [[= GetterSetter<"Hidden">]] int hidden_ = 7;
};

suite<"PropertiesAnnotations"> annotationsSuite = [] {
  "base class members are not listed"_test = [] {
    expect(eq(Properties<Derived>::size, 1uz));
    expect(eq(nameOf<Properties<Derived>::First>(), std::string_view{"Own"}));
  };

  "private members are listed and accessible"_test = [] {
    Secret secret;
    expect(eq(Properties<Secret>::First::Def::get(secret), 7));
  };
};

// ---------------------------------------------------------------------------
// 2. Listing properties
// ---------------------------------------------------------------------------

struct Plain {
  int value;
};

suite<"PropertiesListing"> listingSuite = [] {
  "lists annotated members in declaration order"_test = [] {
    expect(eq(Props::size, 3uz));
    expect(eq(nameOf<Age>(), std::string_view{"Age"}));
    expect(eq(nameOf<Score>(), std::string_view{"Score"}));
    expect(eq(nameOf<Weight>(), std::string_view{"Weight"}));
  };

  "class without annotations is empty"_test = [] {
    expect(Properties<Plain>::empty);
  };
};

// ---------------------------------------------------------------------------
// 3. Querying
// ---------------------------------------------------------------------------

suite<"PropertiesQueries"> queriesSuite = [] {
  "reports value types"_test = [] {
    ExpectType<Age::Def::type, int>();
    ExpectType<Weight::Def::type, float>();
  };

  "reports access"_test = [] {
    expect(Age::Def::readable and Age::Def::writable);
    expect(Score::Def::readable and not Score::Def::writable);
    expect(not Weight::Def::readable and Weight::Def::writable);
  };

  "filters with a type-level lambda"_test = [] {
    using Writable = Props::FilterWithCallableReturningMetaBool<
        []<typename P>(MetaIdentity<P>) {
          return MetaBool<P::Def::writable>{};
        }>;

    ExpectType<Writable, TypeList<Age, Weight>>();
  };
};

// ---------------------------------------------------------------------------
// 4. Reading and writing
// ---------------------------------------------------------------------------

suite<"PropertiesAccess"> accessSuite = [] {
  "sets and gets data members"_test = [] {
    Person p{};
    Age::Def::set(p, 11);
    Weight::Def::set(p, 72.f);

    expect(eq(p.age, 11));
    expect(eq(p.weight, 72.f));
    expect(eq(Age::Def::get(p), 11));
  };

  "visits every property at run time"_test = [] {
    std::vector<std::string_view> names;
    Props::DoForEach([&names]<typename P>(P) { names.push_back(P::Name); });

    expect(eq(names.size(), 3uz));
    expect(eq(names.front(), std::string_view{"Age"}));
  };
};

// ---------------------------------------------------------------------------
// 5. Getter and setter functions
// ---------------------------------------------------------------------------

class Account {
  int balance_ = 0;

 public:
  [[= Getter<"Balance">]] int balance() const { return balance_; }
  [[= Setter<"Balance">]] void setBalance(int value) { balance_ = value; }
};

struct Reordered {
  int value = 0;
  [[= Setter<"Value">]] void setValue(int v) { value = v; }
  [[= Getter<"Value">]] const int& getValue() const { return value; }
};

struct ReadOnlyMethod {
  [[= GetterSetter<"Answer">]] int answer() const { return 42; }
};

suite<"PropertiesFunctions"> functionsSuite = [] {
  "pairs a getter with a setter"_test = [] {
    using Balance = Properties<Account>::First;
    Account account;
    Balance::Def::set(account, 250);

    expect(eq(Properties<Account>::size, 1uz));
    expect(eq(Balance::Def::get(account), 250));
  };

  "setter may be declared first"_test = [] {
    using Value = Properties<Reordered>::First;
    ExpectType<Value::Def::type, int>();
    expect(Value::Def::readable and Value::Def::writable);
  };

  "GetterSetter on a function only reads"_test = [] {
    using Answer = Properties<ReadOnlyMethod>::First;
    expect(Answer::Def::readable and not Answer::Def::writable);
  };
};

// ---------------------------------------------------------------------------
// 6. Property information
// ---------------------------------------------------------------------------

struct Range {
  int min, max;
};

struct Volume {
  [[= GetterSetter<"Level", Range{0, 11}>]] int level;
};

suite<"PropertiesInformation"> informationSuite = [] {
  "carries the attached value"_test = [] {
    using Level = Properties<Volume>::First;
    expect(eq(Level::info.min, 0));
    expect(eq(Level::info.max, 11));
  };

  "defaults to NullPropertyInfo"_test = [] {
    ExpectType<std::remove_cvref_t<decltype(Age::info)>, NullPropertyInfo>();
  };
};

}  // namespace

int main() {}
