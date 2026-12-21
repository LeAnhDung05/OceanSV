#pragma once
#include "CoreMinimal.h"

struct FA0Run
{
    FString Mode,Folder;
    int32 Frame=0,Pass=0;
    double Start=0,Last=0;
    TArray<FString> Rows;
    TSharedFuture<FString> Saving;
#if WITH_EDITOR
    TArray<FString> Plan;
    TWeakObjectPtr<class UPrimitiveComponent> Hidden;
    TSharedPtr<class FA0View,ESPMode::ThreadSafe> Observer;
#endif
};
