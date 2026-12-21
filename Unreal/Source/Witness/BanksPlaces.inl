namespace Banks
{
static const Shore::FStop Lane[]={
    {{-570,-240,175},TEXT("Bring the bread home"),TEXT("Speak to Mother"),370},
    {{-1460,235,183},TEXT("Settle the customs account"),TEXT("Read the tally"),375},
    {{-2180,-225,166},TEXT("Find your brother's shelter"),TEXT("Lift the cloth"),370},
    {{-3000,235,177},TEXT("Weigh salt at the market"),TEXT("Ask about the river"),375},
    {{-3990,-227,167},TEXT("Check the copyist's letter"),TEXT("Compare the two accounts"),373},
    {{-4750,220,181},TEXT("Choose who leaves in the cart"),TEXT("Speak to the driver"),370},
    {{-5510,0,247},TEXT("Leave through the west gate"),TEXT("Take the Jordan road"),334},
    {{-15520,-225,215},TEXT("Listen among the travelers"),TEXT("Ask about John"),350},
    {{-16220,-218,180},TEXT("Watch the stranger enter the water"),TEXT("Watch from the riverbank"),366},
    {{-15765,272,211},TEXT("Find the courier in the crowd"),TEXT("Decide what to report"),389}
};
static const Shore::FStop Docks[]={{{626,-166,185},TEXT("Listen to the man in blue"),TEXT("Ask where your brother went"),308}};
static const TCHAR* const Jobs[]={TEXT("Mend another net"),TEXT("Sort the market weights"),TEXT("Copy the three marks"),TEXT("Haul in a net")};
static const TCHAR* const StoryHead[]={TEXT("The weight of a net"),TEXT("Whose mark is this?"),TEXT("The second road"),TEXT("At the Jordan")};
struct FResident {int Model; double X,Y,Heading,Scale; int Duty;};
// One named background for each pilgrim. The selected origin is absent.
constexpr int Pilgrim[]={18,19,20,22,25,26,28,30};
static const FResident People[]={
    {2,-475,-187,-1.30,1.01,0},{1,-1470,184,.91,.94,1},{4,-2021,-197,-2.01,1.02,2},{3,-2012,-345,3.14,.93,3},
    {0,-3027,154,2.90,.97,1},{2,-3208,128,.32,.98,1},{5,-3944,-211,-2.11,1.,0},{1,-4840,188,.73,1.04,0},
    {0,-5060,171,.18,.79,4},{4,-5360,-178,1.9,1.01,5},{2,-939,183,-.63,.92,4},{1,-1714,113,.29,1.03,4},
    {2,-3559,-195,-1.98,1.04,4},{3,-5830,181,-.75,1.04,5},
    {5,-16220,-235,.2,1.05,6},{1,-16595,-178,0.,1.01,7},{2,-15520,-230,2.88,1.,6},
    {4,-15770,260,-2.3,.96,6},{0,-15812,-450,2.85,.89,6},{3,-15943,-384,2.61,1.,6},
    {1,-16052,420,-1.83,.93,6},{2,-15742,415,-2.15,.91,6},{1,-15400,378,-2.6,.93,6},
    {5,-15383,274,-2.7,.96,6},{4,-15630,-275,-2.99,1.,6},{0,-15600,-403,2.72,.76,6},
    {2,-15980,270,-2.68,1.,6},{0,-16100,317,-2.17,1.,6},{3,-15172,-454,-2.96,.96,6},
    {1,-15096,-546,-3.,1.,6},{4,-16001,-292,2.96,.91,6},{2,-15802,-185,3.1,1.01,6}
};
static const TCHAR* const DebtResult[]={TEXT("The tally is still on the table."),TEXT("Paid in full. The clay seal goes into Mother's palm."),TEXT("Half the debt remains. Your name is on the court's list of porters."),TEXT("You leave the tally unsigned. The collector sends a man to the gate.")};
static const TCHAR* const AidResult[]={TEXT("Your brother waits at the shelter."),TEXT("He eats your last loaf. Someone outside calls your brother's name."),TEXT("A neighbor binds his wound. Your brother owes her an explanation."),TEXT("Two coins change hands. The wounded man is left waiting.")};
static const TCHAR* const CartResult[]={TEXT("No one has decided who will ride."),TEXT("Your brother slips out with the rebels. The gate watch has your description."),TEXT("The clerk takes your brother in. He tears up the family debt."),TEXT("The driver takes both men out under his own guarantee.")};
static const TCHAR* const Answers[]={TEXT("The clerk folds the report. Your words can be checked against the crowd."),TEXT("The clerk pays for a good story. His copy now bears your name."),TEXT("The list of witnesses goes into the river. The clerk keeps an empty page.")};
}
