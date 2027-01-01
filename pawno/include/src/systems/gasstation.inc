/*
	Project: GodFather
	File name: systems/gasstation.inc
	Desc: Stacje paliw i dystrybutory.

	Gracz: /tankuj (w aucie przy dystrybutorze, drugi raz przerywa), /stacja (przy ikonie stacji)
	Admin: /addstacja [cena], /usunstacja, /addpompa [ID stacji] [model, 0 = pompa z mapy], /usunpompa
*/

#include <YSI_Coding\y_hooks>

#define MAX_GAS_STATIONS	50
#define MAX_GAS_PUMPS		200

#define GAS_ADMIN_LEVEL		1
#define GAS_PUMP_DIST		6.0		// odleglosc auta od dystrybutora
#define GAS_FILL_STEP		2		// litry na sekunde
#define GAS_MAX_PRICE		100		// maksymalna cena litra
#define GAS_TANK_DEFAULT	60
#define GAS_SELL_PERCENT	70

#define DIALOG_GAS_MENU		460
#define DIALOG_GAS_PETROL	461
#define DIALOG_GAS_DIESEL	462

enum stationInfo {
	gsId,
	gsOwnerId,
	gsOwnerType,		// 0 = na sprzedaz, 1 = gracz
	gsName[32],
	gsPrice,
	gsPetrolPrice,
	gsDieselPrice,
	gsCash,
	gsTax,				// procent od sprzedazy dla miasta
	gsEarn,				// laczny obrot
	Float:gsPos[3],
	STREAMER_TAG_PICKUP:gsPickupId,
	STREAMER_TAG_3D_TEXT_LABEL:gsLabel
};

enum gaspumpInfo {
	gpId,
	gpStationId,
	bool:gpIsActive,
	Float:gpPos[3],
	gpModel,
	Float:gpRot,
	STREAMER_TAG_OBJECT:gpObject,
	STREAMER_TAG_3D_TEXT_LABEL:gpLabel
};

new GasStationInfo[MAX_GAS_STATIONS][stationInfo];
new GasPumpInfo[MAX_GAS_PUMPS][gaspumpInfo];

new GasFillPump[MAX_PLAYERS];		// 0 = nie tankuje
new GasFillVeh[MAX_PLAYERS];
new GasFillLitres[MAX_PLAYERS];
new GasFillCost[MAX_PLAYERS];
new GasMenu[MAX_PLAYERS];

stock Gas_Msg(playerid, const msg[]) {
	SendClientMessage(playerid, COLOR_GREY, msg);
	return 1;
}

stock Gas_Money(playerid, amount) {
	ConsumingMoney[playerid] = 1;
	GivePlayerMoney(playerid, amount);
}

// stacja po ID z bazy; 0 = nie ma
stock Gas_StationByDb(dbid) {
	for(new s = 1; s < MAX_GAS_STATIONS; s++) if(dbid && GasStationInfo[s][gsId] == dbid) return s;
	return 0;
}

stock Gas_Save(s) {
	new query[256];

	format(query, sizeof(query), "UPDATE `GasStation` SET `OwnerID` = '%d', `OwnerType` = '%d', `PetrolPrice` = '%d', `DieselPrice` = '%d', `Cash` = '%d', `Earn` = '%d' WHERE `ID` = '%d'",
		GasStationInfo[s][gsOwnerId], GasStationInfo[s][gsOwnerType], GasStationInfo[s][gsPetrolPrice], GasStationInfo[s][gsDieselPrice],
		GasStationInfo[s][gsCash], GasStationInfo[s][gsEarn], GasStationInfo[s][gsId]);
	mysql_query(query);
}

