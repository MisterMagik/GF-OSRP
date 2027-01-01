/*
	Project: GodFather
	File name: systems/item.inc
	Desc: Przedmioty i ekwipunek z kategoriami oraz odkladaniem na ziemie.

	Gracz: /p (ekwipunek), /podnies, /bron (chowanie broni), /bagaznik
	Admin: /dajitem [ID] [nr przedmiotu] [ilosc]

	Wymaga tabel z items.sql oraz wywolania Item_Load() w OnGameModeInit.
*/

#include <YSI_Coding\y_hooks>

#define ITEM_ADMIN_LEVEL		1
#define ITEM_MAX_WEIGHT			20000		// limit udzwigu w gramach
#define ITEM_MAX_STACK			100000
#define MAX_GROUND_ITEMS		200
#define ITEM_GROUND_LIFETIME	(48 * 3600)	// po tylu sekundach rzecz z ziemi znika (przy starcie serwera)
#define ITEM_DIST				2.0

#define DIALOG_ITEM_CATS		400
#define DIALOG_ITEM_LIST		401
#define DIALOG_ITEM_ACTION		402
#define DIALOG_ITEM_DROP		403
#define DIALOG_ITEM_GIVE		404
#define DIALOG_ITEM_GROUND		405
#define DIALOG_ITEM_WEAPONS		406
#define DIALOG_TRUNK_MENU		407
#define DIALOG_TRUNK_TAKE		408
#define DIALOG_TRUNK_PUT		409
#define DIALOG_TRUNK_TAKE_QTY	410
#define DIALOG_TRUNK_PUT_QTY	411

#define WEAPON_SLOTS			13
#define WEAPON_MAX_AMMO			500		// ile naboi mozna miec zaladowanych w jednej broni

// ---------------------------------------------------------------------------
// Katalog. ID = pozycja na liscie (zapisywane w bazie!): nowe dopisuj TYLKO na koncu.
// Pierwsze trzy musza odpowiadac towarom z corners.inc.
// ---------------------------------------------------------------------------
#define ITEM_CATS				6
#define ITEM_COUNT				25

#define ITEMCAT_DRUG			0
#define ITEMCAT_FOOD			1
#define ITEMCAT_MED				2
#define ITEMCAT_OTHER			3
#define ITEMCAT_WEAPON			4
#define ITEMCAT_AMMO			5

#define ITEM_MARIJUANA			0
#define ITEM_MATERIALS			8

new const ItemCatName[ITEM_CATS][] = {"Narkotyki", "Jedzenie i picie", "Medyczne", "Rozne", "Bron", "Amunicja"};

enum eItemDef {
	idName[24],
	idCat,
	idWeight,		// gramy za sztuke
	idHeal,			// ile HP daje uzycie
	bool:idUsable,
	idModel,		// obiekt na ziemi
	idWeapon,		// ID broni SA-MP (0 = to nie bron)
	idSlot,			// slot broni w SA-MP
	idAmmo			// nr przedmiotu z amunicja (-1 = biala / nie dotyczy)
};

new const ItemDefs[ITEM_COUNT][eItemDef] = {
	{"Marihuana",	ITEMCAT_DRUG,	1,		10, true,	1578,	0, 0, -1},	// 0
	{"Amfetamina",	ITEMCAT_DRUG,	1,		15, true,	1579,	0, 0, -1},	// 1
	{"Kokaina",		ITEMCAT_DRUG,	1,		20, true,	1575,	0, 0, -1},	// 2
	{"Hamburger",	ITEMCAT_FOOD,	250,	15, true,	2703,	0, 0, -1},	// 3
	{"Pizza",		ITEMCAT_FOOD,	500,	25, true,	1582,	0, 0, -1},	// 4
	{"Woda",		ITEMCAT_FOOD,	500,	5,  true,	1484,	0, 0, -1},	// 5
	{"Bandaz",		ITEMCAT_MED,	100,	20, true,	11747,	0, 0, -1},	// 6
	{"Apteczka",	ITEMCAT_MED,	1000,	60, true,	11738,	0, 0, -1},	// 7
	{"Materialy",	ITEMCAT_OTHER,	10,		0,  false,	1279,	0, 0, -1},	// 8
	{"Kanister",	ITEMCAT_OTHER,	5000,	0,  false,	1650,	0, 0, -1},	// 9
	{"Kij baseball",	ITEMCAT_WEAPON,	1000,	0, true,	336,	5,	1, -1},	// 10
	{"Noz",				ITEMCAT_WEAPON,	300,	0, true,	335,	4,	1, -1},	// 11
	{"Colt 45",			ITEMCAT_WEAPON,	1100,	0, true,	346,	22,	2, 20},	// 12
	{"Desert Eagle",	ITEMCAT_WEAPON,	2000,	0, true,	348,	24,	2, 21},	// 13
	{"Shotgun",			ITEMCAT_WEAPON,	3500,	0, true,	349,	25,	3, 22},	// 14
	{"Uzi",				ITEMCAT_WEAPON,	2500,	0, true,	352,	28,	4, 20},	// 15
	{"MP5",				ITEMCAT_WEAPON,	3000,	0, true,	353,	29,	4, 20},	// 16
	{"AK-47",			ITEMCAT_WEAPON,	4300,	0, true,	355,	30,	5, 23},	// 17
	{"M4",				ITEMCAT_WEAPON,	3400,	0, true,	356,	31,	5, 24},	// 18
	{"Karabin",			ITEMCAT_WEAPON,	4000,	0, true,	357,	33,	6, 23},	// 19
	{"Naboje 9mm",		ITEMCAT_AMMO,	10,		0, true,	2358,	0,	0, -1},	// 20
	{"Naboje .50",		ITEMCAT_AMMO,	20,		0, true,	2358,	0,	0, -1},	// 21
	{"Naboje 12ga",		ITEMCAT_AMMO,	40,		0, true,	2358,	0,	0, -1},	// 22
	{"Naboje 7.62",		ITEMCAT_AMMO,	16,		0, true,	2358,	0,	0, -1},	// 23
	{"Naboje 5.56",		ITEMCAT_AMMO,	12,		0, true,	2358,	0,	0, -1}	// 24
};

enum eGround {
	giSQL,			// 0 = wolny slot
	giItem,
	giQty,
	Float:giX,
	Float:giY,
	Float:giZ,
	giInt,
	giVW,
	STREAMER_TAG_OBJECT:giObject,
	STREAMER_TAG_3D_TEXT_LABEL:giLabel
};

