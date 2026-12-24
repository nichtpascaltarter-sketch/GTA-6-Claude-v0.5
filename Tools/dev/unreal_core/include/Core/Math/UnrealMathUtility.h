#pragma once

#include "Containers/ContainersFwd.h"
#include "Math/MathFwd.h"
#include "Math/NumericLimits.h"

template<typename T> class TRange;

#define UE_PI (3.1415926535897932f)
#define UE_SMALL_NUMBER (1.e-8f)
#define UE_KINDA_SMALL_NUMBER (1.e-4f)
#define UE_BIG_NUMBER (3.4e+38f)
#define UE_EULERS_NUMBER (2.71828182845904523536f)
#define UE_GOLDEN_RATIO (1.6180339887498948482045868343656381f)
#define UE_FLOAT_NON_FRACTIONAL (8388608.f)
#define UE_DOUBLE_PI (3.141592653589793238462643383279502884197169399)
#define UE_DOUBLE_SMALL_NUMBER (1.e-8)
#define UE_DOUBLE_KINDA_SMALL_NUMBER (1.e-4)
#define UE_DOUBLE_BIG_NUMBER (3.4e+38)
#define UE_MAX_FLT 3.402823466e+38F
#define UE_INV_PI (0.31830988618f)
#define UE_HALF_PI (1.57079632679f)
#define UE_TWO_PI (6.28318530717f)
#define UE_DOUBLE_HALF_PI (1.57079632679489661923)
#define UE_DOUBLE_TWO_PI (6.28318530717958647692)
#define UE_SQRT_2 (1.4142135623730950488016887242097f)
#define UE_DELTA (0.00001f)
#define UE_THRESH_NORMALS_ARE_PARALLEL (0.999845f)
#define UE_THRESH_NORMALS_ARE_ORTHOGONAL (0.017455f)
// The short names still exist beside those with UE_.
#define PI UE_PI
#define SMALL_NUMBER UE_SMALL_NUMBER
#define KINDA_SMALL_NUMBER UE_KINDA_SMALL_NUMBER
#define BIG_NUMBER UE_BIG_NUMBER
#define DOUBLE_PI UE_DOUBLE_PI
#define DOUBLE_SMALL_NUMBER UE_DOUBLE_SMALL_NUMBER
#define DOUBLE_KINDA_SMALL_NUMBER UE_DOUBLE_KINDA_SMALL_NUMBER
#define INV_PI UE_INV_PI
#define HALF_PI UE_HALF_PI
#define TWO_PI UE_TWO_PI

namespace UnrealStandIn
{
	template<typename A, typename B> using TProduct = decltype(std::declval<A>() * std::declval<B>());
	template<typename T> concept CWhole = std::is_integral_v<T>;
	template<typename T> concept CFraction = std::is_floating_point_v<T>;
	// float for whole numbers too, as the engine's own overloads for float are chosen then
	template<typename T> using TFraction = std::conditional_t<std::is_same_v<T, double>, double, float>;
}

