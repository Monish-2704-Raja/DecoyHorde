// Decoy: Horde Protocol

#include "DecoyHUD.h"
#include "DecoyGun.h"
#include "DecoyInteract.h"
#include "DecoyPlayerCharacter.h"
#include "DecoyRound.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Engine/World.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Styling/CoreStyle.h"

namespace
{
	const FLinearColor Bone(0.80f, 0.78f, 0.72f, 1.0f);
	const FLinearColor Dim(0.42f, 0.42f, 0.41f, 1.0f);
	const FLinearColor Blood(0.55f, 0.025f, 0.018f, 1.0f);

	FLinearColor Fade(const FLinearColor& Color, float Alpha)
	{
		return FLinearColor(Color.R, Color.G, Color.B, Color.A * FMath::Clamp(Alpha, 0.0f, 1.0f));
	}

	float Ramp(float T, float From, float Length)
	{
		return FMath::SmoothStep(0.0f, 1.0f, FMath::Clamp((T - From) / Length, 0.0f, 1.0f));
	}
}

FSlateFontInfo ADecoyHUD::Font(const TCHAR* Style, float Size, int32 Spacing) const
{
	FSlateFontInfo Info(Face.Get(), FMath::Max(1, FMath::RoundToInt(Size * S * 0.75f)), FName(Style));
	Info.LetterSpacing = Spacing;
	return Info;
}

FVector2D ADecoyHUD::Measure(const FString& Text, const FSlateFontInfo& Info) const
{
	return FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text, Info);
}

void ADecoyHUD::Write(const FString& Text, float X, float Y, const FSlateFontInfo& Info, const FLinearColor& Color, float Align)
{
	if (Color.A <= 0.004f)
	{
		return;
	}
	const float Shift = Align > 0.0f ? Measure(Text, Info).X * Align : 0.0f;
	FCanvasTextItem Item(FVector2D(FMath::RoundToFloat(X * S - Shift), FMath::RoundToFloat(Y * S)), FText::FromString(Text), Info, Color);
	Item.BlendMode = SE_BLEND_Translucent;
	Item.EnableShadow(FLinearColor(0.0f, 0.0f, 0.0f, 0.7f * Color.A), FVector2D(0.0f, FMath::Max(1.0f, 1.5f * S)));
	Canvas->DrawItem(Item);
}

void ADecoyHUD::Box(float X, float Y, float Width, float Height, const FLinearColor& Color)
{
	FCanvasTileItem Item(FVector2D(X * S, Y * S), FVector2D(Width * S, FMath::Max(1.0f, Height * S)), Color);
	Item.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Item);
}

void ADecoyHUD::Shade(float Alpha)
{
	FCanvasTileItem Item(FVector2D::ZeroVector, FVector2D(Canvas->ClipX, Canvas->ClipY), FLinearColor(0.0f, 0.0f, 0.0f, Alpha));
	Item.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Item);
}

void ADecoyHUD::Key(const FString& Name, const FString& What, float X, float Y, float Alpha)
{
	Write(Name, X, Y, Font(TEXT("Bold"), 22.0f, 60), Fade(Bone, Alpha));
	Write(What, X + 250.0f, Y, Font(TEXT("Regular"), 22.0f), Fade(Dim, Alpha));
}

void ADecoyHUD::NotifyHitMarker(bool bKill)
{
	HitMarkerTime = GetWorld()->GetRealTimeSeconds();
	bHitMarkerKill = bKill;
}

void ADecoyHUD::AddMessage(const FString& Text)
{
	Messages.Emplace(Text, GetWorld()->GetRealTimeSeconds());
	if (Messages.Num() > 4)
	{
		Messages.RemoveAt(0);
	}
}