new GroundItem[MAX_GROUND_ITEMS][eGround];
new PlayerItem[MAX_PLAYERS][ITEM_COUNT];
new ItemOwnerChar[MAX_PLAYERS];				// czyj ekwipunek jest w pamieci
new ItemSelCat[MAX_PLAYERS];
new ItemSel[MAX_PLAYERS];
new ItemListMap[MAX_PLAYERS][ITEM_COUNT];
new ItemUseTick[MAX_PLAYERS];
new WpnItem[MAX_PLAYERS][WEAPON_SLOTS];		// nr przedmiotu + 1 (0 = pusty slot)
new WpnAmmo[MAX_PLAYERS][WEAPON_SLOTS];		// stan amunicji wg serwera
new bool:WpnDirty[MAX_PLAYERS][WEAPON_SLOTS];
new WpnGiveTime[MAX_PLAYERS];
new WpnListMap[MAX_PLAYERS][WEAPON_SLOTS];
new ItemSyncCounter;

// ---------------------------------------------------------------------------
// Ekwipunek
// ---------------------------------------------------------------------------
stock Item_Save(playerid, item) {
	new query[192];

	if(PlayerItem[playerid][item] > 0) {
		format(query, sizeof(query), "REPLACE INTO `PlayerItems` (`CharID`, `ItemID`, `Qty`) VALUES ('%d', '%d', '%d')",
			ItemOwnerChar[playerid], item, PlayerItem[playerid][item]);
	} else {
		format(query, sizeof(query), "DELETE FROM `PlayerItems` WHERE `CharID` = '%d' AND `ItemID` = '%d'",
			ItemOwnerChar[playerid], item);
	}
	mysql_query(query);
}

// Wczytuje ekwipunek przy pierwszym uzyciu (takze po zmianie postaci).
stock Item_Ensure(playerid) {
	if(!gPlayerLogged[playerid] || PlayerInfo[playerid][pID] <= 0) return 0;
	if(ItemOwnerChar[playerid] == PlayerInfo[playerid][pID]) return 1;

	if(ItemOwnerChar[playerid]) {	// zmiana postaci (/relog)
		Weapon_Flush(playerid);
		ResetPlayerWeapons(playerid);
	}

	for(new i = 0; i < ITEM_COUNT; i++) PlayerItem[playerid][i] = 0;
	ItemOwnerChar[playerid] = PlayerInfo[playerid][pID];

	new query[128], row[32], item, qty;

	format(query, sizeof(query), "SELECT `ItemID`, `Qty` FROM `PlayerItems` WHERE `CharID` = '%d'", ItemOwnerChar[playerid]);
	mysql_query(query);
	mysql_store_result();

	if(mysql_result_stored()) {
		while(mysql_fetch_row(row, "|")) {
			sscanf(row, "p<|>ii", item, qty);
			if(item >= 0 && item < ITEM_COUNT) PlayerItem[playerid][item] = qty;
		}
	}
	mysql_free_result();

	Weapon_Load(playerid);

	// jednorazowe przeniesienie starych pol pDrugs i pMats do ekwipunku
	if(PlayerInfo[playerid][pDrugs] > 0) {
		PlayerItem[playerid][ITEM_MARIJUANA] += PlayerInfo[playerid][pDrugs];
		PlayerInfo[playerid][pDrugs] = 0;
		Item_Save(playerid, ITEM_MARIJUANA);
	}
	if(PlayerInfo[playerid][pMats] > 0) {
		PlayerItem[playerid][ITEM_MATERIALS] += PlayerInfo[playerid][pMats];
		PlayerInfo[playerid][pMats] = 0;
		Item_Save(playerid, ITEM_MATERIALS);
	}
	return 1;
}

stock Item_Count(playerid, item) {
	if(item < 0 || item >= ITEM_COUNT || !Item_Ensure(playerid)) return 0;
	return PlayerItem[playerid][item];
}

stock Item_Weight(playerid) {
	new total;
	for(new i = 0; i < ITEM_COUNT; i++) total += PlayerItem[playerid][i] * ItemDefs[i][idWeight];

	// wyjeta bron i zaladowane naboje tez waza
	for(new s = 0; s < WEAPON_SLOTS; s++) {
		new item = WpnItem[playerid][s] - 1;
		if(item < 0) continue;

		total += ItemDefs[item][idWeight];
		if(ItemDefs[item][idAmmo] != -1) total += WpnAmmo[playerid][s] * ItemDefs[ItemDefs[item][idAmmo]][idWeight];
	}
	return total;
}

// Zwraca 1 po dodaniu, 0 gdy sie nie zmiesci.
stock Item_Add(playerid, item, qty) {
	if(item < 0 || item >= ITEM_COUNT || qty < 1 || qty > ITEM_MAX_STACK || !Item_Ensure(playerid)) return 0;
	if(Item_Weight(playerid) + qty * ItemDefs[item][idWeight] > ITEM_MAX_WEIGHT) return 0;

	PlayerItem[playerid][item] += qty;
	Item_Save(playerid, item);
	return 1;
}

// Zwraca, ile faktycznie zabrano.
stock Item_Remove(playerid, item, qty) {
	new have = Item_Count(playerid, item);

	if(qty > have) qty = have;
	if(qty <= 0) return 0;

	PlayerItem[playerid][item] -= qty;
	Item_Save(playerid, item);
	return qty;
}

// ---------------------------------------------------------------------------
// Bron. Zasada przeciw duplikacji: przedmiot jest ALBO w PlayerItems, ALBO w PlayerWeapons,
// a amunicje liczy serwer i moze ona tylko malec.
// ---------------------------------------------------------------------------
stock Weapon_Save(playerid, slot) {
	new query[192];

	if(WpnItem[playerid][slot]) {
		format(query, sizeof(query), "REPLACE INTO `PlayerWeapons` (`CharID`, `Slot`, `ItemID`, `Ammo`) VALUES ('%d', '%d', '%d', '%d')",
			ItemOwnerChar[playerid], slot, WpnItem[playerid][slot] - 1, WpnAmmo[playerid][slot]);
	} else {
		format(query, sizeof(query), "DELETE FROM `PlayerWeapons` WHERE `CharID` = '%d' AND `Slot` = '%d'",
			ItemOwnerChar[playerid], slot);
	}
	mysql_query(query);
	WpnDirty[playerid][slot] = false;
}

stock Weapon_Flush(playerid) {
	if(!ItemOwnerChar[playerid]) return;
	for(new s = 0; s < WEAPON_SLOTS; s++) if(WpnDirty[playerid][s]) Weapon_Save(playerid, s);
}

