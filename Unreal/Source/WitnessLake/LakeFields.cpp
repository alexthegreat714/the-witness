#include "LakeFields.h"
#include "LakeSound.h"
#include "Townsfolk.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
    enum{Ploughs,Threshes,Works};
    constexpr float Pace=72,Dawn=6.4f,Dusk=17.7f,Round=305,Drag=268,Kneel=43,Seat=85;          // centimetres a second, hours, how wide the oxen go round on a floor, how far the sledge is behind them, how much lower one is on his knees, and how far below the top of a seat his feet would be if he stood
    const TCHAR* const People[3][2][2]={{{TEXT("Cook"),TEXT("Villager")},{TEXT("Widow"),TEXT("Neighbor")}},{{TEXT("Salter"),TEXT("Elder")},{TEXT("Clerk"),TEXT("Villager")}},{{TEXT("Clerk"),TEXT("Villager")},{TEXT("Salter"),TEXT("Elder")}}};
    UStaticMeshComponent* Hang(AActor* Of,USceneComponent* On,const TCHAR* Piece,const FVector& At=FVector::ZeroVector)
    {
        UStaticMeshComponent* C=NewObject<UStaticMeshComponent>(Of);C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(LakeKit(Piece));C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->bAffectDistanceFieldLighting=false;C->SetupAttachment(On);C->SetRelativeLocation(At);C->RegisterComponent();C->SetVisibility(false);return C;
    }
    // The horse's joints at .80, as in Tools/ox_kit.py.
    void Beast(FLakeHorse& H,AActor* Of,float Rhythm)
    {
        USceneComponent* R=NewObject<USceneComponent>(Of);R->SetMobility(EComponentMobility::Movable);R->SetupAttachment(Of->GetRootComponent());R->RegisterComponent();H.Root=R;H.Rhythm=Rhythm;constexpr float K=.80f;
        Hang(Of,R,TEXT("OxBody"));H.Neck=Hang(Of,R,TEXT("OxNeck"),FVector(64,0,113)*K);H.Tail=Hang(Of,R,TEXT("OxTail"),FVector(-97,0,140)*K);
        for(int32 I=0;I<4;++I)
        {
            const bool bFront=I<2;const float S=I%2?17:-17;
            H.Upper[I]=Hang(Of,R,bFront?TEXT("OxArm"):TEXT("OxThigh"),(bFront?FVector(50,S,87):FVector(-62,S,98))*K);H.Lower[I]=Hang(Of,H.Upper[I].Get(),bFront?TEXT("OxShin"):TEXT("OxHock"),(bFront?FVector(1.4,0,-42):FVector(-10.5,0,-45.5))*K);
        }
    }
    float Down(FName Act){return Act==TEXT("Kneel")?Kneel:Act==TEXT("Sit")?Seat:0;}
    FVector2D Way2(float Yaw){return FVector2D(FMath::Cos(FMath::DegreesToRadians(Yaw)),FMath::Sin(FMath::DegreesToRadians(Yaw)));}
    void Taut(UStaticMeshComponent* C,const FVector& From,const FVector& To,float Thick){if(!C)return;const FVector Run=To-From;C->SetWorldLocationAndRotation(From,Run.Rotation());C->SetWorldScale3D(FVector(Run.Size()/100,Thick,Thick));}
    bool Hands(const FLakePerson& P,FVector& At){const USkeletalMeshComponent* B=P.Body.Get();if(!B)return false;At=(B->GetSocketLocation(TEXT("hand_l"))+B->GetSocketLocation(TEXT("hand_r")))/2;return true;}
}
void FLakeFields::Read()
{
    bRead=true;FString Text;TSharedPtr<FJsonObject> All;
    if(!FFileHelper::LoadFileToString(Text,*(FPaths::ProjectContentDir()/TEXT("Town/fields.json")))||!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),All)){UE_LOG(LogTemp,Error,TEXT("TOWN the work in the fields is not in this build"));return;}
    const auto Spot=[](const TSharedPtr<FJsonValue>& V){return FVector2D(V->AsArray()[0]->AsNumber(),V->AsArray()[1]->AsNumber());};
    for(const auto& V:All->GetArrayField(TEXT("sites")))
    {
        const auto& O=V->AsObject();FSite& P=Sites.AddDefaulted_GetRef();const FString Kind=O->GetStringField(TEXT("kind"));P.Kind=Kind==TEXT("plough")?Ploughs:Kind==TEXT("thresh")?Threshes:Works;P.At=Spot(O->GetField<EJson::Array>(TEXT("at")));P.bKeeps=O->GetBoolField(TEXT("keeps"));P.bSpring=!O->GetIntegerField(TEXT("summer"));O->TryGetBoolField(TEXT("night"),P.bNight);
        if(P.Kind==Ploughs)for(const auto& Q:O->GetArrayField(TEXT("way")))P.Way.Add(Spot(Q));
        if(P.Kind==Works)for(int32 I=0;I<2;++I)for(const auto& Q:O->GetArrayField(TEXT("people"))[I]->AsArray()){const auto& A=Q->AsArray();FSpot& S=P.Folk[I].AddDefaulted_GetRef();S.At=Spot(Q);S.Yaw=A[2]->AsNumber();S.Act=*A[3]->AsString();S.Secs=A[4]->AsNumber();S.bTakes=A[5]->AsNumber()>0;}
    }
    UE_LOG(LogTemp,Display,TEXT("TOWN there is work at %d places in the fields"),Sites.Num());
}
bool FLakeFields::Open(const FSite& P,bool bSummer) const {if(P.bNight)return Hour>18.9f||Hour<5.4f;return Hour>Dawn&&Hour<Dusk&&!(bSabbath&&P.bKeeps)&&!(bSummer&&P.bSpring);}
float FLakeFields::Floor(UWorld& World,FVector2D At,float Near,bool bFind)
{
    FHitResult Hit;return World.LineTraceSingleByChannel(Hit,FVector(At,bFind?30000:Near+150),FVector(At,bFind?-500:Near-300),ECC_Visibility)&&!Hit.bStartPenetrating?float(Hit.ImpactPoint.Z):Near;
}
void FLakeFields::Make(UWorld& World,FSlot& L,int32 I)
{
    L.bMade=true;if(!Of.IsValid()){AActor* A=World.SpawnActor<AActor>();USceneComponent* Root=NewObject<USceneComponent>(A);Root->SetMobility(EComponentMobility::Movable);A->SetRootComponent(Root);Root->RegisterComponent();Of=A;}
    AActor* A=Of.Get();USceneComponent* Root=A->GetRootComponent();for(int32 K=0;K<2;++K){if(L.Who[K].Make(&World,People[I][K][0],People[I][K][1],false,{TEXT("Kneel"),TEXT("Carry"),TEXT("Hold"),TEXT("Sit")}))L.Who[K].Hide(true);Beast(L.Ox[K],A,1.3f+2.4f*K+I);}
    L.Yoke=Hang(A,Root,TEXT("OxYoke"));L.Plough=Hang(A,Root,TEXT("Plough"));L.Stilt=Hang(A,Root,TEXT("PloughStilt"));L.Sledge=Hang(A,Root,TEXT("SledgeDrawn"));L.Load=Hang(A,Root,TEXT("Sheaf"));for(auto& C:L.Rope)C=Hang(A,Root,TEXT("TowLine"));
}
void FLakeFields::Drop(FSlot& L)
{
    L.Site=-1;for(FLakePerson& P:L.Who)P.Hide(true);for(FLakeHorse& H:L.Ox)if(H.Root.IsValid())H.Root->SetVisibility(false,true);
    for(const auto& C:{L.Yoke,L.Plough,L.Stilt,L.Sledge,L.Rope[0],L.Rope[1],L.Load})if(C.IsValid())C->SetVisibility(false);
}
FTransform FLakeFields::Team(UWorld& World,FSlot& L,FVector2D At,float Yaw,float Dt,float Speed,bool bPlace)
{
    const FVector2D F=Way2(Yaw),R(-F.Y,F.X);float Z[2]={0,0};
    for(int32 K=0;K<2;++K)
    {
        USceneComponent* C=L.Ox[K].Root.Get();if(!C)continue;const FVector2D Q=At+R*(K?55:-55);const float Now=bPlace?0:C->GetComponentLocation().Z,Fore=Floor(World,Q+F*40,Now,bPlace),Hind=Floor(World,Q-F*50,Now,bPlace);
        Z[K]=bPlace?(Fore+Hind)/2:FMath::FInterpTo(Now,(Fore+Hind)/2,Dt,9);C->SetWorldLocationAndRotation(FVector(Q,Z[K]),FRotator(FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(Fore-Hind,90.f)),-20.f,20.f),Yaw,0));
        L.Ox[K].Pace=FMath::FInterpTo(L.Ox[K].Pace,Speed*(K?1.02f:.98f),Dt,4);L.Ox[K].Gait(Dt,Clock,.80f);L.Ox[K].Neck->AddRelativeRotation(FRotator(-9,0,0));
    }
    const float Mid=(Z[0]+Z[1])/2,Back=Floor(World,At-F*205,Mid,false);const FTransform T(FRotator(FMath::RadiansToDegrees(FMath::Atan2(Mid-Back-L.Lift,205.f)),Yaw,-FMath::RadiansToDegrees(FMath::Atan2(Z[1]-Z[0],110.f))),FVector(At,Mid));
    if(L.Yoke.IsValid())L.Yoke->SetWorldTransform(T);return T;
}
void FLakeFields::Work(UWorld& World,FSlot& L,const FSite& P,float Dt,bool bPlace)
{
    bool bLoad=false;
    for(int32 K=0;K<2;++K)
    {
        FLakePerson& Q=L.Who[K];const TArray<FSpot>& W=P.Folk[K];if(!Q.Actor.IsValid()||!W.Num())continue;
        const auto Settle=[&](const FSpot& S,bool bFind){const float G=Floor(World,S.At,Q.Feet().Z,bFind);Q.bLaden=false;Q.Act(S.Act);Q.Stand(FVector(S.At,G-Down(S.Act)),S.Yaw);L.bGoes[K]=false;};
        if(bPlace){L.At[K]=FMath::RandHelper(W.Num());L.Rest[K]=W[L.At[K]].Secs*FMath::FRandRange(.3f,1.f);Q.Doing=NAME_None;Settle(W[L.At[K]],true);continue;}
        const int32 Last=(L.At[K]+W.Num()-1)%W.Num();
        if(!L.bGoes[K])
        {
            if(W.Num()<2||(L.Rest[K]-=Dt)>0)continue;const FSpot& S=W[L.At[K]];if(Down(S.Act)>0)Q.Stand(Q.Feet()+FVector(0,0,Down(S.Act)-1.3f),Q.Yaw());L.At[K]=(L.At[K]+1)%W.Num();L.bGoes[K]=true;Q.bLaden=S.bTakes;continue;
        }
        const FSpot& S=W[L.At[K]];if(Q.Go(FVector(S.At,Q.Feet().Z),82,Dt,9)){Settle(S,false);L.Rest[K]=S.Secs*FMath::FRandRange(.75f,1.25f);continue;}
        if(W[Last].bTakes&&L.Load.IsValid())if(FVector H;Hands(Q,H)){bLoad=true;L.Load->SetWorldLocationAndRotation(H+FVector(Way2(Q.Yaw())*9,-44),FRotator(-8,Q.Yaw(),0));}
    }
    if(L.Load.IsValid())L.Load->SetVisibility(bLoad);
}
void FLakeFields::Go(UWorld& World,FSlot& L,const FVector& Eye,float Dt,bool bPlace)
{
    FSite& P=Sites[L.Site];
    if(bPlace)
    {
        const bool bBeasts=P.Kind!=Works;for(FLakeHorse& H:L.Ox)if(H.Root.IsValid())H.Root->SetVisibility(bBeasts,true);
        L.Yoke->SetVisibility(bBeasts);for(const auto& C:{L.Plough,L.Stilt})C->SetVisibility(P.Kind==Ploughs);for(const auto& C:{L.Sledge,L.Rope[0],L.Rope[1]})C->SetVisibility(P.Kind==Threshes);L.Load->SetVisibility(false);
        L.Who[0].Hide(false);L.Who[1].Hide(bBeasts||!P.Folk[1].Num());L.Lift=0;L.Was=P.At;
    }
    if(P.Kind==Works){Work(World,L,P,Dt,bPlace);return;}
    FLakePerson& Man=L.Who[0];const FVector2D Me(Eye);const float Gone=Hour*120*Pace-P.Held;Man.bLaden=true;
    if(P.Kind==Ploughs)
    {
        const int32 N=P.Way.Num();const auto On=[&](float S){S=FMath::Fmod(S/100,float(N));if(S<0)S+=N;const int32 I=int32(S)%N;return FMath::Lerp(P.Way[I],P.Way[(I+1)%N],S-int32(S));};
        const auto Heads=[&](float S){const FVector2D D=On(S+130)-On(S-130);return float(FMath::RadiansToDegrees(FMath::Atan2(D.Y,D.X)));};
        const FVector2D At=On(Gone);const float Yaw=Heads(Gone);const FVector2D F=Way2(Yaw);const bool bStops=FVector2D::Distance(Me,At+F*170)<190||FVector2D::Distance(Me,At-F*250)<130;if(bStops)P.Held+=Dt*Pace;
        L.Lift=FMath::FInterpTo(L.Lift,FMath::Abs(FMath::FindDeltaAngleDegrees(Heads(Gone-150),Heads(Gone+150)))>14?17:0,Dt,2.5f);
        const FTransform T=Team(World,L,At,Yaw,Dt,bStops?0:Pace,bPlace);L.Plough->SetWorldTransform(T);
        const FVector2D Feet=At-F*276;const float G=Floor(World,Feet,bPlace?float(T.GetLocation().Z):float(Man.Feet().Z),false);if(bPlace)Man.Doing=NAME_None;
        Man.Act(bStops?TEXT("Idle"):TEXT("Walk"));if(!bStops&&Man.Body.IsValid())Man.Body->SetPlayRate(.51f);Man.Stand(FVector(Feet,bPlace?G:FMath::FInterpTo(float(Man.Feet().Z)-1.3f,G,Dt,10)),Yaw);
        if(FVector H;Hands(Man,H)){const FVector Foot=T.TransformPosition(FVector(-222,0,9)),Run=H+FVector(F*5,-2)-Foot;L.Stilt->SetWorldLocationAndRotation(Foot,FRotationMatrix::MakeFromZX(Run,FVector(F,0)).ToQuat());L.Stilt->SetWorldScale3D(FVector(1,1,Run.Size()/100));}
        L.Was=At;return;
    }
    const float A=FMath::RadiansToDegrees(FMath::Fmod(Gone/Round,2*PI));const FVector2D Q=P.At+Way2(A)*Round,F=Way2(A+90);const bool bStops=FVector2D::Distance(Me,Q+F*170)<180;if(bStops)P.Held+=Dt*Pace;
    const FTransform T=Team(World,L,Q,A+90,Dt,bStops?0:Pace,bPlace);const float B=A-FMath::RadiansToDegrees(Drag/Round);const FVector2D D=P.At+Way2(B)*Round,E=Way2(B+90);const float Near=T.GetLocation().Z,Fore=Floor(World,D+E*60,Near,false),Hind=Floor(World,D-E*60,Near,false);
    const FTransform S(FRotator(FMath::RadiansToDegrees(FMath::Atan2(Fore-Hind,120.f)),B+94,0),FVector(D,(Fore+Hind)/2+5));L.Sledge->SetWorldTransform(S);
    if(bPlace)Man.Doing=NAME_None;Man.Act(TEXT("Idle"));Man.Stand(S.TransformPosition(FVector(-8,0,6)),B+94);const FVector End=T.TransformPosition(FVector(-140,0,62)),Bow=T.TransformPosition(FVector(56,0,118));
    Taut(L.Rope[0].Get(),End,S.TransformPosition(FVector(98,0,30)),1);if(FVector H;Hands(Man,H))Taut(L.Rope[1].Get(),H,Bow,.4f);L.Was=Q;
}
void FLakeFields::Tick(UWorld& World,const FVector& Eye,float Dt,bool bSummer)
{
    Clock+=Dt;const ATownDay* Day=nullptr;for(TActorIterator<ATownDay> It(&World);It;++It){Day=*It;break;}
    if(!Day){for(FSlot& L:Slots)if(L.Site>=0)Drop(L);return;}
    if(!bRead)Read();
    Hour=Day->TimeOfDay();const FVector2D Me(Eye);const auto Far=[&](int32 I){return FVector2D::Distance(Sites[I].At,Me);};
    if((Look-=Dt)<=0)
    {
        Look=.5f;const bool bCame=FVector2D::Distance(Seen,Me)>3000;Seen=Me;for(TActorIterator<ATownsfolk> It(&World);It;++It){bSabbath=It->Sabbath();break;}
        int32 Best=-1;for(int32 I=0;I<Sites.Num();++I)if(!Slots[0].Has(I)&&!Slots[1].Has(I)&&!Slots[2].Has(I)&&Open(Sites[I],bSummer))if(const double D=Far(I);D<24000&&(D>3000||bCame)&&(Best<0||D<Far(Best)))Best=I;
        FSlot* Free=nullptr;for(FSlot& L:Slots){if(L.Site>=0&&(!Open(Sites[L.Site],bSummer)&&Far(L.Site)>4500||Far(L.Site)>27000||Best>=0&&Far(L.Site)>FMath::Max(12000.,Far(Best)+6000)))Drop(L);if(L.Site<0&&!Free&&Best>=0&&Sites[Best].bNight==(&L==Slots+2))Free=&L;}
        if(Best>=0&&Free){if(!Free->bMade)Make(World,*Free,int32(Free-Slots));if(Free->Yoke.IsValid()){Free->Site=Best;Go(World,*Free,Eye,Dt,true);UE_LOG(LogTemp,Display,TEXT("TOWN work of kind %d in the fields %.0f m off at %.1f"),Sites[Best].Kind,Far(Best)/100,Hour);}}
    }
    for(FSlot& L:Slots)if(L.Site>=0){const FVector2D Was=L.Was;Go(World,L,Eye,Dt,false);if(Sites[L.Site].Kind!=Works&&FVector2D::Distance(Was,L.Was)>600)Go(World,L,Eye,Dt,true);}
}
