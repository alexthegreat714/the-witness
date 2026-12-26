#pragma once
#include "CoreMinimal.h"
#include "LakeMission.h"
#include "NoQuestionsAsked.generated.h"
class UPointLightComponent;
class UDynamicMeshComponent;
class UInstancedStaticMeshComponent;

/** The smugglers' landing in the reeds: their boat drawn up, a mule, a shuttered lamp, and three men besides Gidon. */
struct FReedLanding
{
    FLakePerson Crew[3];
    TWeakObjectPtr<USceneComponent> Boat,Mule,Load,Light;
    /** The reeds stand there by day too. */
    void Make(AActor* On,const ALakeMission& Of,bool bMen=true);
    void Show(bool bOn,bool bBoat=true);
    void Leave();
};

/** Act 1, the outlaw road: No Questions Asked. The words are the storyboard's own, in ArtSource/Story/no_questions_asked.ink. */
UCLASS()
class WITNESSLAKE_API ANoQuestionsAsked : public ALakeMission
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void Tick(float Dt) override;
    /** Where Gidon waits in the reeds, in map metres. */
    static FVector2D Meeting() {return FVector2D(1672.4,541.4);}
private:
    enum class EStage:uint8{Out,Cross,Cove,Home,Done};
    void Enter(EStage To);
    /** Sets out the next place while the screen is dark. */
    void Arrange();
    virtual FHands Auto(float Dt) override;
    void Play(const FHands& H,float Dt);
    void Row(const FHands& H,float Dt);
    void Seat();
    void Caught(const TCHAR* Why);
    void Lights();
    void Ashore(FVector2D At,const FVector& LookAt);
    /** Takes the boat that lies off the cove from the water for the crossing, and puts it back. */
    void Moored(bool bBack);
    FVector On(FVector2D Map) const {return Ground(Map*100);}
    float Off(FVector2D Map) const {return FVector2D::Distance(FVector2D(Ship.Pos),Map*100)/100;}
    static float Toward(FVector2D From,FVector2D To) {return FMath::RadiansToDegrees(FMath::Atan2(To.Y-From.Y,To.X-From.X));}
    UPointLightComponent* Lantern(USceneComponent* To,const FVector& At,float Candelas,float Reach,float Glow);
    void Sits(FLakePerson& P,FVector2D At,FVector2D Faces);

    UPROPERTY() TObjectPtr<USceneComponent> Hull;
    UPROPERTY() TObjectPtr<USceneComponent> Beach;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Oars;
    UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Lamps;
    UPROPERTY() TObjectPtr<UDynamicMeshComponent> First;
    UPROPERTY() TObjectPtr<UDynamicMeshComponent> Second;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Tablet;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Read3;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Coins;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Boats;
    FTransform Berth;
    int32 Which=-1;
    TArray<float> Burn;
    FReedLanding Reeds;
    FLakePerson Gidon,Zimri,Slave;
    FLakeHull Ship;
    EStage Stage=EStage::Out;
    float ShotAt=-1,After=0,Stroke=0,LastHead=0,Heard=0,Loud=0,GidonYaw=0;
    int32 Fails=0,Leg=0;
    bool bSet=false,bAboard=false,bHushed=false,bSaid=false;
};