struct FGenericPlatformMath
{
	template<UnrealStandIn::CNumber T> static constexpr T Abs(T Value);
	template<UnrealStandIn::CNumber T> static constexpr T Sign(T Value);
	template<typename T> static constexpr T Max(T A, T B);
	template<typename T> static constexpr T Min(T A, T B);
	template<UnrealStandIn::CNumber A, UnrealStandIn::COther<A> B> static constexpr UnrealStandIn::TProduct<A, B> Max(A X, B Y);
	template<UnrealStandIn::CNumber A, UnrealStandIn::COther<A> B> static constexpr UnrealStandIn::TProduct<A, B> Min(A X, B Y);
	template<typename T, typename... More> requires (sizeof...(More) > 1) static constexpr T Max(T A, More... Others);
	template<typename T, typename... More> requires (sizeof...(More) > 1) static constexpr T Min(T A, More... Others);
	template<typename T> static T Max(const TArray<T>& Values, int32* MaxIndex = nullptr);
	template<typename T> static T Min(const TArray<T>& Values, int32* MinIndex = nullptr);
	static float Sin(float Value);
	static double Sin(double Value);
	static float Cos(float Value);
	static double Cos(double Value);
	static float Tan(float Value);
	static double Tan(double Value);
	static float Asin(float Value);
	static double Asin(double Value);
	static float Acos(float Value);
	static double Acos(double Value);
	static float Atan(float Value);
	static double Atan(double Value);
	static float Atan2(float Y, float X);
	static double Atan2(double Y, double X);
	template<UnrealStandIn::CNumber A, UnrealStandIn::COther<A> B> static UnrealStandIn::TProduct<A, B> Atan2(A Y, B X);
	static float Sqrt(float Value);
	static double Sqrt(double Value);
	static float InvSqrt(float Value);
	static double InvSqrt(double Value);
	static float Pow(float A, float B);
	static double Pow(double A, double B);
	template<UnrealStandIn::CNumber A, UnrealStandIn::COther<A> B> static UnrealStandIn::TProduct<A, B> Pow(A X, B Y);
	static float Exp(float Value);
	static double Exp(double Value);
	static float Loge(float Value);
	static double Loge(double Value);
	static float Fmod(float X, float Y);
	static double Fmod(double X, double Y);
	template<UnrealStandIn::CNumber A, UnrealStandIn::COther<A> B> static UnrealStandIn::TProduct<A, B> Fmod(A X, B Y);
	static float Frac(float Value);
	static double Frac(double Value);
	static int32 TruncToInt(float F);
	static int64 TruncToInt(double F);
	static int32 TruncToInt32(float F);
	static int32 TruncToInt32(double F);
	static int64 TruncToInt64(double F);
	static float TruncToFloat(float F);
	static double TruncToFloat(double F);
	static int32 FloorToInt(float F);
	static int64 FloorToInt(double F);
	static int32 FloorToInt32(float F);
	static int32 FloorToInt32(double F);
	static int64 FloorToInt64(double F);
	static float FloorToFloat(float F);
	static double FloorToFloat(double F);
	static double FloorToDouble(double F);
	static int32 CeilToInt(float F);
	static int64 CeilToInt(double F);
	static int32 CeilToInt32(float F);
	static int32 CeilToInt32(double F);
	static float CeilToFloat(float F);
	static double CeilToFloat(double F);
	static int32 RoundToInt(float F);
	static int64 RoundToInt(double F);
	static int32 RoundToInt32(float F);
	static int32 RoundToInt32(double F);
	static float RoundToFloat(float F);
	static double RoundToFloat(double F);
	static double RoundToDouble(double F);
	static bool IsNaN(float A);
	static bool IsNaN(double A);
	static bool IsFinite(float A);
	static bool IsFinite(double A);
	static int32 Rand();
	static float FRand();
	static void RandInit(int32 Seed);
	static void SRandInit(int32 Seed);
	static float SRand();
	static uint32 RoundUpToPowerOfTwo(uint32 Value);
	static uint32 FloorLog2(uint32 Value);
	static uint32 CeilLogTwo(uint32 Value);

#include "more/FGenericPlatformMath.inl"
};

struct FMath : public FGenericPlatformMath
{
	static int32 RandHelper(int32 A);
	static int32 RandRange(int32 Min, int32 Max);
	static int64 RandRange(int64 Min, int64 Max);
	static float RandRange(float Min, float Max);
	static double RandRange(double Min, double Max);
	static float FRandRange(float Min, float Max);
	static double FRandRange(double Min, double Max);
	template<UnrealStandIn::CNumber A, UnrealStandIn::COther<A> B> static UnrealStandIn::TProduct<A, B> FRandRange(A Min, B Max);
	static bool RandBool();
	static FVector VRand();
	static FVector VRandCone(const FVector& Direction, float HalfAngleRad);
	static FVector VRandCone(const FVector& Direction, float HorizontalHalfAngleRad, float VerticalHalfAngleRad);
	static FVector RandPointInBox(const FBox& Box);
	static FVector2D RandPointInCircle(float Radius);

