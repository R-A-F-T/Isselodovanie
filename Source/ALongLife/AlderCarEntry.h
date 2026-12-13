#pragma once

// Car-local X points forwards, Y to the right. The driver's eye is on
// the right in a Skyline / Mark II. Don't reach across an occupied seat.
namespace AlderCarEntry
{
enum class Action { Ignore, Open, Close, Driver, Passenger };

constexpr bool DriverSide(double CameraY, double DriverY)
{
    return (CameraY > 0.) == (DriverY > 0.);
}

constexpr Action Target(bool Driver, bool Open, bool Occupied, bool AimAtSeat)
{
    if (!AimAtSeat && !Open) return Action::Open;
    if (Occupied) return AimAtSeat ? Action::Ignore : Action::Close;
    return Driver ? Action::Driver : Action::Passenger;
}

// Ray in hinge coordinates. Use both the fixed opening and the animated
// panel so the same tap works at any stage of the opening animation.
template<class Point>
double DoorHit(const Point& Eye, const Point& Ray, double Width, double Bottom, double Top)
{
    if (Ray.Y > -.0001 && Ray.Y < .0001) return 0.;
    const double Distance = -Eye.Y / Ray.Y;
    if (Distance < 1. || Distance > 265.) return 0.;
    const double X = Eye.X + Distance * Ray.X, Z = Eye.Z + Distance * Ray.Z;
    return X >= -Width && X <= 0. && Z >= Bottom && Z <= Top ? Distance : 0.;
}
}