stock Weapon_Load(playerid) {
	new query[128], row[48], slot, item, ammo;

	for(new s = 0; s < WEAPON_SLOTS; s++) {
		WpnItem[playerid][s] = 0;
		WpnAmmo[playerid][s] = 0;
		WpnDirty[playerid][s] = false;
	}

	format(query, sizeof(query), "SELECT `Slot`, `ItemID`, `Ammo` FROM `PlayerWeapons` WHERE `CharID` = '%d'", ItemOwnerChar[playerid]);
	mysql_query(query);
	mysql_store_result();

	if(mysql_result_stored()) {
		while(mysql_fetch_row(row, "|")) {
			sscanf(row, "p<|>iii", slot, item, ammo);
			if(slot < 0 || slot >= WEAPON_SLOTS || item < 0 || item >= ITEM_COUNT) continue;

			WpnItem[playerid][slot] = item + 1;
			WpnAmmo[playerid][slot] = ammo;
		}
	}
	mysql_free_result();
}

stock Weapon_GiveToClient(playerid, slot) {
	new item = WpnItem[playerid][slot] - 1;

	if(item < 0) return;

	new weapon = ItemDefs[item][idWeapon];
	new ammo = (ItemDefs[item][idAmmo] == -1) ? 1 : WpnAmmo[playerid][slot];

	if(ammo < 1) return;

	GivePlayerWeapon(playerid, weapon, ammo);
	SetPlayerAmmo(playerid, weapon, ammo);	// GivePlayerWeapon dodaje, wiec ustawiamy dokladnie
	WpnGiveTime[playerid] = gettime();
}

// SA-MP nie ma zabierania jednej broni: czyscimy wszystko i oddajemy pozostale.
stock Weapon_TakeFromClient(playerid, removeSlot) {
	new weapon[WEAPON_SLOTS], ammo[WEAPON_SLOTS];

	for(new s = 0; s < WEAPON_SLOTS; s++) GetPlayerWeaponData(playerid, s, weapon[s], ammo[s]);
	ResetPlayerWeapons(playerid);

	for(new s = 0; s < WEAPON_SLOTS; s++) {
		if(s == removeSlot) continue;

		if(WpnItem[playerid][s]) Weapon_GiveToClient(playerid, s);
		else if(weapon[s] && ammo[s] > 0) GivePlayerWeapon(playerid, weapon[s], ammo[s]);
	}
}

stock Weapon_Load_Ammo(playerid, slot, ammoItem) {
	new qty = WEAPON_MAX_AMMO - WpnAmmo[playerid][slot];

	qty = Item_Remove(playerid, ammoItem, qty);
	if(!qty) return 0;

	WpnAmmo[playerid][slot] += qty;
	Weapon_Save(playerid, slot);
	return qty;
}

stock Weapon_Equip(playerid, item) {
	if(!Item_CanAct(playerid) || Item_Count(playerid, item) < 1) return 0;

	new slot = ItemDefs[item][idSlot], ammoItem = ItemDefs[item][idAmmo], str[128];

	if(WpnItem[playerid][slot]) {
		SendClientMessage(playerid, COLOR_GREY, "Bron: Masz juz wyjeta bron tego rodzaju. Schowaj ja: /bron.");
		return 0;
	}
	if(ammoItem != -1 && Item_Count(playerid, ammoItem) < 1) {
		format(str, sizeof(str), "Bron: Potrzebujesz amunicji: %s.", ItemDefs[ammoItem][idName]);
		SendClientMessage(playerid, COLOR_GREY, str);
		return 0;
	}

	// najpierw zabieramy z ekwipunku, dopiero potem dajemy do reki
	if(!Item_Remove(playerid, item, 1)) return 0;

	WpnItem[playerid][slot] = item + 1;
	WpnAmmo[playerid][slot] = 0;
	Weapon_Save(playerid, slot);

	if(ammoItem != -1) Weapon_Load_Ammo(playerid, slot, ammoItem);
	Weapon_GiveToClient(playerid, slot);

	format(str, sizeof(str), "Bron: Wyjales %s (amunicja: %d).", ItemDefs[item][idName], WpnAmmo[playerid][slot]);
	SendClientMessage(playerid, COLOR_GREEN, str);
	return 1;
}

stock Weapon_Holster(playerid, slot) {
	if(!Item_CanAct(playerid) || !WpnItem[playerid][slot]) return 0;

	new item = WpnItem[playerid][slot] - 1, ammo = WpnAmmo[playerid][slot], ammoItem = ItemDefs[item][idAmmo], str[128];

	Weapon_TakeFromClient(playerid, slot);

	WpnItem[playerid][slot] = 0;
	WpnAmmo[playerid][slot] = 0;
	Weapon_Save(playerid, slot);

	// bez limitu wagi: wyjeta bron i tak liczy sie do udzwigu
	PlayerItem[playerid][item]++;
	Item_Save(playerid, item);

	if(ammoItem != -1 && ammo > 0) {
		PlayerItem[playerid][ammoItem] += ammo;
		Item_Save(playerid, ammoItem);
	}

	format(str, sizeof(str), "Bron: Schowales %s.", ItemDefs[item][idName]);
	SendClientMessage(playerid, COLOR_GREEN, str);
	return 1;
}

// Uzycie paczki naboi: doladowuje wyjeta bron.
stock Weapon_Reload(playerid, ammoItem) {
	if(!Item_CanAct(playerid)) return 0;

	for(new s = 0; s < WEAPON_SLOTS; s++) {
		if(!WpnItem[playerid][s] || ItemDefs[WpnItem[playerid][s] - 1][idAmmo] != ammoItem) continue;
		if(WpnAmmo[playerid][s] >= WEAPON_MAX_AMMO) continue;

		if(!Weapon_Load_Ammo(playerid, s, ammoItem)) return 0;
		Weapon_GiveToClient(playerid, s);
		SendClientMessage(playerid, COLOR_GREEN, "Bron: Doladowano.");
		return 1;
	}
	SendClientMessage(playerid, COLOR_GREY, "Bron: Nie masz wyjetej broni, do ktorej pasuje ta amunicja.");
	return 0;
}

stock Weapon_ShowList(playerid) {
	if(!Item_Ensure(playerid)) return 0;

	new list[512], line[64], n;

	strcat(list, "Bron\tAmunicja\n");

	for(new s = 0; s < WEAPON_SLOTS; s++) {
		if(!WpnItem[playerid][s]) continue;

		format(line, sizeof(line), "%s\t%d\n", ItemDefs[WpnItem[playerid][s] - 1][idName], WpnAmmo[playerid][s]);
		strcat(list, line);
		WpnListMap[playerid][n++] = s;
	}

	if(!n) return SendClientMessage(playerid, COLOR_GREY, "Bron: Nie masz wyjetej broni. Wyjmiesz ja przez /p.");

	for(new i = n; i < WEAPON_SLOTS; i++) WpnListMap[playerid][i] = -1;

	return osrp_ShowPlayerDialog(playerid, DIALOG_ITEM_WEAPONS, DIALOG_STYLE_TABLIST_HEADERS, "Wyjeta bron", list, "Schowaj", "Zamknij");
}

