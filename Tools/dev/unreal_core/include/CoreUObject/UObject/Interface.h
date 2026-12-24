#pragma once

#include "UObject/Object.h"

class UInterface : public UObject
{
public:
	typedef UObject Super;
	typedef UInterface ThisClass;
	static UClass* StaticClass();
	UInterface();
	UInterface(const FObjectInitializer& ObjectInitializer);
};

class IInterface
{
protected:
	virtual ~IInterface() {}

public:
	typedef UInterface UClassType;
};