void ADecoyHUD::DrawHUD()
{
	Super::DrawHUD();

	const ADecoyRound* Round = ADecoyRound::Get(this);
	if (!Canvas || !Round || !FSlateApplication::IsInitialized())
	{
		return;
	}
	if (!Face)
	{
		Face = NewObject<UFont>(this);
		Face->FontCacheType = EFontCacheType::Runtime;
		Face->GetMutableInternalCompositeFont() = *FCoreStyle::GetDefaultFont();
	}
	S = Canvas->ClipY / 1080.0f;
	W = Canvas->ClipX / S;
	H = 1080.0f;

	const float T = GetWorld()->GetRealTimeSeconds() - Round->GetPhaseStartTime();
	const ADecoyPlayerCharacter* Player = Cast<ADecoyPlayerCharacter>(GetOwningPawn());
	switch (Round->GetPhase())
	{
	case EDecoyPhase::Title:		DrawTitle(*Round, T); break;
	case EDecoyPhase::HowToPlay:	DrawHowTo(T); break;
	case EDecoyPhase::Playing:
		if (Player)
		{
			DrawPlay(*Round, *Player);
		}
		Shade(1.0f - Ramp(T, 0.1f, 0.9f));
		break;
	default:						DrawEnd(*Round, T); break;
	}
}

void ADecoyHUD::DrawTitle(const ADecoyRound& Round, float T)
{
	// letterbox
	Box(0.0f, 0.0f, W, 92.0f, FLinearColor::Black);
	Box(0.0f, H - 92.0f, W, 92.0f, FLinearColor::Black);

	const float X = 150.0f;
	Write(TEXT("DECOY"), X - 8.0f, 560.0f, Font(TEXT("Bold"), 168.0f, 120), Fade(Bone, Ramp(T, 0.6f, 1.6f)));
	Box(X, 772.0f, 430.0f * Ramp(T, 1.4f, 1.2f), 3.0f, Blood);
	Write(TEXT("HORDE PROTOCOL"), X, 790.0f, Font(TEXT("Light"), 40.0f, 520), Fade(Bone, Ramp(T, 1.8f, 1.2f)));

	const float Pulse = 0.65f + 0.35f * FMath::Sin(T * 2.2f);
	Write(TEXT("ENTER   START"), X, 896.0f, Font(TEXT("Bold"), 22.0f, 220), Fade(Bone, Ramp(T, 2.4f, 0.8f) * Pulse));
	Write(TEXT("ESC   QUIT"), X + 330.0f, 896.0f, Font(TEXT("Regular"), 22.0f, 220), Fade(Dim, Ramp(T, 2.4f, 0.8f)));
	Shade(1.0f - Ramp(T, 0.0f, 1.8f));
}

void ADecoyHUD::DrawHowTo(float T)
{
	Shade(0.78f * Ramp(T, 0.0f, 0.4f));
	const float A = Ramp(T, 0.1f, 0.5f);
	const float X = 150.0f;
	Write(TEXT("HOW TO STAY ALIVE"), X, 130.0f, Font(TEXT("Bold"), 54.0f, 90), Fade(Bone, A));
	Box(X, 212.0f, 430.0f * A, 3.0f, Blood);

	const TCHAR* Keys[][2] = {
		{ TEXT("W A S D"), TEXT("Move") },
		{ TEXT("MOUSE"), TEXT("Look") },
		{ TEXT("LEFT CLICK"), TEXT("Fire") },
		{ TEXT("R"), TEXT("Reload") },
		{ TEXT("SHIFT"), TEXT("Sprint. Loud") },
		{ TEXT("C"), TEXT("Crouch. Quiet") },
		{ TEXT("1  2  3  4"), TEXT("Your guns. Or the wheel") },
		{ TEXT("E"), TEXT("Use: car alarm, generator") },
		{ TEXT("H"), TEXT("Show what they smell and hear") },
		{ TEXT("ESC"), TEXT("Back to title") } };
	float Y = 268.0f;
	for (const auto& Row : Keys)
	{
		Key(Row[0], Row[1], X, Y, A);
		Y += 50.0f;
	}

	const float X2 = FMath::Max(W * 0.53f, 900.0f);
	const TCHAR* Rules[][2] = {
		{ TEXT("THEY HEAR"), TEXT("Every shot pulls them to where you fired it.") },
		{ TEXT("THEY SEE"), TEXT("10 metres in front of them. Crouching halves it.") },
		{ TEXT("THEY SMELL"), TEXT("Inside 5 metres they know you are there, even from behind.") },
		{ TEXT("AIM HIGH"), TEXT("The head kills at once. The body takes a few.") },
		{ TEXT("THREE ROUNDS"), TEXT("Each is harder, and each has a new gun for you to find.") },
		{ TEXT("BE THE DECOY"), TEXT("You cannot shoot them all. Make noise somewhere else, then go.") } };
	Y = 268.0f;
	for (const auto& Row : Rules)
	{
		Write(Row[0], X2, Y, Font(TEXT("Bold"), 24.0f, 160), Fade(Bone, A));
		Write(Row[1], X2, Y + 34.0f, Font(TEXT("Regular"), 22.0f), Fade(Dim, A));
		Y += 96.0f;
	}

	const float Pulse = 0.65f + 0.35f * FMath::Sin(T * 2.2f);
	Write(TEXT("ENTER   BEGIN"), X, 896.0f, Font(TEXT("Bold"), 22.0f, 220), Fade(Bone, A * Pulse));
}