	template<typename T> static constexpr T Square(T A);
	template<typename T> static constexpr T Cube(T A);
	template<UnrealStandIn::CNumber T> static constexpr T Clamp(T X, T Min, T Max);
	template<UnrealStandIn::CNumber A, UnrealStandIn::CNumber B, UnrealStandIn::CNumber C>
	requires (!std::is_same_v<A, B> || !std::is_same_v<B, C>)
	static constexpr UnrealStandIn::TProduct<UnrealStandIn::TProduct<A, B>, C> Clamp(A X, B Min, C Max);
	template<UnrealStandIn::CNumber T> static constexpr T Wrap(T X, T Min, T Max);
	template<UnrealStandIn::CNumber T> static constexpr T WrapExclusive(T X, T Min, T Max);
	template<typename T> static constexpr T Max3(T A, T B, T C);
	template<typename T> static constexpr T Min3(T A, T B, T C);
	template<UnrealStandIn::CWhole T> static constexpr T DivideAndRoundUp(T Dividend, T Divisor);
	template<UnrealStandIn::CWhole T> static constexpr T DivideAndRoundDown(T Dividend, T Divisor);
	template<UnrealStandIn::CWhole T> static constexpr T DivideAndRoundNearest(T Dividend, T Divisor);
	template<UnrealStandIn::CWhole T> static constexpr bool IsPowerOfTwo(T Value);
	template<typename T, typename U> static constexpr bool IsWithin(const T& Value, const U& Min, const U& Max);
	template<typename T, typename U> static constexpr bool IsWithinInclusive(const T& Value, const U& Min, const U& Max);
	static float Floor(float F);
	static double Floor(double F);
	static float Log2(float Value);
	static double Log2(double Value);
	template<UnrealStandIn::CFraction T> static void SinCos(std::type_identity_t<T>* Sine, std::type_identity_t<T>* Cosine, T Value);

	static bool IsNearlyEqual(float A, float B, float Tolerance = UE_SMALL_NUMBER);
	static bool IsNearlyEqual(double A, double B, double Tolerance = UE_DOUBLE_SMALL_NUMBER);
	template<UnrealStandIn::CNumber A, UnrealStandIn::COther<A> B> static bool IsNearlyEqual(A X, B Y, UnrealStandIn::TProduct<A, B> Tolerance = 1.e-8f);
	static bool IsNearlyZero(float Value, float Tolerance = UE_SMALL_NUMBER);
	static bool IsNearlyZero(double Value, double Tolerance = UE_DOUBLE_SMALL_NUMBER);
	template<UnrealStandIn::CNumber T> static constexpr auto DegreesToRadians(T Degrees) -> UnrealStandIn::TProduct<T, float>;
	template<UnrealStandIn::CNumber T> static constexpr auto RadiansToDegrees(T Radians) -> UnrealStandIn::TProduct<T, float>;
	template<UnrealStandIn::CFraction A, UnrealStandIn::CFraction B> static auto FindDeltaAngleDegrees(A From, B To) -> UnrealStandIn::TProduct<A, B>;
	template<UnrealStandIn::CFraction A, UnrealStandIn::CFraction B> static auto FindDeltaAngleRadians(A From, B To) -> UnrealStandIn::TProduct<A, B>;
	template<UnrealStandIn::CFraction T> static T UnwindDegrees(T Angle);
	template<UnrealStandIn::CFraction T> static T UnwindRadians(T Angle);
	template<UnrealStandIn::CFraction T> static T ClampAngle(T Degrees, T Min, T Max);
	template<UnrealStandIn::CNumber A, UnrealStandIn::CNumber B> static auto GridSnap(A Location, B Grid) -> UnrealStandIn::TProduct<A, B>;
	template<UnrealStandIn::CFraction T> static T SmoothStep(T A, T B, T X);

