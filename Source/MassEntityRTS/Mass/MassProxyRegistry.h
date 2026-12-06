#pragma once

#include "CoreMinimal.h"
#include "Mass/EntityHandle.h"
#include "MassEntityTypes.h"
#include "MassUnitProxy.h"

class AMassUnitProxy;

class FMassProxyRegistry
{
public:
    static TMap<FMassEntityHandle, TWeakObjectPtr<AMassUnitProxy>>& Get()
    {
        static TMap<FMassEntityHandle, TWeakObjectPtr<AMassUnitProxy>> Map;
        return Map;
    }

    static void Register(FMassEntityHandle E, AMassUnitProxy* P) 
    { 
        Get().Add(E, P); 
    }

    static AMassUnitProxy* Find(FMassEntityHandle E)
    {
        auto* P = Get().Find(E);
        return P ? P->Get() : nullptr;
    }
    static void Unregister(FMassEntityHandle E) { Get().Remove(E); }
    static void Clear() { Get().Reset(); }
};
