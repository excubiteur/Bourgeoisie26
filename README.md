# Bourgeoisie26 - for the propertied classes

A small C++26 library for propertied classes: annotate members, then enumerate, read and write them through reflection.

Code that treats a class as a set of named values, such as serialisation, configuration or a property editor, usually needs a hand-written table that repeats every member. The table drifts out of step with the class. With Bourgeoisie26 the class is the table:

```cpp
struct Person {
  [[= GetterSetter<"Age">]] int age;
  [[= Getter<"Score">]] int score;
};

// One element per annotated member, in declaration order
using Props = Properties<Person>;
Props::First::Def::set(person, 42);
```

The names live in namespace `Bourgeoisie26` and come from a single `import Bourgeoisie26;`, which also imports [MetaUtils26](https://github.com/excubiteur/MetaUtils26).

| Component | What it does |
|---|---|
| `GetterSetter`, `Getter`, `Setter`, `SetterOnly` | Annotations that mark a member as a property |
| `Properties<T>` | A `TypeList` of the properties of `T` |
| `PropDef` | Reads and writes one property through member pointers |

## Contents

- [Requirements](#requirements), [Build](#build) and [Use](#use)
- Tutorial
  - [Your first program](#your-first-program)
  - [Annotating members](#1-annotating-members)
  - [Listing properties](#2-listing-properties)
  - [Querying](#3-querying)
  - [Reading and writing](#4-reading-and-writing)
  - [Getter and setter functions](#5-getter-and-setter-functions)
  - [Property information](#6-property-information)
  - [Use in templates](#7-use-in-templates)

## Requirements

GCC 16.2 (`-freflection`, `import std`), CMake 4.5+, Ninja, Conan 2.
Needs `metautils26`. Run `conan create` in that repo first.

## Build

```sh
conan profile detect --exist-ok
conan create . -pr conan/profiles/gcc16 --build=missing   # package, run examples and test_package
conan build  . -pr conan/profiles/gcc16 --build=missing   # work inside this repo
```

Add `-c tools.build:skip_test=True` to leave the examples and unit tests out.
The unit tests in [`tests/`](tests) cover the tutorial and `PropDef`. They use
[Boost.UT](https://github.com/boost-ext/ut), which CMake fetches from GitHub.
Edit the compiler paths in `conan/profiles/gcc16` if GCC is not in `/opt/gcc-16.2.0`.

## Use

```python
self.requires("bourgeoisie26/0.1.0")
```

```cmake
set(CMAKE_CXX_MODULE_STD ON)
add_compile_options(-freflection)   # also applies to the std module
find_package(Bourgeoisie26 CONFIG REQUIRED)
target_link_libraries(app PRIVATE Bourgeoisie26::Bourgeoisie26)
```

## Tutorial

### Your first program

Build and install the package once with `conan create` (see [Build](#build)), add the lines from [Use](#use) to your project, and try:

```cpp
import std;
import Bourgeoisie26;

using namespace Bourgeoisie26;

struct Window {
  [[= GetterSetter<"Width">]] int width;
  [[= GetterSetter<"Height">]] int height;
};

int main() {
  Window window{.width = 640, .height = 480};

  Properties<Window>::DoForEach([&window]<typename P>(P) {
    std::println("{} = {}", P::Name, P::Def::get(window));
  });
}
```

It prints `Width = 640` and `Height = 480`.

The sections below are [`examples/PropertiesTutorial.cpp`](examples/PropertiesTutorial.cpp), in order. Much of it is checked by `static_assert`, so if it compiles, those claims hold. They share this setup:

```cpp
import std;
import Bourgeoisie26;

using namespace MetaUtils26;
using namespace Bourgeoisie26;
using std::same_as;
```

### 1. Annotating members

Annotate a member to make it a property. The string is the property’s name, which need not match the member’s. The annotation also says what is allowed: `GetterSetter`, `Getter` or `SetterOnly`. `Setter` is the fourth kind, and needs a `Getter` of the same name ([section 5](#5-getter-and-setter-functions)).

```cpp
struct Person {
  [[= GetterSetter<"Age">]] int age;                // read and write
  [[= Getter<"Score">]] int score;                  // read only
  [[= SetterOnly<"Weight">]] float weight;          // write only
  int height;                                       // not a property
};
```

### 2. Listing properties

`Properties<T>` is a `MetaUtils26::TypeList` with one element per property name.

```cpp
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
```

### 3. Querying

Each element `P` has `P::Name`, `P::info` and `P::Def`. `Def` holds the value `type` and the `readable` and `writable` flags.

```cpp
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
```

### 4. Reading and writing

`Def::get` and `Def::set` take the object. `DoForEach` visits every property at run time.

```cpp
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
```

### 5. Getter and setter functions

Annotate member functions to run your own code on access.

- A `Getter` and a `Setter` with the same name form one property, in either declaration order.
- `GetterSetter` on a data member serves both roles. On a function it only reads.
- A write-only property uses `SetterOnly`. A `Setter` without a `Getter` is a compile error.
- Two getters, or two setters, with the same name are a compile error.

```cpp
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
```

### 6. Property information

Attach data such as limits or labels to a property and read it back at compile time.

```cpp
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
```

### 7. Use in templates

Generic code needs only the class. This block also contains the tutorial’s `main`.

```cpp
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
```

Only annotated non-static members declared in `T` itself are listed. Private members are included, and members of base classes are not.

## Examples

The full program is in [`examples/`](examples): `PropertiesTutorial`.

Extracted from [CppUtils26](https://github.com/excubiteur/CppUtils26). Public domain (Unlicense).