task Weapon_Sync[1000]() {
	new weapon, ammo, now = gettime();
	new bool:save = (++ItemSyncCounter % 5 == 0);

	for(new p = 0; p < MAX_PLAYERS; p++) {
		if(!IsPlayerConnected(p) || !gPlayerLogged[p] || !ItemOwnerChar[p]) continue;
		if(ItemOwnerChar[p] != PlayerInfo[p][pID]) continue;

		// po nadaniu broni czekamy, az klient odesle aktualne dane
		if(now - WpnGiveTime[p] > 3 && !PlayerPaintballing[p]) {
			for(new s = 0; s < WEAPON_SLOTS; s++) {
				if(!WpnItem[p][s] || ItemDefs[WpnItem[p][s] - 1][idAmmo] == -1) continue;

				GetPlayerWeaponData(p, s, weapon, ammo);

				if(weapon == ItemDefs[WpnItem[p][s] - 1][idWeapon] && ammo >= 0 && ammo < WpnAmmo[p][s]) {
					WpnAmmo[p][s] = ammo;
					WpnDirty[p][s] = true;
				}
			}
		}
		if(save) Weapon_Flush(p);
	}
}

hook OnPlayerWeaponShot(playerid, weaponid, hittype, hitid, Float:fX, Float:fY, Float:fZ) {
	if(PlayerPaintballing[playerid]) return Y_HOOKS_CONTINUE_RETURN_1;

	for(new s = 0; s < WEAPON_SLOTS; s++) {
		if(!WpnItem[playerid][s] || ItemDefs[WpnItem[playerid][s] - 1][idWeapon] != weaponid) continue;

		if(WpnAmmo[playerid][s] > 0) {
			WpnAmmo[playerid][s]--;
			WpnDirty[playerid][s] = true;
		}
		break;
	}
	return Y_HOOKS_CONTINUE_RETURN_1;
}

// Po spawnie gamemode czysci bron (SetPlayerWeapons), wiec oddajemy ja z opoznieniem.
forward Weapon_Restore(playerid);
public Weapon_Restore(playerid) {
	if(!IsPlayerConnected(playerid) || !Item_Ensure(playerid)) return 0;
	if(PlayerInfo[playerid][pJailed] > 0 || PlayerPaintballing[playerid]) return 0;

	for(new s = 0; s < WEAPON_SLOTS; s++) Weapon_GiveToClient(playerid, s);
	return 1;
}

hook OnPlayerSpawn(playerid) {
	SetTimerEx("Weapon_Restore", 1500, false, "i", playerid);
	return Y_HOOKS_CONTINUE_RETURN_1;
}

hook OnPlayerDisconnect(playerid, reason) {
	Weapon_Flush(playerid);
	ItemOwnerChar[playerid] = 0;
	return Y_HOOKS_CONTINUE_RETURN_1;
}

// ---------------------------------------------------------------------------
// Przedmioty na ziemi
// ---------------------------------------------------------------------------
stock Item_FreeGround() {
	for(new i = 0; i < MAX_GROUND_ITEMS; i++) if(!GroundItem[i][giSQL]) return i;
	return -1;
}

stock Item_CreateVisual(g) {
	new str[96], item = GroundItem[g][giItem];

	GroundItem[g][giObject] = CreateDynamicObject(ItemDefs[item][idModel], GroundItem[g][giX], GroundItem[g][giY], GroundItem[g][giZ] - 0.92,
		0.0, 0.0, 0.0, GroundItem[g][giVW], GroundItem[g][giInt]);

	format(str, sizeof(str), "%s x%d\n{AAAAAA}/podnies", ItemDefs[item][idName], GroundItem[g][giQty]);
	GroundItem[g][giLabel] = CreateDynamic3DTextLabel(str, COLOR_WHITE, GroundItem[g][giX], GroundItem[g][giY], GroundItem[g][giZ] - 0.6,
		8.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, GroundItem[g][giVW], GroundItem[g][giInt]);
}

stock Item_DeleteGround(g) {
	new query[96];

	format(query, sizeof(query), "DELETE FROM `GroundItems` WHERE `ID` = '%d'", GroundItem[g][giSQL]);
	mysql_query(query);

	DestroyDynamicObject(GroundItem[g][giObject]);
	DestroyDynamic3DTextLabel(GroundItem[g][giLabel]);
	GroundItem[g][giSQL] = 0;
}

stock Item_Load() {
	new query[128], row[128], g;

	format(query, sizeof(query), "DELETE FROM `GroundItems` WHERE `Dropped` < '%d'", gettime() - ITEM_GROUND_LIFETIME);
	mysql_query(query);

	mysql_query("SELECT `ID`, `ItemID`, `Qty`, `PosX`, `PosY`, `PosZ`, `Interior`, `World` FROM `GroundItems`");
	mysql_store_result();

	if(mysql_result_stored()) {
		while(g < MAX_GROUND_ITEMS && mysql_fetch_row(row, "|")) {
			new id, item, qty, Float:x, Float:y, Float:z, interior, vw;

			sscanf(row, "p<|>iiifffii", id, item, qty, x, y, z, interior, vw);
			if(item < 0 || item >= ITEM_COUNT) continue;

			GroundItem[g][giSQL] = id;
			GroundItem[g][giItem] = item;
			GroundItem[g][giQty] = qty;
			GroundItem[g][giX] = x;
			GroundItem[g][giY] = y;
			GroundItem[g][giZ] = z;
			GroundItem[g][giInt] = interior;
			GroundItem[g][giVW] = vw;
			Item_CreateVisual(g);
			g++;
		}
	}
	mysql_free_result();

	printf("[ITEMS] Wczytano %d przedmiotow z ziemi.", g);
}

stock Item_CanAct(playerid) {
	if(!Item_Ensure(playerid)) return 0;

	if(GetPlayerState(playerid) != PLAYER_STATE_ONFOOT || PlayerInfo[playerid][pJailTime] > 0) {
		SendClientMessage(playerid, COLOR_GREY, "Ekwipunek: Nie mozesz tego teraz zrobic.");
		return 0;
	}
	return 1;
}

