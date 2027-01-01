// Decoy: Horde Protocol

#pragma once

#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"
#include "GameFramework/HUD.h"
#include "DecoyHUD.generated.h"

class ADecoyRound;
class ADecoyPlayerCharacter;

/** Draws the title, how to play, in-game and end screens in one style */
UCLASS()
class DECOYHORDE_API ADecoyHUD : public AHUD
{
	GENERATED_BODY()

public:

	virtual void DrawHUD() override;

	void NotifyHitMarker(bool bKill);

	/** A short line above the ammunition: what was picked up */
	void AddMessage(const FString& Text);

protected:

	/** The engine's Roboto faces as a font object, which is what the canvas can draw */
	UPROPERTY()
	TObjectPtr<class UFont> Face;

	float S = 1.0f;
	float W = 1920.0f;
	float H = 1080.0f;
	float SmoothHealth = 1.0f;
	double HitMarkerTime = -10.0;
	bool bHitMarkerKill = false;
	TArray<TPair<FString, double>> Messages;

	FSlateFontInfo Font(const TCHAR* Style, float Size, int32 Spacing = 0) const;
	FVector2D Measure(const FString& Text, const FSlateFontInfo& Info) const;

	/** Align: 0 left, 0.5 centre, 1 right. Positions are in a 1920x1080 frame */
	void Write(const FString& Text, float X, float Y, const FSlateFontInfo& Info, const FLinearColor& Color, float Align = 0.0f);
	void Box(float X, float Y, float Width, float Height, const FLinearColor& Color);
	void Shade(float Alpha);
	void Key(const FString& Name, const FString& What, float X, float Y, float Alpha);

	void DrawTitle(const ADecoyRound& Round, float T);
	void DrawHowTo(float T);
	void DrawPlay(const ADecoyRound& Round, const ADecoyPlayerCharacter& Player);
	void DrawEnd(const ADecoyRound& Round, float T);
};
