#pragma once

#include "CoreMinimal.h"
#include "Chaos/PBDSpringConstraints.h"

// A narrow, cross-braced cloth panel driving the two sides of the tunic.
// Simulate in the translating resident frame (+X forward, +Y right), in cm.
// The animation supplies local belt motion, locomotion speed and yaw rate.
struct FStreetCloth
{
private:
    using FPoint = Chaos::Softs::FSolverVec3;
    static constexpr int32 Width = 3;
    static constexpr int32 Count = 4 * Width;
    int32 Iterations = 4;
    static constexpr double Interval = 1.0 / 120.0;
    static constexpr float Dt = static_cast<float>(Interval);

    Chaos::Softs::FSolverParticles Cloth;
    TUniquePtr<Chaos::Softs::FPBDSpringConstraints> Seams;
    FVector2D LastWaist = FVector2D::ZeroVector;
    FVector2D PreviousHem = FVector2D::ZeroVector;
    FVector2D Hem = FVector2D::ZeroVector;
    double LastSpeed = 0., LastTurn = 0., Remainder = 0.;
    float SolvedSpeed = 0.f, SolvedTurn = 0.f;
    bool bStarted = false;

    static FPoint Rest(int32 I, const FVector2D& Waist)
    {
        const int32 Row = I / Width;
        return FPoint(float(Waist.X), float(Waist.Y) + (I % Width - 1) * (13.f + Row), -17.f * Row);
    }

    void Reset(const FVector2D& Waist, double Speed, double Turn)
    {
        for (int32 I = 0; I < Count; ++I)
        {
            Cloth.P(I) = Cloth.X(I) = Rest(I, Waist);
            Cloth.V(I) = Cloth.Acceleration(I) = FPoint(0.f, 0.f, 0.f);
            Cloth.M(I) = I < Width ? 0.f : 1.f;
            // Both mass arrays are used by Chaos, including the packed SIMD solver.
            Cloth.PAndInvM(I).InvM = Cloth.InvM(I) = Cloth.M(I);
        }
        LastWaist = Waist;
        LastSpeed = Speed;
        LastTurn = Turn;
        SolvedSpeed = float(Speed);
        SolvedTurn = float(Turn);
        Remainder = 0.;
        PreviousHem = Hem = FVector2D::ZeroVector;
    }

    void Advance(const FVector2D& Waist, float Speed, float Turn)
    {
        const float Accel = FMath::Clamp((Speed - SolvedSpeed) / Dt, -720.f, 720.f);
        const float YawAccel = FMath::Clamp((Turn - SolvedTurn) / Dt, -16.f, 16.f);
        SolvedSpeed = Speed;
        SolvedTurn = Turn;
        for (int32 I = 0; I < Count; ++I)
        {
            const FPoint Anchor = Rest(I, Waist);
            if (I < Width)
            {
                Cloth.P(I) = Anchor;
                continue;
            }
            const FPoint& X = Cloth.X(I);
            const float Y = X.Y - float(Waist.Y);
            const float HeightFraction = float(I / Width) / 3.f;
            // Gravity, local frame inertia, air resistance and fabric drape
            // toward the body. A turn pulls opposite sides in opposite ways.
            const float Air = (Speed - Turn * Y) * (.39f + .28f * HeightFraction);
            const FPoint Force(72.f * (Anchor.X - X.X) - .46f * Accel + .51f * YawAccel * Y - Air,
                               75.f * (Anchor.Y - X.Y) - .21f * Speed * Turn, -980.f);
            Cloth.P(I) = X + (Cloth.V(I) * .937f + Force * Dt) * Dt;
        }
        for (int32 It = 0; It < Iterations; ++It)
        {
            Seams->Apply(Cloth, Dt);
        }
        for (int32 I = 0; I < Count; ++I)
        {
            Cloth.V(I) = (Cloth.P(I) - Cloth.X(I)) * (1.f / Dt);
            Cloth.X(I) = Cloth.P(I);
        }
        // Soften the outermost folds with the centre seam, then limit the
        // rendered motion around the knee without feeding clamps into Chaos.
        const auto Edge = [&](int32 I)
        {
            const double X = .8 * Cloth.X(I).X + .2 * Cloth.X(Count - 2).X - Waist.X;
            return FMath::Clamp(X * .76, -5., 5.);
        };
        PreviousHem = Hem;
        Hem = FVector2D(Edge(Count - Width), Edge(Count - 1));
    }

public:
    FStreetCloth()
    {
        Cloth.AddParticles(Count);
        Reset(FVector2D::ZeroVector, 0., 0.);
        TArray<Chaos::TVector<int32, 2>> Edges;
        for (int32 I = Width; I < Count; ++I)
        {
            Edges.Emplace(I - Width, I);
            if (I % Width != 0)
            {
                Edges.Emplace(I - 1, I);
                Edges.Emplace(I - Width - 1, I);
                Edges.Emplace(I - Width, I - 1);
            }
            if (I >= Width * 2) Edges.Emplace(I - 2 * Width, I);
        }
        Seams = MakeUnique<Chaos::Softs::FPBDSpringConstraints>(
            Cloth, 0, Count, Edges, TConstArrayView<float>(),
            Chaos::Softs::FSolverVec2(.985f, .985f));
        Seams->ApplyProperties(Dt, Iterations);
    }

    FVector2D Tick(double Step, FVector2D WaistOffsetCm, double ForwardSpeedCmPerSec, double TurnRadPerSec, int32 Tier)
    {
        // The base cut and walk folds remain in the cloth shader at every tier.
        // Reset the solver when restoring physics so the hem doesn't jump.
        if (Tier <= 0)
        {
            bStarted = false;
            return FVector2D::ZeroVector;
        }
        const int32 DesiredIterations = Tier >= 2 ? 7 : 4;
        if (DesiredIterations != Iterations)
        {
            Iterations = DesiredIterations;
            Seams->ApplyProperties(Dt, Iterations);
        }
        if (!FMath::IsFinite(Step) || WaistOffsetCm.ContainsNaN() ||
            !FMath::IsFinite(ForwardSpeedCmPerSec) || !FMath::IsFinite(TurnRadPerSec))
        {
            bStarted = false;
            return FVector2D::ZeroVector;
        }
        const double Speed = FMath::Clamp(ForwardSpeedCmPerSec, -700., 700.);
        const double Turn = FMath::Clamp(TurnRadPerSec, -6., 6.);
        // Don't drag cloth across camera cuts, teleports, long sleeps or LOD changes.
        if (!bStarted || Step > .15 || (WaistOffsetCm - LastWaist).SizeSquared() > 625.)
        {
            Reset(WaistOffsetCm, Speed, Turn);
            bStarted = true;
        }
        if (Step > 0. && Step <= .15)
        {
            Remainder += Step;
            while (Remainder >= Interval)
            {
                Remainder -= Interval;
                const double Alpha = FMath::Clamp(1. - Remainder / Step, 0., 1.);
                Advance(LastWaist + (WaistOffsetCm - LastWaist) * Alpha,
                        float(FMath::Lerp(LastSpeed, Speed, Alpha)), float(FMath::Lerp(LastTurn, Turn, Alpha)));
            }
            LastWaist = WaistOffsetCm;
            LastSpeed = Speed;
            LastTurn = Turn;
        }
        return PreviousHem + (Hem - PreviousHem) * (Remainder / Interval);
    }
};
