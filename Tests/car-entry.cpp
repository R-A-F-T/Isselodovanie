// Run from the project root with sh Tests/car-entry.sh.
#include "AlderCarEntry.h"
#include <cassert>
#include <cmath>
#include <iostream>

struct Point { double X,Y,Z; };

int main()
{
    using namespace AlderCarEntry;
    for(double wheelY:{-32.5,35.})for(double side:{-1.,1.}){
        const bool driver=DriverSide(156.*side,wheelY);
        const auto expected=side*wheelY>0.?Action::Driver:Action::Passenger;
        assert(Target(driver,false,false,false)==Action::Open);
        assert(Target(driver,true,false,false)==expected); // Same aim, second tap
        assert(Target(driver,false,false,true)==expected); // Direct seat
        assert(Target(driver,true,false,true)==expected);
        assert(Target(driver,true,true,true)==Action::Ignore);
        assert(Target(driver,true,true,false)==Action::Close);
        assert(Target(driver,false,true,false)==Action::Open);

        // Aiming at the door halfway between hinge and latch at 0, 27 and 68 degrees.
        for(double angle:{0.,27.,68.}){
            const double yaw=-side*angle*std::acos(-1.)/180.;
            const Point eye{-55.,side*110.,80.};
            const Point local{eye.X*std::cos(yaw)+eye.Y*std::sin(yaw),
                              eye.Y*std::cos(yaw)-eye.X*std::sin(yaw),eye.Z};
            const double length=std::hypot(-55.-local.X,local.Y,local.Z);
            const Point ray{(-55.-local.X)/length,-local.Y/length,-local.Z/length};
            assert(std::abs(DoorHit(local,ray,110.,-58.,45.)-length)<1.e-6);
        }
    }
    const Point across{0.,1.,0.};
    assert(!DoorHit(Point{-120.,-100.,0.},across,110.,-60.,40.)); // rear door
    assert(!DoorHit(Point{10.,-100.,0.},across,110.,-60.,40.));   // bonnet
    assert(!DoorHit(Point{-45.,-100.,60.},across,110.,-60.,40.)); // roof
    assert(!DoorHit(Point{-45.,-266.,0.},across,110.,-60.,40.));  // out of reach
    assert(!DoorHit(Point{-45.,100.,0.},across,110.,-60.,40.));   // looking away
    assert(!DoorHit(Point{-45.,-100.,0.},Point{1.,0.,0.},110.,-60.,40.));
    std::cout<<"PASS front door targeting, both layouts and sides, occupied seats and reach\n";
}
