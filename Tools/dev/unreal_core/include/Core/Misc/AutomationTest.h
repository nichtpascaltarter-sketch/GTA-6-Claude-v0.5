// The macros of automation tests; the generated part of this header holds the documented classes.
#pragma once

#include "CoreMinimal.h"

#define UNREAL_TEST(Class, Base, PrettyName, TestFlags) \
	class Class : public Base \
	{ \
	public: \
		Class(const FString& Name) : Base(Name, false) {} \
		virtual EAutomationTestFlags GetTestFlags() const override { return TestFlags; } \
		virtual uint32 GetRequiredDeviceNum() const override { return 1; } \
	protected: \
		virtual void GetTests(TArray<FString>& Names, TArray<FString>& Commands) const override { Names.Add(TEXT(PrettyName)); } \
		virtual bool RunTest(const FString& Parameters) override; \
		virtual FString GetBeautifiedTestName() const override { return TEXT(PrettyName); } \
	};
#define IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, PrettyName, TestFlags) \
	UNREAL_TEST(Class, FAutomationTestBase, PrettyName, TestFlags) \
	namespace { Class UE_JOIN(Class, Instance)(TEXT(#Class)); }
