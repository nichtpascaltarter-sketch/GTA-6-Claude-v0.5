#pragma once

#include "CoreMinimal.h"
#include "UObject/ObjectMacros.h"

class UClass;
class UObject;
class UPackage;

class UObjectBase
{
public:
	virtual ~UObjectBase();
	UClass* GetClass() const;
	UObject* GetOuter() const;
	FName GetFName() const;
	uint32 GetUniqueID() const;
	EObjectFlags GetFlags() const;

#include "more/UObjectBase.inl"

protected:
	UObjectBase();
};
