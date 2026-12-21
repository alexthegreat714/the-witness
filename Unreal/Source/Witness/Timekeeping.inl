// A fixed equinoctial day. These are local solar minutes on the saved civil
// clock, not timezone timestamps. An hour is named for its ending mark:
// at the stroke of noon the sixth hour is ending, a minute later the seventh
// is underway. The first night watch starts exactly at sunset.
constexpr int DawnMinute=360,SunsetMinute=1080,MinutesPerDay=1440;
// Playable weeks compress the years between acts. Days is the minimum
// number of civil date changes since the preceding decision. -1 leaves
// early scenes free to follow the player's own week.
struct FRoadStop {int Days,Minute,CivilWeekday;};
constexpr FRoadStop RoadCalendar[]={
    { 7, 720,-1}, // Sychar
    {21,1140,-1}, // Storm
    { 8, 510,-1}, // Centurion
    {35, 600,-1}, // News of John
    { 2,1020,-1}, // Bread on the hillside
    {56, 540,-1}, // Siloam
    {28, 840,-1}, // Bethany
    { 0,1030,-1}, // Offer before sundown
    { 0,1140,-1}, // Commitment that evening
    { 1, 540, 5}, // Jericho before the feast
    { 2, 630, 0}, // Entry into Jerusalem
    { 1, 700, 1}, // Temple
    { 1, 690, 2}, // The coin
    { 1, 930, 3}, // Silver
    { 1,1290, 4}, // Gethsemane, after sunset
    { 1, 140, 5}, // Courtyard
    { 0, 400, 5}, // Pilate
    { 0, 540, 5}, // Golgotha
    { 2, 370, 0}, // The empty tomb, after the Sabbath
    {49, 540, 0}  // Pentecost, seven weeks later
};
static_assert(sizeof(RoadCalendar)/sizeof(*RoadCalendar)==20);
struct FTimePeriod
{
    const TCHAR *Title,*Verse;
    int Start,Length;
};
constexpr FTimePeriod Periods[]={
    {TEXT("First hour"),   TEXT("Mt 20:1"),  DawnMinute,61},
    {TEXT("Second hour"),  TEXT("Jn 11:9"),  421,60},
    {TEXT("Third hour"),   TEXT("Mt 20:3"),  481,60},
    {TEXT("Fourth hour"),  TEXT("Jn 11:9"),  541,60},
    {TEXT("Fifth hour"),   TEXT("Jn 11:9"),  601,60},
    {TEXT("Sixth hour"),   TEXT("Acts 10:9"),661,60},
    {TEXT("Seventh hour"), TEXT("Jn 4:52"),  721,60},
    {TEXT("Eighth hour"),  TEXT("Jn 11:9"),  781,60},
    {TEXT("Ninth hour"),   TEXT("Mt 20:5"),  841,60},
    {TEXT("Tenth hour"),   TEXT("Jn 1:39"),  901,60},
    {TEXT("Eleventh hour"),TEXT("Mt 20:6"),  961,60},
    {TEXT("Twelfth hour"), TEXT("Mt 20:12"),1021,59},
    {TEXT("Evening"),      TEXT("Mk 13:35"),SunsetMinute,180},
    {TEXT("Midnight"),     TEXT("Lk 12:38"),1260,180},
    {TEXT("Cockcrow"),     TEXT("Mk 13:35"),   0,180},
    {TEXT("Morning"),      TEXT("Mt 14:25"), 180,180}
};
constexpr int PeriodCount=sizeof(Periods)/sizeof(*Periods);
constexpr int PeriodAt(int Minute)
{
    if(Minute<DawnMinute)return Minute<180?14:15;
    if(Minute>=SunsetMinute)return Minute<1260?12:13;
    return Minute==DawnMinute?0:(Minute-DawnMinute-1)/60;
}
static_assert(PeriodCount==16 && PeriodAt(540)==2 && PeriodAt(720)==5 && PeriodAt(1020)==10);

// Inclusive period indices. Intervals can span midnight or cross sunrise.
struct FHourWindow
{
    int First,Last;
    const TCHAR* Note;
    constexpr bool Allows(int Minute)const
    {
        const int Slot=PeriodAt(Minute);
        return First<=Last?(Slot>=First && Slot<=Last):(Slot>=First || Slot<=Last);
    }
};