stock Gas_RefreshStation(s) {
	new str[192];

	DestroyDynamicPickup(GasStationInfo[s][gsPickupId]);
	DestroyDynamic3DTextLabel(GasStationInfo[s][gsLabel]);

	if(GasStationInfo[s][gsOwnerType]) format(str, sizeof(str), "%s (ID %d)\nBenzyna: $%d/l  Diesel: $%d/l\n{AAAAAA}/stacja",
		GasStationInfo[s][gsName], GasStationInfo[s][gsId], GasStationInfo[s][gsPetrolPrice], GasStationInfo[s][gsDieselPrice]);
	else format(str, sizeof(str), "%s (ID %d) na sprzedaz: $%d\nBenzyna: $%d/l  Diesel: $%d/l\n{AAAAAA}/stacja",
		GasStationInfo[s][gsName], GasStationInfo[s][gsId], GasStationInfo[s][gsPrice], GasStationInfo[s][gsPetrolPrice], GasStationInfo[s][gsDieselPrice]);

	GasStationInfo[s][gsPickupId] = CreateDynamicPickup(1239, 1, GasStationInfo[s][gsPos][0], GasStationInfo[s][gsPos][1], GasStationInfo[s][gsPos][2], 0, 0);
	GasStationInfo[s][gsLabel] = CreateDynamic3DTextLabel(str, COLOR_WHITE, GasStationInfo[s][gsPos][0], GasStationInfo[s][gsPos][1], GasStationInfo[s][gsPos][2] + 0.5,
		15.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 0, 0, 0);
}

stock Gas_RefreshPump(p) {
	DestroyDynamic3DTextLabel(GasPumpInfo[p][gpLabel]);

	GasPumpInfo[p][gpLabel] = CreateDynamic3DTextLabel(GasPumpInfo[p][gpIsActive] ? ("Dystrybutor\n{AAAAAA}/tankuj") : ("Dystrybutor nieczynny"),
		COLOR_WHITE, GasPumpInfo[p][gpPos][0], GasPumpInfo[p][gpPos][1], GasPumpInfo[p][gpPos][2] + 0.8, 10.0,
		INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 0, 0, 0);
}

stock Gas_CreatePumpObject(p) {
	if(!GasPumpInfo[p][gpModel]) return;

	GasPumpInfo[p][gpObject] = CreateDynamicObject(GasPumpInfo[p][gpModel], GasPumpInfo[p][gpPos][0], GasPumpInfo[p][gpPos][1],
		GasPumpInfo[p][gpPos][2], 0.0, 0.0, GasPumpInfo[p][gpRot], 0, 0);
}

stock InitGasStationData() {
	new id, row[256], posStr[64];

	mysql_query("SELECT `ID`, `OwnerID`, `OwnerType`, `Name`, `Price`, `PetrolPrice`, `DieselPrice`, `Cash`, `Tax`, `Earn`, `Pos` FROM `GasStation` ORDER BY `ID`");
	mysql_store_result();

	if(mysql_result_stored()) {
		while(id < MAX_GAS_STATIONS - 1 && mysql_fetch_row(row, "|")) {
			id++;

			sscanf(row, "p<|>iiis[32]iiiiiis[64]",
				GasStationInfo[id][gsId], GasStationInfo[id][gsOwnerId], GasStationInfo[id][gsOwnerType], GasStationInfo[id][gsName],
				GasStationInfo[id][gsPrice], GasStationInfo[id][gsPetrolPrice], GasStationInfo[id][gsDieselPrice],
				GasStationInfo[id][gsCash], GasStationInfo[id][gsTax], GasStationInfo[id][gsEarn], posStr);

			sscanf(posStr, "p<,>fff", GasStationInfo[id][gsPos][0], GasStationInfo[id][gsPos][1], GasStationInfo[id][gsPos][2]);
		}
	}
	mysql_free_result();

	for(new s = 1; s <= id; s++) Gas_RefreshStation(s);

	printf("[STACJE PALIW] Wczytano %d stacji paliw.", id);
	return 1;
}