stock Item_Drop(playerid, item, qty) {
	if(!Item_CanAct(playerid)) return 0;

	if(qty < 1 || qty > Item_Count(playerid, item)) {
		SendClientMessage(playerid, COLOR_GREY, "Ekwipunek: Nie masz tylu sztuk.");
		return 0;
	}

	new g = Item_FreeGround();
	if(g == -1) {
		SendClientMessage(playerid, COLOR_GREY, "Ekwipunek: Na ziemi lezy juz za duzo rzeczy.");
		return 0;
	}

	new query[256], Float:x, Float:y, Float:z;

	GetPlayerPos(playerid, x, y, z);

	GroundItem[g][giItem] = item;
	GroundItem[g][giQty] = qty;
	GroundItem[g][giX] = x;
	GroundItem[g][giY] = y;
	GroundItem[g][giZ] = z;
	GroundItem[g][giInt] = GetPlayerInterior(playerid);
	GroundItem[g][giVW] = GetPlayerVirtualWorld(playerid);

	format(query, sizeof(query), "INSERT INTO `GroundItems` (`ItemID`, `Qty`, `PosX`, `PosY`, `PosZ`, `Interior`, `World`, `Dropped`) VALUES ('%d', '%d', '%f', '%f', '%f', '%d', '%d', '%d')",
		item, qty, x, y, z, GroundItem[g][giInt], GroundItem[g][giVW], gettime());
	mysql_query(query);

	GroundItem[g][giSQL] = mysql_insert_id();
	if(!GroundItem[g][giSQL]) {
		SendClientMessage(playerid, COLOR_GREY, "Ekwipunek: Blad bazy danych.");
		return 0;
	}

	Item_Remove(playerid, item, qty);
	Item_CreateVisual(g);

	ApplyAnimation(playerid, "BOMBER", "BOM_Plant", 4.1, 0, 0, 0, 0, 0, 1);

	format(query, sizeof(query), "Ekwipunek: Odlozyles %s x%d.", ItemDefs[item][idName], qty);
	SendClientMessage(playerid, COLOR_GREEN, query);
	return 1;
}

stock Item_IsNear(playerid, g) {
	return GroundItem[g][giSQL]
		&& GetPlayerInterior(playerid) == GroundItem[g][giInt]
		&& GetPlayerVirtualWorld(playerid) == GroundItem[g][giVW]
		&& IsPlayerInRangeOfPoint(playerid, ITEM_DIST, GroundItem[g][giX], GroundItem[g][giY], GroundItem[g][giZ]);
}

stock Item_Pickup(playerid, g) {
	if(!Item_CanAct(playerid)) return 0;

	if(!Item_IsNear(playerid, g)) {
		SendClientMessage(playerid, COLOR_GREY, "Ekwipunek: Tej rzeczy nie ma w poblizu.");
		return 0;
	}

	new str[96], item = GroundItem[g][giItem], qty = GroundItem[g][giQty];

	if(!Item_Add(playerid, item, qty)) {
		SendClientMessage(playerid, COLOR_GREY, "Ekwipunek: Nie udzwigniesz tego.");
		return 0;
	}

	Item_DeleteGround(g);
	ApplyAnimation(playerid, "BOMBER", "BOM_Plant", 4.1, 0, 0, 0, 0, 0, 1);

	format(str, sizeof(str), "Ekwipunek: Podniosles %s x%d.", ItemDefs[item][idName], qty);
	SendClientMessage(playerid, COLOR_GREEN, str);
	return 1;
}

// ---------------------------------------------------------------------------
// Uzywanie i przekazywanie
// ---------------------------------------------------------------------------
stock Item_Use(playerid, item) {
	if(!Item_Ensure(playerid) || !ItemDefs[item][idUsable]) return 0;
	if(PlayerInfo[playerid][pJailTime] > 0) return 0;

	if(ItemDefs[item][idCat] == ITEMCAT_WEAPON) return Weapon_Equip(playerid, item);
	if(ItemDefs[item][idCat] == ITEMCAT_AMMO) return Weapon_Reload(playerid, item);

	if(gettime() - ItemUseTick[playerid] < 5) {
		SendClientMessage(playerid, COLOR_GREY, "Ekwipunek: Odczekaj chwile.");
		return 0;
	}
	if(!Item_Remove(playerid, item, 1)) return 0;

	ItemUseTick[playerid] = gettime();

	new Float:hp, str[96];

	GetPlayerHealth(playerid, hp);
	hp += float(ItemDefs[item][idHeal]);
	if(hp > 100.0) hp = 100.0;
	SetPlayerHealth(playerid, hp);

	format(str, sizeof(str), "Ekwipunek: Uzyles: %s (+%d HP).", ItemDefs[item][idName], ItemDefs[item][idHeal]);
	SendClientMessage(playerid, COLOR_GREEN, str);
	return 1;
}

stock Item_Give(playerid, targetid, item, qty) {
	if(!Item_CanAct(playerid)) return 0;

	new Float:x, Float:y, Float:z, str[128];

	if(targetid == playerid || !IsPlayerConnected(targetid) || !Item_Ensure(targetid)) {
		SendClientMessage(playerid, COLOR_GREY, "Ekwipunek: Nie ma takiego gracza.");
		return 0;
	}

	GetPlayerPos(targetid, x, y, z);

	if(!IsPlayerInRangeOfPoint(playerid, 3.0, x, y, z) || GetPlayerInterior(playerid) != GetPlayerInterior(targetid)
		|| GetPlayerVirtualWorld(playerid) != GetPlayerVirtualWorld(targetid)) {
		SendClientMessage(playerid, COLOR_GREY, "Ekwipunek: Ten gracz jest za daleko.");
		return 0;
	}

	if(qty < 1 || qty > Item_Count(playerid, item)) {
		SendClientMessage(playerid, COLOR_GREY, "Ekwipunek: Nie masz tylu sztuk.");
		return 0;
	}

	if(!Item_Add(targetid, item, qty)) {
		SendClientMessage(playerid, COLOR_GREY, "Ekwipunek: Ten gracz tego nie udzwignie.");
		return 0;
	}
	Item_Remove(playerid, item, qty);

	format(str, sizeof(str), "Ekwipunek: Dales %s x%d graczowi %s.", ItemDefs[item][idName], qty, PlayerInfo[targetid][pName]);
	SendClientMessage(playerid, COLOR_GREEN, str);
	format(str, sizeof(str), "Ekwipunek: %s dal Ci %s x%d.", PlayerInfo[playerid][pName], ItemDefs[item][idName], qty);
	SendClientMessage(targetid, COLOR_GREEN, str);
	return 1;
}

// ---------------------------------------------------------------------------
// Bagazniki (tylko pojazdy graczy). Zawartosc zawsze czytana z bazy, bez kopii w pamieci.
// ---------------------------------------------------------------------------
#define TRUNK_DEFAULT_KG		50

