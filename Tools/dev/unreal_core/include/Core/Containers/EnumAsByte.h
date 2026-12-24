#pragma once

#include "Templates/TypeHash.h"

template<class Enum> class TEnumAsByte
{
	static_assert(std::is_enum_v<Enum> && std::is_convertible_v<Enum, int>, "TEnumAsByte is for a plain enum; an enum class is used as it is");

public:
	typedef Enum EnumType;
	TEnumAsByte() = default;
	TEnumAsByte(Enum Value);
	explicit TEnumAsByte(int32 Value);
	explicit TEnumAsByte(uint8 Value);
	TEnumAsByte& operator=(Enum Value);
	bool operator==(Enum Value) const;
	bool operator==(TEnumAsByte Value) const;
	operator Enum() const;
	Enum GetValue() const;
	uint8 GetIntValue() const;
	friend uint32 GetTypeHash(const TEnumAsByte&) { return 0; }
};
