#include "LakeScene.h"
#include "LakeSound.h"
#include "LakeRegion.h"
#include "LakeStory.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"

void ALakeScene::Arm(const TCHAR* Name)
{
    if(!Paddle)
    {
        Paddle=Piece(Name,Me->GetEye(),FTransform(FRotator(62,-18,0),FVector(48,26,-34)));Paddle->SetCastShadow(false);
    }
    Paddle->SetStaticMesh(LakeKit(Name));Paddle->SetWorldScale3D(FVector(FString(Name)==TEXT("Knife")?1.4f:1));Paddle->SetVisibility(true);Armed=Name;Strength=1;Floored=0;Swing=0;
    Parries=FString(Name)==TEXT("Knife")?TEXT("He knocks your arm aside"):TEXT("He turns it aside");
}
void ALakeScene::Disarm(){if(Paddle)Paddle->SetVisibility(false);Gauge=0;Bar=-1;if(Floored>0){Me->bSeated=false;Down=0;Floored=0;}}

bool ALakeScene::Brawl(const FHands& H,TArray<FLakeFoe>& Foes,float Dt,TArray<FLakeFoe>* Friends,int32 AtOnce)
{
    // Whatever lies nearest will do.
    if(!Paddle||!Paddle->IsVisible())Arm(TEXT("Club"));
    const FVector Mine=Me->GetActorLocation();
    if(Floored>0&&(Floored-=Dt)<=0){Me->bSeated=false;Down=0;}
    Strength=FMath::Min(1.f,Strength+.025f*Dt);GaugeName=TEXT("Strength");Gauge=FMath::Max(Strength,.01f);
    // The one he is looking at is the one he strikes.
    int32 Aim=-1,OnMe=0,Left=0;float Best=1e9;
    for(int32 I=0;I<Foes.Num();++I)
    {
        const FLakeFoe& G=Foes[I];if(G.bOut)continue;
        ++Left;OnMe+=G.bOnMe;const FVector To=Who(*G.Name)->Feet()-Mine;const float S=To.Size2D()+4*FMath::Abs(FMath::FindDeltaAngleDegrees(Me->GetControlRotation().Yaw,To.Rotation().Yaw));if(S<Best){Best=S;Aim=I;}
    }
    float Far=1e9;bool bFacing=false;const bool bStrikes=Strikes(Floored>0?FHands():H,Aim>=0?Who(*Foes[Aim].Name)->Feet():Mine+FVector(9999,0,0),Far,bFacing,Dt)&&Floored<=0;
    if(Paddle&&Armed==TEXT("Knife"))
    {
        // A knife goes straight in and back.
        const float S=Swing>0?FMath::Sin(PI*Swing/.5f):0;Paddle->SetRelativeLocationAndRotation(H.bGuard?FVector(40,5,-10):FVector(38+30*S,17-9*S,-17+5*S),H.bGuard?FRotator(35,-70,20):FRotator(14-12*S,-34+30*S,0));
    }
    if(Aim>=0&&Far<700)Prompt=TEXT("Left mouse   Strike     Hold right mouse   Guard");
    const auto Falls=[&](FLakeFoe& G)
    {
        G.bOut=true;G.bOnMe=false;G.Gone=0;FLakePerson& P=*Who(*G.Name);P.Way.Reset();P.Act(TEXT("Idle"));const bool bRuns=G.Runs.X<1e8;
        if(!bRuns){if(P.Moves.Contains(TEXT("Fall")))P.Act(TEXT("Fall"),false);else if(P.Moves.Contains(TEXT("Kneel"))){P.Act(TEXT("Kneel"));P.Stand(P.Feet()-FVector(0,0,Knees),P.Yaw());}}
        UE_LOG(LogTemp,Display,TEXT("NIGHT %s %s after %.0f s"),*G.Name,bRuns?TEXT("runs"):TEXT("goes down"),In);
    };
    const auto Come=[&](FLakePerson& P,const FVector& To,float Reach,bool bRun)
    {
        // Straight at him over open ground, and by the walking map when that is any distance.
        const float D=FVector::Dist2D(P.Feet(),To);if(D<Reach)return true;
        if(D>450)Walks(P,Metres(To),bRun?390:200,Dt,bRun);else P.Go(To,bRun?380:190,Dt,Reach,bRun);
        return false;
    };
    if(Friends)for(FLakeFoe& B:*Friends)
    {
        FLakePerson& P=*Who(*B.Name);
        if(B.Foe<0||Foes[B.Foe].bOut)
        {
            B.Foe=-1;B.Phase=1;float Close=1e9;
            for(int32 K=0;K<Foes.Num();++K)if(!Foes[K].bOut){float D=FVector::Dist2D(Who(*Foes[K].Name)->Feet(),P.Feet());for(const FLakeFoe& O:*Friends)if(&O!=&B&&O.Foe==K)D+=700;if(D<Close){Close=D;B.Foe=K;}}
        }
        if(B.Foe<0){P.Act(TEXT("Idle"));continue;}
        FLakeFoe& G=Foes[B.Foe];FLakePerson& Q=*Who(*G.Name);const float D=FVector::Dist2D(Q.Feet(),P.Feet());B.Beat-=Dt;
        if(B.Phase==1){if(Come(P,Q.Feet(),155,D>320)){P.Face(Q.Feet(),Dt);if(B.Beat<=0){B.Phase=2;B.Beat=.5f;P.Act(TEXT("Punch"),false);}else P.Act(TEXT("Idle"));}}
        else if(B.Phase==2)
        {
            P.Face(Q.Feet(),Dt);
            if(B.Beat<=0){B.Phase=3;B.Beat=FMath::FRandRange(1.3f,2.2f);if(D<260&&FMath::FRand()<.3f){--G.His;G.Phase=1;G.Beat=.8f;Q.Act(TEXT("Idle"));if(G.His>0)Q.Act(TEXT("Hit"),false);else Falls(G);}}
        }
        else if(B.Beat<=0){B.Phase=1;B.Beat=.2f;P.Act(TEXT("Idle"));}
    }
    for(int32 I=0;I<Foes.Num();++I)
    {
        FLakeFoe& G=Foes[I];FLakePerson& P=*Who(*G.Name);
        if(G.bOut)
        {
            if(G.Runs.X<1e8&&P.Shown()){G.Gone+=Dt;if(Walks(P,G.Runs,430,Dt,true)||G.Gone>9)P.Hide(true);}
            continue;
        }
        const FVector Feet=P.Feet();const float ToMe=FVector::Dist2D(Feet,Mine);
        const bool bPairs=Friends&&Friends->Num()>0;
        if(!G.bOnMe&&OnMe<AtOnce&&Floored<=0&&(!bPairs||ToMe<460)&&G.Phase==1){G.bOnMe=true;++OnMe;}
        if(G.bOnMe&&((bPairs&&ToMe>700)||Floored>0)){G.bOnMe=false;--OnMe;}
        int32 Foe=-1;if(!G.bOnMe&&bPairs){float Close=1e9;for(int32 K=0;K<Friends->Num();++K)if(const float D=FVector::Dist2D(Who(*(*Friends)[K].Name)->Feet(),Feet)+((*Friends)[K].Foe==I?-400:0);D<Close){Close=D;Foe=K;}}
        const FVector To=G.bOnMe||Foe<0?Mine:Who(*(*Friends)[Foe].Name)->Feet();const float Gap0=FVector::Dist2D(Feet,To);G.Beat-=Dt;
        if(G.Phase==1)
        {
            // Those whose turn it is not stand round and wait.
            if(!G.bOnMe&&Foe<0){if(Gap0>420)Come(P,To,400,true);else{P.Act(TEXT("Idle"));P.Face(To,Dt);}continue;}
            if(Come(P,To,G.bOnMe?205:155,Gap0>320)){P.Face(To,Dt);if(G.Beat<=0){G.Phase=2;G.Beat=.5f;P.Act(TEXT("Idle"));P.Act(TEXT("Punch"),false);}else P.Act(TEXT("Idle"));}
        }
        else if(G.Phase==2)
        {
            P.Face(To,Dt);
            if(G.Beat<=0)
            {
                G.Phase=3;G.Beat=1.3f;const bool bSeen=FMath::Abs(FMath::FindDeltaAngleDegrees(Me->GetControlRotation().Yaw,(Feet-Mine).Rotation().Yaw))<45;
                if(!G.bOnMe){if(Foe>=0){FLakeFoe& B=(*Friends)[Foe];if(Gap0<260&&B.Phase!=2&&FMath::FRand()<.3f){FLakePerson& Q=*Who(*B.Name);B.Phase=3;B.Beat=.9f;Q.Act(TEXT("Idle"));Q.Act(TEXT("Hit"),false);}}}
                else if(H.bGuard&&bSeen&&Floored<=0){G.Beat=1.8f;LakeHear(this,TEXT("Clack"));Hint=TEXT("Now, while he is open");HintLeft=1.4f;}
                else if(ToMe<275){++Blows0;Strength-=.24f;Dark=.7f;UE_LOG(LogTemp,Display,TEXT("NIGHT the player is struck, %.2f left"),Strength);}
            }
        }
        else if(G.Beat<=0){G.Phase=1;G.Beat=FMath::FRandRange(.5f,1.2f);P.Act(TEXT("Idle"));}
        if(I==Aim&&bStrikes&&Far<295&&bFacing)
        {
            if(G.Phase==3||!G.bOnMe)
            {
                --G.His;++Landed;G.Phase=1;G.Beat=.6f;if(!G.bOnMe){G.bOnMe=true;++OnMe;}P.Act(TEXT("Idle"));if(G.His>0)P.Act(TEXT("Hit"),false);else Falls(G);
            }
            else{Hint=Parries;HintLeft=1.2f;}
        }
    }
    // Nobody stands inside anybody.
    TArray<FLakePerson*> All;if(Friends)for(FLakeFoe& B:*Friends)All.Add(Who(*B.Name));const int32 Ours=All.Num();for(FLakeFoe& G:Foes)if(!G.bOut)All.Add(Who(*G.Name));
    for(int32 K=0;K<All.Num();++K)
    {
        const FVector At=All[K]->Feet();FVector Push=FVector::ZeroVector;
        const auto From=[&](const FVector& Q,float Room){const FVector D=(At-Q).GetSafeNormal2D();const float Close=FVector::Dist2D(At,Q);if(Close<Room)Push+=(D.IsNearlyZero()?FVector(1,0,0):D)*(Room-Close);};
        From(Mine,K<Ours?85:105);for(FLakePerson* Q:All)if(Q!=All[K])From(Q->Feet(),75);
        if(!Push.IsNearlyZero())if(const FVector To=At+Push*FMath::Min(1.f,Dt*9);Paths.Open(Metres(To+Push.GetSafeNormal2D()*20)))All[K]->Actor->SetActorLocation(To);
    }
    if(Aim>=0&&!Foes[Aim].bOut&&Far<420){Bar=float(Foes[Aim].His)/Foes[Aim].Whole;BarLow=BarHigh=0;}
    if(Strength<=0)
    {
        ++Downs;Strength=.75f;Floored=3;Me->bSeated=true;Down=62;Dark=.96f;Hint=TEXT("You are on your knees. Get up");HintLeft=3;UE_LOG(LogTemp,Display,TEXT("NIGHT the player is knocked down"));
        for(FLakeFoe& G:Foes)G.bOnMe=false;
    }
    if(!Left&&Floored>0){Floored=0;Me->bSeated=false;Down=0;}
    return !Left;
}
void ALakeScene::Boxes(FHands& H,const TArray<FLakeFoe>& Foes)
{
    const FLakeFoe* Aim=nullptr;float Near0=1e9;
    for(const FLakeFoe& G:Foes)if(!G.bOut)if(const float D=FVector::Dist2D(Who(*G.Name)->Feet(),Here)-(G.bOnMe?300:0);D<Near0){Near0=D;Aim=&G;}
    if(!Aim)return;
    const FVector At=Who(*Aim->Name)->Feet();Gaze=At+FVector(0,0,125);const float D=FVector::Dist2D(At,Here);if(D>235&&Floored<=0)Me->AddMovementInput((At-Here).GetSafeNormal2D());
    H.bGuard=Aim->Phase==2;H.bStrike=!H.bGuard&&D<285&&(Aim->Phase==3||!Aim->bOnMe)&&Beats();
}
bool ALakeScene::Noticed(const TArray<FLakePerson*>& By,float Range,float Half,float Dt,float Slow)
{
    float Most=0;const float Speed=Me->GetVelocity().Size2D(),Loud=Speed>330?1.6f:Speed>30?1:.7f;
    for(const FLakePerson* P:By)
    {
        if(!P||!P->Shown())continue;
        const FVector Eyes=P->Feet()+FVector(0,0,158);Most=FMath::Max(Most,Sees(Eyes,P->Yaw(),Here,Range,Half)*Loud);
        // Running feet are heard from behind as well.
        if(Speed>330&&FVector::Dist2D(P->Feet(),Here)<520)Most=FMath::Max(Most,.8f);
    }
    Notice=FMath::Clamp(Notice+(Most>0?Most*Dt/Slow:-.22f*Dt),0.f,1.f);GaugeName=TEXT("Noticed");Gauge=Notice;return Notice>=1;
}
