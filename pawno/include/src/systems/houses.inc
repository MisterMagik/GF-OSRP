/*
	Project: GodFather
	File name: systems/dom.inc
	Desc: Houses + custom interiors built from objects.

	Gracz: /dom (menu), /wejdz, /wyjdz, /meble, /schowek, /granice, /czynsz
	Admin: /adddom [cena], /usundom (przy wejsciu), /podworko [ID domu] [0/1/2]

	Needs the tables from domy.sql and Dom_Load() in OnGameModeInit (after the DB connects).
*/

#include <YSI_Coding\y_hooks>

#define DOM_ADMIN_LEVEL		1
#define MAX_DOMY			100
#define MAX_DOM_OBJ			150			// limit obiektow w jednym domu
#define MAX_YARD_OBJ		50			// limit obiektow na podworku (wlicza sie do MAX_DOM_OBJ)
#define YARD_MAX_SIZE		40.0		// najdluzszy bok dzialki
#define YARD_HEIGHT			15.0		// jak wysoko/nisko od wejscia mozna budowac
#define YARD_CAT			6			// kategoria "Podworko" w katalogu
#define MAX_DOMY_GRACZA		3			// ile domow moze miec jedna postac
#define CZYNSZ_PROMILE		2			// czynsz na wyplate: 2 = 0,2% ceny domu
#define CZYNSZ_MIN			10
#define DOM_VW				10000		// VirtualWorld domu = DOM_VW + ID z bazy
#define DOM_SELL_PERCENT	70
#define DOM_MAX_RANGE		40.0		// jak daleko od srodka mozna budowac

// srodek wlasnego wnetrza (wysoko w powietrzu, kazdy dom ma osobny VirtualWorld)
#define DOM_CUSTOM_X		2000.0
#define DOM_CUSTOM_Y		2000.0
#define DOM_CUSTOM_Z		1500.0
#define DOM_CUSTOM_INT		1

#define DIALOG_DOM_MENU		430
#define DIALOG_DOM_INTERIOR	431
#define DIALOG_DOM_SELL		432
#define DIALOG_MEBLE_MENU	433
#define DIALOG_MEBLE_CAT	434
#define DIALOG_MEBLE_ITEM	435
#define DIALOG_MEBLE_MODEL	436
#define DIALOG_MEBLE_LIST	437

#define STORAGE_MAX_WEIGHT	500000		// pojemnosc schowka w gramach (500 kg)

#define DIALOG_STORE_MENU		438
#define DIALOG_STORE_TAKE		439
#define DIALOG_STORE_PUT		440
#define DIALOG_STORE_TAKE_QTY	441
#define DIALOG_STORE_PUT_QTY	442

enum eDomInt {
	diName[32],
	diInt,
	Float:diX,
	Float:diY,
	Float:diZ
};

// ID 0 MUSI byc wlasnym wnetrzem
new const DomInt[][eDomInt] = {
	{"Wlasne (budowane z obiektow)", DOM_CUSTOM_INT, DOM_CUSTOM_X, DOM_CUSTOM_Y, DOM_CUSTOM_Z},
	{"Dom Rydera", 2, 2468.8420, -1698.2109, 1013.5078},
	{"Dom CJ", 3, 2496.0498, -1692.3200, 1014.7422},
	{"Willa Madd Dogga", 5, 1298.8716, -797.0010, 1084.0078}
};

// ---------------------------------------------------------------------------
// Katalog mebli: dopisuj smialo. {kategoria, model, nazwa}
// ---------------------------------------------------------------------------
new const MebelCat[][] = {"Sciany i podlogi", "Drzwi", "Salon", "Sypialnia", "Kuchnia i lazienka", "Dekoracje", "Podworko"};

enum eMebel {
	mbCat,
	mbModel,
	mbName[24]
};

new const Meble[][eMebel] = {
	{0, 19353, "Sciana mala"},
	{0, 19445, "Sciana dluga"},
	{0, 19386, "Sciana z otworem"},
	{0, 19399, "Sciana z oknem"},
	{0, 19379, "Podloga / sufit duzy"},
	{1, 1502,  "Drzwi drewniane"},
	{1, 1494,  "Drzwi"},
	{2, 1702,  "Kanapa"},
	{2, 1703,  "Kanapa czarna"},
	{2, 2311,  "Stolik"},
	{2, 19786, "Telewizor"},
	{3, 1700,  "Lozko"},
	{3, 1794,  "Lozko drewniane"},
	{3, 2307,  "Szafa"},
	{4, 2131,  "Lodowka"},
	{4, 2132,  "Zlew kuchenny"},
	{4, 2514,  "Toaleta"},
	{4, 2526,  "Wanna"},
	{5, 2001,  "Roslina"},
	{5, 2815,  "Dywan"},
	{6, 1408,  "Plot drewniany"},
	{6, 1411,  "Plot z siatki"},
	{6, 970,   "Barierka"},
	{6, 1280,  "Lawka"},
	{6, 1281,  "Stol ogrodowy"},
	{6, 1481,  "Grill"},
	{6, 642,   "Parasol"},
	{6, 615,   "Drzewo"},
	{6, 870,   "Kwiaty"},
	{6, 1231,  "Latarnia"},
	{6, 1337,  "Kosz na smieci"}
};

enum eDom {
	dmSQL,			// 0 = wolny slot
	dmOwner,		// ID postaci, 0 = na sprzedaz
	dmOwnerName[24],
	dmPrice,
	dmLocked,
	dmInterior,		// indeks w DomInt
	Float:dmX,
	Float:dmY,
	Float:dmZ,
	Float:dmA,
	dmEntInt,
	dmEntVW,
	dmDebt,			// zalegly czynsz; >0 blokuje dom
	Float:dmMinX,	// dzialka; brak gdy dmMaxX <= dmMinX
	Float:dmMinY,
	Float:dmMaxX,
	Float:dmMaxY,
	STREAMER_TAG_PICKUP:dmPickup,
	STREAMER_TAG_3D_TEXT_LABEL:dmLabel
};

enum eDomObj {
	doSQL,			// 0 = wolny slot
	doYard,			// 1 = stoi na podworku
	doModel,
	Float:doX,
	Float:doY,
	Float:doZ,
	Float:doRX,
	Float:doRY,
	Float:doRZ,
	STREAMER_TAG_OBJECT:doObject
};

new Dom[MAX_DOMY][eDom];
new DomObj[MAX_DOMY][MAX_DOM_OBJ][eDomObj];

new DomInside[MAX_PLAYERS];		// indeks domu + 1
new DomMenu[MAX_PLAYERS];		// dom, ktorego dotyczy otwarty dialog
new DomMenuSQL[MAX_PLAYERS];
new DomEditObj[MAX_PLAYERS];	// slot obiektu + 1
new DomEditSQL[MAX_PLAYERS];	// ID obiektu w bazie
new DomEditDom[MAX_PLAYERS];	// dom edytowanego obiektu
new Float:YardCorner[MAX_PLAYERS][2];
new YardCornerDom[MAX_PLAYERS];	// ID domu, dla ktorego zapisano rog 1
new STREAMER_TAG_OBJECT:YardMarker[MAX_PLAYERS][4];
new DomPick[MAX_PLAYERS];		// wybrana kategoria
new DomListMap[MAX_PLAYERS][MAX_DOM_OBJ];
new StoreSQL[MAX_PLAYERS];			// ID domu, ktorego schowek jest otwarty
new StoreItem[MAX_PLAYERS];
new StoreMap[MAX_PLAYERS][ITEM_COUNT];

