#pragma once

#include "Containers/UnrealString.h"
#include "Delegates/Delegate.h"
#include "Modules/ModuleInterface.h"
#include "Templates/SharedPointer.h"
#include "UObject/NameTypes.h"

class FModuleManager
{
public:
	static FModuleManager& Get();
	static bool IsModuleLoaded(FName Name);
	IModuleInterface* LoadModule(FName Name);
	IModuleInterface& LoadModuleChecked(FName Name);
	IModuleInterface* GetModule(FName Name);
	template<typename T> static T& LoadModuleChecked(FName Name);
	template<typename T> static T* LoadModulePtr(FName Name);
	template<typename T> static T& GetModuleChecked(FName Name);
	template<typename T> static T* GetModulePtr(FName Name);
#include "more/FModuleManager.inl"
};

class FDefaultModuleImpl : public IModuleInterface {};
class FDefaultGameModuleImpl : public IModuleInterface
{
	virtual bool IsGameModule() const override { return true; }
};

#define UNREAL_GAME_NAME(Name) TEXT("") L"" UE_STRINGIZE(Name)
#define UNREAL_MODULE(Class, Name) \
	static_assert(std::is_base_of_v<IModuleInterface, Class>, "a module class comes from IModuleInterface"); \
	extern "C" IModuleInterface* UnrealStandInMakeModule_##Name() { return new Class(); }
#define IMPLEMENT_MODULE(Class, Name) UNREAL_MODULE(Class, Name)
#define IMPLEMENT_GAME_MODULE(Class, Name) UNREAL_MODULE(Class, Name)
#define IMPLEMENT_PRIMARY_GAME_MODULE(Class, Name, GameName) \
	UNREAL_MODULE(Class, Name) \
	extern "C" const TCHAR* UnrealStandInPrimaryModule() { return UNREAL_GAME_NAME(GameName); }