stock InitGasPumpData() {
	new id, row[192], posStr[64], active;

	mysql_query("SELECT `ID`, `stationId`, `isActive`, `Pos`, `Model`, `Rot` FROM `GasPump` ORDER BY `ID`");
	mysql_store_result();

	if(mysql_result_stored()) {
		while(id < MAX_GAS_PUMPS - 1 && mysql_fetch_row(row, "|")) {
			id++;

			sscanf(row, "p<|>iiis[64]if", GasPumpInfo[id][gpId], GasPumpInfo[id][gpStationId], active, posStr,
				GasPumpInfo[id][gpModel], GasPumpInfo[id][gpRot]);
			sscanf(posStr, "p<,>fff", GasPumpInfo[id][gpPos][0], GasPumpInfo[id][gpPos][1], GasPumpInfo[id][gpPos][2]);

			GasPumpInfo[id][gpIsActive] = (active != 0);
			Iter_Add(GasPumpItter, id);
		}
	}
	mysql_free_result();

	foreach(new p : GasPumpItter) {
		Gas_CreatePumpObject(p);
		Gas_RefreshPump(p);
	}

	printf("[STACJE PALIW] Wczytano %d dystrybutorow.", id);
	return 1;
}

// najblizszy dystrybutor w zasiegu; -1 = brak
stock GetClosestGasPump(playerid) {
	new best = -1, Float:dist = GAS_PUMP_DIST, Float:t;

	if(GetPlayerInterior(playerid) != 0 || GetPlayerVirtualWorld(playerid) != 0) return -1;

	foreach(new p : GasPumpItter) {
		t = GetPlayerDistanceFromPoint(playerid, GasPumpInfo[p][gpPos][0], GasPumpInfo[p][gpPos][1], GasPumpInfo[p][gpPos][2]);

		if(t < dist) {
			dist = t;
			best = p;
		}
	}
	return best;
}

stock Gas_TankSize(v) {
	switch(VehicleInfo[v][vModelID]) {
		case 403, 514, 515: return floatround(TRUCK_FUEL_TANK);
		case 414, 431, 437, 456, 498, 499: return 100;
	}
	return GAS_TANK_DEFAULT;
}

stock Gas_Stop(playerid) {
	if(!GasFillPump[playerid]) return;

	new str[128], query[128], v = GasFillVeh[playerid];

	GasFillPump[playerid] = 0;

	if(VehicleInfo[v][vID] > 0) {
		format(query, sizeof(query), "UPDATE `Vehicles` SET `Fuel` = '%f' WHERE `ID` = '%d'", VehicleInfo[v][vFuel], VehicleInfo[v][vID]);
		mysql_query(query);
	}

	format(str, sizeof(str), "Stacja: Zatankowano %d l za $%d.", GasFillLitres[playerid], GasFillCost[playerid]);
	SendClientMessage(playerid, COLOR_GREEN, str);
}

task Gas_Fill[1000]() {
	new engine, lights, alarm, doors, bonnet, boot, objective;

	for(new i = 0; i < MAX_PLAYERS; i++) {
		if(!GasFillPump[i] || !IsPlayerConnected(i)) continue;

		new p = GasFillPump[i], v = GasFillVeh[i], s = Gas_StationByDb(GasPumpInfo[p][gpStationId]);

		GetVehicleParamsEx(v, engine, lights, alarm, doors, bonnet, boot, objective);

		if(!s || !GasPumpInfo[p][gpIsActive] || GetPlayerState(i) != PLAYER_STATE_DRIVER || GetPlayerVehicleID(i) != v
			|| engine == 1 || GetClosestGasPump(i) != p) {
			Gas_Stop(i);
			continue;
		}

		new price = (VehicleInfo[v][vEngineType] == 1) ? GasStationInfo[s][gsDieselPrice] : GasStationInfo[s][gsPetrolPrice];
		new litres = floatround(float(Gas_TankSize(v)) - VehicleInfo[v][vFuel], floatround_ceil);

		if(litres > GAS_FILL_STEP) litres = GAS_FILL_STEP;
		if(price > 0 && litres > GetPlayerMoney(i) / price) litres = GetPlayerMoney(i) / price;

		if(litres <= 0) {
			Gas_Stop(i);
			continue;
		}

		new cost = litres * price, tax = cost * GasStationInfo[s][gsTax] / 100;

		GivePlayerMoney(i, -cost);
		VehicleInfo[v][vFuel] += float(litres);
		if(VehicleInfo[v][vFuel] > float(Gas_TankSize(v))) VehicleInfo[v][vFuel] = float(Gas_TankSize(v));

		Tax += tax;
		GasStationInfo[s][gsCash] += cost - tax;
		GasStationInfo[s][gsEarn] += cost;
		Gas_Save(s);

		GasFillLitres[i] += litres;
		GasFillCost[i] += cost;

		new str[96];
		format(str, sizeof(str), "~w~Tankowanie: ~y~%.0f / %d l~n~~w~Koszt: ~g~$%d", VehicleInfo[v][vFuel], Gas_TankSize(v), GasFillCost[i]);
		GameTextForPlayer(i, str, 1100, 3);
	}
}

