#pragma once

#include "CoreMinimal.h"
#include "MassEntityTypes.h"
#include "MassEntityElementTypes.h"
#include "Tags.generated.h"

/* Empty structs for filtering entities in processors, for example "this processor handling only alives" */
USTRUCT() struct FPlayerTag : public FMassTag 
{ 
	GENERATED_BODY() 
};

USTRUCT() struct FEnemyTag : public FMassTag 
{ 
	GENERATED_BODY() 
};

USTRUCT() struct FDeadTag : public FMassTag 
{ 
	GENERATED_BODY() 
};
