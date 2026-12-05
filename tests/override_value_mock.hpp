#pragma once

#include "jwrap/jwrap.hpp"

namespace jw {

// Stand-in until jwrap declares override_json.
template <class T> void override_json(T&, const Value&) {}

} // namespace jw
