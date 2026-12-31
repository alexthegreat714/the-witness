#include "LakeLamps.h"
#include "LakeMission.h"
#include "Townsfolk.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "UObject/UObjectIterator.h"

namespace
{
    // In the order of Tools/lamp_places.py. The light stands off the wall, along the way the piece looks, by Out and Up.
    struct FSort{const TCHAR* Name;float Candelas,Reach,Out,Up,Wide,Least;FLinearColor Color;};
    const FSort Sorts[]={
        {TEXT("WindowGlow"),1.9f,620,46,208,16,0,FLinearColor(1,.50f,.17f)},
        // The flame mesh stays on the wick. This proxy supplies spill outside
        // the stone hood, whose top and shelf otherwise saturate as one square.
        // At the front lip the new falloff is ~1/7 of the old irradiance.
        {TEXT("LampFlame"),3.3f,950,42,7,6,.0008f,FLinearColor(1,.42f,.12f)},
        {TEXT("CressetFlame"),24,1700,46,48,10,.0002f,FLinearColor(1,.50f,.17f)},
        {TEXT("LampFlame"),6,900,0,14,4,.0008f,FLinearColor(1,.55f,.21f)},
        {TEXT("PitFlame"),13,2000,0,130,20,.00012f,FLinearColor(1,.46f,.14f)},
        {TEXT("KilnGlow"),3,1000,-72,42,16,0,FLinearColor(1,.40f,.11f)}};
    int32 LakeLights(){const IConsoleVariable* V=IConsoleManager::Get().FindConsoleVariable(TEXT("sg.ShadowQuality"));const int32 Q=V?V->GetInt():3;return Q<1?8:Q<2?12:18;}
    constexpr float Far=15000,Yard=4500;
}
void FLakeLamps::Read(UWorld& World)
{
    FString Text;TSharedPtr<FJsonValue> Rows;Tries=0;FString Folder=FPaths::ProjectContentDir()/TEXT("Town");FParse::Value(FCommandLine::Get(),TEXT("LakeTownData="),Folder);
    if(!FFileHelper::LoadFileToString(Text,*(Folder/TEXT("lamps.json")))&&!FFileHelper::LoadFileToString(Text,*(FPaths::ProjectContentDir()/TEXT("Town/lamps.json")))){UE_LOG(LogTemp,Error,TEXT("TOWN the lamps are not in this build"));return;}
    if(!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Rows)){UE_LOG(LogTemp,Error,TEXT("TOWN the lamps cannot be read"));return;}
    AActor* Of=World.SpawnActor<AActor>();USceneComponent* Root=NewObject<USceneComponent>(Of);Root->SetMobility(EComponentMobility::Movable);Of->SetRootComponent(Root);Root->RegisterComponent();
    TArray<FTransform> At[UE_ARRAY_COUNT(Sorts)];FRandomStream R(2911);
    for(const auto& V:Rows->AsArray())
    {
        const auto& P=V->AsArray();FFlame& F=All.AddDefaulted_GetRef();F.Kind=int32(P[0]->AsNumber());F.At=FVector(P[1]->AsNumber(),P[2]->AsNumber(),P[3]->AsNumber());F.Yaw=P[4]->AsNumber();F.bKeeps=P[5]->AsNumber()>.5;
        const FSort& S=Sorts[F.Kind];F.From=F.At+FRotator(0,F.Yaw,0).RotateVector(FVector(0,S.Out,S.Up));F.Id=At[F.Kind].Add(FTransform(FRotator(0,F.Yaw,0),F.At,FVector::ZeroVector));
        // One window in three has no lamp. Most are out by eleven, and one gate lamp in six burns till morning.
        const float Kind=R.FRand();F.Even=17.9f+R.FRandRange(0,.9f);F.Late=F.Kind==2||F.Kind>3?99:F.Kind==1?(Kind<.17f?99:R.FRandRange(21.2f,23.2f)):Kind<.34f?0:R.FRandRange(20.4f,22.9f);F.Early=F.Kind==0&&Kind>.72f?R.FRandRange(4.5f,5.3f):99;
        // The lamps in the yards near the player are lit by MarketMorning.cpp, and keep its hours.
        if(F.Kind==3){F.Even=18.1f;F.Late=22.2f;F.Early=4.8f;}
    }
    for(int32 K=0;K<UE_ARRAY_COUNT(Sorts);++K)
    {
        UInstancedStaticMeshComponent* C=NewObject<UInstancedStaticMeshComponent>(Of);C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(LakeKit(Sorts[K].Name));C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(false);
        C->bAffectDistanceFieldLighting=false;C->bAffectDynamicIndirectLighting=false;C->SetupAttachment(Root);C->RegisterComponent();C->AddInstances(At[K],false,true);C->SetVisibility(false);Parts.Add(C);
    }
    // Eyes that are used to the dark see into the shadows, but see little colour there.
    UPostProcessComponent* P=NewObject<UPostProcessComponent>(Of);P->SetupAttachment(Root);P->bUnbound=true;P->Priority=40;P->bEnabled=false;P->Settings.bOverride_ColorGammaShadows=true;P->Settings.bOverride_ColorSaturationShadows=true;P->Settings.ColorSaturationShadows=FVector4(1,1,1,.5f);P->RegisterComponent();Shade=P;Dark=-100;
    const int32 Many=LakeLights();for(int32 I=0;I<Many;++I)
    {
        UPointLightComponent* L=NewObject<UPointLightComponent>(Of);L->SetMobility(EComponentMobility::Movable);L->SetupAttachment(Root);L->SetCastShadows(I<3);L->SetIntensityUnits(ELightUnits::Candelas);L->SetIntensity(0);L->SetVisibility(false);
        L->bAffectsWorld=true;L->RegisterComponent();Lights.AddDefaulted_GetRef().Is=L;
    }
    UE_LOG(LogTemp,Display,TEXT("TOWN %d windows, %d gate lamps, %d fire baskets, %d lamps in yards, %d fires out of doors and %d kilns"),At[0].Num(),At[1].Num(),At[2].Num(),At[3].Num(),At[4].Num(),At[5].Num());
}
float FLakeLamps::Burning(const FFlame& F,float Hour,int32 Date) const
{
    const auto From=[Hour](float A,float B){return FMath::SmoothStep(A,A+.08f,Hour)*(1-FMath::SmoothStep(B-.12f,B,Hour));};
    float Even=F.Even,Late=F.Late;
    if(F.bKeeps&&(F.Kind<2||F.Kind==3))
    {
        // Before the Sabbath every house has its lamp lit while the sun is up, and lets it burn out; the next evening nobody strikes a light until the stars are seen.
        if(Date%7==6){Even-=1.3f;Late=FMath::Max(Late,22.6f+F.Even-17.9f);}
        else if(Date%7==0)Even=FMath::Max(Even,18.9f)+.2f;
    }
    if(Late>90)return Hour>12?From(Even,99):1-FMath::SmoothStep(5.4f,5.8f,Hour);
    return FMath::Max(From(Even,Late),F.Early<90&&!(F.bKeeps&&Date%7==0)?From(F.Early,6.1f):0.f);
}
void FLakeLamps::Sky(UWorld& World,float Down)
{
    if(!Air.IsValid())for(TObjectIterator<USkyAtmosphereComponent> It;It;++It)if(It->GetWorld()==&World){Air=*It;Dark=-100;break;}
    if(!Mist.IsValid())for(TObjectIterator<UExponentialHeightFogComponent> It;It;++It)if(It->GetWorld()==&World&&It->GetOwner()&&It->GetOwner()->IsA<AExponentialHeightFog>()){Mist=*It;Haze=It->FogInscatteringLuminance;Glare=It->DirectionalInscatteringLuminance;Dark=-100;break;}
    if(!Air.IsValid()||FMath::Abs(Down-Dark)<.05f)return;
    Dark=Down;static float N[9]={.16f,.15f,.16f,.16f,.02f,.12f,.19f,.34f,1.32f};static bool bAsked=false;
    if(!bAsked){bAsked=true;FString T;if(FParse::Value(FCommandLine::Get(),TEXT("LakeSky="),T,false)){TArray<FString> P;T.ParseIntoArray(P,TEXT("/"));for(int32 I=0;I<9&&I<P.Num();++I)N[I]=FCString::Atof(*P[I]);}}
    const float Night=FMath::SmoothStep(3.f,22.f,Down);
    Air->SetSkyAndAerialPerspectiveLuminanceFactor(FLinearColor(FMath::Lerp(1.f,N[0],Night),FMath::Lerp(1.f,N[1],Night),FMath::Lerp(1.f,N[2],Night)));
    // The mist has a brightness of its own, the day's; it goes down with the sun.
    if(UExponentialHeightFogComponent* C=Mist.Get()){const float K=FMath::Pow(N[4],FMath::SmoothStep(-7.f,15.f,Down));C->SetFogInscatteringColor(FLinearColor(Haze.R*K,Haze.G*K,Haze.B*K));C->SetDirectionalInscatteringColor(FLinearColor(Glare.R*K,Glare.G*K,Glare.B*K));}
    if(UPostProcessComponent* P=Shade.Get()){P->BlendWeight=FMath::SmoothStep(-4.f,12.f,Down);P->bEnabled=P->BlendWeight>.01f;P->Settings.ColorGammaShadows=FVector4(N[8],N[8]*1.03f,N[8]*1.08f,1);}
    for(TObjectIterator<UDirectionalLightComponent> It;It;++It)if(It->GetWorld()==&World&&It->GetAtmosphereSunLightIndex()==1){It->CloudScatteredLuminanceScale=FLinearColor(N[3]*.8f,N[3]*.9f,N[3]*1.15f);It->SetLightColor(FLinearColor(N[5],N[6],N[7]));It->MarkRenderStateDirty();}
}
void FLakeLamps::Tick(UWorld& World,const FVector& Eye,float Dt)
{
    if(!All.Num()){if(Tries<=0||(Wait-=Dt)>0)return;Wait=1;--Tries;for(TActorIterator<ALakeMission> It(&World);It;++It){Read(World);break;}return;}
    Clock+=Dt;
    if((Look-=Dt)<=0)
    {
        Look=.25f;float Hour=-1,Down=-90;int32 Date=1;
        for(TActorIterator<ATownsfolk> It(&World);It;++It){Hour=It->Hour;Date=It->Date;break;}
        for(TActorIterator<ALakeMission> It(&World);It;++It){Down=It->Mood().SunPitch;break;}
        if(Hour<0)Hour=Down>12?21.f:Down>2?18.6f:12.f;
        Sky(World,Down);
        TArray<TPair<float,int32>> Near;int32 Lit=0;TBitArray<> Told(false,Parts.Num());
        for(int32 I=0;I<All.Num();++I)
        {
            // Nothing is seen to burn while the sun is high, whatever the clock says.
            FFlame& F=All[I];const FSort& S=Sorts[F.Kind];F.Burns=Down<-14?0:Burning(F,Hour,Date);Lit+=F.Burns>.01f;const float Off=FVector::Dist(F.At,Eye);if(F.Kind==3&&Off<Yard)F.Burns=0;
            // Far off a flame is drawn larger than it is, or it would be lost between two points of the screen.
            const float Size=F.Burns>.01f?FMath::Max(1.f,S.Least*Off*(F.Kind?1:0))*(F.Kind?FMath::Lerp(.5f,1.f,F.Burns):1.f):0.f;
            if(FMath::Abs(Size-F.Size)>.12f*FMath::Max(Size,F.Size)){F.Size=Size;if(auto* C=Parts[F.Kind].Get())C->UpdateInstanceTransform(F.Id,FTransform(FRotator(0,F.Yaw,0),F.At,FVector(Size)),true,false,true);Told[F.Kind]=true;}
            if(F.Burns>.01f&&Off<Far)Near.Add({Off/FMath::Sqrt(S.Candelas),I});
        }
        for(int32 K=0;K<Parts.Num();++K)if(auto* C=Parts[K].Get()){if(Told[K])C->MarkRenderInstancesDirty();if(C->IsVisible()!=(Lit>0))C->SetVisibility(Lit>0);}
        // The nearest three have shadows, and a light only changes places when it has to.
        Near.Sort([](const auto& A,const auto& B){return A.Key<B.Key;});Near.SetNum(FMath::Min(Near.Num(),Lights.Num()));
        TSet<int32> Want;for(const auto& N:Near)Want.Add(N.Value);
        for(FLight& L:Lights){if(Want.Contains(L.Next))Want.Remove(L.Next);else L.Next=-1;}
        for(const auto& N:Near)if(Want.Contains(N.Value))for(FLight& L:Lights)if(L.Next<0){L.Next=N.Value;break;}
    }
    for(int32 I=0;I<Lights.Num();++I)
    {
        FLight& L=Lights[I];UPointLightComponent* C=L.Is.Get();if(!C)continue;
        if(L.Of!=L.Next)
        {
            L.Share=FMath::Max(0.f,L.Share-Dt*1.6f);
            if(L.Share<=0){L.Of=L.Next;if(L.Of>=0){const FFlame& F=All[L.Of];const FSort& S=Sorts[F.Kind];C->SetWorldLocation(F.From);C->SetAttenuationRadius(S.Reach);C->SetSourceRadius(S.Wide);C->SetLightColor(S.Color);}}
        }
        else L.Share=FMath::Min(1.f,L.Share+Dt*1.2f);
        const bool bOn=L.Of>=0&&L.Share>0;if(C->IsVisible()!=bOn)C->SetVisibility(bOn);if(!bOn)continue;
        const FFlame& F=All[L.Of];const float K=F.Kind==2||F.Kind>3?.13f:.06f;
        const float WantInt=Sorts[F.Kind].Candelas*F.Burns*L.Share*(1+K*FMath::Sin(Clock*11.3f+L.Of)+.7f*K*FMath::Sin(Clock*23.1f+L.Of*2.f));if(FMath::Abs(C->Intensity-WantInt)>.015f*FMath::Max(.5f,C->Intensity))C->SetIntensity(WantInt);
    }
}