void ADecoyHUD::DrawPlay(const ADecoyRound& Round, const ADecoyPlayerCharacter& Player)
{
	const double Now = GetWorld()->GetRealTimeSeconds();
	const float Delta = GetWorld()->GetDeltaSeconds();
	const float StageT = Now - Round.GetStageStartTime();
	const float Margin = 72.0f;

	// objective, top left
	const float Slide = (1.0f - Ramp(StageT, 0.2f, 0.7f)) * 30.0f;
	const float In = Ramp(StageT, 0.2f, 0.7f);
	Box(Margin, 64.0f, 3.0f, 62.0f * In, Blood);
	Write(FString::Printf(TEXT("ROUND %d OF 3   %s   %d / 4"), Round.GetLevel(), ADecoyRound::LevelName(Round.GetLevel()), Round.GetStage()), Margin + 18.0f - Slide, 60.0f, Font(TEXT("Bold"), 17.0f, 260), Fade(Dim, In));
	Write(Round.GetObjective().ToString(), Margin + 18.0f - Slide, 86.0f, Font(TEXT("Regular"), 27.0f), Fade(Bone, In));

	// the hint stays for a while, low in the middle
	const float HintAlpha = Ramp(StageT, 1.0f, 0.6f) * (1.0f - Ramp(StageT, 9.0f, 1.0f));
	Write(Round.GetHint().ToString(), W * 0.5f, 862.0f, Font(TEXT("Regular"), 24.0f), Fade(Bone, HintAlpha), 0.5f);

	// the yard gate on its way up
	if (Round.IsYard() && Round.GetStage() == 3)
	{
		const float Open = Round.GetGateProgress();
		Write(FString::Printf(TEXT("GATE  %d %%"), FMath::FloorToInt(Open * 100.0f)), W * 0.5f, 138.0f, Font(TEXT("Bold"), 17.0f, 260), Bone, 0.5f);
		Box(W * 0.5f - 170.0f, 166.0f, 340.0f, 5.0f, FLinearColor(0.02f, 0.02f, 0.02f, 0.65f));
		Box(W * 0.5f - 170.0f, 166.0f, 340.0f * Open, 5.0f, Bone);
	}

	// what E does here
	if (const ADecoyUsable* Thing = Player.GetFocus())
	{
		const FString Text = FString::Printf(TEXT("E    %s"), *Thing->GetPrompt());
		const FSlateFontInfo Info = Font(TEXT("Bold"), 20.0f, 160);
		const float Width = Measure(Text, Info).X + 44.0f;
		Box(W * 0.5f - Width * 0.5f, 646.0f, Width, 46.0f, FLinearColor(0.01f, 0.01f, 0.01f, 0.6f));
		Box(W * 0.5f - Width * 0.5f, 646.0f, 3.0f, 46.0f, Blood);
		Write(Text, W * 0.5f, 654.0f, Info, Bone, 0.5f);
	}

	// what was picked up, newest at the bottom
	Messages.RemoveAll([Now](const TPair<FString, double>& Line) { return Now - Line.Value > 3.4; });
	for (int32 i = 0; i < Messages.Num(); ++i)
	{
		const float Age = Now - Messages[i].Value;
		Write(Messages[i].Key, W - Margin, H - 250.0f - (Messages.Num() - 1 - i) * 32.0f, Font(TEXT("Bold"), 20.0f, 120), Fade(Bone, Ramp(Age, 0.0f, 0.15f) * (1.0f - Ramp(Age, 2.6f, 0.8f))), 1.0f);
	}

	// timer, top centre
	const float Left = Round.GetTimeLeft();
	const int32 Whole = FMath::CeilToInt(Left);
	const bool bLate = Left < 30.0f;
	const float TimerPulse = bLate ? 0.7f + 0.3f * FMath::Cos(Left * UE_TWO_PI) : 1.0f;
	Write(FString::Printf(TEXT("%d:%02d"), Whole / 60, Whole % 60), W * 0.5f, 54.0f, Font(TEXT("Light"), 54.0f, 40), Fade(bLate ? FLinearColor(0.85f, 0.07f, 0.04f) : Bone, TimerPulse), 0.5f);

	// health, bottom left
	const float Life = FMath::Clamp(Player.GetHealth() / 100.0f, 0.0f, 1.0f);
	SmoothHealth = FMath::FInterpTo(SmoothHealth, Life, Delta, 3.0f);
	const float BarY = H - 84.0f;
	const FLinearColor LifeColor = Life > 0.4f ? Bone : FLinearColor(0.85f, 0.07f, 0.04f);
	Write(TEXT("HEALTH"), Margin, BarY - 34.0f, Font(TEXT("Bold"), 17.0f, 260), Dim);
	Write(FString::Printf(TEXT("%d"), FMath::CeilToInt(Player.GetHealth())), Margin + 300.0f, BarY - 46.0f, Font(TEXT("Light"), 34.0f), LifeColor, 1.0f);
	for (int32 i = 0; i < 5; ++i)
	{
		const float Part = 56.0f;
		const float X = Margin + i * 61.0f;
		Box(X, BarY, Part, 7.0f, FLinearColor(0.02f, 0.02f, 0.02f, 0.65f));
		Box(X, BarY, Part * FMath::Clamp(SmoothHealth * 5.0f - i, 0.0f, 1.0f), 7.0f, Fade(Blood, 0.9f));
		Box(X, BarY, Part * FMath::Clamp(Life * 5.0f - i, 0.0f, 1.0f), 7.0f, LifeColor);
	}

	// ammo, bottom right
	if (const ADecoyGun* Gun = Cast<ADecoyGun>(Player.GetCurrentWeapon()))
	{
		const float Right = W - Margin;
		const int32 Rounds = Gun->GetRoundsInMagazine();
		const FString Spare = FString::FromInt(Gun->GetSpareRounds());
		const FSlateFontInfo Small = Font(TEXT("Light"), 34.0f);
		const float Wider = Spare.Len() > 2 ? 20.0f * (Spare.Len() - 2) : 0.0f;
		Write(Spare, Right, BarY - 32.0f, Small, Dim, 1.0f);
		Write(FString::FromInt(Rounds), Right - 74.0f - Wider, BarY - 70.0f, Font(TEXT("Light"), 76.0f), Rounds > 0 ? Bone : FLinearColor(0.85f, 0.07f, 0.04f), 1.0f);
		Box(Right - 62.0f - Wider, BarY - 46.0f, 2.0f, 52.0f, Fade(Blood, 0.9f));
		Write(Gun->IsReloading() ? TEXT("RELOADING") : Gun->GetDisplayName().ToUpper(), Right, BarY - 96.0f, Font(TEXT("Bold"), 17.0f, 260), Dim, 1.0f);
		if (Rounds == 0 && !Gun->IsReloading())
		{
			Write(Gun->GetSpareRounds() > 0 ? TEXT("PRESS R TO RELOAD") : TEXT("EMPTY"), W * 0.5f, 606.0f, Font(TEXT("Bold"), 18.0f, 200), Bone, 0.5f);
		}
	}

	// crosshair opens with movement and spread
	const float CX = W * 0.5f;
	const float CY = H * 0.5f;
	const float Gap = 7.0f + Player.GetAimSpread() * 3.2f;
	const FLinearColor Cross(0.85f, 0.84f, 0.8f, 0.75f);
	Box(CX - 1.0f, CY - 1.0f, 2.0f, 2.0f, Cross);
	Box(CX - Gap - 9.0f, CY - 1.0f, 9.0f, 2.0f, Cross);
	Box(CX + Gap, CY - 1.0f, 9.0f, 2.0f, Cross);
	Box(CX - 1.0f, CY - Gap - 9.0f, 2.0f, 9.0f, Cross);
	Box(CX - 1.0f, CY + Gap, 2.0f, 9.0f, Cross);

	// a short mark when a bullet lands on one of them
	const float MarkT = Now - HitMarkerTime;
	if (MarkT < 0.25f)
	{
		const FLinearColor Mark = Fade(bHitMarkerKill ? FLinearColor(0.9f, 0.06f, 0.03f) : Bone, 1.0f - MarkT / 0.25f);
		for (int32 i = 0; i < 4; ++i)
		{
			const FVector2D Dir((i & 1) ? 1.0 : -1.0, (i & 2) ? 1.0 : -1.0);
			FCanvasLineItem Line((FVector2D(CX, CY) + Dir * 9.0) * S, (FVector2D(CX, CY) + Dir * 17.0) * S);
			Line.SetColor(Mark);
			Line.LineThickness = 2.0f * S;
			Canvas->DrawItem(Line);
		}
	}
}