CMD:tankuj(playerid, params[]) {
	if(!gPlayerLogged[playerid]) return 1;

	if(GasFillPump[playerid]) {
		Gas_Stop(playerid);
		return 1;
	}
	if(GetPlayerState(playerid) != PLAYER_STATE_DRIVER) return Gas_Msg(playerid, "Stacja: Musisz siedziec za kierownica.");

	new p = GetClosestGasPump(playerid), v = GetPlayerVehicleID(playerid);
	new engine, lights, alarm, doors, bonnet, boot, objective;

	if(p == -1 || !GasPumpInfo[p][gpIsActive] || !Gas_StationByDb(GasPumpInfo[p][gpStationId])) return Gas_Msg(playerid, "Stacja: Nie ma tu czynnego dystrybutora.");
	if(v < 1 || v >= MAX_VEHICLES || (VehicleInfo[v][vEngineType] != 0 && VehicleInfo[v][vEngineType] != 1)) return Gas_Msg(playerid, "Stacja: Tego pojazdu tu nie zatankujesz.");

	GetVehicleParamsEx(v, engine, lights, alarm, doors, bonnet, boot, objective);
	if(engine == 1) return Gas_Msg(playerid, "Stacja: Najpierw zgas silnik.");
	if(VehicleInfo[v][vFuel] >= float(Gas_TankSize(v))) return Gas_Msg(playerid, "Stacja: Bak jest pelny.");

	GasFillPump[playerid] = p;
	GasFillVeh[playerid] = v;
	GasFillLitres[playerid] = 0;
	GasFillCost[playerid] = 0;
	return Gas_Msg(playerid, "Stacja: Tankowanie rozpoczete. /tankuj przerywa.");
}

// ---------------------------------------------------------------------------
// Wlasciciel
// ---------------------------------------------------------------------------
stock Gas_AtStation(playerid) {
	for(new s = 1; s < MAX_GAS_STATIONS; s++) {
		if(GasStationInfo[s][gsId] && IsPlayerInRangeOfPoint(playerid, 2.5, GasStationInfo[s][gsPos][0], GasStationInfo[s][gsPos][1], GasStationInfo[s][gsPos][2])
			&& GetPlayerInterior(playerid) == 0 && GetPlayerVirtualWorld(playerid) == 0) return s;
	}
	return 0;
}

stock bool:Gas_IsOwner(playerid, s) {
	return GasStationInfo[s][gsOwnerType] == 1 && PlayerInfo[playerid][pID] > 0 && GasStationInfo[s][gsOwnerId] == PlayerInfo[playerid][pID];
}

