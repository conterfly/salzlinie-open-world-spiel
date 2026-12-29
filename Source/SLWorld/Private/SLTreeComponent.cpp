#include "SLTreeComponent.h"

const FName USLTreeComponent::ThinProfileName(TEXT("SLThinTree"));

USLTreeComponent::USLTreeComponent()
{
	SetCollisionProfileName(ThinProfileName);
}
