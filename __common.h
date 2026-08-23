#pragma once

/*
Contract: dependent_false is intended for static assertions whose result must
depend on a template parameter. identity_projection returns a value copy of its
argument. no_op accepts and ignores arguments of any type and never throws.
 */

#include <type_traits>

namespace CBCommon {

template<class...>
struct dependent_false : std::false_type {};

struct identity_projection_t {
	template<class T>
	constexpr T operator () (const T& val) const {return val;}
};
inline constexpr identity_projection_t identity_projection{};

struct no_op_t {
	template<class ...Args>
	constexpr void operator () (Args&&...) const noexcept {}
};
inline constexpr no_op_t no_op{};

}
