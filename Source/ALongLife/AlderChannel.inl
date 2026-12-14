// Match the top of the carriageway, the bridge mesh and the flood plain.
// The fall of the approach is spread over several 12 m terrain cells.
constexpr double KamenkaDeck=2.04;
double GradeKamenka(double X,double Y,double Natural){
    if(X< -740.||X> -398.||Y<707.||Y>901.)return Natural;
    const double Channel=FMath::Abs(Y-804.-5.*FMath::Sin((X+520.)*.042));
    const double LengthFade=GradedSite(X+569.,0.,102.,1.,68.);
    const double Cut=3.6*(1.-Ease(7.,24.,Channel));
    return FMath::Lerp(Natural,KamenkaDeck-.24-Cut,LengthFade*(1.-Ease(27.,92.,Channel)));
}
