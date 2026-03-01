// Fill out your copyright notice in the Description page of Project Settings.


#include "CallEverythingLibrary.h"

FCallFunctionResult UCallEverythingLibrary::CallObjectFunction(const FString& InObjectPath, const FString& FunctionName,
	FCallFunctionParam& InParam)
{
	UObject* ObjectByPath = GetObjectByPath(InObjectPath);
	if (!ObjectByPath)
	{
		FCallFunctionResult Result;
		Result.Error = FString::Printf(TEXT("Object not found at path: %s"), *InObjectPath);
		return Result;
	}

	return CallObjectFunctionByObject(ObjectByPath, FunctionName, InParam);
}

FCallFunctionResult UCallEverythingLibrary::CallStaticFunction(const FString& InFunctionPathOrName,
	FCallFunctionParam& InParam)
{
    FCallFunctionResult Result;

    UFunction* Function = FindObject<UFunction>(nullptr, *InFunctionPathOrName);
    if (!Function)
    {
        Result.Error = FString::Printf(TEXT("Static function not found: %s"), *InFunctionPathOrName);
        return Result;
    }

    if (!Function->HasAnyFunctionFlags(FUNC_Static))
    {
        Result.Error = FString::Printf(TEXT("Function %s is not static"), *InFunctionPathOrName);
        return Result;
    }

    UClass* OwnerClass = Cast<UClass>(Function->GetOuter());
    if (!OwnerClass)
    {
        Result.Error = FString::Printf(TEXT("Function %s has no owning UClass (Outer=%s)"),
                                       *InFunctionPathOrName,
                                       *GetNameSafe(Function->GetOuter()));
        return Result;
    }

    UObject* CallObject = OwnerClass->GetDefaultObject();
    if (!IsValid(CallObject))
    {
        Result.Error = FString::Printf(TEXT("Failed to get CDO for owning class: %s"), *OwnerClass->GetName());
        return Result;
    }

    int32 ExpectedArgs = 0;
    for (TFieldIterator<FProperty> It(Function); It; ++It)
    {
        FProperty* Prop = *It;
        if (Prop->HasAnyPropertyFlags(CPF_Parm) && !Prop->HasAnyPropertyFlags(CPF_ReturnParm))
        {
            ExpectedArgs++;
        }
    }

    if (InParam.Params.Num() != ExpectedArgs)
    {
        Result.Error = FString::Printf(TEXT("Function %s expects %d parameters, but %d were provided"),
                                       *InFunctionPathOrName, ExpectedArgs, InParam.Params.Num());
        return Result;
    }

    FStructOnScope ParamScope(Function);
    uint8* ParamData = (uint8*)ParamScope.GetStructMemory();

    {
        int32 ArgIndex = 0;
        for (TFieldIterator<FProperty> It(Function); It; ++It)
        {
            FProperty* Prop = *It;
            if (!Prop->HasAnyPropertyFlags(CPF_Parm) || Prop->HasAnyPropertyFlags(CPF_ReturnParm))
            {
                continue;
            }

            void* ValuePtr = Prop->ContainerPtrToValuePtr<void>(ParamData);
            Prop->ImportText_Direct(*InParam.Params[ArgIndex], ValuePtr, nullptr, PPF_None);
            ArgIndex++;
        }
    }

    CallObject->ProcessEvent(Function, ParamData);
    Result.Called = true;

    {
        int32 ArgIndex = 0;
        for (TFieldIterator<FProperty> It(Function); It; ++It)
        {
            FProperty* Prop = *It;

            if (!Prop->HasAnyPropertyFlags(CPF_Parm) || Prop->HasAnyPropertyFlags(CPF_ReturnParm))
            {
                continue;
            }

            const bool bWriteBack =
                Prop->HasAnyPropertyFlags(CPF_OutParm) ||
                Prop->HasAnyPropertyFlags(CPF_ReferenceParm);

            if (bWriteBack)
            {
                void* ValuePtr = Prop->ContainerPtrToValuePtr<void>(ParamData);

                Prop->ExportText_Direct(InParam.Params[ArgIndex], ValuePtr, nullptr, nullptr, PPF_None);
            }

            ArgIndex++;
        }
    }

    if (FProperty* ReturnProp = Function->GetReturnProperty())
    {
        void* RetPtr = ReturnProp->ContainerPtrToValuePtr<void>(ParamData);
        ReturnProp->ExportText_Direct(Result.ReturnValue, RetPtr, nullptr, nullptr, PPF_None);
    }

    return Result;
}

