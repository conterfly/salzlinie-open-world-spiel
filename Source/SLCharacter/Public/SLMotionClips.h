// Alle Aufnahmen von Menschen in einem Asset, 30 Bilder je Sekunde. Die Datenbanken PSD_* verweisen nur auf Bilder darin.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "SLMotionSkeleton.h"

#include "SLMotionClips.generated.h"

/** Eine Aufnahme am Stück. */
USTRUCT(BlueprintType)
struct FSLMotionClip
{
	GENERATED_BODY()

	/** Quelle und Nummer, z. B. CMU_35_01 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Motion")
	FName Name;

	/** Gangart, z. B. Neutral oder Drunk */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Motion")
	FName Style;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Motion", meta = (ClampMin = "0"))
	int32 FirstFrame = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Motion", meta = (ClampMin = "2"))
	int32 FrameNum = 0;
};

/** Ein Bild, gepackt wie in Motion.slmotion. */
struct FSLMotionFrame
{
	/** Ort der Figur auf dem Boden in cm und Blickrichtung in Radiant */
	float Root[3];

	/** Becken von der Figur aus, in Hundertstel cm */
	int16 Pelvis[3];

	/** Je Gelenk drei Zahlen der Drehung mit 15 Bit. Die obersten Bits sagen, welche vierte Zahl fehlt. */
	uint16 Rotations[FSLMotionPose::JointCount][3];

	/** Bit 0 linker, Bit 1 rechter Fuß steht */
	uint8 Contacts;

	/** Bits nach ESLMotionLabel */
	uint8 Labels;
};
static_assert(sizeof(FSLMotionFrame) == 152);

/** Wofür ein Bild taugt. Jede Datenbank nimmt die Bilder mit ihrem Bit. */
UENUM(BlueprintType)
enum class ESLMotionLabel : uint8
{
	Walk,
	Jog,
	Sprint,
	/** Anhalten und Loslaufen */
	Stop,
	/** Auf der Stelle oder im Lauf */
	Turn,
	/** Ruhig stehen */
	Idle
};

/** Stelle in den Aufnahmen. */
struct FSLMotionPlace
{
	int32 Clip = INDEX_NONE;

	/** Vom Anfang der Aufnahme, mit Bruchteil */
	double Frame = 0.0;

	/** Links und rechts vertauscht */
	bool bMirrored = false;

	bool IsValid() const { return Clip != INDEX_NONE; }
};

UCLASS(BlueprintType)
class SLCHARACTER_API USLMotionClips : public UDataAsset
{
	GENERATED_BODY()

public:
	static constexpr double Fps = 30.0;

	/** Ort und Blickrichtung der Figur. Vor dem Anfang und nach dem Ende geht es geradeaus weiter. */
	struct FRoot
	{
		FVector2D LocationCm = FVector2D::ZeroVector;
		double YawRad = 0.0;
	};

	/** false, wenn die Aufnahmen nicht zu den Bildern passen. */
	bool SetFrames(TArray<FSLMotionFrame>&& NewFrames);

	int32 GetFrameCount() const { return Frames.Num(); }
	const FSLMotionFrame& GetFrame(const FSLMotionClip& Clip, int32 Frame) const { return Frames[Clip.FirstFrame + FMath::Clamp(Frame, 0, Clip.FrameNum - 1)]; }

	/** Speicher aller Bilder. */
	int64 GetSizeBytes() const { return static_cast<int64>(Frames.Num()) * sizeof(FSLMotionFrame); }

	FRoot GetRoot(const FSLMotionPlace& Place) const;

	/** Haltung zwischen zwei Bildern. */
	void GetPose(const FSLMotionPlace& Place, FSLMotionPose& OutPose) const;

	/** Tempo der Aufnahme an dieser Stelle, von der Figur aus gesehen. */
	FVector2D GetVelocityCmPerSec(const FSLMotionPlace& Place) const;

	/** Bit 0 linker, Bit 1 rechter Fuß steht. */
	uint8 GetContacts(const FSLMotionPlace& Place) const;

	/** Aufnahme, zu der dieses Bild gehört. */
	int32 FindClip(int32 FrameIndex) const;

	virtual void Serialize(FArchive& Ar) override;

	/** Aus SourceData/034_Motion-Matching/SLMotionClips.csv, aufsteigend nach FirstFrame. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SL|Motion", meta = (SLRequired, TitleProperty = "Name"))
	TArray<FSLMotionClip> Clips;

private:
	static void Unpack(const FSLMotionFrame& Frame, FSLMotionPose& OutPose);

	/** Kein UPROPERTY: Bei über 100.000 Bildern dauert das Laden Feld für Feld zu lange. */
	TArray<FSLMotionFrame> Frames;
};
