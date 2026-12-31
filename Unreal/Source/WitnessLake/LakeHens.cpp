#include "LakeHens.h"
#include "LakeMission.h"
#include "LakeSound.h"
#include "Townsfolk.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
    // The same numbers as in Tools/hen_kit.py: where the legs and the neck are set on.
    const FVector Hip(0,0,15),Side(0,4,0),Neck(8.8f,0,23.8f);
    const TCHAR* const Sorts[]={TEXT("Hen"),TEXT("GreyHen"),TEXT("Cock")};
    const TCHAR* const Names[]={TEXT("Body"),TEXT("Neck"),TEXT("Leg")};
    constexpr int32 Each=UE_ARRAY_COUNT(Names),Chick=UE_ARRAY_COUNT(Sorts);
    constexpr float Near=6500,Dawn=5.6f,Dusk=18.3f;
}
void FLakeHens::Read(UWorld& World)
{
    FString Text;TSharedPtr<FJsonValue> All;Tries=0;FString Folder=FPaths::ProjectContentDir()/TEXT("Town");FParse::Value(FCommandLine::Get(),TEXT("LakeTownData="),Folder);
    if(!FFileHelper::LoadFileToString(Text,*(Folder/TEXT("hens.json")))||!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),All)){UE_LOG(LogTemp,Error,TEXT("TOWN the hens are not in this build"));return;}
    AActor* Of=World.SpawnActor<AActor>();USceneComponent* Root=NewObject<USceneComponent>(Of);Root->SetMobility(EComponentMobility::Movable);Of->SetRootComponent(Root);Root->RegisterComponent();
    const auto Add=[&](const FString& Name)
    {
        UInstancedStaticMeshComponent* C=NewObject<UInstancedStaticMeshComponent>(Of);C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(LakeKit(*Name));C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->bAffectDistanceFieldLighting=false;C->bAffectDynamicIndirectLighting=false;C->SetCullDistances(9000,11000);C->SetupAttachment(Root);C->RegisterComponent();C->SetVisibility(false);Parts.Add(C);
    };
    for(const TCHAR* Sort:Sorts)for(const TCHAR* Part:Names)Add(FString(Sort)+Part);
    Add(TEXT("Chick"));
    int32 Many[UE_ARRAY_COUNT(Sorts)+1]={};FRandomStream R(4117);
    for(const auto& V:All->AsArray())
    {
        const auto& O=V->AsObject();FYard& Y=Yards.AddDefaulted_GetRef();
        for(const auto& Q:O->GetArrayField(TEXT("at"))){const auto& P=Q->AsArray();Y.At.Add(FVector(P[0]->AsNumber(),P[1]->AsNumber(),P[2]->AsNumber()));Y.Middle+=Y.At.Last();}
        Y.Middle/=Y.At.Num();for(const auto& Q:O->GetArrayField(TEXT("to"))){TArray<int32>& N=Y.Next.AddDefaulted_GetRef();for(const auto& P:Q->AsArray())N.Add(int32(P->AsNumber()));}
        Y.First=Is.Num();Y.Voice=R.FRandRange(1,6);const int32 Cocks=O->GetIntegerField(TEXT("cock")),Hens=O->GetIntegerField(TEXT("hens")),Chicks=O->GetIntegerField(TEXT("chicks"));Y.Many=Cocks+Hens+Chicks;
        for(int32 I=0;I<Y.Many;++I)
        {
            FBird& B=Is.AddDefaulted_GetRef();B.Kind=I<Cocks?2:I<Cocks+Hens?(R.FRand()<.36f?1:0):Chick;B.Id=Many[B.Kind]++;B.Size=B.Kind==Chick?R.FRandRange(.9f,1.15f):B.Kind==2?R.FRandRange(1.12f,1.2f):R.FRandRange(.94f,1.06f);
            // The chicks go after the last of the hens.
            B.Lead=B.Kind==Chick?Y.First+Cocks+Hens-1:-1;B.At=B.To=B.Kind==Chick?Is[B.Lead].At:R.RandHelper(Y.At.Num());B.Yaw=R.FRandRange(0,360);B.Rhythm=R.FRandRange(0,2*PI);B.Wait=R.FRandRange(0,4);
        }
    }
    for(int32 K=0;K<=Chick;++K)for(int32 P=0;P<(K==Chick?1:Each);++P){TArray<FTransform> T;T.Init(FTransform(FQuat::Identity,FVector(0,0,-100000)),Many[K]*(P==2?2:1));if(T.Num())Parts[K*Each+P]->AddInstances(T,false,true);}
    UE_LOG(LogTemp,Display,TEXT("TOWN %d hens, %d cocks and %d chicks in %d yards"),Many[0]+Many[1],Many[2],Many[Chick],Yards.Num());
}
void FLakeHens::Pose(FBird& B)
{
    const FTransform World(FRotator(0,B.Yaw,0),B.Pos,FVector(B.Size));const int32 P=B.Kind*Each;
    const auto Put=[&](int32 Part,int32 Id,const FTransform& T){Parts[P+Part]->UpdateInstanceTransform(Id,T,true,false,true);Moved.Add(P+Part);};
    if(B.Kind==Chick){const float Hop=FMath::Abs(FMath::Sin(B.Step))*FMath::Min(1.f,B.Pace/20);Put(0,B.Id,FTransform(FRotator(B.Nod,0,7*FMath::Sin(B.Step)*FMath::Min(1.f,B.Pace/20)),FVector(0,0,.9f*Hop))*World);return;}
    const float Going=FMath::Min(1.f,B.Pace/16),Sway=(B.Pace>90?36:25)*Going;
    const FVector Up(0,0,-B.Down-1.1f*Going*FMath::Abs(FMath::Sin(B.Step)));const FTransform Body=FTransform(-Hip)*FTransform(FRotator(B.Tilt,2.5f*Going*FMath::Sin(B.Step),0),Hip+Up);
    Put(0,B.Id,Body*World);
    // The head stays where it is while the body comes after it, and then goes on ahead.
    const float Bob=Going*FMath::Sin(2*B.Step+.8f);Put(1,B.Id,FTransform(FRotator(B.Nod+5*Bob,B.Turn,0),Neck+FVector(1.5f*Bob,0,0))*Body*World);
    for(int32 S=0;S<2;++S)
    {
        const float A=B.Step+S*PI,Kick=B.Does==EDo::Scratches&&(int32(B.Bend)&1)==S?1.f:0.f,Lift=FMath::Max(Going*FMath::Max(0.f,FMath::Cos(A)),Kick*FMath::Max(0.f,FMath::Sin(2*PI*FMath::Frac(B.Bend))));
        const float Swing=Sway*FMath::Sin(A)+Kick*30*FMath::Cos(2*PI*FMath::Frac(B.Bend));
        Put(2,B.Id*2+S,FTransform(FRotator(Swing,0,0),Hip+(S?Side:-Side)+FVector(0,0,-FMath::Min(B.Down,3.f)),FVector(1,1,(1-.24f*Lift)*(1-FMath::Clamp(B.Down/15,0.f,.8f))))*World);
    }
}
void FLakeHens::Think(UWorld& World,const FYard& Y,FBird& B,const FVector& Eye)
{
    // What it does next, mostly what hens do: look for food.
    const float R=FMath::FRand();const TArray<int32>& Next=Y.Next[B.At];
    if(R<.40f&&Next.Num())
    {
        // Not onto a square that another has.
        for(int32 Try=0;Try<4;++Try){const int32 To=Next[FMath::RandHelper(Next.Num())];bool bFree=true;for(int32 I=Y.First;I<Y.First+Y.Many;++I)bFree&=Is[I].Kind==Chick||&Is[I]==&B||(Is[I].To!=To&&FVector::Dist2D(Is[I].Pos,Y.At[To])>45);if(!bFree)continue;B.To=To;B.Does=EDo::Goes;B.Wait=20;return;}
    }
    if(R<.74f){B.Does=EDo::Pecks;B.Wait=FMath::FRandRange(1.4f,4.5f);}
    else if(R<.84f&&B.Kind!=Chick){B.Does=EDo::Scratches;B.Bend=0;B.Wait=FMath::FRandRange(1.f,1.9f);}
    else if(R<.87f&&B.Kind==2&&FVector::Dist2D(Eye,B.Pos)<4200){B.Does=EDo::Crows;B.Wait=2.7f;LakeHear(&World,TEXT("Rooster"),B.Pos+FVector(0,0,40),.8f);}
    else if(R<.90f&&B.Kind<2){B.Does=EDo::Rests;B.Wait=FMath::FRandRange(9.f,25.f);}
    else{B.Does=EDo::Looks;B.Wait=FMath::FRandRange(.8f,3.f);}
}
void FLakeHens::Move(UWorld& World,const FYard& Y,FBird& B,const FVector& Eye,float Dt)
{
    const FVector From=B.Pos-Eye;const double Close=From.Size2D();const bool bShy=Close<190&&FMath::Abs(From.Z+80)<220;
    if(bShy&&B.Does!=EDo::Flees&&B.Lead<0)
    {
        // Of the squares it can reach, the one farthest from him.
        double Best=-1e9;for(const int32 N:Y.Next[B.At]){const FVector To=Y.At[N]-B.Pos;const double S=FVector::Dist2D(Y.At[N],Eye)-FVector::Dist2D(Y.At[N],B.Pos)*.2+70*(To.GetSafeNormal2D()|From.GetSafeNormal2D());if(S>Best){Best=S;B.To=N;}}
        if(Best>-1e8){if(FMath::FRand()<.4f)LakeHear(&World,TEXT("Squawk"),B.Pos+FVector(0,0,30),.55f);B.Does=EDo::Flees;B.Wait=4;}
    }
    FVector Goal=Y.At[B.To];if(B.Lead>=0)
    {
        const FBird& H=Is[B.Lead];const float A=B.Rhythm+.35f*FMath::Sin(Clock*.21f+B.Rhythm*3);Goal=H.Pos+FVector(FMath::Cos(A),FMath::Sin(A),0)*(24+11*FMath::Sin(B.Rhythm*5));B.At=H.At;
        const double Off=FVector::Dist2D(Goal,B.Pos);if(Off>(B.Does==EDo::Goes?5:22)){B.Does=EDo::Goes;B.Wait=2;}else if(B.Does==EDo::Goes)B.Wait=0;
    }
    const FVector Gap=Goal-B.Pos;const double Off=Gap.Size2D();const bool bGoes=B.Does==EDo::Goes||B.Does==EDo::Flees;float Want=0;
    if(bGoes)
    {
        if(Off<4){B.At=B.Lead>=0?B.At:B.To;B.Wait=0;}
        const float Heading=FMath::RadiansToDegrees(FMath::Atan2(Gap.Y,Gap.X)),Turn=FMath::FindDeltaAngleDegrees(B.Yaw,Heading),Most=(B.Does==EDo::Flees?620:B.Lead>=0?420:240)*Dt;if(Off>1)B.Yaw+=FMath::Clamp(Turn,-Most,Most);
        Want=(B.Does==EDo::Flees?210:B.Lead>=0?FMath::Clamp(float(Off)*2.2f,14.f,120.f):27+8*FMath::Sin(B.Rhythm*7))*FMath::Clamp(1.2f-FMath::Abs(Turn)/60,0.f,1.f);if(Off<20&&B.Does==EDo::Goes)Want=FMath::Min(Want,8+float(Off)*1.4f);
    }
    // It lets another go by, and then thinks of something else.
    if(B.Does==EDo::Goes&&B.Lead<0)for(int32 I=Y.First;I<Y.First+Y.Many;++I)
    {
        const FBird& O=Is[I];if(&O==&B||O.Kind==Chick)continue;const FVector2D Way(O.Pos-B.Pos);const double D=Way.Size();
        if(D<48&&(Way|FVector2D(Gap))>.35*D*Off&&(O.Pace<5||&O<&B)){Want=0;B.Wait=FMath::Min(B.Wait,FMath::Max(.05f,1.2f*FMath::Frac(B.Rhythm*3)));break;}
    }
    B.Pace=FMath::FInterpTo(B.Pace,Want,Dt,B.Does==EDo::Flees?9:6);
    if(B.Pace>1.5f&&Off>.5)
    {
        const FVector Step=(B.Lead>=0||FMath::Abs(FMath::FindDeltaAngleDegrees(B.Yaw,FMath::RadiansToDegrees(FMath::Atan2(Gap.Y,Gap.X))))<25?Gap.GetSafeNormal2D():FRotator(0,B.Yaw,0).Vector())*FMath::Min(double(B.Pace*Dt),Off);
        B.Pos.X+=Step.X;B.Pos.Y+=Step.Y;B.Step+=B.Pace*Dt/((B.Kind==Chick?5.5f:B.Pace>90?34:24)*B.Size)*2*PI;
        FHitResult Hit;if(World.LineTraceSingleByChannel(Hit,B.Pos+FVector(0,0,45),B.Pos-FVector(0,0,60),ECC_Visibility)&&!Hit.bStartPenetrating)B.Pos.Z=FMath::FInterpTo(B.Pos.Z,Hit.ImpactPoint.Z,Dt,16);
    }
    else if(!bGoes)B.Pace=0;
    B.Bend+=Dt*2.7f;
    float Tilt=0,Nod=0,Down=0,Fast=7;const float Beat=FMath::Frac(Clock*1.25f+B.Rhythm);
    switch(B.Does)
    {
    // It bows, strikes two or three times, and lifts its head to look.
    case EDo::Pecks:{const bool bLow=Beat<.72f;const float Hit=FMath::Max(0.f,FMath::Sin(Beat*2*PI/.24f));Tilt=bLow?-26:-9;Nod=bLow?-84-24*Hit:-18;Fast=16;break;}
    case EDo::Scratches:Tilt=-13;Nod=-34;break;
    case EDo::Flees:Tilt=-9;Nod=-22;Fast=12;break;
    case EDo::Crows:{const bool bCries=B.Wait<2.3f&&B.Wait>.5f;Tilt=bCries?19:4;Nod=bCries?20:-4;break;}
    case EDo::Rests:Down=9.5f;Nod=-6;break;
    default:break;
    }
    if(B.Kind==Chick){Nod=B.Does==EDo::Pecks&&Beat<.6f?-34*FMath::Abs(FMath::Sin(Beat*10*PI)):0;Down=0;}
    // It turns its head by jerks.
    if((B.Does==EDo::Looks||B.Does==EDo::Rests)&&FMath::FRand()<Dt*1.5f)B.TurnTo=FMath::FRandRange(-62.f,62.f);else if(B.Does!=EDo::Looks&&B.Does!=EDo::Rests)B.TurnTo=0;
    B.Tilt=FMath::FInterpTo(B.Tilt,Tilt,Dt,Fast);B.Nod=FMath::FInterpTo(B.Nod,Nod,Dt,Fast*1.3f);B.Turn=FMath::FInterpTo(B.Turn,B.TurnTo,Dt,15);B.Down=FMath::FInterpTo(B.Down,Down,Dt,3);
    if((B.Wait-=Dt)<=0){if(B.Lead>=0){B.Does=Is[B.Lead].Does==EDo::Rests?EDo::Looks:EDo::Pecks;B.Wait=FMath::FRandRange(1.f,3.f);}else Think(World,Y,B,Eye);}
}
void FLakeHens::Tick(UWorld& World,const FVector& Eye,float Dt)
{
    if(!Yards.Num()){if(Tries<=0||(Wait-=Dt)>0)return;Wait=1;--Tries;for(TActorIterator<ALakeMission> It(&World);It;++It){Read(World);break;}return;}
    Clock+=Dt;
    if((Look-=Dt)<=0)
    {
        Look=.3f;bool bNow=false;for(TActorIterator<ATownsfolk> It(&World);It;++It){Hour=It->Hour;bNow=Hour>Dawn&&Hour<Dusk;break;}
        if(bNow!=bOut){bOut=bNow;for(auto& C:Parts)C->SetVisibility(bOut);UE_LOG(LogTemp,Display,TEXT("TOWN the hens are %s at %.1f"),bOut?TEXT("out"):TEXT("in"),Hour);}
        for(FYard& Y:Yards)Y.bNear=FVector::Dist2D(Y.Middle,Eye)<Near;
    }
    if(!bOut)return;
    for(FYard& Y:Yards)
    {
        if(!Y.bNear)continue;
        for(int32 I=Y.First;I<Y.First+Y.Many;++I)
        {
            FBird& B=Is[I];
            if(!B.bStood){B.bStood=true;B.Pos=B.Lead>=0?Is[B.Lead].Pos+FVector(FMath::Cos(B.Rhythm),FMath::Sin(B.Rhythm),0)*25:Y.At[B.At];FHitResult Hit;if(World.LineTraceSingleByChannel(Hit,B.Pos+FVector(0,0,60),B.Pos-FVector(0,0,150),ECC_Visibility)&&!Hit.bStartPenetrating)B.Pos.Z=Hit.ImpactPoint.Z;}
            Move(World,Y,B,Eye,Dt);if(FVector::DistSquared2D(B.Pos,Eye)<FMath::Square(4500.)||((GFrameCounter+I)&3)==0)Pose(B);
        }
        if((Y.Voice-=Dt)<0){Y.Voice=FMath::FRandRange(1.6f,7.f);const FBird& B=Is[Y.First+FMath::RandHelper(Y.Many)];if(FVector::Dist(B.Pos,Eye)<2600)LakeHear(&World,B.Kind==Chick?TEXT("Cheep"):TEXT("Cluck"),B.Pos+FVector(0,0,25),B.Kind==Chick?.35f:.5f);}
    }
    for(const int32 I:Moved)Parts[I]->MarkRenderInstancesDirty();Moved.Reset();
}
