#pragma once

#include "CoreTypes.h"

template<typename T> struct TRemoveReference { typedef std::remove_reference_t<T> Type; };
template<typename T> struct TIsPointer { enum { Value = std::is_pointer_v<T> }; };
template<typename T> struct TIsEnum { enum { Value = std::is_enum_v<T> }; };
template<typename T> struct TIsArithmetic { enum { Value = std::is_arithmetic_v<T> }; };
template<typename A, typename B> struct TIsSame { enum { Value = std::is_same_v<A, B> }; };
template<typename Derived, typename Base> struct TIsDerivedFrom { enum { Value = std::is_base_of_v<Base, Derived>, IsDerived = Value }; };
template<typename From, typename To> struct TPointerIsConvertibleFromTo { enum { Value = std::is_convertible_v<From*, To*> }; };
template<bool Condition, typename T = void> struct TEnableIf { };
template<typename T> struct TEnableIf<true, T> { typedef T Type; };
template<bool Condition, typename A, typename B> struct TChooseClass { typedef std::conditional_t<Condition, A, B> Result; };
template<typename T> struct TIdentity { typedef T Type; };
template<typename T> struct TDecay { typedef std::decay_t<T> Type; };
template<typename T> struct TCallTraits { typedef const T& ParamType; };

template<typename T> [[nodiscard]] constexpr std::remove_reference_t<T>&& MoveTemp(T&& Object)
{
	static_assert(std::is_lvalue_reference_v<T>, "MoveTemp needs a variable, not a temporary");
	static_assert(!std::is_const_v<std::remove_reference_t<T>>, "MoveTemp needs a variable that is not const");
	return static_cast<std::remove_reference_t<T>&&>(Object);
}
template<typename T> [[nodiscard]] constexpr std::remove_reference_t<T>&& MoveTempIfPossible(T&& Object)
{
	return static_cast<std::remove_reference_t<T>&&>(Object);
}
template<typename T> [[nodiscard]] constexpr T&& Forward(std::remove_reference_t<T>& Object) { return static_cast<T&&>(Object); }
template<typename T> [[nodiscard]] constexpr T&& Forward(std::remove_reference_t<T>&& Object) { return static_cast<T&&>(Object); }
template<typename T> [[nodiscard]] constexpr T CopyTemp(const T& Object) { return Object; }
template<typename T> std::add_rvalue_reference_t<T> DeclVal();
template<typename T> void Swap(T& A, T& B);
template<typename T> void Exchange(T& A, T& B);
template<typename T> constexpr T ImplicitConv(std::type_identity_t<T> Object);
template<typename T> constexpr const T& AsConst(T& Object) { return Object; }

template<typename T, SIZE_T N> constexpr uint32 UnrealArrayCount(const T (&)[N]) { return N; }
#define UE_ARRAY_COUNT(Array) (UnrealArrayCount(Array))
#define ARRAY_COUNT(Array) UE_ARRAY_COUNT(Array)

template<typename T, typename U = T> struct TGuardValue
{
	[[nodiscard]] TGuardValue(T& Variable, const U& NewValue);
	~TGuardValue();
	const T& GetOriginalValue() const;
};
struct FScopedBoolGuard;

template<typename Lambda> struct TUnrealAtScopeEnd
{
	Lambda Body;
	~TUnrealAtScopeEnd() { Body(); }
};
struct FUnrealAtScopeEnd
{
	template<typename Lambda> friend TUnrealAtScopeEnd<Lambda> operator+(FUnrealAtScopeEnd, Lambda&& Body) { return { static_cast<Lambda&&>(Body) }; }
};
#define ON_SCOPE_EXIT const auto UE_JOIN(AtScopeEnd_, __LINE__) = FUnrealAtScopeEnd() + [&]()

struct FNoncopyable
{
	FNoncopyable() = default;
	FNoncopyable(const FNoncopyable&) = delete;
	FNoncopyable& operator=(const FNoncopyable&) = delete;
};

template<typename T = void> struct TLess { template<typename A, typename B> bool operator()(const A& a, const B& b) const { return a < b; } };
template<typename T = void> struct TGreater { template<typename A, typename B> bool operator()(const A& a, const B& b) const { return b < a; } };

template<typename Function, typename... Args> decltype(auto) Invoke(Function&& F, Args&&... args)
{
	return static_cast<Function&&>(F)(static_cast<Args&&>(args)...);
}
template<typename T> constexpr T Align(T Value, uint64 Alignment);
template<typename T> constexpr bool IsAligned(T Value, uint64 Alignment);
template<typename T> constexpr std::underlying_type_t<T> ToUnderlying(T Value) { return static_cast<std::underlying_type_t<T>>(Value); }