// { model, pojemnosc w kg }. Modele spoza listy maja TRUNK_DEFAULT_KG. 0 = brak schowka.
new const TrunkSizes[][2] = {
	// rowery
	{481, 0}, {509, 0}, {510, 0},
	// motocykle i skutery
	{448, 5}, {461, 5}, {462, 5}, {463, 5}, {468, 5}, {471, 5}, {521, 5}, {522, 5}, {523, 5}, {581, 5}, {586, 5},
	// sportowe
	{402, 25}, {411, 20}, {415, 20}, {429, 20}, {451, 20}, {541, 20},
	// terenowe
	{400, 100}, {489, 100}, {505, 100}, {579, 100},
	// pickupy
	{422, 150}, {478, 150}, {543, 150}, {554, 150},
	// vany
	{413, 200}, {440, 200}, {459, 200}, {482, 200},
	// ciezarowki
	{414, 400}, {456, 400}, {498, 400}, {499, 400}
};

new TrunkVeh[MAX_PLAYERS];
new TrunkSQL[MAX_PLAYERS];
new TrunkItem[MAX_PLAYERS];

stock Trunk_Capacity(model) {
	for(new i = 0; i < sizeof(TrunkSizes); i++) if(TrunkSizes[i][0] == model) return TrunkSizes[i][1] * 1000;
	return TRUNK_DEFAULT_KG * 1000;
}

stock Trunk_IsAtRear(playerid, v) {
	new Float:x, Float:y, Float:z, Float:a, Float:sx, Float:sy, Float:sz;

	if(!GetVehiclePos(v, x, y, z)) return 0;
	if(GetPlayerVirtualWorld(playerid) != GetVehicleVirtualWorld(v)) return 0;

	GetVehicleZAngle(v, a);
	GetVehicleModelInfo(GetVehicleModel(v), VEHICLE_MODEL_INFO_SIZE, sx, sy, sz);

	x += (sy / 2.0 + 0.3) * floatsin(a, degrees);
	y -= (sy / 2.0 + 0.3) * floatcos(a, degrees);

	return IsPlayerInRangeOfPoint(playerid, 1.8, x, y, z);
}

// Sprawdzane przy KAZDEJ operacji, bo dialog moze wisiec, a auto odjechac.
stock Trunk_Check(playerid, v) {
	if(!Item_CanAct(playerid)) return 0;

	if(v < 1 || v >= MAX_VEHICLES || VehicleInfo[v][vID] != TrunkSQL[playerid] || !VehicleInfo[v][vSpawned]
		|| !Trunk_IsAtRear(playerid, v)) {
		SendClientMessage(playerid, COLOR_GREY, "Bagaznik: Nie stoisz juz przy bagazniku.");
		return 0;
	}
	if(VehicleInfo[v][vLocked]) {
		SendClientMessage(playerid, COLOR_GREY, "Bagaznik: Pojazd jest zamkniety (/zamek).");
		return 0;
	}
	return 1;
}

// Wypelnia tablice zawartoscia bagaznika, zwraca laczna wage.
stock Trunk_Read(vehSQL, items[ITEM_COUNT]) {
	new query[128], row[32], item, qty, weight;

	for(new i = 0; i < ITEM_COUNT; i++) items[i] = 0;

	format(query, sizeof(query), "SELECT `ItemID`, `Qty` FROM `VehicleItems` WHERE `VehID` = '%d'", vehSQL);
	mysql_query(query);
	mysql_store_result();

	if(mysql_result_stored()) {
		while(mysql_fetch_row(row, "|")) {
			sscanf(row, "p<|>ii", item, qty);
			if(item < 0 || item >= ITEM_COUNT) continue;

			items[item] = qty;
			weight += qty * ItemDefs[item][idWeight];
		}
	}
	mysql_free_result();
	return weight;
}

stock Trunk_Set(vehSQL, item, qty) {
	new query[192];

	if(qty > 0) format(query, sizeof(query), "REPLACE INTO `VehicleItems` (`VehID`, `ItemID`, `Qty`) VALUES ('%d', '%d', '%d')", vehSQL, item, qty);
	else format(query, sizeof(query), "DELETE FROM `VehicleItems` WHERE `VehID` = '%d' AND `ItemID` = '%d'", vehSQL, item);
	mysql_query(query);
}

stock Trunk_SetBoot(v, open) {
	new engine, lights, alarm, doors, bonnet, boot, objective;

	GetVehicleParamsEx(v, engine, lights, alarm, doors, bonnet, boot, objective);
	SetVehicleParamsEx(v, engine, lights, alarm, doors, bonnet, open, objective);
}

stock Trunk_ShowMenu(playerid) {
	new v = TrunkVeh[playerid];

	if(!Trunk_Check(playerid, v)) return 0;

	new items[ITEM_COUNT], title[64], weight = Trunk_Read(TrunkSQL[playerid], items);

	format(title, sizeof(title), "Bagaznik (%.1f / %d kg)", weight / 1000.0, Trunk_Capacity(GetVehicleModel(v)) / 1000);
	return osrp_ShowPlayerDialog(playerid, DIALOG_TRUNK_MENU, DIALOG_STYLE_LIST, title, "Wyjmij\nWloz\nZamknij klape", "Wybierz", "Zamknij");
}

// take = true: zawartosc bagaznika, false: ekwipunek gracza
stock Trunk_ShowList(playerid, bool:take) {
	new items[ITEM_COUNT], list[1024], line[64], n;

	if(take) Trunk_Read(TrunkSQL[playerid], items);
	else for(new i = 0; i < ITEM_COUNT; i++) items[i] = Item_Count(playerid, i);

	for(new i = 0; i < ITEM_COUNT; i++) {
		if(items[i] <= 0) continue;

		format(line, sizeof(line), "%s x%d\n", ItemDefs[i][idName], items[i]);
		strcat(list, line);
		ItemListMap[playerid][n++] = i;
	}

	if(!n) {
		SendClientMessage(playerid, COLOR_GREY, "Bagaznik: Nie ma czego przeniesc.");
		return Trunk_ShowMenu(playerid);
	}
	for(new i = n; i < ITEM_COUNT; i++) ItemListMap[playerid][i] = -1;

	return osrp_ShowPlayerDialog(playerid, take ? DIALOG_TRUNK_TAKE : DIALOG_TRUNK_PUT, DIALOG_STYLE_LIST,
		take ? ("Wyjmij") : ("Wloz"), list, "Wybierz", "Wstecz");
}