stock Gas_ShowMenu(playerid, s) {
	new list[192];

	GasMenu[playerid] = s;

	if(!GasStationInfo[s][gsOwnerType]) format(list, sizeof(list), "Kup za $%d", GasStationInfo[s][gsPrice]);
	else if(Gas_IsOwner(playerid, s)) {
		format(list, sizeof(list), "Cena benzyny ($%d)\nCena diesla ($%d)\nWyplac gotowke ($%d)\nWlacz/wylacz dystrybutory\nSprzedaj stacje",
			GasStationInfo[s][gsPetrolPrice], GasStationInfo[s][gsDieselPrice], GasStationInfo[s][gsCash]);
	}
	else return Gas_Msg(playerid, "Stacja: To nie jest Twoja stacja.");

	return osrp_ShowPlayerDialog(playerid, DIALOG_GAS_MENU, DIALOG_STYLE_LIST, GasStationInfo[s][gsName], list, "Wybierz", "Zamknij");
}

hook OnDialogResponse(playerid, dialogid, response, listitem, inputtext[]) {
	if(dialogid < DIALOG_GAS_MENU || dialogid > DIALOG_GAS_DIESEL) return Y_HOOKS_CONTINUE_RETURN_1;
	if(PlayerInfo[playerid][pDialog] != dialogid || !response) return Y_HOOKS_BREAK_RETURN_1;

	new s = GasMenu[playerid];

	if(!s || Gas_AtStation(playerid) != s) return Y_HOOKS_BREAK_RETURN_1;

	if(dialogid == DIALOG_GAS_MENU && !GasStationInfo[s][gsOwnerType]) {
		if(PlayerInfo[playerid][pID] <= 0 || GetPlayerMoney(playerid) < GasStationInfo[s][gsPrice]) {
			Gas_Msg(playerid, "Stacja: Nie stac Cie.");
			return Y_HOOKS_BREAK_RETURN_1;
		}
		Gas_Money(playerid, -GasStationInfo[s][gsPrice]);
		GasStationInfo[s][gsOwnerId] = PlayerInfo[playerid][pID];
		GasStationInfo[s][gsOwnerType] = 1;
		Gas_Save(s);
		Gas_RefreshStation(s);
		Gas_Msg(playerid, "Stacja: Kupiles stacje.");
		return Y_HOOKS_BREAK_RETURN_1;
	}

	if(!Gas_IsOwner(playerid, s)) return Y_HOOKS_BREAK_RETURN_1;

	if(dialogid == DIALOG_GAS_MENU) {
		switch(listitem) {
			case 0: osrp_ShowPlayerDialog(playerid, DIALOG_GAS_PETROL, DIALOG_STYLE_INPUT, "Benzyna", "Cena za litr (1-100):", "Zapisz", "Anuluj");
			case 1: osrp_ShowPlayerDialog(playerid, DIALOG_GAS_DIESEL, DIALOG_STYLE_INPUT, "Diesel", "Cena za litr (1-100):", "Zapisz", "Anuluj");
			case 2: {
				new cash = GasStationInfo[s][gsCash];

				if(cash > 0) {
					GasStationInfo[s][gsCash] = 0;
					Gas_Save(s);
					Gas_Money(playerid, cash);
				}
			}
			case 3: {
				foreach(new p : GasPumpItter) {
					if(GasPumpInfo[p][gpStationId] != GasStationInfo[s][gsId]) continue;

					new query[96];

					GasPumpInfo[p][gpIsActive] = !GasPumpInfo[p][gpIsActive];
					format(query, sizeof(query), "UPDATE `GasPump` SET `isActive` = '%d' WHERE `ID` = '%d'", _:GasPumpInfo[p][gpIsActive], GasPumpInfo[p][gpId]);
					mysql_query(query);
					Gas_RefreshPump(p);
				}
				Gas_Msg(playerid, "Stacja: Przelaczono dystrybutory.");
			}
			case 4: {
				new payout = GasStationInfo[s][gsPrice] / 100 * GAS_SELL_PERCENT + GasStationInfo[s][gsCash];

				GasStationInfo[s][gsOwnerId] = 0;
				GasStationInfo[s][gsOwnerType] = 0;
				GasStationInfo[s][gsCash] = 0;
				Gas_Save(s);
				Gas_RefreshStation(s);
				Gas_Money(playerid, payout);
				Gas_Msg(playerid, "Stacja: Sprzedano.");
			}
		}
		return Y_HOOKS_BREAK_RETURN_1;
	}

	new price = strval(inputtext);

	if(price < 1 || price > GAS_MAX_PRICE) {
		Gas_Msg(playerid, "Stacja: Cena musi byc od 1 do 100.");
		return Y_HOOKS_BREAK_RETURN_1;
	}
	if(dialogid == DIALOG_GAS_PETROL) GasStationInfo[s][gsPetrolPrice] = price;
	else GasStationInfo[s][gsDieselPrice] = price;

	Gas_Save(s);
	Gas_RefreshStation(s);
	return Y_HOOKS_BREAK_RETURN_1;
}

