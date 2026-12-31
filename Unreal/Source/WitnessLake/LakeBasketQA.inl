#pragma once
#if !UE_BUILD_SHIPPING
// Only the unattended headless QA runner can drive the market, boat or title.
namespace FirstBasketQA
{
    static inline const FString& Route()
    {
        static const FString Name=[]() -> FString {
            const TCHAR* Args=FCommandLine::Get();
            FString User,Value;
            if(!FParse::Param(Args,TEXT("unattended"))||!FParse::Param(Args,TEXT("nullrhi"))||
               !FParse::Value(Args,TEXT("UserDir="),User)||!User.Contains(TEXT("qa-basket-"))||
               !FParse::Value(Args,TEXT("LakeFirstBasket="),Value))return {};
            return Value==TEXT("earn")||Value==TEXT("paid")||Value==TEXT("home")||Value==TEXT("check")?Value:FString();
        }();
        return Name;
    }
}
#endif
