#include "Townsfolk.h"
#include "LakeRegion.h"
#include "LakeStory.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/Paths.h"

// The five other towns. Each has its own people and walking map, as Capernaum has, and they are only there while he is near.
namespace
{
    struct FTown{const TCHAR* Name;FVector2D Low,High,Square,Toward;bool bAntipas;};      // in town metres
    const FTown Towns[]={{TEXT("magdala"),{-1052,-388},{-738,-44},{-873,-284},{-862,-284},true},{TEXT("tiberias"),{-1176,-1318},{-896,-876},{-966,-969},{-966,-958},true},{TEXT("bethsaida"),{520,-348},{936,192},{813,122},{824,122},false},
        {TEXT("hippos"),{-48,-1822},{310,-1580},{209,-1748},{218,-1756},false},{TEXT("chorazin"),{40,336},{264,524},{153,421},{159,432},true}};
    float Off(const FTown& T,FVector2D At){return FVector2D(FMath::Max3(T.Low.X-At.X,At.X-T.High.X,0.),FMath::Max3(T.Low.Y-At.Y,At.Y-T.High.Y,0.)).Size();}
}
void ATownsfolk::Charts(const ALakeMission& Of,const FString& Town)
{
    for(const FTown& T:Towns)
    {
        if(Town!=TEXT("all")&&Town!=T.Name)continue;
        FLakePaths P;P.Build(Of.GetWorld(),Of,T.Low,T.High);const float Up=Of.Ground(ALakeMission::Town(T.Square.X,T.Square.Y)).Z;UE_LOG(LogTemp,Display,TEXT("TOWN walking map of %s kept: %d"),T.Name,P.Save(FPaths::ProjectSavedDir()/FString(T.Name)+TEXT(".walk"),FMath::Abs(Up)>2000?Up:0));
    }
}
FString ATownDay::Lines0(const TCHAR* Knot) const {return Abroad?FString(Towns[Town0].Name)+TEXT("_")+Knot:FString(Knot);}
bool ATownDay::Beyond() const {return Abroad&&!Towns[Town0].bAntipas;}
void ATownDay::Travels()
{
    const FVector2D At=Metres(Me->GetActorLocation());
    if(Abroad&&Off(Towns[Town0],At)>330){if(Speech!=0)Hushes();Abroad->Destroy();Abroad=nullptr;Town0=-1;Search=0;for(int32& W:Which)W=-1;}
    if(!Abroad)for(int32 I=0;I<UE_ARRAY_COUNT(Towns);++I)
    {
        if(Off(Towns[I],At)>210||Lacks.Contains(I))continue;
        const double Began=FPlatformTime::Seconds();if(Speech!=0)Hushes();ATownsfolk* New=GetWorld()->SpawnActor<ATownsfolk>();New->Without(*Story);New->bBoats=true;
        if(!New->Open(*this,Towns[I].Name)){New->Destroy();Lacks.Add(I);break;}
        Abroad=New;Town0=I;Abroad->Jump(Folk->Hour);Search=0;for(int32& W:Which)W=-1;Greeted.Reset();
        UE_LOG(LogTemp,Display,TEXT("TOWN comes to %s, made in %.0f ms"),Towns[I].Name,1000*(FPlatformTime::Seconds()-Began));break;
    }
    if(Abroad){if(FMath::Abs(Abroad->Hour-Folk->Hour)>.05f)Abroad->Jump(Folk->Hour);else Abroad->Hour=Folk->Hour;}
    // Capernaum rests while he is far from it.
    const bool bHome=At.X>-178-260&&At.X<244+260&&At.Y>-32-260&&At.Y<178+260;
    if(bHome!=Folk->IsActorTickEnabled()){Folk->SetActorTickEnabled(bHome);if(bHome)Folk->Jump(Folk->Hour);}
}
bool ATownDay::Tours(FHands& H,float Dt)
{
    // -LakeOpen=towns: to each town in turn, to speak with somebody and to overhear two of them.
    static const bool bTour=Opening()==TEXT("towns");if(!bTour)return true;
    static int32 Now0=0,Part=0,Seen=0,Wrong=0;static float T=0,Held0=0;static FString Name;T+=Dt;
    const auto Fails=[&](const TCHAR* Why){++Wrong;UE_LOG(LogTemp,Error,TEXT("TOWN %s: %s"),Towns[Now0].Name,Why);};
    if(Now0>=UE_ARRAY_COUNT(Towns)){if(Part==0){Part=1;UE_LOG(LogTemp,Display,TEXT("TOWN talk finished in the other towns, %d wrong"),Wrong);FPlatformMisc::RequestExit(false);}return false;}
    static int32 Speaker=INDEX_NONE;
    const FTown& W=Towns[Now0];const auto Goes=[&](FVector2D To,FVector At){
        Me->bSeated=true;
        Me->GetCharacterMovement()->StopMovementImmediately();
        Me->GetCharacterMovement()->DisableMovement();
        Me->SetActorEnableCollision(false);
        Me->SetActorLocation(Spot(To)+FVector(0,0,88));Look(At);
    };
    const auto Before=[&](const FDweller& D,float Far){const FVector P=D.Now.GetLocation();Me->SetActorLocation(P+D.Now.GetRotation().RotateVector(FVector(0,1,0))*Far+FVector(0,0,88));Look(P+FVector(0,0,(D.Doing==1?112:140)*D.Size));};
    const FDweller* Who0=Abroad&&Abroad->People.IsValidIndex(Speaker)?&Abroad->People[Speaker]:nullptr;
    switch(Part)
    {
    case 0:Folk->Jump(9.6f);Now=TownSky(9.6f);Calm=Hum=99;Goes(W.Square,Spot(W.Toward)+FVector(0,0,120));Part=1;T=0;break;
    case 1:
        Calm=Hum=99;Look(Spot(W.Toward)+FVector(0,0,120));if(T<7)break;
        if(!Abroad){Fails(TEXT("nobody is there"));++Now0;Part=0;break;}
        {
            int32 Up=0;for(const FDweller& D:Abroad->People)Up+=D.Now.GetLocation().Z>-50000&&FVector2D::Distance(Metres(D.Now.GetLocation()),W.Square)<40;
            UE_LOG(LogTemp,Display,TEXT("TOWN t %s at %.1f: %d people, %d walking, %d away, %d within 40 m of the square"),W.Name,Folk->Hour,Abroad->People.Num(),Abroad->Walking,Abroad->Out,Up);
        }
        Shot(*(FString(W.Name)+TEXT("_square")));Abroad->TryAll();Part=2;T=0;break;
    case 2:
    {
        const FDweller* Best=nullptr;float Least=1e9;
        for(const FDweller& D:Abroad->People){const float F=FVector2D::Distance(Metres(D.Now.GetLocation()),W.Square);if(D.Doing==0&&!D.Way.Num()&&D.Size>.9f&&!D.Work.Contains(TEXT("seller"))&&!D.Work.Contains(TEXT("trader"))&&!D.Work.Contains(TEXT("monger"))&&F<Least){Least=F;Best=&D;}}
        if(!Best){Fails(TEXT("nobody stands about"));Part=4;break;}
        Name=Best->Name;Speaker=int32(Best-Abroad->People.GetData());
        Before(*Best,195);Calm=0;Hum=99;Greeted.Reset();Seen=0;Held0=0;Part=3;T=0;break;
    }
    case 3:
        Hum=99;if(!Who0||T>70){Fails(*FString::Printf(TEXT("cannot speak with %s: %s"),*Name,*Prompt));if(Speech)Hushes();Part=4;break;}
        if(Speech==1){Seen=FMath::Max(Seen,1);break;}
        if(!Speech&&Seen<2)
        {
            // A passing greeting is optional. Use the same aim and visibility
            // query as the player, stepping around a stall when necessary.
            const FVector P=Who0->Now.GetLocation();
            const FVector Aim=P+FVector(0,0,130*Who0->Size);
            Look(Aim);
            if(T<2.5f)break;
            if(Abroad->Facing(Me->GetEye()->GetComponentLocation(),Me->GetControlRotation().Vector())==Who0)
                H.bUse=true;
            else
            {
                for(float Angle:{0.f,45.f,-45.f,90.f,-90.f,135.f,-135.f,180.f})
                {
                    const FVector Front=Who0->Now.GetRotation().RotateVector(FVector(0,1,0));
                    const FVector To=P+Front.RotateAngleAxis(Angle,FVector::UpVector)*150+FVector(0,0,88);
                    const FVector TalkEye=To+FVector(0,0,72);
                    if(Abroad->Facing(TalkEye,(Aim-TalkEye).GetSafeNormal())==Who0){Me->SetActorLocation(To);Look(Aim);break;}
                }
            }
            break;
        }
        if(Speech&&Talker!=Speaker){Fails(TEXT("wrong speaker"));Hushes();Part=4;break;}
        if(!Speech){UE_LOG(LogTemp,Display,TEXT("TOWN t %s: spoke with %s, %s"),W.Name,*Name,*Who0->Work);Part=4;break;}
        if(Seen<2)Seen=2;if(!Story->Choices.Num()){Held0=0;break;}
        if((Held0+=Dt)<.9f)break;Held0=0;if(Seen==2)Shot(*(FString(W.Name)+TEXT("_talk")));H.Pick=FMath::Min(Seen-2,Story->Choices.Num()-1);++Seen;break;
    case 4:Folk->Jump(17.8f);Abroad->Jump(17.8f);Now=TownSky(17.8f);Calm=99;Hum=99;Part=5;T=0;break;
    case 5:
    {
        if(T<1)break;const FDweller* One=nullptr;for(const FDweller& D:Abroad->People)if(D.bTells&&!D.Way.Num()&&D.Now.GetLocation().Z>-50000){One=&D;break;}
        if(!One){Fails(TEXT("nobody to overhear"));++Now0;Part=0;break;}
        Name=One->Name;Before(*One,420);Hum=0;Part=6;T=0;Seen=0;break;
    }
    case 6:
        Calm=99;if(Speech==2&&!Seen){Seen=1;Shot(*(FString(W.Name)+TEXT("_gossip")));}
        if(Seen&&!Speech){UE_LOG(LogTemp,Display,TEXT("TOWN t %s: overheard"),W.Name);++Now0;Part=0;break;}
        if(T>45){Fails(TEXT("nobody gossips"));if(Speech)Hushes();++Now0;Part=0;}break;
    }
    return true;
}