// ---------------------------------------------------------------------------
// Pomocnicze
// ---------------------------------------------------------------------------
stock Dom_Msg(playerid, const msg[]) {
	SendClientMessage(playerid, COLOR_GREY, msg);
	return 1;
}

stock Dom_Money(playerid, amount) {
	ConsumingMoney[playerid] = 1;	// zeby antycheat nie zglosil naglej gotowki
	GivePlayerMoney(playerid, amount);
}

stock Dom_IsOwner(playerid, d) {
	return PlayerInfo[playerid][pID] > 0 && Dom[d][dmOwner] == PlayerInfo[playerid][pID];
}

// dom, w ktorym gracz jest, albo przy ktorego wejsciu stoi; -1 = brak
stock Dom_Get(playerid) {
	new d = DomInside[playerid] - 1;

	if(d >= 0 && Dom[d][dmSQL] && GetPlayerVirtualWorld(playerid) == DOM_VW + Dom[d][dmSQL]) return d;

	for(d = 0; d < MAX_DOMY; d++) {
		if(Dom[d][dmSQL] && IsPlayerInRangeOfPoint(playerid, 2.0, Dom[d][dmX], Dom[d][dmY], Dom[d][dmZ])
			&& GetPlayerInterior(playerid) == Dom[d][dmEntInt] && GetPlayerVirtualWorld(playerid) == Dom[d][dmEntVW]) return d;
	}
	return -1;
}

stock Dom_Refresh(d) {
	new str[160];

	DestroyDynamicPickup(Dom[d][dmPickup]);
	DestroyDynamic3DTextLabel(Dom[d][dmLabel]);

	if(Dom[d][dmOwner]) format(str, sizeof(str), "Dom %d\nWlasciciel: %s\n{AAAAAA}/wejdz  /dom", Dom[d][dmSQL], Dom[d][dmOwnerName]);
	else format(str, sizeof(str), "Dom %d na sprzedaz\nCena: $%d\n{AAAAAA}/dom", Dom[d][dmSQL], Dom[d][dmPrice]);

	Dom[d][dmPickup] = CreateDynamicPickup(Dom[d][dmOwner] ? 1239 : 1273, 1, Dom[d][dmX], Dom[d][dmY], Dom[d][dmZ], Dom[d][dmEntVW], Dom[d][dmEntInt]);
	Dom[d][dmLabel] = CreateDynamic3DTextLabel(str, COLOR_WHITE, Dom[d][dmX], Dom[d][dmY], Dom[d][dmZ] + 0.5, 12.0,
		INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 0, Dom[d][dmEntVW], Dom[d][dmEntInt]);
}

stock Dom_Save(d) {
	new query[256];

	format(query, sizeof(query), "UPDATE `Houses` SET `OwnerID` = '%d', `OwnerName` = '%s', `Locked` = '%d', `InteriorType` = '%d' WHERE `ID` = '%d'",
		Dom[d][dmOwner], Dom[d][dmOwnerName], Dom[d][dmLocked], Dom[d][dmInterior], Dom[d][dmSQL]);
	mysql_query(query);
}

// ---------------------------------------------------------------------------
// Czynsz
// ---------------------------------------------------------------------------
stock Dom_Rent(d) {
	new rent = Dom[d][dmPrice] / 1000 * CZYNSZ_PROMILE;

	return (rent < CZYNSZ_MIN) ? CZYNSZ_MIN : rent;
}

stock Dom_SaveDebt(d) {
	new query[96];

	format(query, sizeof(query), "UPDATE `Houses` SET `Debt` = '%d' WHERE `ID` = '%d'", Dom[d][dmDebt], Dom[d][dmSQL]);
	mysql_query(query);
}

// Wywolywane z PayDay(): pobiera czynsz i zaleglosci z konta w banku.
stock Dom_Czynsz(playerid) {
	new str[144], rent, total;

	for(new d = 0; d < MAX_DOMY; d++) {
		if(!Dom[d][dmSQL] || !Dom_IsOwner(playerid, d)) continue;

		rent = Dom_Rent(d);
		total = rent + Dom[d][dmDebt];

		if(PlayerInfo[playerid][pAccount] >= total) {
			PlayerInfo[playerid][pAccount] -= total;
			Dom[d][dmDebt] = 0;
			format(str, sizeof(str), "Dom %d: Pobrano czynsz $%d z konta.", Dom[d][dmSQL], total);
		} else {
			Dom[d][dmDebt] += rent;
			format(str, sizeof(str), "Dom %d: Brak srodkow! Zaleglosc $%d, dom zablokowany. Zaplac: /czynsz", Dom[d][dmSQL], Dom[d][dmDebt]);
		}
		Dom_SaveDebt(d);
		SendClientMessage(playerid, COLOR_GREY, str);
	}
}

// ---------------------------------------------------------------------------
// Obiekty
// ---------------------------------------------------------------------------
stock Dom_ObjCreate(d, o) {
	new vw = DOM_VW + Dom[d][dmSQL], interior = DOM_CUSTOM_INT;

	if(DomObj[d][o][doYard]) {
		vw = Dom[d][dmEntVW];
		interior = Dom[d][dmEntInt];
	}

	DomObj[d][o][doObject] = CreateDynamicObject(DomObj[d][o][doModel], DomObj[d][o][doX], DomObj[d][o][doY], DomObj[d][o][doZ],
		DomObj[d][o][doRX], DomObj[d][o][doRY], DomObj[d][o][doRZ], vw, interior);
}

// ---------------------------------------------------------------------------
// Podworko
// ---------------------------------------------------------------------------
stock bool:Yard_Exists(d) {
	return Dom[d][dmMaxX] > Dom[d][dmMinX];
}

// czy punkt lezy na dzialce (i nie zastawia wejscia)
stock bool:Yard_CanPlace(d, Float:x, Float:y, Float:z) {
	if(!Yard_Exists(d)) return false;
	if(x < Dom[d][dmMinX] || x > Dom[d][dmMaxX] || y < Dom[d][dmMinY] || y > Dom[d][dmMaxY]) return false;
	if(floatabs(z - Dom[d][dmZ]) > YARD_HEIGHT) return false;

	return floatabs(x - Dom[d][dmX]) > 1.5 || floatabs(y - Dom[d][dmY]) > 1.5 || floatabs(z - Dom[d][dmZ]) > 2.5;
}

stock bool:Yard_IsPlayerOn(playerid, d) {
	new Float:x, Float:y, Float:z;

	if(!Yard_Exists(d) || GetPlayerInterior(playerid) != Dom[d][dmEntInt] || GetPlayerVirtualWorld(playerid) != Dom[d][dmEntVW]) return false;

	GetPlayerPos(playerid, x, y, z);
	return x >= Dom[d][dmMinX] && x <= Dom[d][dmMaxX] && y >= Dom[d][dmMinY] && y <= Dom[d][dmMaxY]
		&& floatabs(z - Dom[d][dmZ]) <= YARD_HEIGHT;
}

stock Yard_Count(d) {
	new count;

	for(new o = 0; o < MAX_DOM_OBJ; o++) if(DomObj[d][o][doSQL] && DomObj[d][o][doYard]) count++;
	return count;
}

stock Yard_HideMarkers(playerid) {
	for(new i = 0; i < 4; i++) {
		if(YardMarker[playerid][i]) DestroyDynamicObject(YardMarker[playerid][i]);
		YardMarker[playerid][i] = STREAMER_TAG_OBJECT:0;
	}
}

