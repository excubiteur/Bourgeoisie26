// Unit tests for PropDef, the accessor that Properties<T> builds. The tutorial
// only reaches it through Def.

import Bourgeoisie26;
import TestSupport;

using namespace Bourgeoisie26;
using namespace boost::ut;
using TestSupport::ExpectType;

namespace {

struct Player {
  std::string name;
  int health() const { return health_; }
  void setHealth(int value) { health_ = value; }
  int health_ = 100;
};

using Name = PropDef<&Player::name, &Player::name>;
using Health = PropDef<&Player::health, &Player::setHealth>;
using ReadOnly = PropDef<&Player::name, NullSetter{}>;
using WriteOnly = PropDef<NullGetter{}, &Player::setHealth>;

template <typename Def, typename Self>
concept CanSet = requires(Self&& self) {
  Def::set(std::forward<Self>(self), typename Def::type{});
};

suite<"PropDef"> propDefSuite = [] {
  "deduces the value type"_test = [] {
    ExpectType<Name::type, std::string>();
    ExpectType<Health::type, int>();
    ExpectType<WriteOnly::type, int>();
  };

  "reports access"_test = [] {
    expect(ReadOnly::readable and not ReadOnly::writable);
    expect(not WriteOnly::readable and WriteOnly::writable);
  };

  "preserves the value category of a data member"_test = [] {
    Player p;
    ExpectType<decltype(Name::get(p)), std::string&>();
    ExpectType<decltype(Name::get(std::as_const(p))), const std::string&>();
    ExpectType<decltype(Name::get(std::move(p))), std::string&&>();
  };

  "calls member functions"_test = [] {
    Player p;
    Health::set(p, 5);
    expect(eq(Health::get(p), 5));
  };

  "cannot set through a const object"_test = [] {
    expect(CanSet<Name, Player&>);
    expect(not CanSet<Name, const Player&>);
    expect(not CanSet<Health, const Player&>);
  };
};

}  // namespace

int main() {}
