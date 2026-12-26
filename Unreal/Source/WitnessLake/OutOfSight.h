#pragma once
#include "CoreMinimal.h"
#include "LakeMission.h"
#include "OutOfSight.generated.h"
class UPointLightComponent;class ATownsfolk;

/** Act 1, the outcasts' road: Out of Sight. The words are the storyboard's own, in ArtSource/Story/out_of_sight.ink. */
UCLASS()
class WITNESSLAKE_API AOutOfSight : public ALakeMission
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void Tick(float Dt) override;
    /** Where Hanan watches the street outside his own gate, in town metres. */
    static FVector2D Gate() {return FVector2D(-20.2,18.7);}
private:
    enum class EStage:uint8{House,Lanes,Road,Camp,Torches,Leaving,Days,Done};
    struct FStop{FVector2D At,Looks;};
    /** A soldier with a torch, going from door to door. */
    struct FBearer{FLakePerson P;TWeakObjectPtr<UStaticMeshComponent> Torch;TArray<FStop> Stops;int32 At=0;float Rest=0,Wary=0;bool bThere=false,bBangs=false;};
    void Enter(EStage To);
    /** Sets out the next place while the screen is dark. */
    void Arrange();
    virtual FHands Auto(float Dt) override;
    void Play(const FHands& H,float Dt);
    void Post(int32 Who,TArray<FStop> Stops,int32 First=0);
    void Orders(int32 Who,TArray<FStop> Stops);
    /** Walks them round. One who sees something stops and looks. */
    void Rounds(float Dt,float Speed,bool bLoops);
    float Watched(const FVector& Man,float Far) const;
    /** Fills the gauge while they see him. True once they have him. */
    bool Spotted(float Dt);
    void Lights();
    void Lift(bool bUp);
    static FVector2D Map(float X,float Y) {return Metres(FVector(X*100,Y*100,0));}
    static float YawTo(FVector2D From,FVector2D To) {return (FVector(Town(To),0)-FVector(Town(From),0)).Rotation().Yaw;}
    FVector2D Stands() const;
    float Gap(FVector2D P) const {return FVector2D::Distance(Stands(),P);}
    UStaticMeshComponent* Set(const TCHAR* Name,FVector2D At,FVector2D Faces,float Up=0);
    void Glow(const FVector& At,float Candelas,float Size,bool bShadow);
    void Put(FVector2D At,const FVector& LookAt);
    /** Level is a place where the bare ground is as high as where he sits. */
    void Sits(FLakePerson& P,FVector2D At,FVector2D Faces,FVector2D Level);
    void Stands(FLakePerson& P,FVector2D At,FVector2D Faces);
    /** On his back, under the blanket, his feet towards that place. */
    void Lays(FVector2D At,FVector2D Feet);

    FBearer Men[5];
    FLakePerson Hanan,Ezra,Yose,Eliab,Other;
    UPROPERTY() TObjectPtr<ATownsfolk> Folk;
    UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Torches;
    UPROPERTY() TArray<TObjectPtr<UDynamicMeshComponent>> Burning;
    UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Lamps;
    UPROPERTY() TArray<TObjectPtr<UDynamicMeshComponent>> Flames;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Props;
    EStage Stage=EStage::House;
    FString Was;
    TArray<float> Burn;
    float ShotAt=-1,After=0,Seen=0,Far=1500,Calls=0,Low=0;
    int32 Caught=0,Nearest=-1;
    bool bSet=false,bCarry=false,bHalf=false,bCrouch=false,bSits=false;
};