stock Trunk_Put(playerid, item, qty) {
	new v = TrunkVeh[playerid];

	if(!Trunk_Check(playerid, v)) return 0;

	if(qty < 1 || qty > Item_Count(playerid, item)) return SendClientMessage(playerid, COLOR_GREY, "Bagaznik: Nie masz tylu sztuk.");

	new items[ITEM_COUNT], weight = Trunk_Read(TrunkSQL[playerid], items);

	// dzielenie zamiast mnozenia, zeby duza liczba nie przekrecila licznika
	if(qty > (Trunk_Capacity(GetVehicleModel(v)) - weight) / ItemDefs[item][idWeight]) {
		return SendClientMessage(playerid, COLOR_GREY, "Bagaznik: To sie nie zmiesci.");
	}

	if(!Item_Remove(playerid, item, qty)) return 0;
	Trunk_Set(TrunkSQL[playerid], item, items[item] + qty);

	return SendClientMessage(playerid, COLOR_GREEN, "Bagaznik: Wlozono.");
}

stock Trunk_Take(playerid, item, qty) {
	if(!Trunk_Check(playerid, TrunkVeh[playerid])) return 0;

	new items[ITEM_COUNT];

	Trunk_Read(TrunkSQL[playerid], items);

	if(qty < 1 || qty > items[item]) return SendClientMessage(playerid, COLOR_GREY, "Bagaznik: Nie ma tam tylu sztuk.");

	if(qty > (ITEM_MAX_WEIGHT - Item_Weight(playerid)) / ItemDefs[item][idWeight]) {
		return SendClientMessage(playerid, COLOR_GREY, "Bagaznik: Nie udzwigniesz tego.");
	}

	// najpierw odejmujemy z bagaznika, potem dodajemy graczowi
	Trunk_Set(TrunkSQL[playerid], item, items[item] - qty);
	Item_Add(playerid, item, qty);

	return SendClientMessage(playerid, COLOR_GREEN, "Bagaznik: Wyjeto.");
}

CMD:bagaznik(playerid, params[]) {
	if(!Item_CanAct(playerid)) return 1;

	foreach(new v : VehItter) {
		if(VehicleInfo[v][vOwnerType] != VEHICLE_OWNER_TYPE_PLAYER || !VehicleInfo[v][vSpawned]) continue;
		if(!Trunk_IsAtRear(playerid, v)) continue;

		if(!Trunk_Capacity(GetVehicleModel(v))) {
			SendClientMessage(playerid, COLOR_GREY, "Bagaznik: Ten pojazd nie ma schowka.");
			return 1;
		}

		TrunkVeh[playerid] = v;
		TrunkSQL[playerid] = VehicleInfo[v][vID];

		if(!Trunk_Check(playerid, v)) return 1;

		Trunk_SetBoot(v, 1);
		Trunk_ShowMenu(playerid);
		return 1;
	}

	SendClientMessage(playerid, COLOR_GREY, "Bagaznik: Stan z tylu prywatnego pojazdu.");
	return 1;
}

CMD:bron(playerid, params[]) {
	Weapon_ShowList(playerid);
	return 1;
}

// ---------------------------------------------------------------------------
// Dialogi
// ---------------------------------------------------------------------------
stock Item_ShowCats(playerid) {
	if(!Item_Ensure(playerid)) return 0;

	new list[512], line[64], title[64], count;

	strcat(list, "Kategoria\tRodzaje\n");

	// zawsze wszystkie kategorie, zeby listitem = ID kategorii
	for(new c = 0; c < ITEM_CATS; c++) {
		count = 0;
		for(new i = 0; i < ITEM_COUNT; i++) if(ItemDefs[i][idCat] == c && PlayerItem[playerid][i] > 0) count++;

		format(line, sizeof(line), "%s\t%d\n", ItemCatName[c], count);
		strcat(list, line);
	}
	strcat(list, "{FFFF00}Rzeczy na ziemi obok\t \n");

	format(title, sizeof(title), "Ekwipunek (%.1f / %.1f kg)", Item_Weight(playerid) / 1000.0, ITEM_MAX_WEIGHT / 1000.0);
	return osrp_ShowPlayerDialog(playerid, DIALOG_ITEM_CATS, DIALOG_STYLE_TABLIST_HEADERS, title, list, "Wybierz", "Zamknij");
}

stock Item_ShowList(playerid, cat) {
	new list[1024], line[80], n;

	ItemSelCat[playerid] = cat;
	strcat(list, "Przedmiot\tIlosc\tWaga\n");

	for(new i = 0; i < ITEM_COUNT; i++) {
		if(ItemDefs[i][idCat] != cat || Item_Count(playerid, i) <= 0) continue;

		format(line, sizeof(line), "%s\t%d\t%.2f kg\n", ItemDefs[i][idName], PlayerItem[playerid][i],
			PlayerItem[playerid][i] * ItemDefs[i][idWeight] / 1000.0);
		strcat(list, line);
		ItemListMap[playerid][n++] = i;
	}

	if(!n) {
		SendClientMessage(playerid, COLOR_GREY, "Ekwipunek: Ta kategoria jest pusta.");
		return Item_ShowCats(playerid);
	}

	// pozostale pozycje mapy czyscimy
	for(new i = n; i < ITEM_COUNT; i++) ItemListMap[playerid][i] = -1;

	return osrp_ShowPlayerDialog(playerid, DIALOG_ITEM_LIST, DIALOG_STYLE_TABLIST_HEADERS, ItemCatName[cat], list, "Wybierz", "Wstecz");
}

stock Item_ShowGround(playerid) {
	new list[1024], line[64], n;

	for(new g = 0; g < MAX_GROUND_ITEMS && n < ITEM_COUNT; g++) {
		if(!Item_IsNear(playerid, g)) continue;

		format(line, sizeof(line), "%s x%d\n", ItemDefs[GroundItem[g][giItem]][idName], GroundItem[g][giQty]);
		strcat(list, line);
		// zapamietujemy ID z bazy, bo slot moze zostac zajety przez cos innego
		ItemListMap[playerid][n++] = GroundItem[g][giSQL];
	}

	if(!n) {
		SendClientMessage(playerid, COLOR_GREY, "Ekwipunek: W poblizu nic nie lezy.");
		return 0;
	}
	for(new i = n; i < ITEM_COUNT; i++) ItemListMap[playerid][i] = 0;

	return osrp_ShowPlayerDialog(playerid, DIALOG_ITEM_GROUND, DIALOG_STYLE_LIST, "Na ziemi", list, "Podnies", "Zamknij");
}

stock Item_ShowAction(playerid) {
	new title[64], item = ItemSel[playerid];

	format(title, sizeof(title), "%s x%d", ItemDefs[item][idName], Item_Count(playerid, item));
	return osrp_ShowPlayerDialog(playerid, DIALOG_ITEM_ACTION, DIALOG_STYLE_LIST, title, "Uzyj\nDaj graczowi\nOdloz na ziemie", "Wybierz", "Wstecz");
}