void ADecoyHUD::DrawEnd(const ADecoyRound& Round, float T)
{
	const bool bCleared = Round.GetPhase() == EDecoyPhase::Cleared;
	const bool bWon = Round.GetPhase() == EDecoyPhase::Won || bCleared;
	Shade((bWon ? 0.72f : 0.8f) * Ramp(T, 0.0f, 1.2f));

	const float X = 150.0f;
	Write(bCleared ? (Round.GetLevel() == 1 ? TEXT("ROUND 1 CLEAR") : TEXT("ROUND 2 CLEAR")) : bWon ? TEXT("YOU GOT OUT") : Round.GetTimeLeft() > 0.0f ? TEXT("YOU DIED") : TEXT("TOO LATE"), X - 6.0f, 400.0f, Font(TEXT("Bold"), 132.0f, 70), Fade(bWon ? Bone : FLinearColor(0.72f, 0.03f, 0.02f), Ramp(T, 0.5f, 1.0f)));
	Box(X, 576.0f, 430.0f * Ramp(T, 1.0f, 0.8f), 3.0f, Blood);
	const float A = Ramp(T, 1.2f, 0.7f);
	Write(Round.GetEndReason(), X, 598.0f, Font(TEXT("Light"), 34.0f), Fade(Bone, A));

	const int32 Time = FMath::RoundToInt(Round.GetRoundTime());
	const TCHAR* Names[] = { TEXT("TIME"), TEXT("KILLS"), TEXT("SHOTS") };
	const FString Values[] = { FString::Printf(TEXT("%d:%02d"), Time / 60, Time % 60), FString::FromInt(Round.GetKills()), FString::FromInt(Round.GetShots()) };
	for (int32 i = 0; i < 3; ++i)
	{
		Write(Names[i], X + i * 190.0f, 690.0f, Font(TEXT("Bold"), 17.0f, 260), Fade(Dim, A));
		Write(Values[i], X + i * 190.0f, 714.0f, Font(TEXT("Light"), 44.0f), Fade(Bone, A));
	}

	const float Pulse = 0.65f + 0.35f * FMath::Sin(T * 2.2f);
	if (bCleared)
	{
		Write(Round.GetLevel() == 1 ? TEXT("Next: the freight yard. Harder. You get the automatic rifle and a fresh bandage, and keep your guns.") : TEXT("Next: the quarantine camp. The hardest one. You get the Storm machine gun and a fresh bandage, and keep your guns."), X, 800.0f, Font(TEXT("Regular"), 24.0f), Fade(Dim, A));
	}
	Write(bCleared ? TEXT("ENTER   CONTINUE") : bWon ? TEXT("ENTER   PLAY AGAIN") : TEXT("ENTER   RETRY"), X, 896.0f, Font(TEXT("Bold"), 22.0f, 220), Fade(Bone, Ramp(T, 1.6f, 0.6f) * Pulse));
	Write(TEXT("ESC   TITLE"), X + 400.0f, 896.0f, Font(TEXT("Regular"), 22.0f, 220), Fade(Dim, Ramp(T, 1.6f, 0.6f)));
}