forward Yard_MarkersTimeout(playerid);
public Yard_MarkersTimeout(playerid) {
	Yard_HideMarkers(playerid);
}

// Stala podloga 2x2 (nie da sie jej usunac, zeby nikt nie spadl).
stock Dom_Floor(d) {
	for(new x = 0; x < 2; x++) {
		for(new y = 0; y < 2; y++) {
			CreateDynamicObject(19379, DOM_CUSTOM_X - 5.25 + x * 10.5, DOM_CUSTOM_Y - 4.8 + y * 9.6, DOM_CUSTOM_Z - 1.1,
				0.0, 90.0, 0.0, DOM_VW + Dom[d][dmSQL], DOM_CUSTOM_INT);
		}
	}
}

stock Dom_ObjFree(d) {
	for(new o = 0; o < MAX_DOM_OBJ; o++) if(!DomObj[d][o][doSQL]) return o;
	return -1;
}

stock Dom_ObjDelete(d, o) {
	new query[96];

	format(query, sizeof(query), "DELETE FROM `HouseObjects` WHERE `ID` = '%d'", DomObj[d][o][doSQL]);
	mysql_query(query);

	DestroyDynamicObject(DomObj[d][o][doObject]);
	DomObj[d][o][doSQL] = 0;
}

stock Dom_ClearObjects(d) {
	for(new o = 0; o < MAX_DOM_OBJ; o++) if(DomObj[d][o][doSQL]) Dom_ObjDelete(d, o);
}

// ---------------------------------------------------------------------------
// Wczytywanie
// ---------------------------------------------------------------------------
stock Dom_Load() {
	new row[320], n, objects;

	mysql_query("SELECT `ID`, `OwnerID`, `Price`, `Locked`, `InteriorType`, `PosX`, `PosY`, `PosZ`, `PosA`, `EntInt`, `EntWorld`, `YardMinX`, `YardMinY`, `YardMaxX`, `YardMaxY`, `Debt`, `OwnerName` FROM `Houses` ORDER BY `ID`");
	mysql_store_result();

	if(mysql_result_stored()) {
		while(n < MAX_DOMY && mysql_fetch_row(row, "|")) {
			sscanf(row, "p<|>iiiiiffffiiffffis[24]", Dom[n][dmSQL], Dom[n][dmOwner], Dom[n][dmPrice], Dom[n][dmLocked], Dom[n][dmInterior],
				Dom[n][dmX], Dom[n][dmY], Dom[n][dmZ], Dom[n][dmA], Dom[n][dmEntInt], Dom[n][dmEntVW],
				Dom[n][dmMinX], Dom[n][dmMinY], Dom[n][dmMaxX], Dom[n][dmMaxY], Dom[n][dmDebt], Dom[n][dmOwnerName]);
			if(Dom[n][dmInterior] < 0 || Dom[n][dmInterior] >= sizeof(DomInt)) Dom[n][dmInterior] = 0;
			n++;
		}
	}
	mysql_free_result();

	for(new d = 0; d < n; d++) {
		Dom_Refresh(d);
		Dom_Floor(d);
	}

	mysql_query("SELECT `ID`, `HouseID`, `Model`, `X`, `Y`, `Z`, `RX`, `RY`, `RZ`, `Yard` FROM `HouseObjects`");
	mysql_store_result();

	if(mysql_result_stored()) {
		while(mysql_fetch_row(row, "|")) {
			new id, house, model, yard, Float:x, Float:y, Float:z, Float:rx, Float:ry, Float:rz;

			sscanf(row, "p<|>iiiffffffi", id, house, model, x, y, z, rx, ry, rz, yard);

			for(new d = 0; d < n; d++) {
				if(Dom[d][dmSQL] != house) continue;

				new o = Dom_ObjFree(d);
				if(o == -1) break;

				DomObj[d][o][doSQL] = id;
				DomObj[d][o][doYard] = yard;
				DomObj[d][o][doModel] = model;
				DomObj[d][o][doX] = x;
				DomObj[d][o][doY] = y;
				DomObj[d][o][doZ] = z;
				DomObj[d][o][doRX] = rx;
				DomObj[d][o][doRY] = ry;
				DomObj[d][o][doRZ] = rz;
				Dom_ObjCreate(d, o);
				objects++;
				break;
			}
		}
	}
	mysql_free_result();

	printf("[DOMY] Wczytano domow: %d, obiektow: %d.", n, objects);
}

// ---------------------------------------------------------------------------
// Wejscie / wyjscie
// ---------------------------------------------------------------------------
forward Dom_Unfreeze(playerid);
public Dom_Unfreeze(playerid) {
	if(IsPlayerConnected(playerid)) TogglePlayerControllable(playerid, 1);
}

stock Dom_Enter(playerid, d) {
	new i = Dom[d][dmInterior], vw = DOM_VW + Dom[d][dmSQL];

	DomInside[playerid] = d + 1;

	// zamrazamy na chwile, zeby obiekty zdazyly sie pojawic
	TogglePlayerControllable(playerid, 0);
	SetPlayerVirtualWorld(playerid, vw);
	SetPlayerInterior(playerid, DomInt[i][diInt]);
	SetPlayerPos(playerid, DomInt[i][diX], DomInt[i][diY], DomInt[i][diZ]);
	Streamer_UpdateEx(playerid, DomInt[i][diX], DomInt[i][diY], DomInt[i][diZ], vw, DomInt[i][diInt]);
	SetTimerEx("Dom_Unfreeze", 1500, false, "i", playerid);
}

stock Dom_Exit(playerid) {
	new d = DomInside[playerid] - 1;

	if(d < 0) return;

	CancelEdit(playerid);
	DomEditObj[playerid] = 0;
	DomInside[playerid] = 0;

	SetPlayerVirtualWorld(playerid, Dom[d][dmEntVW]);
	SetPlayerInterior(playerid, Dom[d][dmEntInt]);
	SetPlayerPos(playerid, Dom[d][dmX], Dom[d][dmY], Dom[d][dmZ]);
	SetPlayerFacingAngle(playerid, Dom[d][dmA]);
}

stock Dom_KickAll(d) {
	for(new p = 0; p < MAX_PLAYERS; p++) {
		if(IsPlayerConnected(p) && DomInside[p] == d + 1) Dom_Exit(p);
	}
}

// ---------------------------------------------------------------------------
// Dialogi
// ---------------------------------------------------------------------------
stock Dom_ShowMenu(playerid, d) {
	new title[32], list[192];

	DomMenu[playerid] = d;
	DomMenuSQL[playerid] = Dom[d][dmSQL];
	format(title, sizeof(title), "Dom %d", Dom[d][dmSQL]);

	if(!Dom[d][dmOwner]) format(list, sizeof(list), "Kup za $%d", Dom[d][dmPrice]);
	else if(Dom_IsOwner(playerid, d)) {
		format(list, sizeof(list), "%s\nZmien wnetrze\nMeble\nSprzedaj\nSchowek", Dom[d][dmLocked] ? ("Otworz drzwi") : ("Zamknij drzwi"));
	}
	else return Dom_Msg(playerid, "Dom: To nie jest Twoj dom.");

	return osrp_ShowPlayerDialog(playerid, DIALOG_DOM_MENU, DIALOG_STYLE_LIST, title, list, "Wybierz", "Zamknij");
}

