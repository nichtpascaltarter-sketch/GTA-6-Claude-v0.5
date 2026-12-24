#pragma once

#include "Templates/SubclassOf.h"
#include "UObject/ObjectPtr.h"
#include "UObject/UObjectBaseUtility.h"
#include "UObject/WeakObjectPtrTemplates.h"

namespace ECastCheckedType
{
	enum Type { NullAllowed, NullChecked };
}

namespace UnrealStandIn
{
	// The result of a cast is const when the object is.
	template<class To, class From> using TCastTo = std::conditional_t<std::is_const_v<From>, const To, To>;

	template<class To, class From> constexpr void CastCheck()
	{
		static_assert(sizeof(From) > 0, "Cast from a class that is only declared here: include its header");
		static_assert(sizeof(To) > 0, "Cast to a class that is only declared here: include its header");
		static_assert(std::is_base_of_v<UObjectBase, std::remove_cv_t<From>> || std::is_polymorphic_v<From>, "Cast is for UObjects and their interfaces");
	}
}

template<class To, class From> UnrealStandIn::TCastTo<To, From>* Cast(From* Object) { UnrealStandIn::CastCheck<To, From>(); return nullptr; }
template<class To, class From> UnrealStandIn::TCastTo<To, From>* Cast(const TObjectPtr<From>& Object) { UnrealStandIn::CastCheck<To, From>(); return nullptr; }
template<class To, class From> UnrealStandIn::TCastTo<To, From>* Cast(const TWeakObjectPtr<From>& Object) { UnrealStandIn::CastCheck<To, From>(); return nullptr; }
template<class To, class From> UnrealStandIn::TCastTo<To, From>*
CastChecked(From* Object, ECastCheckedType::Type Type = ECastCheckedType::NullChecked) { UnrealStandIn::CastCheck<To, From>(); return nullptr; }
template<class To, class From> UnrealStandIn::TCastTo<To, From>*
CastChecked(const TObjectPtr<From>& Object, ECastCheckedType::Type Type = ECastCheckedType::NullChecked) { UnrealStandIn::CastCheck<To, From>(); return nullptr; }
template<class To, class From> UnrealStandIn::TCastTo<To, From>*
CastChecked(const TWeakObjectPtr<From>& Object, ECastCheckedType::Type Type = ECastCheckedType::NullChecked) { UnrealStandIn::CastCheck<To, From>(); return nullptr; }
template<class To, class From> UnrealStandIn::TCastTo<To, From>* ExactCast(From* Object) { UnrealStandIn::CastCheck<To, From>(); return nullptr; }
template<class To, class From> UnrealStandIn::TCastTo<To, From>* ExactCast(const TObjectPtr<From>& Object) { UnrealStandIn::CastCheck<To, From>(); return nullptr; }

template<class FieldType> FieldType* CastField(class FField* Field);
template<class FieldType> const FieldType* CastField(const class FField* Field);
