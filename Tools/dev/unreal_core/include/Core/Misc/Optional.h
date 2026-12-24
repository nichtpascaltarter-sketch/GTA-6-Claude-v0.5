#pragma once

#include "Templates/TypeHash.h"
#include "Misc/IntrusiveUnsetOptionalState.h"

struct FNullOpt { explicit constexpr FNullOpt(int) {} };
inline constexpr FNullOpt NullOpt{0};

template<typename T> struct TOptional
{
	typedef T ElementType;
	TOptional() = default;
	TOptional(FNullOpt);
	TOptional(const T& Value);
	TOptional(T&& Value);
	template<typename... Args> explicit TOptional(EInPlace, Args&&... args);
	TOptional(const TOptional&);
	TOptional(TOptional&&);
	TOptional& operator=(const TOptional&);
	TOptional& operator=(TOptional&&);
	TOptional& operator=(const T& Value);
	TOptional& operator=(T&& Value);
	bool IsSet() const;
	explicit operator bool() const;
	void Reset();
	template<typename... Args> T& Emplace(Args&&... args);
	T& GetValue();
	const T& GetValue() const;
	const T& Get(const T& Fallback) const;
	T* GetPtrOrNull();
	const T* GetPtrOrNull() const;
	T& operator*();
	const T& operator*() const;
	T* operator->();
	const T* operator->() const;
	friend bool operator==(const TOptional& A, const TOptional& B) { return true; }
};
