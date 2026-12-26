#pragma once
#include "CoreMinimal.h"
#include "LakeMission.h"
#include "LetterOfTheLaw.generated.h"
class UPointLightComponent;class ATownsfolk;

/** Act 1, the law road: By the Letter of the Law. The words are the storyboard's own, in ArtSource/Story/letter_of_the_law.ink. */
UCLASS()
class WITNESSLAKE_API ALetterOfTheLaw : public ALakeMission
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void Tick(float Dt) override;
    /** Where Yoezer reads in the shade of his courtyard, in town metres. */
    static FVector2D Shade() {return FVector2D(-48.2,42.3);}
private:
    enum class EStage:uint8{Road,Yard,Walk,Ambush,Fight,Hearing,Lost,Done};
    /** Someone who finds his own way through the lanes. */
    struct FRunner{FLakePerson P;TArray<FVector2D> Way;float Look=0,Beat=0;int32 His=2,Phase=0;bool bOnMe=false,bOut=false;};
    void Enter(EStage To);
    /** Sets out the next place while the screen is dark. */
    void Arrange();
    virtual FHands Auto(float Dt) override;
    void Play(const FHands& H,float Dt);
    /** True once he is within reach, in cm. */
    bool Chase(FRunner& R,FVector2D To,float Speed,float Dt,float Reach,bool bRun=false);
    void Follow(float Dt);
    /** Has the three men meet him where he is, if he took another street. */
    void Intercept();
    void Fight(const FHands& H,float Dt);
    /** Keeps them from walking through him and through each other. */
    void Apart(float Dt);
    void Crowd(float Dt);
    static float YawTo(FVector2D From,FVector2D To) {return (FVector(Town(To),0)-FVector(Town(From),0)).Rotation().Yaw;}
    FVector2D Stands() const;
    float Gap(FVector2D P) const {return FVector2D::Distance(Stands(),P);}
    UStaticMeshComponent* Set(const TCHAR* Name,FVector2D At,FVector2D Faces,bool bSolid=false,float Up=0);
    void Lamp(FVector2D At,float Up,float Candelas);
    void Put(FVector2D At,const FVector& LookAt);
    /** A place to stand near another, that can be walked to. */
    FVector2D Beside(FVector2D At,float Off,float Turn) const;
    void Sits(FLakePerson& P,FVector2D At,FVector2D Faces);

    FRunner Yoezer,Zakkai,Elders[2],Men[3];
    UPROPERTY() TObjectPtr<ATownsfolk> Folk;
    UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Lamps;
    UPROPERTY() TArray<TObjectPtr<UDynamicMeshComponent>> Flames;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Props;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Wheel;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Pot;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Coins;
    EStage Stage=EStage::Road;
    FString Was;
    TArray<float> Burn;
    float ShotAt=-1,After=0,Spin=430,Life=1,Strength=1,Floored=0,CoinsLeft=0;
    int32 Downs=0,Blow=0;
    FVector2D Fell=FVector2D::ZeroVector,Lair[2],Stops[3];
    bool bSet=false,bAsks=false,bMet=false,bStops=false,bLeads=false;
};