UObject* UCallEverythingLibrary::GetObjectByPath(const FString& ObjectPath)
{
	return FindObject<UObject>(nullptr, *ObjectPath);
}

TArray<FString> UCallEverythingLibrary::ListAllObjectPaths(const FString& InSearch)
{
	TArray<FString> Out;
	
	for (TObjectIterator<UObject> It; It; ++It)
	{
		UObject* Obj = *It;
		if (Obj->GetPathName().Contains(InSearch))
		{
			Out.Add(Obj->GetPathName());
		}
	}
	
	return Out;
}

FCallFunctionResult UCallEverythingLibrary::CallObjectFunctionByObject(UObject* Object, const FString& FunctionName,
                                                               FCallFunctionParam& InParam)
{
	FCallFunctionResult Result;

	if (!IsValid(Object))
	{
		Result.Error = TEXT("Object is null or invalid");
		return Result;
	}

	UFunction* Function = Object->FindFunction(*FunctionName);
	if (!Function)
	{
		Result.Error = FString::Printf(TEXT("Function %s not found in object %s"), *FunctionName, *Object->GetName());
		return Result;
	}

	int32 Expected = 0;
	for (TFieldIterator<FProperty> It(Function); It; ++It)
	{
		FProperty* Prop = *It;
		if (Prop->HasAnyPropertyFlags(CPF_Parm) && !Prop->HasAnyPropertyFlags(CPF_ReturnParm))
		{
			Expected++;
		}
	}

	if (InParam.Params.Num() != Expected)
	{
		Result.Error = FString::Printf(TEXT("Function %s expects %d parameters, but %d were provided"),
		                               *FunctionName, Expected, InParam.Params.Num());
		return Result;
	}

	FStructOnScope ParamScope(Function);
	uint8* ParamData = (uint8*)ParamScope.GetStructMemory();
	
	{
		int32 Idx = 0;
		for (TFieldIterator<FProperty> It(Function); It; ++It)
		{
			FProperty* Prop = *It;
			if (!Prop->HasAnyPropertyFlags(CPF_Parm) || Prop->HasAnyPropertyFlags(CPF_ReturnParm))
			{
				continue;
			}

			Prop->ImportText_InContainer(*InParam.Params[Idx], ParamData, Object, PPF_None);
			Idx++;
		}
	}


	Object->ProcessEvent(Function, ParamData);
	Result.Called = true;

	{
		int32 Idx = 0;
		for (TFieldIterator<FProperty> It(Function); It; ++It)
		{
			FProperty* Prop = *It;
			if (Prop->HasAnyPropertyFlags(CPF_ReturnParm))
			{
				// Return value is handled separately below, so skip it here.
				break;
			}
			
			if (!Prop->HasAnyPropertyFlags(CPF_Parm) || !Prop->HasAnyPropertyFlags(CPF_OutParm))
			{
				Idx++;
				continue;
			}
			
			void* RetPtr = It->ContainerPtrToValuePtr<void>(ParamData);
			Prop->ExportText_Direct(InParam.Params[Idx], RetPtr, nullptr, nullptr, PPF_None);
			Idx++;
		}
	}

	if (FProperty* ReturnProp = Function->GetReturnProperty())
	{
		void* RetPtr = ReturnProp->ContainerPtrToValuePtr<void>(ParamData);
		ReturnProp->ExportText_Direct(Result.ReturnValue, RetPtr, nullptr, nullptr, PPF_None);
	}

	return Result;
}

TArray<FFunctionInfo> UCallEverythingLibrary::GetObjectFunctionInfos(TSubclassOf<UObject> InClass)
{
	TArray<FFunctionInfo> Out;

	for (TFieldIterator<UFunction> It(InClass); It; ++It)
	{
		UFunction* Function = *It;

		FFunctionInfo Info;
		Info.FunctionName = Function->GetName();
		for (FProperty* Property = Function->PropertyLink; Property; Property = Property->PropertyLinkNext)
		{
			FString ParamName = Property->GetName();
			FString ParamType = Property->GetCPPType();

			Info.ParamsName.Add(MoveTemp(ParamName));
			Info.ParamsType.Add(MoveTemp(ParamType));
		}
		Out.Add(Info);
	}

	return Out;
}
