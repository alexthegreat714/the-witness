// Transient manipulation of objects. Only the final exchange changes the
// account. A reload during a transaction restores the last paid sale.
struct FCounter
{
    enum EControl { Left, Right, Take, Swap, Offer, Undo };
    int Phase=0,Units=0,Sorted=0,Side=0,Error=0;
    float Clock=0,Slide=0;
    bool Working=false;
    int Price(const FFisher& F)const{return F.Record[1]==1?2:F.Record[1]==2?3:1;}
    void Begin(int Scene)
    {
        *this=FCounter{}; Working=true;
        Units=Scene==2?1:Scene==3?2:0;
    }
    void Tick(float Dt)
    {
        if(!Working)return;
        Clock+=Dt;
        if(Slide>0){Slide-=Dt;if(Slide<=0){Slide=0;Sorted++;}}
    }
    int Amount(const FFisher& F)const
    {
        if(F.Scene==3)return Units==1?1:Units==2?Price(F):4;
        return Units;
    }
    // Return a Tally answer only when the player commits a real transaction.
    int Act(const FFisher& F,EControl Input)
    {
        if(!Working || Slide>0)return 0;
        Error=0;
        const int D=Input==Left?-1:Input==Right?1:0;
        switch(F.Scene)
        {
        case 0:
            if(!D)return 0;
            if(Sorted<2)
            {
                if((Sorted==0 && D>0)||(Sorted==1 && D<0)){Error=1;return 0;}
                Slide=.45f;Side=D;return 0;
            }
            return D<0?1:2;
        case 1:
            if(D)
            {
                Units+=D;
                if(Units<(Phase?1:0))Units=Phase?1:0;
                if(Units>(Phase?3:5))Units=Phase?3:5;
            }
            if(Input==Take)
            {
                if(Phase)return Units==1?3:Units==2?1:2;
                if(Units==3){Phase=1;Units=2;}else Error=2;
            }
            break;
        case 2:case 3:
            if(D)
            {
                Units+=D;int Min=F.Scene==2?0:1;
                if(Units<Min)Units=Min;
                if(Units>Min+2)Units=Min+2;
            }
            if(Input==Take)return F.Scene==2?(Units==0?3:Units==1?1:2):(Units==1?2:Units==2?1:3);
            break;
        case 4:
            if(Input==Take)return 1;
            if(Input==Swap)return 2;
            if(Input==Offer)return 3;
            break;
        case 5:
            if(!Phase && Input==Take){Phase=1;break;}
            if(Phase==1 && D){Units|=D<0?1:2;if(Units==3)Phase=2;break;}
            if(Phase==2 && (Input==Take||Input==Swap))return Input==Take?1:2;
            break;
        case 6:
            if(Input==Left || F.Record[4]==2)Units|=1;
            if(Input==Right)Units|=2;
            if(Input==Take){if(Units==3)return 1;Error=3;}
            break;
        case 16:
            if(D)Units=(Units+D+3)%3;
            if(Input==Take)return Units+1;
            break;
        default:break;
        }
        return 0;
    }
};
