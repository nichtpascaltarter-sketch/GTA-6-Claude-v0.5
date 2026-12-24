#pragma once

#include "CoreTypes.h"

namespace ENamedThreads
{
	enum Type : int32
	{
		UnusedAnchor = -1, RHIThread, GameThread, ActualRenderingThread, AnyThread = 0xff,
		GameThread_Local = GameThread | 0x100, AnyBackgroundThreadNormalTask = AnyThread | 0x1000,
		AnyBackgroundHiPriTask = AnyThread | 0x1200, AnyNormalThreadNormalTask = AnyThread, AnyHiPriThreadNormalTask = AnyThread | 0x800,
		AnyHiPriThreadHiPriTask = AnyThread | 0xa00
	};
}
