#include <YSI_Coding\y_hooks>
#include <YSI_Data\y_iterate>

enum E_BUS_STOP_DATA {
    StopName[64],
    Float:StopX,
    Float:StopY,
    Float:StopZ,
    Text3D:StopLabel
}

static 
    BusStops[MAX_BUS_STOPS][E_BUS_STOP_DATA],
    Iterator:BusStopsIter<MAX_BUS_STOPS>;

// API: Funkcja do tworzenia nowych przystanków
stock CreateBusStop(const name[], Float:x, Float:y, Float:z) {
    new id = Iter_Free(BusStopsIter);
    if(id == ITER_NONE) return -1;

    format(BusStops[id][StopName], 64, name);
    BusStops[id][StopX] = x;
    BusStops[id][StopY] = y;
    BusStops[id][StopZ] = z;

    new label_str[128];
    format(label_str, sizeof(label_str), "{FFCC00}[ Przystanek ]\n{FFFFFF}%s\n{AAAAAA}Użyj /rozklad", name);
    
    // Tworzenie dynamicznego tekstu (Streamer Plugin)
    BusStops[id][StopLabel] = CreateDynamic3DTextLabel(label_str, 0xFFFFFFFF, x, y, z + 0.5, 20.0);

    Iter_Add(BusStopsIter, id);
    return id;
}

// Hook: Automatyczne ładowanie przy starcie gamemode
hook OnGameModeInit() {
    CreateBusStop("Unity Station", 1782.12, -1891.54, 13.38);
    CreateBusStop("Pershing Square", 1481.23, -1745.12, 13.54);
    return 1;
}

// Komenda: Sprawdzanie rozkładu jazdy (Pawn.CMD)
CMD:rozklad(playerid, params[]) {
    foreach(new i : BusStopsIter) {
        if(IsPlayerInRangeOfPoint(playerid, BUS_STOP_RANGE, BusStops[i][StopX], BusStops[i][StopY], BusStops[i][StopZ])) {
            new title[64], content[256];
            format(title, sizeof(title), "Rozkład: %s", BusStops[i][StopName]);
            strcat(content, "{FFCC00}Linia 10: {FFFFFF}Centrum (Co 5 min)\n{FFCC00}Linia 22: {FFFFFF}Market (Co 15 min)");
            
            return ShowPlayerDialog(playerid, DIALOG_BUS_STOP, DIALOG_STYLE_MSGBOX, title, content, "Zamknij", "");
        }
    }
    return SendClientMessage(playerid, 0xFF0000FF, "Błąd: Nie jesteś na przystanku!");
}