// Zwraca dom, w ktorym gracz moze teraz budowac, i mowi, czy to podworko.
stock Meble_Find(playerid, &yard) {
	new d = DomInside[playerid] - 1;

	yard = 0;
	if(d >= 0 && Dom[d][dmSQL] && GetPlayerVirtualWorld(playerid) == DOM_VW + Dom[d][dmSQL]) {
		return (Dom_IsOwner(playerid, d) && Dom[d][dmInterior] == 0) ? d : -1;
	}

	if(GetPlayerState(playerid) != PLAYER_STATE_ONFOOT) return -1;

	for(d = 0; d < MAX_DOMY; d++) {
		if(Dom[d][dmSQL] && Dom_IsOwner(playerid, d) && Yard_IsPlayerOn(playerid, d)) {
			yard = 1;
			return d;
		}
	}
	return -1;
}

stock Meble_Check(playerid, &yard) {
	new d = Meble_Find(playerid, yard);

	if(d == -1) Dom_Msg(playerid, "Meble: Musisz byc na swoim podworku albo w swoim wlasnym wnetrzu.");
	else if(Dom[d][dmDebt] > 0) {
		Dom_Msg(playerid, "Meble: Najpierw zaplac zalegly czynsz (/czynsz).");
		return -1;
	}
	return d;
}

stock Meble_ShowMenu(playerid) {
	new yard, d = Meble_Check(playerid, yard), title[48], count;

	if(d == -1) return 0;

	if(yard) format(title, sizeof(title), "Podworko (%d / %d)", Yard_Count(d), MAX_YARD_OBJ);
	else {
		for(new o = 0; o < MAX_DOM_OBJ; o++) if(DomObj[d][o][doSQL] && !DomObj[d][o][doYard]) count++;
		format(title, sizeof(title), "Meble (%d / %d)", count, MAX_DOM_OBJ - Yard_Count(d));
	}

	return osrp_ShowPlayerDialog(playerid, DIALOG_MEBLE_MENU, DIALOG_STYLE_LIST, title,
		"Dodaj z katalogu\nDodaj po ID modelu\nLista obiektow (edycja)\nKopiuj najblizszy\nUsun najblizszy", "Wybierz", "Zamknij");
}

stock Meble_ShowItems(playerid, cat) {
	new list[512], n;

	DomPick[playerid] = cat;
	for(new i = 0; i < sizeof(Meble); i++) {
		if(Meble[i][mbCat] != cat) continue;
		strcat(list, Meble[i][mbName]);
		strcat(list, "\n");
		n++;
	}
	if(n) osrp_ShowPlayerDialog(playerid, DIALOG_MEBLE_ITEM, DIALOG_STYLE_LIST, "Katalog", list, "Dodaj", "Wstecz");
}

stock Meble_Edit(playerid, d, o) {
	DomEditObj[playerid] = o + 1;
	DomEditSQL[playerid] = DomObj[d][o][doSQL];
	DomEditDom[playerid] = d;
	EditDynamicObject(playerid, DomObj[d][o][doObject]);
	Dom_Msg(playerid, "Meble: Dyskietka zapisuje, ESC anuluje. Spacja + mysz obraca kamere.");
}

stock Meble_Add(playerid, model, Float:x, Float:y, Float:z, Float:rx, Float:ry, Float:rz) {
	new yard, d = Meble_Check(playerid, yard), query[256];

	if(d == -1) return 0;

	new o = Dom_ObjFree(d);
	if(o == -1 || (yard && Yard_Count(d) >= MAX_YARD_OBJ)) return Dom_Msg(playerid, "Meble: Osiagnieto limit obiektow.");
	if(yard && !Yard_CanPlace(d, x, y, z)) return Dom_Msg(playerid, "Meble: To miejsce jest poza dzialka albo zastawia wejscie (/granice).");

	format(query, sizeof(query), "INSERT INTO `HouseObjects` (`HouseID`, `Model`, `X`, `Y`, `Z`, `RX`, `RY`, `RZ`, `Yard`) VALUES ('%d', '%d', '%f', '%f', '%f', '%f', '%f', '%f', '%d')",
		Dom[d][dmSQL], model, x, y, z, rx, ry, rz, yard);
	mysql_query(query);

	new id = mysql_insert_id();
	if(!id) return Dom_Msg(playerid, "Meble: Blad bazy danych.");

	DomObj[d][o][doSQL] = id;
	DomObj[d][o][doYard] = yard;
	DomObj[d][o][doModel] = model;
	DomObj[d][o][doX] = x;
	DomObj[d][o][doY] = y;
	DomObj[d][o][doZ] = z;
	DomObj[d][o][doRX] = rx;
	DomObj[d][o][doRY] = ry;
	DomObj[d][o][doRZ] = rz;
	Dom_ObjCreate(d, o);
	Streamer_Update(playerid);
	Meble_Edit(playerid, d, o);
	return 1;
}

// nowy obiekt 2 metry przed graczem
stock Meble_AddInFront(playerid, model) {
	new Float:x, Float:y, Float:z, Float:a;

	GetPlayerPos(playerid, x, y, z);
	GetPlayerFacingAngle(playerid, a);

	return Meble_Add(playerid, model, x - 2.0 * floatsin(a, degrees), y + 2.0 * floatcos(a, degrees), z, 0.0, 0.0, a);
}

stock Meble_Nearest(playerid, d, yard) {
	new best = -1, Float:dist = 5.0, Float:t;

	for(new o = 0; o < MAX_DOM_OBJ; o++) {
		if(!DomObj[d][o][doSQL] || DomObj[d][o][doYard] != yard) continue;

		t = GetPlayerDistanceFromPoint(playerid, DomObj[d][o][doX], DomObj[d][o][doY], DomObj[d][o][doZ]);
		if(t < dist) {
			dist = t;
			best = o;
		}
	}
	return best;
}

stock Meble_ShowList(playerid, d, yard) {
	new list[2048], line[48], n;

	// pokazujemy maksymalnie 40 obiektow w promieniu 6 m
	for(new o = 0; o < MAX_DOM_OBJ && n < 40; o++) {
		if(!DomObj[d][o][doSQL] || DomObj[d][o][doYard] != yard) continue;

		new Float:t = GetPlayerDistanceFromPoint(playerid, DomObj[d][o][doX], DomObj[d][o][doY], DomObj[d][o][doZ]);
		if(t > 6.0) continue;

		format(line, sizeof(line), "Model %d (%.1f m)\n", DomObj[d][o][doModel], t);
		strcat(list, line);
		DomListMap[playerid][n++] = DomObj[d][o][doSQL];
	}
	if(!n) return Dom_Msg(playerid, "Meble: Brak obiektow w promieniu 6 m.");

	for(new i = n; i < MAX_DOM_OBJ; i++) DomListMap[playerid][i] = 0;

	return osrp_ShowPlayerDialog(playerid, DIALOG_MEBLE_LIST, DIALOG_STYLE_LIST, "Obiekty w poblizu", list, "Edytuj", "Wstecz");
}

