#ifndef l_roommaker_h
#define l_roommaker_h

void create();
void eventAbort();
varargs mixed eventCreateRoom(string file, string climate);
void eventPrintTitle(string title);
void MainMenu();
void MainMenuCommand(string str);
void ClimateMenu();
void ClimateMenuCommand(string cmd);
void TownMenu();
void TownMenuCommand(string cmd);
void PropertiesMenu();
void PropertiesMenuCommand(string cmd, string *props);
void ShortMenu();
void ShortMenuCommand(string str);
void LongMenu();
void LongMenuCommand(string cmd);
void InventoryMenu();
void InventoryMenuCommand(string cmd, string *items);
void ItemsMenu();
void ItemsMenuCommand(string cmd, string *items);
void CompleteItem(string *items);
void PropertiesMenu();
void PropertiesMenuCommand(string cmd, string *props);
void DirsMenu(string type);
void DirsMenuCommand(string cmd, string type, string *sorties);
void ObviousExitsMenu();
void ObviousExitsMenuCommand(string cmd);
void SaveRoom();

varargs string GetValue(mixed val, string str);

#endif /* l_roommaker_h */
