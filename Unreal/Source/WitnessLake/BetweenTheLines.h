#pragma once
#include "CoreMinimal.h"
#include "LakeMission.h"
#include "BetweenTheLines.generated.h"
class UPointLightComponent;

/** Act 1, the law road: Between the Lines. The words are the storyboard's own, in ArtSource/Story/between_the_lines.ink. */
UCLASS()
class WITNESSLAKE_API ABetweenTheLines : public ALakeMission
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void Tick(float Dt) override;
    /** Where Yair eats alone, on the beach west of the jetties, in town metres. */
    static FVector2D Meeting() {return FVector2D(-120,-6);}
private:
    enum class EStage:uint8{Yard,Work,Hush,Last,Leave,Woken,Done};
    void Enter(EStage To);
    virtual FHands Auto(float Dt) override;
    void Play(const FHands& H,float Dt);
    /** What his feet do on the boards. The men next door wake once there is too much of it. */
    void Listen(float Dt);
    void Crowd(float Dt);
    /** A place in the storehouse, in metres from its middle: Y toward the street, and the records room at X below 0. */
    static FVector At(float X,float Y,float Z=0);
    static FVector At(FVector2D P,float Z=0) {return At(P.X,P.Y,Z);}
    FVector2D Stands() const;
    float Gap(FVector2D P) const {return FVector2D::Distance(Stands(),P);}
    static float Yaws(FVector2D Way) {return (At(Way)-At(0,0)).Rotation().Yaw;}
    UStaticMeshComponent* Set(const TCHAR* Name,FVector2D P,FVector2D Faces,float Z=0,bool bSolid=false);
    void Put(const FVector& Feet,const FVector& LookAt);
    void LampOn(bool bOn);
    void March(const TArray<FVector2D>& Way,float Speed);

    FLakePerson Yair,Guard,Sleeper;
    UPROPERTY() TObjectPtr<UPointLightComponent> Light;
    UPROPERTY() TObjectPtr<UPointLightComponent> Glow;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Lamp;
    UPROPERTY() TObjectPtr<UDynamicMeshComponent> Flame;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Scroll;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Ledger;
    EStage Stage=EStage::Yard;
    FString Was;
    float ShotAt=-1,After=0,Noise=0,Most=0,Still=0,Low=0;
    int32 Round=0,Loose=-1,Creaks=0,Step=0,Leg=-1;
    bool bSet=false,bCarry=false,bWrites=false,bLamp=true,bWoke=false;
};
