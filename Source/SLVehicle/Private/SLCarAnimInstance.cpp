#include "SLCarAnimInstance.h"
#include "SLCar.h"
#include "SLCarAnimProxy.h"

FAnimInstanceProxy* USLCarAnimInstance::CreateAnimInstanceProxy()
{
	return new FSLCarAnimProxy(this);
}

void USLCarAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	if (const ASLCar* const Car = Cast<ASLCar>(TryGetPawnOwner()))
	{
		GetProxyOnGameThread<FSLCarAnimProxy>().SetMoves(Car->GetBoneMoves());
	}
}