hook OnDialogResponse(playerid, dialogid, response, listitem, inputtext[]) {
	if(dialogid < DIALOG_ITEM_CATS || dialogid > DIALOG_TRUNK_PUT_QTY) return Y_HOOKS_CONTINUE_RETURN_1;
	if(PlayerInfo[playerid][pDialog] != dialogid || !Item_Ensure(playerid)) return Y_HOOKS_BREAK_RETURN_1;

	switch(dialogid) {
		case DIALOG_ITEM_CATS: {
			if(!response) return Y_HOOKS_BREAK_RETURN_1;

			if(listitem >= 0 && listitem < ITEM_CATS) Item_ShowList(playerid, listitem);
			else Item_ShowGround(playerid);
		}
		case DIALOG_ITEM_LIST: {
			if(!response) Item_ShowCats(playerid);
			else if(listitem >= 0 && listitem < ITEM_COUNT && ItemListMap[playerid][listitem] >= 0) {
				ItemSel[playerid] = ItemListMap[playerid][listitem];
				Item_ShowAction(playerid);
			}
		}
		case DIALOG_ITEM_ACTION: {
			if(!response) Item_ShowList(playerid, ItemSelCat[playerid]);
			else if(listitem == 0) {
				if(!ItemDefs[ItemSel[playerid]][idUsable]) {
					SendClientMessage(playerid, COLOR_GREY, "Ekwipunek: Tego nie da sie uzyc.");
					Item_ShowAction(playerid);
				}
				else Item_Use(playerid, ItemSel[playerid]);
			}
			else if(listitem == 1) osrp_ShowPlayerDialog(playerid, DIALOG_ITEM_GIVE, DIALOG_STYLE_INPUT, "Daj graczowi", "Wpisz: ID ilosc (np. 3 5)", "Daj", "Wstecz");
			else if(listitem == 2) osrp_ShowPlayerDialog(playerid, DIALOG_ITEM_DROP, DIALOG_STYLE_INPUT, "Odloz na ziemie", "Ile sztuk?", "Odloz", "Wstecz");
		}
		case DIALOG_ITEM_DROP: {
			if(!response) Item_ShowAction(playerid);
			else Item_Drop(playerid, ItemSel[playerid], strval(inputtext));
		}
		case DIALOG_ITEM_GIVE: {
			new target, qty;

			if(!response) Item_ShowAction(playerid);
			else if(sscanf(inputtext, "ui", target, qty)) SendClientMessage(playerid, COLOR_GREY, "Ekwipunek: Wpisz ID i ilosc, np. 3 5.");
			else Item_Give(playerid, target, ItemSel[playerid], qty);
		}
		case DIALOG_ITEM_GROUND: {
			if(!response || listitem < 0 || listitem >= ITEM_COUNT) return Y_HOOKS_BREAK_RETURN_1;

			new id = ItemListMap[playerid][listitem];

			for(new g = 0; g < MAX_GROUND_ITEMS; g++) {
				if(id && GroundItem[g][giSQL] == id) {
					Item_Pickup(playerid, g);
					return Y_HOOKS_BREAK_RETURN_1;
				}
			}
			SendClientMessage(playerid, COLOR_GREY, "Ekwipunek: Ktos byl szybszy.");
		}
		case DIALOG_ITEM_WEAPONS: {
			if(response && listitem >= 0 && listitem < WEAPON_SLOTS && WpnListMap[playerid][listitem] >= 0) {
				Weapon_Holster(playerid, WpnListMap[playerid][listitem]);
			}
		}
		case DIALOG_TRUNK_MENU: {
			if(response && listitem == 0) Trunk_ShowList(playerid, true);
			else if(response && listitem == 1) Trunk_ShowList(playerid, false);
			else if(VehicleInfo[TrunkVeh[playerid]][vID] == TrunkSQL[playerid]) Trunk_SetBoot(TrunkVeh[playerid], 0);
		}
		case DIALOG_TRUNK_TAKE, DIALOG_TRUNK_PUT: {
			if(!response) Trunk_ShowMenu(playerid);
			else if(listitem >= 0 && listitem < ITEM_COUNT && ItemListMap[playerid][listitem] >= 0) {
				TrunkItem[playerid] = ItemListMap[playerid][listitem];
				osrp_ShowPlayerDialog(playerid, dialogid == DIALOG_TRUNK_TAKE ? DIALOG_TRUNK_TAKE_QTY : DIALOG_TRUNK_PUT_QTY,
					DIALOG_STYLE_INPUT, ItemDefs[TrunkItem[playerid]][idName], "Ile sztuk?", "OK", "Wstecz");
			}
		}
		case DIALOG_TRUNK_TAKE_QTY, DIALOG_TRUNK_PUT_QTY: {
			if(response) {
				if(dialogid == DIALOG_TRUNK_TAKE_QTY) Trunk_Take(playerid, TrunkItem[playerid], strval(inputtext));
				else Trunk_Put(playerid, TrunkItem[playerid], strval(inputtext));
			}
			Trunk_ShowMenu(playerid);
		}
	}
	return Y_HOOKS_BREAK_RETURN_1;
}

hook OnPlayerConnect(playerid) {
	ItemOwnerChar[playerid] = 0;
	ItemUseTick[playerid] = 0;
	return Y_HOOKS_CONTINUE_RETURN_1;
}

// ---------------------------------------------------------------------------
// Komendy
// ---------------------------------------------------------------------------
CMD:p(playerid, params[]) {
	Item_ShowCats(playerid);
	return 1;
}

CMD:podnies(playerid, params[]) {
	if(Item_Ensure(playerid)) Item_ShowGround(playerid);
	return 1;
}

CMD:dajitem(playerid, params[]) {
	new target, item, qty, str[128];

	if(!gPlayerLogged[playerid] || PlayerInfo[playerid][pAdmin] < ITEM_ADMIN_LEVEL) return 1;

	if(sscanf(params, "uii", target, item, qty)) {
		SendClientMessage(playerid, COLOR_GRAD1, "Uzycie: /dajitem [ID] [nr przedmiotu] [ilosc]");

		for(new i = 0; i < ITEM_COUNT; i++) {
			format(str, sizeof(str), "%d - %s", i, ItemDefs[i][idName]);
			SendClientMessage(playerid, COLOR_GRAD1, str);
		}
		return 1;
	}

	if(!IsPlayerConnected(target) || !Item_Add(target, item, qty)) {
		SendClientMessage(playerid, COLOR_GREY, "Ekwipunek: Zly gracz, przedmiot lub ilosc (albo brak miejsca).");
		return 1;
	}

	format(str, sizeof(str), "Ekwipunek: Dodano %s x%d graczowi %s.", ItemDefs[item][idName], qty, PlayerInfo[target][pName]);
	SendClientMessage(playerid, COLOR_GREEN, str);
	return 1;
}
