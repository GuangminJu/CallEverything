// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "CallEverythingLibrary.generated.h"

USTRUCT(BlueprintType)
struct FCallFunctionResult
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString ReturnValue;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool Called = false;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString Error;
};

USTRUCT(BlueprintType)
struct FCallFunctionParam
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FString> Params;
};

USTRUCT(BlueprintType)
struct FFunctionInfo
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString FunctionName;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString ReturnType;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FString> ParamsName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FString> ParamsType;
};

UCLASS()
class CALLEVERYTHING_API UCallEverythingLibrary : public UObject
{
	GENERATED_BODY()

	UFUNCTION(BlueprintCallable, Category="CallEverything")
	static FCallFunctionResult CallObjectFunction(const FString& InObjectPath, const FString& FunctionName, UPARAM(ref) FCallFunctionParam& InParam);

	UFUNCTION(BlueprintCallable, Category="CallEverything", meta=(WorldContext="InWorldContextObject"))
	static FCallFunctionResult CallStaticFunction(const FString& InFunctionPathOrName, UPARAM(ref) FCallFunctionParam& InParam);
	
	UFUNCTION(BlueprintCallable, Category="CallEverything")
	static UObject* GetObjectByPath(const FString& ObjectPath);
	
	UFUNCTION(BlueprintCallable, Category="CallEverything")
	static TArray<FString> ListAllObjectPaths(const FString& InSearch);
	
	UFUNCTION(BlueprintCallable, Category="CallEverything")
	static FCallFunctionResult CallObjectFunctionByObject(UObject* Object, const FString& FunctionName, UPARAM(ref) FCallFunctionParam& InParam);
	
	UFUNCTION(BlueprintCallable, Category="CallEverything")
	static TArray<FFunctionInfo> GetObjectFunctionInfos(TSubclassOf<UObject> InClass);
};
