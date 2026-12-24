// The platform's types and switches, as on Windows: 16 bit wide characters, 64 bit pointers.
#pragma once

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <new>
#include <type_traits>
#include <utility>

#ifndef WITH_EDITOR
#define WITH_EDITOR 1
#endif
#define WITH_EDITORONLY_DATA WITH_EDITOR
#define UE_EDITOR WITH_EDITOR
#define UE_GAME (!WITH_EDITOR)
#define UE_SERVER 0
#define UE_CLIENT 0
#define WITH_SERVER_CODE 1
#define WITH_ENGINE 1
#define WITH_COREUOBJECT 1
#define WITH_METADATA WITH_EDITOR
#define WITH_AUTOMATION_TESTS 1
#define WITH_DEV_AUTOMATION_TESTS 1
#define UE_BUILD_DEBUG 0
#define UE_BUILD_DEVELOPMENT 1
#define UE_BUILD_TEST 0
#define UE_BUILD_SHIPPING 0
#define DO_CHECK 1
#define DO_ENSURE 1
#define DO_GUARD_SLOW 0
#define NO_LOGGING 0
#define STATS 1
#define ENABLE_DRAW_DEBUG 1
#define PLATFORM_WINDOWS 1
#define PLATFORM_MICROSOFT 1
#define PLATFORM_LINUX 0
#define PLATFORM_UNIX 0
#define PLATFORM_MAC 0
#define PLATFORM_APPLE 0
#define PLATFORM_IOS 0
#define PLATFORM_ANDROID 0
#define PLATFORM_DESKTOP 1
#define PLATFORM_64BITS 1
#define PLATFORM_CPU_X86_FAMILY 1
#define PLATFORM_CPU_ARM_FAMILY 0

typedef unsigned char uint8;
typedef unsigned short uint16;
typedef unsigned int uint32;
typedef unsigned long long uint64;
typedef signed char int8;
typedef signed short int16;
typedef signed int int32;
typedef signed long long int64;
typedef char ANSICHAR;
typedef wchar_t WIDECHAR;
typedef wchar_t TCHAR;
typedef char8_t UTF8CHAR;
typedef char16_t UTF16CHAR;
typedef char16_t UCS2CHAR;
typedef char32_t UTF32CHAR;
typedef std::size_t SIZE_T;
typedef std::make_signed_t<std::size_t> SSIZE_T;
typedef std::uintptr_t UPTRINT;
typedef std::intptr_t PTRINT;
typedef std::nullptr_t TYPE_OF_NULLPTR;

struct FPlatformTypes
{
	typedef ::uint8 uint8;
	typedef ::uint16 uint16;
	typedef ::uint32 uint32;
	typedef ::uint64 uint64;
	typedef ::int8 int8;
	typedef ::int16 int16;
	typedef ::int32 int32;
	typedef ::int64 int64;
	typedef ::ANSICHAR ANSICHAR;
	typedef ::WIDECHAR WIDECHAR;
	typedef ::TCHAR TCHAR;
	typedef ::SIZE_T SIZE_T;
};

#define TEXT_PASTE(x) L##x
#define TEXT(x) TEXT_PASTE(x)
#define UTF8TEXT(x) u8##x

#define FORCEINLINE inline
#define FORCENOINLINE
#define FORCEINLINE_DEBUGGABLE inline
#define UE_FORCEINLINE_HINT inline
#define RESTRICT __restrict
#define CONSTEXPR constexpr
#define UE_NODISCARD [[nodiscard]]
#define UE_NODISCARD_CTOR [[nodiscard]]
#define UE_NORETURN [[noreturn]]
#define UE_LIFETIMEBOUND [[clang::lifetimebound]]
#define LIKELY(x) (!!(x))
#define UNLIKELY(x) (!!(x))
#define UE_ASSUME(x)
#define CA_SUPPRESS(x)
#define MS_ALIGN(n) alignas(n)
#define GCC_ALIGN(n)
#define DLLEXPORT
#define DLLIMPORT
#define CORE_API
#define COREUOBJECT_API
#define ENGINE_API
#define LINE_TERMINATOR TEXT("\r\n")

#define UE_DEPRECATED(Version, Message) [[deprecated(Message)]]
#define PRAGMA_DISABLE_DEPRECATION_WARNINGS _Pragma("clang diagnostic push") _Pragma("clang diagnostic ignored \"-Wdeprecated-declarations\"")
#define PRAGMA_ENABLE_DEPRECATION_WARNINGS _Pragma("clang diagnostic pop")
#define THIRD_PARTY_INCLUDES_START
#define THIRD_PARTY_INCLUDES_END

// Marks for things that the tool must hear about when our code uses them.
#define UNREAL_NOTE(Text) __attribute__((diagnose_if(1, Text, "warning")))

namespace UnrealStandIn
{
	// Stands for a type that the documentation does not tell: takes part in everything, and is reported as not checked.
	struct FUnknown
	{
		FUnknown() = default;
		template<class T> FUnknown(T&&) UNREAL_NOTE("not checked: unknown type");
		template<class T> operator T() const UNREAL_NOTE("not checked: unknown type");
		template<class... T> FUnknown operator()(T&&...) const UNREAL_NOTE("not checked: unknown type");
	};

	// A value for a parameter that has a default which the documentation does not tell.
	struct FDefault
	{
		template<class T> operator T&() const;
		template<class T> operator T&&() const;
	};
}