// ---------------------------------------------------------------------------
// Schowek (korzysta z przedmiotow z item.inc). Zawartosc zawsze czytana z bazy.
// ---------------------------------------------------------------------------
stock Store_Read(houseSQL, items[ITEM_COUNT]) {
	new query[128], row[32], item, qty, weight;

	for(new i = 0; i < ITEM_COUNT; i++) items[i] = 0;

	format(query, sizeof(query), "SELECT `ItemID`, `Qty` FROM `HouseItems` WHERE `HouseID` = '%d'", houseSQL);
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

stock Store_Set(houseSQL, item, qty) {
	new query[192];

	if(qty > 0) format(query, sizeof(query), "REPLACE INTO `HouseItems` (`HouseID`, `ItemID`, `Qty`) VALUES ('%d', '%d', '%d')", houseSQL, item, qty);
	else format(query, sizeof(query), "DELETE FROM `HouseItems` WHERE `HouseID` = '%d' AND `ItemID` = '%d'", houseSQL, item);
	mysql_query(query);
}

// Sprawdzane przy KAZDEJ operacji, bo dialog moze wisiec.
stock Store_Check(playerid) {
	if(!Item_CanAct(playerid)) return 0;

	new d = DomInside[playerid] - 1;

	if(d < 0 || d != Dom_Get(playerid) || !Dom_IsOwner(playerid, d)) {
		Dom_Msg(playerid, "Schowek: Musisz byc w swoim domu.");
		return 0;
	}
	if(Dom[d][dmDebt] > 0) {
		Dom_Msg(playerid, "Schowek: Najpierw zaplac zalegly czynsz (/czynsz).");
		return 0;
	}
	StoreSQL[playerid] = Dom[d][dmSQL];
	return 1;
}

stock Store_ShowMenu(playerid) {
	if(!Store_Check(playerid)) return 0;

	new items[ITEM_COUNT], title[64], weight = Store_Read(StoreSQL[playerid], items);

	format(title, sizeof(title), "Schowek (%.1f / %d kg)", weight / 1000.0, STORAGE_MAX_WEIGHT / 1000);
	return osrp_ShowPlayerDialog(playerid, DIALOG_STORE_MENU, DIALOG_STYLE_LIST, title, "Wyjmij\nWloz", "Wybierz", "Zamknij");
}

// take = true: zawartosc schowka, false: ekwipunek gracza
stock Store_ShowList(playerid, bool:take) {
	new items[ITEM_COUNT], list[1024], line[64], n;

	if(!Store_Check(playerid)) return 0;

	if(take) Store_Read(StoreSQL[playerid], items);
	else for(new i = 0; i < ITEM_COUNT; i++) items[i] = Item_Count(playerid, i);

	for(new i = 0; i < ITEM_COUNT; i++) {
		if(items[i] <= 0) continue;

		format(line, sizeof(line), "%s x%d\n", ItemDefs[i][idName], items[i]);
		strcat(list, line);
		StoreMap[playerid][n++] = i;
	}

	if(!n) {
		Dom_Msg(playerid, "Schowek: Nie ma czego przeniesc.");
		return Store_ShowMenu(playerid);
	}
	for(new i = n; i < ITEM_COUNT; i++) StoreMap[playerid][i] = -1;

	if(take) return osrp_ShowPlayerDialog(playerid, DIALOG_STORE_TAKE, DIALOG_STYLE_LIST, "Wyjmij", list, "Wybierz", "Wstecz");
	return osrp_ShowPlayerDialog(playerid, DIALOG_STORE_PUT, DIALOG_STYLE_LIST, "Wloz", list, "Wybierz", "Wstecz");
}

stock Store_Put(playerid, item, qty) {
	if(!Store_Check(playerid)) return 0;
	if(qty < 1 || qty > Item_Count(playerid, item)) return Dom_Msg(playerid, "Schowek: Nie masz tylu sztuk.");

	new items[ITEM_COUNT], weight = Store_Read(StoreSQL[playerid], items);

	if(qty > (STORAGE_MAX_WEIGHT - weight) / ItemDefs[item][idWeight]) return Dom_Msg(playerid, "Schowek: To sie nie zmiesci.");

	// najpierw zabieramy ze zrodla, potem dodajemy do celu
	if(!Item_Remove(playerid, item, qty)) return 0;
	Store_Set(StoreSQL[playerid], item, items[item] + qty);
	return Dom_Msg(playerid, "Schowek: Wlozono.");
}

stock Store_Take(playerid, item, qty) {
	if(!Store_Check(playerid)) return 0;

	new items[ITEM_COUNT];

	Store_Read(StoreSQL[playerid], items);

	if(qty < 1 || qty > items[item]) return Dom_Msg(playerid, "Schowek: Nie ma tam tylu sztuk.");
	if(qty > (ITEM_MAX_WEIGHT - Item_Weight(playerid)) / ItemDefs[item][idWeight]) return Dom_Msg(playerid, "Schowek: Nie udzwigniesz tego.");

	Store_Set(StoreSQL[playerid], item, items[item] - qty);
	Item_Add(playerid, item, qty);
	return Dom_Msg(playerid, "Schowek: Wyjeto.");
}

stock Store_Dialog(playerid, dialogid, response, listitem, const inputtext[]) {
	switch(dialogid) {
		case DIALOG_STORE_MENU: {
			if(response) Store_ShowList(playerid, listitem == 0);
		}
		case DIALOG_STORE_TAKE, DIALOG_STORE_PUT: {
			if(!response) Store_ShowMenu(playerid);
			else if(listitem >= 0 && listitem < ITEM_COUNT && StoreMap[playerid][listitem] >= 0) {
				StoreItem[playerid] = StoreMap[playerid][listitem];
				osrp_ShowPlayerDialog(playerid, dialogid == DIALOG_STORE_TAKE ? DIALOG_STORE_TAKE_QTY : DIALOG_STORE_PUT_QTY,
					DIALOG_STYLE_INPUT, "Schowek", "Ile sztuk?", "OK", "Wstecz");
			}
		}
		case DIALOG_STORE_TAKE_QTY, DIALOG_STORE_PUT_QTY: {
			if(response) {
				if(dialogid == DIALOG_STORE_TAKE_QTY) Store_Take(playerid, StoreItem[playerid], strval(inputtext));
				else Store_Put(playerid, StoreItem[playerid], strval(inputtext));
			}
			Store_ShowMenu(playerid);
		}
	}
}

hook OnDialogResponse(playerid, dialogid, response, listitem, inputtext[]) {
	if(dialogid >= DIALOG_STORE_MENU && dialogid <= DIALOG_STORE_PUT_QTY) {
		if(PlayerInfo[playerid][pDialog] == dialogid) Store_Dialog(playerid, dialogid, response, listitem, inputtext);
		return Y_HOOKS_BREAK_RETURN_1;
	}
	if(dialogid < DIALOG_DOM_MENU || dialogid > DIALOG_MEBLE_LIST) return Y_HOOKS_CONTINUE_RETURN_1;
	if(PlayerInfo[playerid][pDialog] != dialogid) return Y_HOOKS_BREAK_RETURN_1;

	// ---- menu domu ----
	if(dialogid <= DIALOG_DOM_SELL) {
		new d = DomMenu[playerid];

		if(!response || Dom_Get(playerid) != d || Dom[d][dmSQL] != DomMenuSQL[playerid]) return Y_HOOKS_BREAK_RETURN_1;

		if(dialogid == DIALOG_DOM_MENU && !Dom[d][dmOwner]) {
			new owned, limit[64];

			for(new i = 0; i < MAX_DOMY; i++) if(Dom[i][dmSQL] && Dom_IsOwner(playerid, i)) owned++;

			if(owned >= MAX_DOMY_GRACZA) {
				format(limit, sizeof(limit), "Dom: Mozesz miec maksymalnie %d domy.", MAX_DOMY_GRACZA);
				Dom_Msg(playerid, limit);
				return Y_HOOKS_BREAK_RETURN_1;
			}
			if(PlayerInfo[playerid][pID] <= 0 || GetPlayerMoney(playerid) < Dom[d][dmPrice]) {
				Dom_Msg(playerid, "Dom: Nie stac Cie.");
				return Y_HOOKS_BREAK_RETURN_1;
			}

			Dom_Money(playerid, -Dom[d][dmPrice]);
			Dom[d][dmOwner] = PlayerInfo[playerid][pID];
			format(Dom[d][dmOwnerName], 24, "%s", PlayerInfo[playerid][pName]);
			Dom[d][dmLocked] = 1;
			Dom_Save(d);
			Dom_Refresh(d);
			Dom_Msg(playerid, "Dom: Kupiles dom. Drzwi otworzysz przez /dom.");
			return Y_HOOKS_BREAK_RETURN_1;
		}

		if(!Dom_IsOwner(playerid, d)) return Y_HOOKS_BREAK_RETURN_1;

		if(dialogid == DIALOG_DOM_MENU) {
			if(listitem == 0) {
				Dom[d][dmLocked] = !Dom[d][dmLocked];
				Dom_Save(d);
				Dom_Msg(playerid, Dom[d][dmLocked] ? ("Dom: Drzwi zamkniete.") : ("Dom: Drzwi otwarte."));
			}
			else if(listitem == 1) {
				new list[160];

				for(new i = 0; i < sizeof(DomInt); i++) {
					strcat(list, DomInt[i][diName]);
					strcat(list, "\n");
				}
				osrp_ShowPlayerDialog(playerid, DIALOG_DOM_INTERIOR, DIALOG_STYLE_LIST, "Wnetrze", list, "Wybierz", "Zamknij");
			}
			else if(listitem == 2) Meble_ShowMenu(playerid);
			else if(listitem == 4) Store_ShowMenu(playerid);
			else if(listitem == 3) {
				new str[160], items[ITEM_COUNT];

				if(Store_Read(Dom[d][dmSQL], items) > 0) {
					Dom_Msg(playerid, "Dom: Przed sprzedaza oproznij schowek.");
					return Y_HOOKS_BREAK_RETURN_1;
				}

				format(str, sizeof(str), "Sprzedac dom za $%d? Meble przepadna.\nZalegly czynsz ($%d) zostanie potracony.", Dom[d][dmPrice] / 100 * DOM_SELL_PERCENT, Dom[d][dmDebt]);
				osrp_ShowPlayerDialog(playerid, DIALOG_DOM_SELL, DIALOG_STYLE_MSGBOX, "Sprzedaz", str, "Sprzedaj", "Anuluj");
			}
		}
		else if(dialogid == DIALOG_DOM_INTERIOR && listitem >= 0 && listitem < sizeof(DomInt)) {
			Dom_KickAll(d);
			Dom[d][dmInterior] = listitem;
			Dom_Save(d);
			Dom_Msg(playerid, "Dom: Zmieniono wnetrze. Wejdz przez /wejdz.");
		}
		else if(dialogid == DIALOG_DOM_SELL) {
			new items[ITEM_COUNT];

			if(Store_Read(Dom[d][dmSQL], items) > 0) return Y_HOOKS_BREAK_RETURN_1;

			Dom_KickAll(d);
			Dom_ClearObjects(d);
			Dom[d][dmOwner] = 0;
			Dom[d][dmOwnerName][0] = EOS;
			Dom[d][dmInterior] = 0;
			Dom[d][dmLocked] = 0;
			Dom_Save(d);
			Dom_Refresh(d);
			new payout = Dom[d][dmPrice] / 100 * DOM_SELL_PERCENT - Dom[d][dmDebt];

			if(payout > 0) Dom_Money(playerid, payout);
			Dom[d][dmDebt] = 0;
			Dom_SaveDebt(d);
		}
		return Y_HOOKS_BREAK_RETURN_1;
	}

	// ---- meble ----
	if(!response) {
		if(dialogid != DIALOG_MEBLE_MENU) Meble_ShowMenu(playerid);
		return Y_HOOKS_BREAK_RETURN_1;
	}

	new yard, d = Meble_Check(playerid, yard);
	if(d == -1) return Y_HOOKS_BREAK_RETURN_1;

	switch(dialogid) {
		case DIALOG_MEBLE_MENU: {
			if(listitem == 0 && yard) Meble_ShowItems(playerid, YARD_CAT);
			else if(listitem == 1 && yard) {
				Dom_Msg(playerid, "Meble: Na podworku stawiasz tylko obiekty z katalogu.");
				Meble_ShowMenu(playerid);
			}
			else if(listitem == 0) {
				new list[192];

				for(new i = 0; i < sizeof(MebelCat); i++) {
					strcat(list, MebelCat[i]);
					strcat(list, "\n");
				}
				osrp_ShowPlayerDialog(playerid, DIALOG_MEBLE_CAT, DIALOG_STYLE_LIST, "Kategorie", list, "Wybierz", "Wstecz");
			}
			else if(listitem == 1) osrp_ShowPlayerDialog(playerid, DIALOG_MEBLE_MODEL, DIALOG_STYLE_INPUT, "Model", "Podaj ID modelu (615 - 19999):", "Dodaj", "Wstecz");
			else if(listitem == 2) Meble_ShowList(playerid, d, yard);
			else {
				new o = Meble_Nearest(playerid, d, yard);

				if(o == -1) Dom_Msg(playerid, "Meble: Brak obiektu w poblizu.");
				else if(listitem == 3) {
					Meble_Add(playerid, DomObj[d][o][doModel], DomObj[d][o][doX], DomObj[d][o][doY], DomObj[d][o][doZ],
						DomObj[d][o][doRX], DomObj[d][o][doRY], DomObj[d][o][doRZ]);
				}
				else {
					Dom_ObjDelete(d, o);
					Meble_ShowMenu(playerid);
				}
			}
		}
		case DIALOG_MEBLE_CAT: {
			if(!yard) Meble_ShowItems(playerid, listitem);
		}
		case DIALOG_MEBLE_ITEM: {
			new n;

			if(yard && DomPick[playerid] != YARD_CAT) return Y_HOOKS_BREAK_RETURN_1;

			for(new i = 0; i < sizeof(Meble); i++) {
				if(Meble[i][mbCat] != DomPick[playerid]) continue;
				if(n++ == listitem) {
					Meble_AddInFront(playerid, Meble[i][mbModel]);
					break;
				}
			}
		}
		case DIALOG_MEBLE_MODEL: {
			new model = strval(inputtext);

			if(yard || model < 615 || model > 19999) Dom_Msg(playerid, "Meble: Zle ID modelu.");
			else Meble_AddInFront(playerid, model);
		}
		case DIALOG_MEBLE_LIST: {
			if(listitem < 0 || listitem >= MAX_DOM_OBJ || !DomListMap[playerid][listitem]) return Y_HOOKS_BREAK_RETURN_1;

			for(new o = 0; o < MAX_DOM_OBJ; o++) {
				if(DomObj[d][o][doSQL] != DomListMap[playerid][listitem] || DomObj[d][o][doYard] != yard) continue;
				Meble_Edit(playerid, d, o);
				break;
			}
		}
	}
	return Y_HOOKS_BREAK_RETURN_1;
}

// Wywolywane z hooka w atm.inc (dwa hooki tego callbacku nie kompiluja sie przez zbyt dluga nazwe).
stock Dom_OnEdit(playerid, STREAMER_TAG_OBJECT:objectid, response, Float:x, Float:y, Float:z, Float:rx, Float:ry, Float:rz) {
	new o = DomEditObj[playerid] - 1, d = DomEditDom[playerid];

	if(o < 0 || d < 0) return 0;
	if(DomObj[d][o][doSQL] != DomEditSQL[playerid] || objectid != DomObj[d][o][doObject]) return 0;
	if(response == EDIT_RESPONSE_UPDATE) return 1;

	DomEditObj[playerid] = 0;

	new bool:allowed;

	if(DomObj[d][o][doYard]) allowed = Yard_CanPlace(d, x, y, z);
	else allowed = floatabs(x - DOM_CUSTOM_X) < DOM_MAX_RANGE && floatabs(y - DOM_CUSTOM_Y) < DOM_MAX_RANGE && floatabs(z - DOM_CUSTOM_Z) < DOM_MAX_RANGE;

	if(response == EDIT_RESPONSE_FINAL && !allowed) Dom_Msg(playerid, "Meble: Poza dozwolonym obszarem, cofnieto.");

	if(response == EDIT_RESPONSE_FINAL && allowed && Dom_IsOwner(playerid, d)) {
		new query[256];

		DomObj[d][o][doX] = x;
		DomObj[d][o][doY] = y;
		DomObj[d][o][doZ] = z;
		DomObj[d][o][doRX] = rx;
		DomObj[d][o][doRY] = ry;
		DomObj[d][o][doRZ] = rz;

		format(query, sizeof(query), "UPDATE `HouseObjects` SET `X` = '%f', `Y` = '%f', `Z` = '%f', `RX` = '%f', `RY` = '%f', `RZ` = '%f' WHERE `ID` = '%d'",
			x, y, z, rx, ry, rz, DomObj[d][o][doSQL]);
		mysql_query(query);
		Dom_Msg(playerid, "Meble: Zapisano. Kolejne: /meble.");
	}

	// ustawiamy zapisana pozycje (nowa albo stara po anulowaniu)
	SetDynamicObjectPos(DomObj[d][o][doObject], DomObj[d][o][doX], DomObj[d][o][doY], DomObj[d][o][doZ]);
	SetDynamicObjectRot(DomObj[d][o][doObject], DomObj[d][o][doRX], DomObj[d][o][doRY], DomObj[d][o][doRZ]);
	return 1;
}

hook OnPlayerDisconnect(playerid, reason) {
	Yard_HideMarkers(playerid);
	return Y_HOOKS_CONTINUE_RETURN_1;
}

hook OnPlayerConnect(playerid) {
	YardCornerDom[playerid] = 0;
	DomInside[playerid] = 0;
	DomEditObj[playerid] = 0;
	return Y_HOOKS_CONTINUE_RETURN_1;
}

hook OnPlayerSpawn(playerid) {
	if(DomInside[playerid]) {	// smierc albo /relog w domu
		DomInside[playerid] = 0;
		DomEditObj[playerid] = 0;
		SetPlayerVirtualWorld(playerid, 0);
		SetPlayerInterior(playerid, 0);
	}
	return Y_HOOKS_CONTINUE_RETURN_1;
}

// ---------------------------------------------------------------------------
// Komendy
// ---------------------------------------------------------------------------
CMD:dom(playerid, params[]) {
	new d = Dom_Get(playerid);

	if(!gPlayerLogged[playerid]) return 1;
	if(d == -1) return Dom_Msg(playerid, "Dom: Nie jestes przy zadnym domu.");

	Dom_ShowMenu(playerid, d);
	return 1;
}

CMD:wejdz(playerid, params[]) {
	new d = Dom_Get(playerid);

	if(!gPlayerLogged[playerid] || d == -1 || DomInside[playerid] || GetPlayerState(playerid) != PLAYER_STATE_ONFOOT) return 1;
	if(!Dom[d][dmOwner]) return Dom_Msg(playerid, "Dom: Ten dom jest na sprzedaz.");
	if(Dom[d][dmLocked]) return Dom_Msg(playerid, "Dom: Drzwi sa zamkniete.");
	if(Dom[d][dmDebt] > 0) return Dom_Msg(playerid, "Dom: Zablokowany za zalegly czynsz (/czynsz).");

	Dom_Enter(playerid, d);
	return 1;
}

CMD:wyjdz(playerid, params[]) {
	new d = DomInside[playerid] - 1;

	if(d < 0 || d != Dom_Get(playerid)) return 1;
	if(Dom[d][dmLocked] && !Dom_IsOwner(playerid, d)) return Dom_Msg(playerid, "Dom: Drzwi sa zamkniete.");

	Dom_Exit(playerid);
	return 1;
}

CMD:schowek(playerid, params[]) {
	Store_ShowMenu(playerid);
	return 1;
}

stock Yard_Save(d) {
	new query[256];

	format(query, sizeof(query), "UPDATE `Houses` SET `YardMinX` = '%f', `YardMinY` = '%f', `YardMaxX` = '%f', `YardMaxY` = '%f' WHERE `ID` = '%d'",
		Dom[d][dmMinX], Dom[d][dmMinY], Dom[d][dmMaxX], Dom[d][dmMaxY], Dom[d][dmSQL]);
	mysql_query(query);

	// usuwamy tylko to, co po zmianie znalazlo sie poza dzialka
	for(new o = 0; o < MAX_DOM_OBJ; o++) {
		if(DomObj[d][o][doSQL] && DomObj[d][o][doYard] && !Yard_CanPlace(d, DomObj[d][o][doX], DomObj[d][o][doY], DomObj[d][o][doZ])) Dom_ObjDelete(d, o);
	}
}

CMD:podworko(playerid, params[]) {
	new id, step, d;

	if(!gPlayerLogged[playerid] || PlayerInfo[playerid][pAdmin] < DOM_ADMIN_LEVEL) return 1;
	if(sscanf(params, "ii", id, step) || step < 0 || step > 2) return Dom_Msg(playerid, "Uzycie: /podworko [ID domu] [1 = rog, 2 = drugi rog, 0 = usun]");

	while(d < MAX_DOMY && (!Dom[d][dmSQL] || Dom[d][dmSQL] != id)) d++;
	if(d == MAX_DOMY) return Dom_Msg(playerid, "Dom: Nie ma takiego domu.");

	if(step == 0) {
		Dom[d][dmMinX] = 0.0;
		Dom[d][dmMinY] = 0.0;
		Dom[d][dmMaxX] = 0.0;
		Dom[d][dmMaxY] = 0.0;
		Yard_Save(d);
		return Dom_Msg(playerid, "Dom: Usunieto podworko.");
	}

	if(GetPlayerInterior(playerid) != Dom[d][dmEntInt] || GetPlayerVirtualWorld(playerid) != Dom[d][dmEntVW]
		|| !IsPlayerInRangeOfPoint(playerid, YARD_MAX_SIZE * 1.5, Dom[d][dmX], Dom[d][dmY], Dom[d][dmZ])) {
		return Dom_Msg(playerid, "Dom: Stoisz za daleko od tego domu.");
	}

	new Float:x, Float:y, Float:z;

	GetPlayerPos(playerid, x, y, z);

	if(step == 1) {
		YardCorner[playerid][0] = x;
		YardCorner[playerid][1] = y;
		YardCornerDom[playerid] = id;
		return Dom_Msg(playerid, "Dom: Zapisano pierwszy rog. Idz na przeciwny i wpisz /podworko [ID] 2.");
	}

	if(YardCornerDom[playerid] != id) return Dom_Msg(playerid, "Dom: Najpierw zaznacz pierwszy rog.");

	new Float:minX = x, Float:maxX = YardCorner[playerid][0], Float:minY = y, Float:maxY = YardCorner[playerid][1];

	if(minX > maxX) {
		minX = YardCorner[playerid][0];
		maxX = x;
	}
	if(minY > maxY) {
		minY = YardCorner[playerid][1];
		maxY = y;
	}

	if(maxX - minX < 3.0 || maxY - minY < 3.0 || maxX - minX > YARD_MAX_SIZE || maxY - minY > YARD_MAX_SIZE) {
		return Dom_Msg(playerid, "Dom: Bok dzialki musi miec od 3 do 40 metrow.");
	}

	for(new i = 0; i < MAX_DOMY; i++) {
		if(i == d || !Dom[i][dmSQL] || !Yard_Exists(i) || Dom[i][dmEntVW] != Dom[d][dmEntVW] || Dom[i][dmEntInt] != Dom[d][dmEntInt]) continue;
		if(minX < Dom[i][dmMaxX] && maxX > Dom[i][dmMinX] && minY < Dom[i][dmMaxY] && maxY > Dom[i][dmMinY]) {
			return Dom_Msg(playerid, "Dom: Ta dzialka nachodzi na inna.");
		}
	}

	Dom[d][dmMinX] = minX;
	Dom[d][dmMinY] = minY;
	Dom[d][dmMaxX] = maxX;
	Dom[d][dmMaxY] = maxY;
	Yard_Save(d);
	YardCornerDom[playerid] = 0;
	return Dom_Msg(playerid, "Dom: Podworko zapisane.");
}

CMD:granice(playerid, params[]) {
	new Float:x, Float:y, best = -1, Float:dist, Float:t;

	for(new h = 0; h < MAX_DOMY; h++) {
		if(!Dom[h][dmSQL] || !Dom_IsOwner(playerid, h) || !Yard_Exists(h)) continue;

		t = GetPlayerDistanceFromPoint(playerid, Dom[h][dmX], Dom[h][dmY], Dom[h][dmZ]);
		if(best == -1 || t < dist) {
			best = h;
			dist = t;
		}
	}
	if(best == -1) return Dom_Msg(playerid, "Dom: Nie masz domu z podworkiem.");

	new d = best;

	Yard_HideMarkers(playerid);

	for(new i = 0; i < 4; i++) {
		x = (i < 2) ? Dom[d][dmMinX] : Dom[d][dmMaxX];
		y = (i % 2) ? Dom[d][dmMinY] : Dom[d][dmMaxY];
		// pacholki widoczne tylko dla tego gracza
		YardMarker[playerid][i] = CreateDynamicObject(1238, x, y, Dom[d][dmZ] - 0.7, 0.0, 0.0, 0.0, Dom[d][dmEntVW], Dom[d][dmEntInt], playerid);
	}
	Streamer_Update(playerid);
	SetTimerEx("Yard_MarkersTimeout", 15000, false, "i", playerid);
	return Dom_Msg(playerid, "Dom: Rogi dzialki oznaczone pacholkami na 15 sekund.");
}

CMD:czynsz(playerid, params[]) {
	new str[144], owned;

	if(!gPlayerLogged[playerid]) return 1;

	for(new d = 0; d < MAX_DOMY; d++) {
		if(!Dom[d][dmSQL] || !Dom_IsOwner(playerid, d)) continue;

		owned++;

		// zaleglosc mozna splacic gotowka
		if(Dom[d][dmDebt] > 0 && GetPlayerMoney(playerid) >= Dom[d][dmDebt]) {
			Dom_Money(playerid, -Dom[d][dmDebt]);
			Dom[d][dmDebt] = 0;
			Dom_SaveDebt(d);
		}

		format(str, sizeof(str), "Dom %d: czynsz $%d na wyplate, zaleglosc $%d.", Dom[d][dmSQL], Dom_Rent(d), Dom[d][dmDebt]);
		SendClientMessage(playerid, COLOR_GREY, str);
	}
	if(!owned) Dom_Msg(playerid, "Dom: Nie masz domu.");
	return 1;
}

CMD:meble(playerid, params[]) {
	Meble_ShowMenu(playerid);
	return 1;
}

CMD:adddom(playerid, params[]) {
	new price, d, query[256];

	if(!gPlayerLogged[playerid] || PlayerInfo[playerid][pAdmin] < DOM_ADMIN_LEVEL) return 1;
	if(sscanf(params, "i", price) || price < 1 || price > 100000000) return Dom_Msg(playerid, "Uzycie: /adddom [cena]");
	if(DomInside[playerid]) return Dom_Msg(playerid, "Dom: Najpierw wyjdz z domu.");

	while(d < MAX_DOMY && Dom[d][dmSQL]) d++;
	if(d == MAX_DOMY) return Dom_Msg(playerid, "Dom: Limit domow.");

	GetPlayerPos(playerid, Dom[d][dmX], Dom[d][dmY], Dom[d][dmZ]);
	GetPlayerFacingAngle(playerid, Dom[d][dmA]);
	Dom[d][dmEntInt] = GetPlayerInterior(playerid);
	Dom[d][dmEntVW] = GetPlayerVirtualWorld(playerid);

	format(query, sizeof(query), "INSERT INTO `Houses` (`Price`, `PosX`, `PosY`, `PosZ`, `PosA`, `EntInt`, `EntWorld`) VALUES ('%d', '%f', '%f', '%f', '%f', '%d', '%d')",
		price, Dom[d][dmX], Dom[d][dmY], Dom[d][dmZ], Dom[d][dmA], Dom[d][dmEntInt], Dom[d][dmEntVW]);
	mysql_query(query);

	Dom[d][dmSQL] = mysql_insert_id();
	if(!Dom[d][dmSQL]) return Dom_Msg(playerid, "Dom: Blad bazy danych.");

	Dom[d][dmOwner] = 0;
	Dom[d][dmOwnerName][0] = EOS;
	Dom[d][dmPrice] = price;
	Dom[d][dmLocked] = 0;
	Dom[d][dmInterior] = 0;
	Dom[d][dmMinX] = 0.0;
	Dom[d][dmMinY] = 0.0;
	Dom[d][dmMaxX] = 0.0;
	Dom[d][dmMaxY] = 0.0;
	Dom[d][dmDebt] = 0;
	Dom_Refresh(d);
	Dom_Floor(d);
	return Dom_Msg(playerid, "Dom: Dodano.");
}

CMD:usundom(playerid, params[]) {
	new d = Dom_Get(playerid), query[96];

	if(!gPlayerLogged[playerid] || PlayerInfo[playerid][pAdmin] < DOM_ADMIN_LEVEL) return 1;
	if(d == -1 || DomInside[playerid]) return Dom_Msg(playerid, "Dom: Stan przy wejsciu domu.");

	Dom_KickAll(d);
	Dom_ClearObjects(d);
	DestroyDynamicPickup(Dom[d][dmPickup]);
	DestroyDynamic3DTextLabel(Dom[d][dmLabel]);

	format(query, sizeof(query), "DELETE FROM `HouseItems` WHERE `HouseID` = '%d'", Dom[d][dmSQL]);
	mysql_query(query);

	format(query, sizeof(query), "DELETE FROM `Houses` WHERE `ID` = '%d'", Dom[d][dmSQL]);
	mysql_query(query);
	Dom[d][dmSQL] = 0;

	// podloga zostaje w pustym VirtualWorld do restartu
	return Dom_Msg(playerid, "Dom: Usunieto.");
}
