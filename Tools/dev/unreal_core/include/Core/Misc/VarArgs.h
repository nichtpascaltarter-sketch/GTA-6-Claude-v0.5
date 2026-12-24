// Format strings: since 5.5 the engine compares them with their arguments while it compiles. These checks are our own.
#pragma once

#include "HAL/Platform.h"

namespace UnrealStandIn
{
	enum class EArgument : uint8 { Text, NarrowText, Whole, Long, Fraction, Character, Pointer, Nothing };

	template<class T> consteval EArgument ArgumentKind()
	{
		using U = std::remove_cv_t<T>;
		if constexpr (std::is_same_v<U, TCHAR>) { return EArgument::Character; }
		else if constexpr (std::is_floating_point_v<U>) { return EArgument::Fraction; }
		else if constexpr (std::is_integral_v<U> || std::is_enum_v<U>) { return sizeof(U) > 4 ? EArgument::Long : EArgument::Whole; }
		else if constexpr (std::is_pointer_v<U>)
		{
			using Pointee = std::remove_cv_t<std::remove_pointer_t<U>>;
			if constexpr (std::is_same_v<Pointee, TCHAR>) { return EArgument::Text; }
			else if constexpr (std::is_same_v<Pointee, ANSICHAR> || std::is_same_v<Pointee, UTF8CHAR>) { return EArgument::NarrowText; }
			else { return EArgument::Pointer; }
		}
		else { return EArgument::Nothing; }
	}

	// Not constexpr on purpose: a call while compiling is an error that shows the name.
	void Error_the_text_has_more_places_than_there_are_arguments();
	void Error_there_are_more_arguments_than_places_in_the_text();
	void Error_an_argument_is_no_number_and_no_pointer_put_an_asterisk_before_an_FString();
	void Error_percent_s_needs_a_TCHAR_pointer();
	void Error_percent_hs_needs_an_ANSICHAR_pointer();
	void Error_percent_d_needs_a_whole_number_of_32_bits();
	void Error_percent_lld_needs_a_whole_number_of_64_bits();
	void Error_percent_f_needs_a_float_or_double();
	void Error_percent_c_needs_a_TCHAR();
	void Error_percent_p_needs_a_pointer();
	void Error_unknown_place_in_the_text();

	template<class... Args> consteval void CheckFormat(const TCHAR* Text)
	{
		constexpr int Count = sizeof...(Args);
		constexpr EArgument Kinds[Count + 1] = { ArgumentKind<Args>()..., EArgument::Nothing };
		for (int i = 0; i < Count; i++)
		{
			if (Kinds[i] == EArgument::Nothing) { Error_an_argument_is_no_number_and_no_pointer_put_an_asterisk_before_an_FString(); }
		}
		int Next = 0;
		for (const TCHAR* c = Text; *c; c++)
		{
			if (*c != L'%') { continue; }
			c++;
			if (*c == L'%') { continue; }
			while (*c == L'-' || *c == L'+' || *c == L' ' || *c == L'#' || *c == L'0') { c++; }
			for (int Part = 0; Part < 2; Part++)
			{
				if (*c == L'*')
				{
					if (Next >= Count) { Error_the_text_has_more_places_than_there_are_arguments(); }
					if (Kinds[Next] != EArgument::Whole) { Error_percent_d_needs_a_whole_number_of_32_bits(); }
					Next++;
					c++;
				}
				while (*c >= L'0' && *c <= L'9') { c++; }
				if (Part == 0 && *c == L'.') { c++; } else { break; }
			}
			int Longs = 0;
			bool bNarrow = false, bSize = false;
			for (;; c++)
			{
				if (*c == L'l') { Longs++; }
				else if (*c == L'h') { bNarrow = true; }
				else if (*c == L'z' || *c == L't' || *c == L'j') { bSize = true; }
				else if (*c == L'I' && c[1] == L'6' && c[2] == L'4') { Longs = 2; c += 2; }
				else { break; }
			}
			if (Next >= Count) { Error_the_text_has_more_places_than_there_are_arguments(); }
			const EArgument Kind = Kinds[Next++];
			switch (*c)
			{
			case L's': case L'S':
				if (bNarrow || *c == L'S') { if (Kind != EArgument::NarrowText) { Error_percent_hs_needs_an_ANSICHAR_pointer(); } }
				else if (Kind != EArgument::Text) { Error_percent_s_needs_a_TCHAR_pointer(); }
				break;
			case L'd': case L'i': case L'u': case L'x': case L'X': case L'o':
				if (Longs == 2 || bSize) { if (Kind != EArgument::Long) { Error_percent_lld_needs_a_whole_number_of_64_bits(); } }
				else if (Kind != EArgument::Whole && Kind != EArgument::Character) { Error_percent_d_needs_a_whole_number_of_32_bits(); }
				break;
			case L'f': case L'F': case L'e': case L'E': case L'g': case L'G': case L'a': case L'A':
				if (Kind != EArgument::Fraction) { Error_percent_f_needs_a_float_or_double(); }
				break;
			case L'c':
				if (Kind != EArgument::Character && Kind != EArgument::Whole) { Error_percent_c_needs_a_TCHAR(); }
				break;
			case L'p':
				if (Kind != EArgument::Pointer && Kind != EArgument::Text && Kind != EArgument::NarrowText) { Error_percent_p_needs_a_pointer(); }
				break;
			default:
				Error_unknown_place_in_the_text();
			}
		}
		if (Next < Count) { Error_there_are_more_arguments_than_places_in_the_text(); }
	}

	template<class... Args> struct TFormat
	{
		template<SIZE_T N> consteval TFormat(const TCHAR (&Text)[N]) { CheckFormat<Args...>(Text); }
	};

	template<class... Args> bool Print(TFormat<std::type_identity_t<Args>...> Format, Args... Arguments);
}
