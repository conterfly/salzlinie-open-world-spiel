#include "SLMotionAssets.h"

#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "SLAssetWriter.h"
#include "SLCsvStructList.h"
#include "SLLocomotionStyleDef.h"
#include "SLLog.h"
#include "SLMotionChooser.h"
#include "SLMotionClips.h"
#include "SLMotionDatabase.h"
#include "SLMotionSchema.h"

namespace
{
	/** Kopf von Motion.slmotion, geschrieben von SourceArt/034_Motion-Matching/make_motion.py. */
	struct FSLMotionHeader
	{
		uint32 Magic;
		uint32 Version;
		uint32 Fps;
		uint32 JointCount;
		uint32 FrameCount;
	};

	/** „SLMO“ */
	constexpr uint32 MotionMagic = 0x4F4D4C53;
	constexpr uint32 MotionVersion = 1;

	/** Die erste gilt für alle Figuren ohne eigene Gangart. */
	const TCHAR* const StyleNames[] = { TEXT("Neutral"), TEXT("Hurried"), TEXT("Tired"), TEXT("Injured"), TEXT("Drunk"), TEXT("Armed"), TEXT("Careful") };

	struct FSLMotionDatabaseName
	{
		const TCHAR* Name;
		ESLMotionLabel Label;
	};

	const FSLMotionDatabaseName DatabaseNames[] = {
		{ TEXT("PSD_Walk"), ESLMotionLabel::Walk },
		{ TEXT("PSD_Jog"), ESLMotionLabel::Jog },
		{ TEXT("PSD_Sprint"), ESLMotionLabel::Sprint },
		{ TEXT("PSD_Stop"), ESLMotionLabel::Stop },
		{ TEXT("PSD_Turn"), ESLMotionLabel::Turn },
		{ TEXT("PSD_Idle"), ESLMotionLabel::Idle },
	};

	FString GetMotionFile(const TCHAR* Name)
	{
		return FPaths::ProjectDir() / TEXT("SourceData/034_Motion-Matching") / Name;
	}

	const USLLocomotionStyleDef* LoadStyle(const TCHAR* Name)
	{
		const FString PackageName = FSLMotionAssets::GetFolder() / TEXT("DA_MotionStyle_") + Name;
		return Cast<USLLocomotionStyleDef>(FSLAssetWriter::Load(PackageName, USLLocomotionStyleDef::StaticClass()));
	}
}

bool FSLMotionAssets::ReadClips(USLMotionClips& Clips)
{
	if (!FSLCsvStructList::ReadFile(GetMotionFile(TEXT("SLMotionClips.csv")), Clips, GET_MEMBER_NAME_CHECKED(USLMotionClips, Clips)))
	{
		return false;
	}
	const FString FileName = GetMotionFile(TEXT("Motion.slmotion"));
	TArray<uint8> Bytes;
	if (!FFileHelper::LoadFileToArray(Bytes, *FileName))
	{
		UE_LOG(LogSLEditor, Error, TEXT("Bewegungsdaten %s fehlen"), *FileName);
		return false;
	}
	FSLMotionHeader Header = {};
	const int64 BodyBytes = static_cast<int64>(Bytes.Num()) - static_cast<int64>(sizeof(Header));
	if (BodyBytes > 0)
	{
		FMemory::Memcpy(&Header, Bytes.GetData(), sizeof(Header));
	}
	if (Header.Magic != MotionMagic || Header.Version != MotionVersion || Header.Fps != static_cast<uint32>(USLMotionClips::Fps)
		|| Header.JointCount != static_cast<uint32>(FSLMotionPose::JointCount) || BodyBytes != static_cast<int64>(Header.FrameCount) * static_cast<int64>(sizeof(FSLMotionFrame)))
	{
		UE_LOG(LogSLEditor, Error, TEXT("%s ist beschaedigt. Mit Git LFS geladen?"), *FileName);
		return false;
	}
	TArray<FSLMotionFrame> Frames;
	Frames.SetNumUninitialized(static_cast<int32>(Header.FrameCount));
	FMemory::Memcpy(Frames.GetData(), Bytes.GetData() + sizeof(Header), static_cast<SIZE_T>(BodyBytes));
	return Clips.SetFrames(MoveTemp(Frames));
}

bool FSLMotionAssets::Build(FObjectSource Source)
{
	bool bNewClips = false;
	USLMotionClips* const Clips = Cast<USLMotionClips>(Source(USLMotionClips::StaticClass(), TEXT("DA_MotionClips"), bNewClips));
	if (Clips == nullptr || (bNewClips && !ReadClips(*Clips)))
	{
		return false;
	}
	bool bNewSchema = false;
	USLMotionSchema* const Schema = Cast<USLMotionSchema>(Source(USLMotionSchema::StaticClass(), TEXT("PSS_Locomotion"), bNewSchema));
	if (Schema == nullptr)
	{
		return false;
	}
	if (bNewSchema)
	{
		Schema->Fit(*Clips);
	}

	bool bNewChooser = false;
	USLMotionChooser* const Chooser = Cast<USLMotionChooser>(Source(USLMotionChooser::StaticClass(), TEXT("CHT_Locomotion"), bNewChooser));
	if (Chooser == nullptr)
	{
		return false;
	}
	TArray<FName> MirroredStyles;
	TArray<TObjectPtr<const USLLocomotionStyleDef>> Styles;
	for (const TCHAR* const Name : StyleNames)
	{
		const USLLocomotionStyleDef* const Style = LoadStyle(Name);
		if (Style == nullptr)
		{
			return false;
		}
		Styles.Add(Style);
		if (Style->bMirror)
		{
			MirroredStyles.AddUnique(Style->ClipStyle);
		}
	}
	TArray<TObjectPtr<const USLMotionDatabase>> Databases;
	for (const FSLMotionDatabaseName& Item : DatabaseNames)
	{
		bool bNewDatabase = false;
		USLMotionDatabase* const Database = Cast<USLMotionDatabase>(Source(USLMotionDatabase::StaticClass(), Item.Name, bNewDatabase));
		if (Database == nullptr)
		{
			return false;
		}
		if (bNewDatabase)
		{
			Database->Build(*Clips, *Schema, Item.Label, MirroredStyles);
		}
		else if (bNewClips || bNewSchema)
		{
			UE_LOG(LogSLEditor, Error, TEXT("%s gehoert zu alten Aufnahmen. Alle PSD_* in %s loeschen und Tools/CreateAssets.ps1 erneut ausfuehren"), Item.Name, *GetFolder());
			return false;
		}
		Databases.Add(Database);
	}
	if (bNewChooser)
	{
		Chooser->Clips = Clips;
		Chooser->Schema = Schema;
		Chooser->Styles = MoveTemp(Styles);
		Chooser->Databases = MoveTemp(Databases);
		return FSLCsvStructList::ReadFile(GetMotionFile(TEXT("SLMotionChoices.csv")), *Chooser, GET_MEMBER_NAME_CHECKED(USLMotionChooser, Choices));
	}
	return true;
}
