#include "Input/SLInputBuffer.h"

void FSLInputBuffer::Press(const FGameplayTag& Tag, double Now)
{
	PressedAt.Add(Tag, Now);
}

bool FSLInputBuffer::Consume(const FGameplayTag& Tag, double Now, float Window)
{
	const double* const Found = PressedAt.Find(Tag);
	if (Found == nullptr)
	{
		return false;
	}
	const double Age = Now - *Found;
	PressedAt.Remove(Tag);
	return Age <= static_cast<double>(Window);
}

void FSLInputBuffer::Clear()
{
	PressedAt.Reset();
}
