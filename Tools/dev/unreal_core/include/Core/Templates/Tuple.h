#pragma once

#include "Templates/TypeHash.h"

template<typename... Types> struct TTuple;

namespace UnrealStandIn
{
	template<uint32 Index, typename First, typename... Rest> struct TNth { typedef typename TNth<Index - 1, Rest...>::Type Type; };
	template<typename First, typename... Rest> struct TNth<0, First, Rest...> { typedef First Type; };
}

template<typename... Types> struct TTuple
{
	TTuple() = default;
	template<typename... Args> requires (sizeof...(Args) == sizeof...(Types) && sizeof...(Args) > 0) TTuple(Args&&... args);
	template<uint32 Index> typename UnrealStandIn::TNth<Index, Types...>::Type& Get();
	template<uint32 Index> const typename UnrealStandIn::TNth<Index, Types...>::Type& Get() const;
	template<typename T> T& Get();
	template<typename T> const T& Get() const;
	bool operator==(const TTuple&) const;
	bool operator!=(const TTuple&) const;
	bool operator<(const TTuple&) const;
};

template<typename KeyType, typename ValueType> struct TTuple<KeyType, ValueType>
{
	KeyType Key;
	ValueType Value;
	TTuple() = default;
	template<typename K, typename V> requires (std::is_constructible_v<KeyType, K> && std::is_constructible_v<ValueType, V>)
	TTuple(K&& InKey, V&& InValue);
	template<uint32 Index> typename UnrealStandIn::TNth<Index, KeyType, ValueType>::Type& Get();
	template<uint32 Index> const typename UnrealStandIn::TNth<Index, KeyType, ValueType>::Type& Get() const;
	bool operator==(const TTuple&) const;
	bool operator!=(const TTuple&) const;
	bool operator<(const TTuple&) const;
};

template<typename KeyType, typename ValueType> using TPair = TTuple<KeyType, ValueType>;

template<typename... Types> TTuple<std::decay_t<Types>...> MakeTuple(Types&&... Args);
template<typename... Types> uint32 GetTypeHash(const TTuple<Types...>&);
template<typename... Types> struct TTieOfTuple { template<typename Tuple> TTieOfTuple& operator=(Tuple&&); };
template<typename... Types> TTieOfTuple<Types...> Tie(Types&... Args);
template<typename Function, typename Tuple> void VisitTupleElements(Function&& Func, Tuple&& Elements);

namespace std
{
	template<typename... Types> struct tuple_size<TTuple<Types...>> : integral_constant<size_t, sizeof...(Types)> {};
	template<size_t Index, typename... Types> struct tuple_element<Index, TTuple<Types...>> { using type = typename UnrealStandIn::TNth<Index, Types...>::Type; };
}
template<size_t Index, typename... Types> decltype(auto) get(TTuple<Types...>& Tuple) { return Tuple.template Get<Index>(); }
template<size_t Index, typename... Types> decltype(auto) get(const TTuple<Types...>& Tuple) { return Tuple.template Get<Index>(); }
template<size_t Index, typename... Types> decltype(auto) get(TTuple<Types...>&& Tuple) { return Tuple.template Get<Index>(); }
