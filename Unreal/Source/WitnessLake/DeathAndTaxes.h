#pragma once
#include "CoreMinimal.h"
#include "LakeMission.h"
#include "MarketMorning.h"
#include "DeathAndTaxes.generated.h"
class UPointLightComponent;class ATownsfolk;

/** Act 1's climax: Death and Taxes. The words are the storyboard's own, in ArtSource/Story/death_and_taxes.ink. Nothing on the screen asks him to choose: it is where he goes that night and the next morning. */
UCLASS()
class WITNESSLAKE_API ADeathAndTaxes : public ALakeMission
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void Tick(float Dt) override;
    /** Where Eleazar sits in the evening, by his father's empty mooring, in town metres. */
    static FVector2D Shore() {return FVector2D(-15.5,-11.5);}
private:
    enum class EStage:uint8{Shore,Night,Gate,Window,Morning,Ridge,Ambush,Ledger,Rider,Empty,Harbor,Warned,Evening,Home,Booth,Done};
    /** Someone in the fight on the road. */
    struct FFighter{FLakePerson P;TArray<FVector2D> Way;float Look=0,Beat=0,Off=0,Side=0;int32 Phase=1,His=2,Foe=-1;bool bOut=false,bOnMe=false;};
    /** A tax cart and the mule that draws it. S is how far along the road its axle is, in metres. */
    struct FWagon{TWeakObjectPtr<USceneComponent> Root;TWeakObjectPtr<UStaticMeshComponent> Bed,Wheels[2];TArray<TWeakObjectPtr<UStaticMeshComponent>> Load;TWeakObjectPtr<UDynamicMeshComponent> Dust;FLakeHorse Mule;float S=0,Tip=0,Free=-1;bool bTips=false;};
    void Enter(EStage To);
    /** Sets out the next place while the screen is dark. */
    void Arrange();
    virtual FHands Auto(float Dt) override;
    void Play(const FHands& H,float Dt);
    // The scene
    static FVector2D Map(float X,float Y) {return Metres(FVector(X*100,Y*100,0));}
    static float YawTo(FVector2D From,FVector2D To) {return (FVector(Town(To),0)-FVector(Town(From),0)).Rotation().Yaw;}
    FVector2D Stands() const;
    float Gap(FVector2D P) const {return FVector2D::Distance(Stands(),P);}
    FLakePerson* Who(const TCHAR* Name) {return People.Find(Name);}
    void Bring(const TCHAR* Name,const TCHAR* Body,const TCHAR* Dress,FVector2D At,FVector2D Faces,TArray<const TCHAR*> More={},bool bSoldier=false);
    void Stands(FLakePerson& P,FVector2D At,FVector2D Faces);
    void Sits(FLakePerson& P,FVector2D At,FVector2D Faces);
    UStaticMeshComponent* Set(const TCHAR* Name,FVector2D At,FVector2D Faces,float Up=0,bool bSolid=false);
    void Glow(const FVector& At,float Candelas,float Size,bool bShadow);
    void Lamp(FVector2D At,FVector2D Faces,float Candelas,bool bShadow);
    void Put(FVector2D At,const FVector& LookAt);
    void Crowd(bool bOn,float Hour=12);
    void Steed(FLakeHorse& H,bool bMule);
    /** Fire, smoke or dust: a sheet that stands on its foot and turns to the eye. */
    UDynamicMeshComponent* Plume(const TCHAR* Material,float Wide,float High,const FVector& Foot,float Amount);
    /** Lamps along the way he may take at night, where the town has them. */
    void Street(std::initializer_list<FVector2D> Places);
    // The road
    void MakeRoad();
    FVector On(float S) const;
    FVector Ahead(float S) const {return (On(S+1)-On(S-1)).GetSafeNormal();}
    FVector Beside(float S,float Off) const {const FVector F=Ahead(S);return On(S)+FVector(-F.Y,F.X,0).GetSafeNormal()*Off*100;}
    float Along(const FVector& P) const;
    void MakeConvoy();
    void Drives(float Dt);
    void Rebels();
    // The fight
    bool Chase(FFighter& R,FVector2D To,float Speed,float Dt,float Reach,bool bRun=false);
    void Fight(const FHands& H,float Dt);
    void Falls(int32 Guard);
    void Apart(float Dt);
    void Fire(float Dt);
    void Lights(float Dt);
    void Leaves();

    /** Eleazar is the first of them, then Menahem. */
    FFighter Band[4],Guards[8];
    FWagon Wagons[4];
    FLakeHorse Mount;
    TMap<FString,FLakePerson> People;
    TArray<FVector> Road;
    UPROPERTY() TObjectPtr<ATownsfolk> Folk;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Basket;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Scrolls;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Chest;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> HandLamp;
    UPROPERTY() TObjectPtr<UPointLightComponent> Pyre;
    UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Lamps;
    UPROPERTY() TArray<TObjectPtr<UDynamicMeshComponent>> Flames;
    UPROPERTY() TArray<TObjectPtr<UDynamicMeshComponent>> Plumes;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Props;
    EStage Stage=EStage::Shore;
    FString Was;
    TArray<float> Burn;
    /** How far along the road the first cart is and how fast it goes, and where the white stone is, in metres. */
    float Lead=0,Pull=0,Stone=0;
    float ShotAt=-1,After=0,Low=0,Down=0,Strength=1,Floored=0,Blaze=0,Calls=0;
    int32 Loads=0,Blow=0,Downs=0,Left=8,HandFlame=-1;
    bool bSet=false,bTown=false,bHolds=false,bEarly=false,bLate=false,bBurns=false,bSpilt=false;
};
