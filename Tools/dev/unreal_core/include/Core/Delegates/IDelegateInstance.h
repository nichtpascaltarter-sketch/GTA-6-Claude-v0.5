#pragma once

#include "Templates/TypeHash.h"

class FDelegateHandle
{
public:
	enum EGenerateNewHandleType { GenerateNewHandle };
	FDelegateHandle() = default;
	explicit FDelegateHandle(EGenerateNewHandleType);
	bool IsValid() const;
	void Reset();
	bool operator==(const FDelegateHandle&) const;
	friend uint32 GetTypeHash(const FDelegateHandle&) { return 0; }
};
