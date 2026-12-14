// Centimetres in the vehicle frame. The steering rim, hands and shifter share
// these coordinates in both seats and on a remote driver's avatar.
static double GripRadius(const FString& Model)
{
    if(Model==TEXT("kamaz")||Model==TEXT("zil130")||Model==TEXT("paz"))return 22.5;
    if(Model==TEXT("gazelle")||Model==TEXT("uaz469"))return 20.5;
    if(Model==TEXT("niva21213")||Model==TEXT("gaz24"))return 19.;
    if(Model==TEXT("oka")||Model==TEXT("impreza"))return 16.7;
    return Model==TEXT("uaz")?20.5:Model==TEXT("niva")?19.:
           Model==TEXT("bmw")||Model==TEXT("skyline")?17.2:17.5;
}
static FVector GripAxis(const FString& Model)
{
    if(Model==TEXT("lada"))return FVector(.343741,0,.939064).GetSafeNormal();
    if(Model==TEXT("skyline"))return FVector(.39163,0,.92012).GetSafeNormal();
    const bool HighColumn=Model==TEXT("kamaz")||Model==TEXT("zil130")||Model==TEXT("paz");
    const double Incline=HighColumn?.91:Model==TEXT("uaz")||Model==TEXT("gazelle")?.53:
        Model==TEXT("niva")||Model==TEXT("uaz469")||Model==TEXT("niva21213")?.39:.30;
    return FVector(Incline,0.,1.).GetSafeNormal();
}
static FQuat ShiftAngle(const JPtr& Car,double Clock)
{
    const int Gear=int(Num(Car,TEXT("gear")));
    const double Vibration=Flag(Car,TEXT("ignition"))?FMath::Sin(Clock*45.)*.52:0.;
    const double Fore=Gear==0?0.:Gear>0&&Gear%2?10.:-9.;
    const double Gate=Gear==0?0.:Gear<0||Gear>4?10.:Gear<3?-10.:0.;
    return FRotator(Fore+Vibration,0.,Gate+Vibration*.55).Quaternion();
}
static FVector ShiftKnob(const FCabinLayout& D,const JPtr& Car,double Clock)
{
    return FVector(D.Eye.X+25.,0,D.Eye.Z-64.)+ShiftAngle(Car,Clock).RotateVector({-5.,0.,22.});
}
