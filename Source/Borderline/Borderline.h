#pragma once
#include "CoreMinimal.h"

DECLARE_LOG_CATEGORY_EXTERN(LogBorderline, Log, All);

// The maps' own coordinates, as in Data/ and in Blender: metres, x east, y north, z up, angles counter-clockwise from east.
// Unreal's: centimetres, X east, Y south (its axes are left-handed), Z up, yaw clockwise from X.
namespace BL
{
inline FVector FromMap(double X, double Y, double Z) { return FVector(X * 100.0, -Y * 100.0, Z * 100.0); }
inline FVector ToMap(const FVector& V) { return FVector(V.X / 100.0, -V.Y / 100.0, V.Z / 100.0); }
// The yaw of something that looks along a compass angle (clockwise from north)
inline double YawFromCompass(double Deg) { return Deg - 90.0; }
}