hook OnPlayerConnect(playerid) {
	GasFillPump[playerid] = 0;
	return Y_HOOKS_CONTINUE_RETURN_1;
}

hook OnPlayerDisconnect(playerid, reason) {
	Gas_Stop(playerid);
	return Y_HOOKS_CONTINUE_RETURN_1;
}

CMD:stacja(playerid, params[]) {
	new s = Gas_AtStation(playerid);

	if(!gPlayerLogged[playerid]) return 1;
	if(!s) return Gas_Msg(playerid, "Stacja: Podejdz do ikony stacji.");

	Gas_ShowMenu(playerid, s);
	return 1;
}

// ---------------------------------------------------------------------------
// Admin
// ---------------------------------------------------------------------------
stock Gas_IsAdmin(playerid) {
	return gPlayerLogged[playerid] && PlayerInfo[playerid][pAdmin] >= GAS_ADMIN_LEVEL;
}

CMD:addstacja(playerid, params[]) {
	new price, s = 1, query[384], Float:x, Float:y, Float:z;

	if(!Gas_IsAdmin(playerid)) return 1;
	if(sscanf(params, "i", price) || price < 1) return Gas_Msg(playerid, "Uzycie: /addstacja [cena]");

	while(s < MAX_GAS_STATIONS && GasStationInfo[s][gsId]) s++;
	if(s == MAX_GAS_STATIONS) return Gas_Msg(playerid, "Stacja: Limit stacji.");

	GetPlayerPos(playerid, x, y, z);

	format(query, sizeof(query), "INSERT INTO `GasStation` (`OwnerID`, `OwnerType`, `Name`, `Price`, `PetrolPrice`, `DieselPrice`, `Cash`, `Tax`, `Earn`, `Pos`) VALUES ('0', '0', 'Stacja paliw', '%d', '5', '6', '0', '10', '0', '%.2f,%.2f,%.2f')",
		price, x, y, z);
	mysql_query(query);

	GasStationInfo[s][gsId] = mysql_insert_id();
	if(!GasStationInfo[s][gsId]) return Gas_Msg(playerid, "Stacja: Blad bazy danych.");

	GasStationInfo[s][gsOwnerId] = 0;
	GasStationInfo[s][gsOwnerType] = 0;
	format(GasStationInfo[s][gsName], 32, "Stacja paliw");
	GasStationInfo[s][gsPrice] = price;
	GasStationInfo[s][gsPetrolPrice] = 5;
	GasStationInfo[s][gsDieselPrice] = 6;
	GasStationInfo[s][gsCash] = 0;
	GasStationInfo[s][gsTax] = 10;
	GasStationInfo[s][gsEarn] = 0;
	GasStationInfo[s][gsPos][0] = x;
	GasStationInfo[s][gsPos][1] = y;
	GasStationInfo[s][gsPos][2] = z;
	Gas_RefreshStation(s);
	return Gas_Msg(playerid, "Stacja: Dodano. ID widac na napisie.");
}