	template<typename T, typename U> requires (!std::is_arithmetic_v<T>) static T Lerp(const T& A, const T& B, const U& Alpha);
	template<UnrealStandIn::CNumber A, UnrealStandIn::CNumber B, UnrealStandIn::CNumber C>
	static constexpr auto Lerp(A From, B To, C Alpha) -> UnrealStandIn::TProduct<UnrealStandIn::TProduct<A, B>, C>;
	template<typename T, typename U> requires (!std::is_arithmetic_v<T>) static T LerpStable(const T& A, const T& B, const U& Alpha);
	template<typename T, typename U> static T BiLerp(const T& P00, const T& P10, const T& P01, const T& P11, const U& X, const U& Y);
	template<typename T> static T CubicInterp(const T& P0, const T& T0, const T& P1, const T& T1, float Alpha);
	template<typename T> static T InterpEaseIn(const T& A, const T& B, float Alpha, float Exponent);
	template<typename T> static T InterpEaseOut(const T& A, const T& B, float Alpha, float Exponent);
	template<typename T> static T InterpEaseInOut(const T& A, const T& B, float Alpha, float Exponent);
	template<typename T> static T InterpSinInOut(const T& A, const T& B, float Alpha);
	template<UnrealStandIn::CNumber A, UnrealStandIn::CNumber B, UnrealStandIn::CNumber C, UnrealStandIn::CNumber D>
	static auto FInterpTo(A Current, B Target, C DeltaTime, D Speed) -> UnrealStandIn::TProduct<A, B>;
	template<UnrealStandIn::CNumber A, UnrealStandIn::CNumber B, UnrealStandIn::CNumber C, UnrealStandIn::CNumber D>
	static auto FInterpConstantTo(A Current, B Target, C DeltaTime, D Speed) -> UnrealStandIn::TProduct<A, B>;
	static FVector VInterpTo(const FVector& Current, const FVector& Target, float DeltaTime, float Speed);
	static FVector VInterpConstantTo(const FVector& Current, const FVector& Target, float DeltaTime, float Speed);
	static FVector2D Vector2DInterpTo(const FVector2D& Current, const FVector2D& Target, float DeltaTime, float Speed);
	static FRotator RInterpTo(const FRotator& Current, const FRotator& Target, float DeltaTime, float Speed);
	static FRotator RInterpConstantTo(const FRotator& Current, const FRotator& Target, float DeltaTime, float Speed);
	static FQuat QInterpTo(const FQuat& Current, const FQuat& Target, float DeltaTime, float Speed);
	static FQuat QInterpConstantTo(const FQuat& Current, const FQuat& Target, float DeltaTime, float Speed);
	static FLinearColor CInterpTo(const FLinearColor& Current, const FLinearColor& Target, float DeltaTime, float Speed);
	template<typename T, UnrealStandIn::CNumber U>
	static auto GetMappedRangeValueClamped(const UE::Math::TVector2<T>& In, const UE::Math::TVector2<T>& Out, U Value) -> UnrealStandIn::TProduct<T, U>;
	template<typename T, UnrealStandIn::CNumber U>
	static auto GetMappedRangeValueUnclamped(const UE::Math::TVector2<T>& In, const UE::Math::TVector2<T>& Out, U Value) -> UnrealStandIn::TProduct<T, U>;
	static float PerlinNoise1D(float Value);
	static float PerlinNoise2D(const FVector2D& Location);
	static float PerlinNoise3D(const FVector& Location);
	static float PointDistToLine(const FVector& Point, const FVector& Direction, const FVector& Origin);
	static float PointDistToLine(const FVector& Point, const FVector& Direction, const FVector& Origin, FVector& OutClosest);
	static float PointDistToSegment(const FVector& Point, const FVector& Start, const FVector& End);

#include "more/FMath.inl"
};
typedef FMath FPlatformMath;
