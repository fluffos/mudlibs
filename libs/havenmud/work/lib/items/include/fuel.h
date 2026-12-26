#ifndef l_fuel_h
#define l_fuel_h

void create();

mixed eventDecreaseFuel(int x);
mixed eventRefuel(int x);

int GetFuelAmount();
int SetFuelAmount(int x);
string GetFuelType();
string SetFuelName(string str);
varargs string GetLong(string val);
int GetMaxFuel();
int SetMaxFuel(int x);
int GetRefuelable();
int SetRefuelable(int x);

/* pure virtual */ string GetShort();

#endif /* l_fuel_h */