CMD:addpompa(playerid, params[]) {
	new station, model, p = 1, query[256], Float:x, Float:y, Float:z, Float:a;

	if(!Gas_IsAdmin(playerid)) return 1;
	if(sscanf(params, "ii", station, model) || (model != 0 && (model < 615 || model > 19999))) return Gas_Msg(playerid, "Uzycie: /addpompa [ID stacji] [model, 0 = pompa z mapy, np. 1676]");
	if(!Gas_StationByDb(station)) return Gas_Msg(playerid, "Stacja: Nie ma takiej stacji.");

	while(p < MAX_GAS_PUMPS && Iter_Contains(GasPumpItter, p)) p++;
	if(p == MAX_GAS_PUMPS) return Gas_Msg(playerid, "Stacja: Limit dystrybutorow.");

	GetPlayerPos(playerid, x, y, z);
	GetPlayerFacingAngle(playerid, a);

	format(query, sizeof(query), "INSERT INTO `GasPump` (`stationId`, `isActive`, `Pos`, `Model`, `Rot`) VALUES ('%d', '1', '%.2f,%.2f,%.2f', '%d', '%.2f')",
		station, x, y, z, model, a);
	mysql_query(query);

	GasPumpInfo[p][gpId] = mysql_insert_id();
	if(!GasPumpInfo[p][gpId]) return Gas_Msg(playerid, "Stacja: Blad bazy danych.");

	GasPumpInfo[p][gpStationId] = station;
	GasPumpInfo[p][gpIsActive] = true;
	GasPumpInfo[p][gpPos][0] = x;
	GasPumpInfo[p][gpPos][1] = y;
	GasPumpInfo[p][gpPos][2] = z;
	GasPumpInfo[p][gpModel] = model;
	GasPumpInfo[p][gpRot] = a;
	Iter_Add(GasPumpItter, p);

	// odsuwamy admina, zeby nie utknal w obiekcie
	if(model) SetPlayerPos(playerid, x + 1.5, y, z + 0.5);

	Gas_CreatePumpObject(p);
	Gas_RefreshPump(p);
	return Gas_Msg(playerid, "Stacja: Dodano dystrybutor.");
}

stock Gas_DeletePump(p) {
	new query[96];

	format(query, sizeof(query), "DELETE FROM `GasPump` WHERE `ID` = '%d'", GasPumpInfo[p][gpId]);
	mysql_query(query);

	for(new i = 0; i < MAX_PLAYERS; i++) if(GasFillPump[i] == p) Gas_Stop(i);

	if(GasPumpInfo[p][gpModel]) DestroyDynamicObject(GasPumpInfo[p][gpObject]);
	DestroyDynamic3DTextLabel(GasPumpInfo[p][gpLabel]);
	GasPumpInfo[p][gpId] = 0;
}

CMD:usunpompa(playerid, params[]) {
	if(!Gas_IsAdmin(playerid)) return 1;

	new p = GetClosestGasPump(playerid);

	if(p == -1) return Gas_Msg(playerid, "Stacja: Brak dystrybutora w poblizu.");

	Gas_DeletePump(p);
	Iter_Remove(GasPumpItter, p);
	return Gas_Msg(playerid, "Stacja: Usunieto dystrybutor.");
}

CMD:usunstacja(playerid, params[]) {
	if(!Gas_IsAdmin(playerid)) return 1;

	new s = Gas_AtStation(playerid), query[96];

	if(!s) return Gas_Msg(playerid, "Stacja: Stan przy ikonie stacji.");

	for(new p = 1; p < MAX_GAS_PUMPS; p++) {
		if(!Iter_Contains(GasPumpItter, p) || GasPumpInfo[p][gpStationId] != GasStationInfo[s][gsId]) continue;

		Gas_DeletePump(p);
		Iter_Remove(GasPumpItter, p);
	}

	format(query, sizeof(query), "DELETE FROM `GasStation` WHERE `ID` = '%d'", GasStationInfo[s][gsId]);
	mysql_query(query);

	DestroyDynamicPickup(GasStationInfo[s][gsPickupId]);
	DestroyDynamic3DTextLabel(GasStationInfo[s][gsLabel]);
	GasStationInfo[s][gsId] = 0;
	return Gas_Msg(playerid, "Stacja: Usunieto stacje.");
}
