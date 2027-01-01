/*
	Project: GodFather
	File name: systems/trucker.inc
	Desc: Praca tirowca - przewoz ladunkow legalnych i kontrabandy.

	Przebieg:
	1. Gracz z prawem jazdy zglasza sie w bazie kierowcow i wpisuje /tir start (wchodzi na sluzbe).
	2. Tylko gracz na sluzbie z prawem jazdy moze wsiasc do ciagnika stojacego na parkingu.
	3. W ciagniku wpisuje /tir ladunek [nr] (lista: /tir towary) i jedzie do checkpointu doczepiania naczepy -
	   po wjechaniu w checkpoint naczepa doczepia sie automatycznie.
	4. Jedzie do punktu dostawy (checkpoint + znacznik na mapie). Zaplata zalezy od dystansu, rodzaju
	   ladunku, czasu i stanu naczepy. Kontrabanda placi duzo wiecej, ale grozi wykryciem przez policje.

	Administrator ustawia wszystkie miejsca komenda /tirpunkt (baza, ciagniki, naczepy, doczepianie, dostawy).
	Ciagniki i naczepy sa zwyklymi pojazdami serwerowymi z vehicle.inc (VehicleInfo, paliwo, silnik, klucz),
	tworzonymi tak jak w AddVehicle(), ale bez zapisu w bazie - po restarcie odtwarza je Truck_Load().
	Stawki i ustawienia ekonomii sa w #define i tablicach TruckCargo* na gorze pliku.

	Gracz: /tir [start | koniec | towary | ladunek nr | status | anuluj]
	Admin: /tirpunkt [dodaj typ [model] | usun id | najblizszy | lista [typ]]
*/

// ---------------------------------------------------------------------------
// Ustawienia ogolne
// ---------------------------------------------------------------------------
#define MAX_TRUCK_SPOTS				60
#define TRUCK_ADMIN_LEVEL			1			// minimalny pAdmin do /tirpunkt (ustaw wyzszy, jesli masz poziomy)

#define TRUCK_DEPOT_RADIUS			30.0		// jak blisko bazy trzeba byc, zeby wejsc na sluzbe
#define TRUCK_BAY_RADIUS			5.0			// jak blisko punktu doczepiania trzeba podjechac
#define TRUCK_DEST_RADIUS			7.0			// jak blisko punktu dostawy trzeba podjechac
#define TRUCK_VEHICLE_HP			2000.0		// zdrowie pojazdow w Twoim systemie (AddVehicle ustawia vEngineHp = 2000.0)
#define TRUCK_COLOR					1			// kolor ciagnikow i naczep
#define TRUCK_MAX_ABSENT			120			// ile sekund gracz moze byc poza ciagnikiem, zanim zlecenie przepada
#define TRUCK_DETACH_TIME			45			// ile sekund gracz ma na ponowne doczepienie odczepionej naczepy

#define TRUCK_FREE_FUEL				1			// 1 = ciagniki na sluzbie same uzupelniaja paliwo (zeby nikt nie utknal na trasie)
#define TRUCK_FUEL_TANK				200.0		// ile litrow ma pelny bak ciagnika
#define TRUCK_FUEL_MIN				30.0		// ponizej tylu litrow bak jest uzupelniany (przy TRUCK_FREE_FUEL 1)

#define DIALOG_TRUCK_CARGO			204			// sprawdz, czy to ID jest u Ciebie wolne

// ---------------------------------------------------------------------------
// EKONOMIA - tu zmieniasz ceny
// Stawki dobrane do Twoich prac dorywczych (ok. $150-210 na minute) i startu gracza ($5000):
// typowy przejazd to ok. 3 km trasy (4-5 minut z doczepianiem): legalnie ok. $930-1180
// (ok. $215-275 na minute, czyli nieco wiecej niz prace dorywcze - za prawo jazdy i dluzsza trase),
// kontrabanda ok. $1700-2600 (ok. 2x wiecej na minute), ale z 35-50% szans na poszukiwanie.
// Za duzo / za malo zarabiaja gracze? Zmien TRUCK_PAY_PERCENT (dziala na wszystkie ladunki naraz)
// albo stawki konkretnych ladunkow w tablicy TruckCargoRate.
// ---------------------------------------------------------------------------
#define TRUCK_PAY_PERCENT			100			// globalny mnoznik wyplat w % (100 = bez zmian, 80 = -20%, 150 = +50%)
#define TRUCK_ROUTE_FACTOR			130			// % linii prostej, ktory liczy sie jako dlugosc trasy po drogach
#define TRUCK_MIN_PAY				200			// minimalna wyplata za dostawe (przed mnoznikiem TRUCK_PAY_PERCENT)
#define TRUCK_MIN_ROUTE				900.0		// minimalna odleglosc dostawy od punktu doczepiania (m, w linii prostej)

#define TRUCK_TIME_BASE				90			// limit czasu dostawy: stale sekundy...
#define TRUCK_TIME_PER_KM			75			// ...plus tyle sekund na kazdy km trasy
#define TRUCK_BONUS_ONTIME			10			// % premii za dostawe w limicie czasu
#define TRUCK_PENALTY_LATE			20			// % kary za duze spoznienie
#define TRUCK_LATE_FACTOR			150			// kara, gdy czas przekroczy tyle % limitu

// Ladunki: legalne (pierwsze) i kontrabanda (kolejne). Dodanie ladunku = nowa pozycja w kazdej tablicy
// i zwiekszenie TRUCK_CARGOS.
#define TRUCK_CARGOS				7

new const TruckCargoName[TRUCK_CARGOS][] = {
	"Towary ogolne",
	"Zywnosc",
	"Materialy budowlane",
	"Paliwo (cysterna)",
	"Papierosy (przemyt)",
	"Bron (nielegalny transport)",
	"Narkotyki (przemyt)"
};

new const TruckCargoLegal[TRUCK_CARGOS] = {1, 1, 1, 1, 0, 0, 0};						// 1 = legalny, 0 = kontrabanda
new const TruckCargoTrailer[TRUCK_CARGOS] = {435, 450, 591, 584, 435, 450, 591};		// model naczepy
new const TruckCargoRate[TRUCK_CARGOS] = {260, 270, 290, 330, 480, 600, 720};			// $ za 1 km trasy
new const TruckCargoRisk[TRUCK_CARGOS] = {0, 0, 0, 0, 35, 45, 50};						// % szans na wykrycie przez policje w trakcie trasy
new const TruckCargoWanted[TRUCK_CARGOS] = {0, 0, 0, 0, 3, 5, 6};						// punkty poszukiwania przy wykryciu

// Dozwolone modele ciagnikow i naczep (przy dodawaniu punktow)
new const TruckCabModels[] = {403, 514, 515};				// Linerunner, Tanker, Roadtrain
new const TruckTrailerModels[] = {435, 450, 591, 584};		// Article Trailer 1, 2, 3, Petrol Trailer

// Typy punktow ustawianych przez admina
#define TRUCK_SPOT_DEPOT			0			// baza kierowcow (tu wchodzi sie na sluzbe)
#define TRUCK_SPOT_CAB				1			// miejsce ciagnika (pojazd stoi tu i wraca po porzuceniu)
#define TRUCK_SPOT_TRAILER			2			// parking naczepy (naczepa stoi tu, gdy nie jest uzywana)
#define TRUCK_SPOT_BAY				3			// stanowisko doczepiania (checkpoint, w ktorym doczepia sie naczepa)
#define TRUCK_SPOT_LEGAL			4			// punkt dostawy ladunkow legalnych
#define TRUCK_SPOT_CONTRA			5			// punkt dostawy kontrabandy
#define TRUCK_SPOT_TYPES			6

new const TruckSpotName[TRUCK_SPOT_TYPES][] = {
	"Baza kierowcow",
	"Ciagnik",
	"Naczepa (parking)",
	"Stanowisko doczepiania",
	"Dostawa legalna",
	"Dostawa kontrabandy"
};

// ---------------------------------------------------------------------------
// Dane
// ---------------------------------------------------------------------------
enum eTruckSpot {
	tksUsed,
	tksSQL,
	tksType,
	tksModel,
	Float:tksX,
	Float:tksY,
	Float:tksZ,
	Float:tksA,
	tksVehicle,			// ID pojazdu (ciagnik / naczepa), 0 = brak
	tksUser,			// playerid + 1 gracza, ktory uzywa ciagnika / naczepy (0 = wolny)
	tksPickup,
	tksLabel
};

enum eTruckPlayer {
	tkpDuty,			// 1 = gracz na sluzbie
	tkpCab,				// indeks punktu ciagnika gracza, -1 = brak
	tkpPhase,			// 0 = brak zlecenia, 1 = jedzie po naczepe, 2 = wiezie ladunek
	tkpCargo,
	tkpTrailer,			// indeks punktu uzywanej naczepy
	tkpBay,
	tkpDest,
	tkpAttachedAt,
	tkpRouteM,			// dlugosc trasy w metrach
	tkpLimit,			// limit czasu w sekundach
	tkpSmuggle,			// 0 = brak ryzyka, 1 = wykrycie jeszcze przed nami, 2 = juz sie zdarzylo
	tkpDetachSince,
	tkpAbsentSince,
	tkpNoticeAt,
	tkpCP,
	tkpIcon,
	tkpRuns,			// statystyki sluzby
	tkpEarned
};

new TruckSpots[MAX_TRUCK_SPOTS][eTruckSpot];
new TruckPlayer[MAX_PLAYERS][eTruckPlayer];

// ---------------------------------------------------------------------------
// Dzielenie tekstu komendy na slowa (bez zaleznosci od zachowania sscanf)
// ---------------------------------------------------------------------------
stock Truck_NextToken(const src[], dest[], size, &pos) {
	new len = strlen(src), start;

	dest[0] = EOS;

	while(pos < len && src[pos] == ' ') pos++;

	start = pos;

	while(pos < len && src[pos] != ' ') pos++;

	if(pos - start > 0) strmid(dest, src, start, pos, size);
	return pos - start;
}

// ---------------------------------------------------------------------------
// Funkcje pomocnicze
// ---------------------------------------------------------------------------

// Czy gracz ma prawo jazdy uprawniajace do pracy tirowca.
// W bazie jest obecnie tylko pCarLic. Gdy dodasz osobne prawo jazdy na ciezarowki, zmien TYLKO te funkcje.
stock Truck_HasLicense(playerid) {
	return (PlayerInfo[playerid][pCarLic] > 0);
}

stock Truck_IsAdmin(playerid) {
	return (gPlayerLogged[playerid] && PlayerInfo[playerid][pAdmin] >= TRUCK_ADMIN_LEVEL);
}

stock Float:Truck_Dist2D(Float:x1, Float:y1, Float:x2, Float:y2) {
	return floatsqroot(floatpower(x1 - x2, 2.0) + floatpower(y1 - y2, 2.0));
}

stock Truck_Notice(playerid, now, const msg[]) {
	if(now - TruckPlayer[playerid][tkpNoticeAt] < 4) return 0;

	TruckPlayer[playerid][tkpNoticeAt] = now;
	SendClientMessage(playerid, COLOR_GREY, msg);
	return 1;
}

stock Truck_IsCabModel(model) {
	for(new i = 0; i < sizeof(TruckCabModels); i++) {
		if(TruckCabModels[i] == model) return 1;
	}
	return 0;
}

stock Truck_IsTrailerModel(model) {
	for(new i = 0; i < sizeof(TruckTrailerModels); i++) {
		if(TruckTrailerModels[i] == model) return 1;
	}
	return 0;
}

stock Truck_FindFreeSpot() {
	for(new i = 0; i < MAX_TRUCK_SPOTS; i++) {
		if(!TruckSpots[i][tksUsed]) return i;
	}
	return -1;
}

stock Truck_SpotBySQL(sqlid) {
	for(new i = 0; i < MAX_TRUCK_SPOTS; i++) {
		if(TruckSpots[i][tksUsed] && TruckSpots[i][tksSQL] == sqlid) return i;
	}
	return -1;
}

// Punkt danego typu, do ktorego nalezy pojazd (ciagnik lub naczepa), albo -1.
stock Truck_SpotByVehicle(vehicleid, type) {
	if(vehicleid <= 0) return -1;

	for(new i = 0; i < MAX_TRUCK_SPOTS; i++) {
		if(TruckSpots[i][tksUsed] && TruckSpots[i][tksType] == type && TruckSpots[i][tksVehicle] == vehicleid) return i;
	}
	return -1;
}

stock Truck_NearDepot(playerid) {
	if(GetPlayerVirtualWorld(playerid) != 0 || GetPlayerInterior(playerid) != 0) return 0;

	for(new i = 0; i < MAX_TRUCK_SPOTS; i++) {
		if(!TruckSpots[i][tksUsed] || TruckSpots[i][tksType] != TRUCK_SPOT_DEPOT) continue;

		if(IsPlayerInRangeOfPoint(playerid, TRUCK_DEPOT_RADIUS, TruckSpots[i][tksX], TruckSpots[i][tksY], TruckSpots[i][tksZ])) return 1;
	}
	return 0;
}

// ---------------------------------------------------------------------------
// ADAPTER POJAZDOW (vehicle.inc)
// System pojazdow zaklada, ze ID pojazdu w SA-MP == indeks w VehicleInfo. Dlatego ciagniki i naczepy tworzymy
// DOKLADNIE tak jak AddVehicle() (GetVehicleFreeIndex + SpawnVehicle + VehItter), ale bez INSERT do bazy.
// Truck_Load() musi byc wywolane PO InitVehicleData().
// ---------------------------------------------------------------------------
stock Truck_CreateVehicle(model, Float:x, Float:y, Float:z, Float:a, isCab) {
	new id = GetVehicleFreeIndex();

	if(id == INVALID_VEHICLE_ID || id >= MAX_VEHICLES) {
		printf("[TIR] Brak wolnego indeksu pojazdu (limit MAX_VEHICLES).");
		return 0;
	}

	VehicleInfo[id][vID] = 0;							// 0 = pojazd spoza bazy: zapisy WHERE ID = 0 nic nie zmieniaja
	VehicleInfo[id][vOwnerID] = VEHICLE_OWNER_SERVER;
	VehicleInfo[id][vOwnerType] = VEHICLE_OWNER_TYPE_SERVER;
	VehicleInfo[id][vBizID] = 0;
	format(VehicleInfo[id][vAccessID], 32, "Brak");
	VehicleInfo[id][vRentID] = 0;
	VehicleInfo[id][vModelID] = model;
	VehicleInfo[id][vColor][0] = TRUCK_COLOR;
	VehicleInfo[id][vColor][1] = TRUCK_COLOR;
	VehicleInfo[id][vPos][0] = x;
	VehicleInfo[id][vPos][1] = y;
	VehicleInfo[id][vPos][2] = z;
	VehicleInfo[id][vPos][3] = a;
	VehicleInfo[id][vLocked] = false;
	VehicleInfo[id][vEngine] = false;
	VehicleInfo[id][vEngineHp] = TRUCK_VEHICLE_HP;
	VehicleInfo[id][vLightsOn] = false;
	VehicleInfo[id][vAccessories] = 0;
	VehicleInfo[id][vPanels] = 0;
	VehicleInfo[id][vDoors] = 0;
	VehicleInfo[id][vLights] = 0;
	VehicleInfo[id][vTires] = 0;
	VehicleInfo[id][vVw] = 0;
	VehicleInfo[id][vInt] = 0;
	VehicleInfo[id][vPaintjob] = -1;
	VehicleInfo[id][vNitro] = -1.0;
	VehicleInfo[id][vRepair] = 0.0;
	VehicleInfo[id][vMileage] = 0.0;
	VehicleInfo[id][vBlock] = false;
	VehicleInfo[id][vDriverID] = INVALID_PLAYER_ID;
	VehicleInfo[id][v3DDesc] = Text3D:INVALID_STREAMER_ID;
	format(VehicleInfo[id][vPlate], 32, "TIR %03d", id);
	format(VehicleInfo[id][vDesc], 128, "Brak");

	for(new i = 0; i < 4; i++) VehicleInfo[id][vWindow][i] = -1;
	for(new i = 0; i < 14; i++) VehicleInfo[id][vComponents][i] = -1;

	if(isCab) {
		VehicleInfo[id][vEngineType] = VEHICLE_ENGINE_DIESEL;
		VehicleInfo[id][vFuel] = TRUCK_FUEL_TANK;
	} else {
		VehicleInfo[id][vEngineType] = VEHICLE_ENGINE_DIESEL;
		VehicleInfo[id][vFuel] = TRUCK_FUEL_TANK;
	}

	VehicleInfo[id][vSpawned] = true;

	Iter_Add(VehItter, id);
	SpawnVehicle(id);

	// kontrola: CreateVehicle musial zwrocic ID rowne indeksowi (SpawnVehicle nie sprawdza wyniku)
	if(GetVehicleModel(id) != model) {
		printf("[TIR] BLAD: pojazd o indeksie %d nie powstal pod tym ID. W systemie pojazdow sa niespawnowane pojazdy (vSpawned = false) albo inny kod tworzy pojazdy poza vehicle.inc.", id);

		Iter_Remove(VehItter, id);
		VehicleInfo[id][vSpawned] = false;
		return 0;
	}
	return id;
}

// Usuwa ciagnik / naczepe (RemoveVehicle: usuwa pojazd z gry i z VehItter; DELETE WHERE ID = 0 nic nie kasuje).
stock Truck_DestroyVehicle(vid) {
	if(vid > 0) RemoveVehicle(vid);
}

stock Truck_Refuel(vid) {
	#if TRUCK_FREE_FUEL
	if(VehicleInfo[vid][vFuel] < TRUCK_FUEL_MIN) VehicleInfo[vid][vFuel] = TRUCK_FUEL_TANK;
	#endif
}

// Wysyla ciagnik / naczepe z powrotem na parking: wysadza graczy, przywraca pozycje domowa z punktu
// (po wysiadce SaveVehicleData nadpisuje vPos biezaca pozycja) i respawnuje przez RespawnVehicle().
stock Truck_SendHome(vid) {
	new spot = -1;

	if(vid <= 0) return 0;

	for(new i = 0; i < MAX_TRUCK_SPOTS; i++) {
		if(TruckSpots[i][tksUsed] && TruckSpots[i][tksVehicle] == vid && (TruckSpots[i][tksType] == TRUCK_SPOT_CAB || TruckSpots[i][tksType] == TRUCK_SPOT_TRAILER)) {
			spot = i;
			break;
		}
	}

	if(spot == -1) return 0;

	ClearVehiclePlayers(vid);

	VehicleInfo[vid][vPos][0] = TruckSpots[spot][tksX];
	VehicleInfo[vid][vPos][1] = TruckSpots[spot][tksY];
	VehicleInfo[vid][vPos][2] = TruckSpots[spot][tksZ];
	VehicleInfo[vid][vPos][3] = TruckSpots[spot][tksA];
	VehicleInfo[vid][vEngine] = false;
	VehicleInfo[vid][vLocked] = false;
	VehicleInfo[vid][vEngineHp] = TRUCK_VEHICLE_HP;

	if(TruckSpots[spot][tksType] == TRUCK_SPOT_CAB) VehicleInfo[vid][vFuel] = TRUCK_FUEL_TANK;

	RespawnVehicle(vid);
	return 1;
}

// ---------------------------------------------------------------------------
// Punkty: tworzenie i usuwanie obiektow na mapie
// ---------------------------------------------------------------------------
stock Truck_SpotCreate(i) {
	new type = TruckSpots[i][tksType], vid;

	TruckSpots[i][tksVehicle] = 0;
	TruckSpots[i][tksUser] = 0;
	TruckSpots[i][tksPickup] = 0;
	TruckSpots[i][tksLabel] = 0;

	if(type == TRUCK_SPOT_DEPOT) {
		TruckSpots[i][tksPickup] = CreateDynamicPickup(1239, 1, TruckSpots[i][tksX], TruckSpots[i][tksY], TruckSpots[i][tksZ] - 0.5, 0, 0);
		TruckSpots[i][tksLabel] = _:CreateDynamic3DTextLabel("Baza kierowcow\n{FFFFFF}/tir start", 0xFFCC00FF, TruckSpots[i][tksX], TruckSpots[i][tksY], TruckSpots[i][tksZ] + 0.5, 15.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 0, 0, 0);
	} else if(type == TRUCK_SPOT_CAB || type == TRUCK_SPOT_TRAILER) {
		vid = Truck_CreateVehicle(TruckSpots[i][tksModel], TruckSpots[i][tksX], TruckSpots[i][tksY], TruckSpots[i][tksZ], TruckSpots[i][tksA], (type == TRUCK_SPOT_CAB) ? 1 : 0);
		TruckSpots[i][tksVehicle] = vid;
	} else if(type == TRUCK_SPOT_BAY) {
		TruckSpots[i][tksLabel] = _:CreateDynamic3DTextLabel("Stanowisko doczepiania naczep", 0xCCCCCCFF, TruckSpots[i][tksX], TruckSpots[i][tksY], TruckSpots[i][tksZ] + 0.5, 12.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 0, 0, 0);
	}
}

stock Truck_SpotDestroy(i) {
	if(TruckSpots[i][tksVehicle] > 0) Truck_DestroyVehicle(TruckSpots[i][tksVehicle]);
	if(TruckSpots[i][tksPickup]) DestroyDynamicPickup(TruckSpots[i][tksPickup]);
	if(TruckSpots[i][tksLabel]) DestroyDynamic3DTextLabel(Text3D:TruckSpots[i][tksLabel]);

	TruckSpots[i][tksVehicle] = 0;
	TruckSpots[i][tksPickup] = 0;
	TruckSpots[i][tksLabel] = 0;
}

// ---------------------------------------------------------------------------
// Stan gracza, znaczniki, koniec zlecenia
// ---------------------------------------------------------------------------
stock Truck_ResetPlayer(playerid) {
	TruckPlayer[playerid][tkpDuty] = 0;
	TruckPlayer[playerid][tkpCab] = -1;
	TruckPlayer[playerid][tkpPhase] = 0;
	TruckPlayer[playerid][tkpCargo] = -1;
	TruckPlayer[playerid][tkpTrailer] = -1;
	TruckPlayer[playerid][tkpBay] = -1;
	TruckPlayer[playerid][tkpDest] = -1;
	TruckPlayer[playerid][tkpAttachedAt] = 0;
	TruckPlayer[playerid][tkpRouteM] = 0;
	TruckPlayer[playerid][tkpLimit] = 0;
	TruckPlayer[playerid][tkpSmuggle] = 0;
	TruckPlayer[playerid][tkpDetachSince] = 0;
	TruckPlayer[playerid][tkpAbsentSince] = 0;
	TruckPlayer[playerid][tkpNoticeAt] = 0;
	TruckPlayer[playerid][tkpCP] = 0;
	TruckPlayer[playerid][tkpIcon] = 0;
	TruckPlayer[playerid][tkpRuns] = 0;
	TruckPlayer[playerid][tkpEarned] = 0;
}

stock Truck_ClearMarkers(playerid) {
	if(TruckPlayer[playerid][tkpCP]) DestroyDynamicCP(TruckPlayer[playerid][tkpCP]);
	if(TruckPlayer[playerid][tkpIcon]) DestroyDynamicMapIcon(TruckPlayer[playerid][tkpIcon]);

	TruckPlayer[playerid][tkpCP] = 0;
	TruckPlayer[playerid][tkpIcon] = 0;
}

// Checkpoint (widoczny tylko dla tego gracza) i globalny znacznik na radarze.
stock Truck_SetMarkers(playerid, Float:x, Float:y, Float:z) {
	Truck_ClearMarkers(playerid);

	TruckPlayer[playerid][tkpCP] = _:CreateDynamicCP(x, y, z, 5.0, 0, 0, playerid, 300.0);
	TruckPlayer[playerid][tkpIcon] = _:CreateDynamicMapIcon(x, y, z, 0, 0xFFCC00FF, 0, 0, playerid, 8000.0, MAPICON_GLOBAL);
}

// Konczy zlecenie: odczepia naczepe, odsyla ja na parking, kasuje znaczniki.
stock Truck_EndJob(playerid, const reason[]) {
	new cab = TruckPlayer[playerid][tkpCab], ts = TruckPlayer[playerid][tkpTrailer], cabVeh, trailerVeh;

	if(ts >= 0 && ts < MAX_TRUCK_SPOTS && TruckSpots[ts][tksUsed]) {
		trailerVeh = TruckSpots[ts][tksVehicle];

		if(cab >= 0 && cab < MAX_TRUCK_SPOTS && TruckSpots[cab][tksUsed]) {
			cabVeh = TruckSpots[cab][tksVehicle];

			if(cabVeh > 0 && GetVehicleTrailer(cabVeh) == trailerVeh) DetachTrailerFromVehicle(cabVeh);
		}

		if(trailerVeh > 0) Truck_SendHome(trailerVeh);		// naczepa wraca na swoj parking

		TruckSpots[ts][tksUser] = 0;
	}

	Truck_ClearMarkers(playerid);

	TruckPlayer[playerid][tkpPhase] = 0;
	TruckPlayer[playerid][tkpCargo] = -1;
	TruckPlayer[playerid][tkpTrailer] = -1;
	TruckPlayer[playerid][tkpBay] = -1;
	TruckPlayer[playerid][tkpDest] = -1;
	TruckPlayer[playerid][tkpSmuggle] = 0;
	TruckPlayer[playerid][tkpDetachSince] = 0;

	if(!isnull(reason) && IsPlayerConnected(playerid)) SendClientMessage(playerid, COLOR_YELLOW, reason);
}

// Zwalnia ciagnik gracza (ciagnik wraca na parking, jesli nikogo w nim nie ma).
stock Truck_ReleaseCab(playerid, respawn) {
	new cab = TruckPlayer[playerid][tkpCab], veh;

	if(cab >= 0 && cab < MAX_TRUCK_SPOTS && TruckSpots[cab][tksUsed]) {
		veh = TruckSpots[cab][tksVehicle];

		if(TruckSpots[cab][tksUser] == playerid + 1) TruckSpots[cab][tksUser] = 0;

		if(respawn && veh > 0) Truck_SendHome(veh);		// wysadza kierowce i odsyla ciagnik na parking
	}

	TruckPlayer[playerid][tkpCab] = -1;
	TruckPlayer[playerid][tkpAbsentSince] = 0;
}

// Pelne sprzatanie po graczu (wyjscie z serwera, koniec sluzby).
stock Truck_Cleanup(playerid) {
	Truck_EndJob(playerid, "");
	Truck_ReleaseCab(playerid, 1);
	TruckPlayer[playerid][tkpDuty] = 0;
}

// ---------------------------------------------------------------------------
// Wyplata
// ---------------------------------------------------------------------------
stock Truck_CalcPay(cargo, routeM, hpPercent, elapsed, limit) {
	new Float:pay = float(routeM) / 1000.0 * float(TruckCargoRate[cargo]) * float(TRUCK_PAY_PERCENT) / 100.0;
	new dmg = 100, minPay = TRUCK_MIN_PAY * TRUCK_PAY_PERCENT / 100, result;

	if(elapsed <= limit) pay = pay * float(100 + TRUCK_BONUS_ONTIME) / 100.0;
	else if(elapsed * 100 > limit * TRUCK_LATE_FACTOR) pay = pay * float(100 - TRUCK_PENALTY_LATE) / 100.0;

	// uszkodzona naczepa = uszkodzony ladunek (ponizej 90% stanu wyplata maleje, minimum 50%)
	if(hpPercent < 90) {
		dmg = hpPercent * 100 / 90;

		if(dmg < 50) dmg = 50;
	}

	pay = pay * float(dmg) / 100.0;
	result = floatround(pay);

	if(result < minPay) result = minPay;
	return result;
}

// ---------------------------------------------------------------------------
// Zlecenie: wybor celu, doczepienie naczepy, dostawa
// ---------------------------------------------------------------------------
// Losuje punkt dostawy odpowiedniego typu, odlegly od stanowiska doczepiania o co najmniej TRUCK_MIN_ROUTE.
stock Truck_PickDest(cargo, Float:bx, Float:by) {
	new type, count, roll, farthest = -1, Float:farDist, Float:dist;

	if(TruckCargoLegal[cargo]) type = TRUCK_SPOT_LEGAL;
	else type = TRUCK_SPOT_CONTRA;

	for(new i = 0; i < MAX_TRUCK_SPOTS; i++) {
		if(!TruckSpots[i][tksUsed] || TruckSpots[i][tksType] != type) continue;

		dist = Truck_Dist2D(bx, by, TruckSpots[i][tksX], TruckSpots[i][tksY]);

		if(farthest == -1 || dist > farDist) {
			farthest = i;
			farDist = dist;
		}

		if(dist >= TRUCK_MIN_ROUTE) count++;
	}

	// zaden nie jest dostatecznie daleko - bierzemy najdalszy
	if(count == 0) return farthest;

	roll = random(count);

	for(new i = 0; i < MAX_TRUCK_SPOTS; i++) {
		if(!TruckSpots[i][tksUsed] || TruckSpots[i][tksType] != type) continue;

		if(Truck_Dist2D(bx, by, TruckSpots[i][tksX], TruckSpots[i][tksY]) < TRUCK_MIN_ROUTE) continue;

		if(roll == 0) return i;
		roll--;
	}
	return farthest;
}

// Gracz wjechal w checkpoint doczepiania: naczepa pojawia sie za ciagnikiem i doczepia sie.
stock Truck_DoAttach(playerid, now) {
	new cab = TruckPlayer[playerid][tkpCab], ts = TruckPlayer[playerid][tkpTrailer], bay = TruckPlayer[playerid][tkpBay], cargo = TruckPlayer[playerid][tkpCargo];
	new veh = TruckSpots[cab][tksVehicle], tveh = TruckSpots[ts][tksVehicle], dest, Float:x, Float:y, Float:z, Float:a, Float:rx, Float:ry, str[160];

	dest = Truck_PickDest(cargo, TruckSpots[bay][tksX], TruckSpots[bay][tksY]);

	if(dest == -1) {
		Truck_EndJob(playerid, "Truck: Brak punktow dostawy dla tego ladunku - zlecenie anulowane (zglos adminowi).");
		return 0;
	}

	GetVehiclePos(veh, x, y, z);
	GetVehicleZAngle(veh, a);

	// naczepa pojawia sie za ciagnikiem i doczepia sie do niego
	rx = x - 9.0 * floatsin(-a, degrees);
	ry = y - 9.0 * floatcos(-a, degrees);

	SetVehiclePos(tveh, rx, ry, z);
	SetVehicleZAngle(tveh, a);
	SetVehicleHealth(tveh, TRUCK_VEHICLE_HP);
	VehicleInfo[tveh][vEngineHp] = TRUCK_VEHICLE_HP;
	AttachTrailerToVehicle(tveh, veh);

	TruckPlayer[playerid][tkpDest] = dest;
	TruckPlayer[playerid][tkpPhase] = 2;
	TruckPlayer[playerid][tkpAttachedAt] = now;
	TruckPlayer[playerid][tkpDetachSince] = 0;
	TruckPlayer[playerid][tkpRouteM] = floatround(Truck_Dist2D(TruckSpots[bay][tksX], TruckSpots[bay][tksY], TruckSpots[dest][tksX], TruckSpots[dest][tksY]) * float(TRUCK_ROUTE_FACTOR) / 100.0);
	TruckPlayer[playerid][tkpLimit] = TRUCK_TIME_BASE + TruckPlayer[playerid][tkpRouteM] * TRUCK_TIME_PER_KM / 1000;

	if(!TruckCargoLegal[cargo] && random(100) < TruckCargoRisk[cargo]) TruckPlayer[playerid][tkpSmuggle] = 1;
	else TruckPlayer[playerid][tkpSmuggle] = 0;

	Truck_SetMarkers(playerid, TruckSpots[dest][tksX], TruckSpots[dest][tksY], TruckSpots[dest][tksZ]);

	format(str, sizeof(str), "Truck: Naczepa doczepiona (%s). Dostarcz ladunek do punktu oznaczonego na mapie. Trasa: ok. %.1f km, limit czasu: %d s.", TruckCargoName[cargo], float(TruckPlayer[playerid][tkpRouteM]) / 1000.0, TruckPlayer[playerid][tkpLimit]);
	SendClientMessage(playerid, COLOR_GREEN, str);

	if(!TruckCargoLegal[cargo]) {
		SendClientMessage(playerid, COLOR_LIGHTRED, "Uwaga: wozisz kontrabande! Jesli policja Cie wypatrzy, dostaniesz poszukiwanie.");
	}
	return 1;
}

// Dostawa na miejscu: wyplata, naczepa wraca na parking.
stock Truck_Complete(playerid, now) {
	new ts = TruckPlayer[playerid][tkpTrailer], cargo = TruckPlayer[playerid][tkpCargo], tveh = TruckSpots[ts][tksVehicle];
	new Float:hp, hpPercent, pay, elapsed = now - TruckPlayer[playerid][tkpAttachedAt], routeM = TruckPlayer[playerid][tkpRouteM], limit = TruckPlayer[playerid][tkpLimit], str[200], timing[24];

	GetVehicleHealth(tveh, hp);

	hpPercent = floatround(hp * 100.0 / TRUCK_VEHICLE_HP);
	if(hpPercent > 100) hpPercent = 100;
	if(hpPercent < 0) hpPercent = 0;

	pay = Truck_CalcPay(cargo, routeM, hpPercent, elapsed, limit);

	GivePlayerMoney(playerid, pay);
	ConsumingMoney[playerid] = 1;

	TruckPlayer[playerid][tkpRuns]++;
	TruckPlayer[playerid][tkpEarned] += pay;

	if(elapsed <= limit) format(timing, sizeof(timing), "w terminie");
	else format(timing, sizeof(timing), "po terminie");

	format(str, sizeof(str), "Truck: Dostarczono ladunek (%s). Zaplata: $%d (trasa %.1f km, %d s, %s, stan naczepy %d%%).", TruckCargoName[cargo], pay, float(routeM) / 1000.0, elapsed, timing, hpPercent);
	SendClientMessage(playerid, COLOR_GREEN, str);

	Truck_EndJob(playerid, "");

	SendClientMessage(playerid, COLOR_GRAD1, "Wybierz nastepny ladunek (/tir ladunek) albo zakoncz sluzbe (/tir koniec).");
}

// ---------------------------------------------------------------------------
// Petla (timer 250 ms)
// ---------------------------------------------------------------------------

// Kontrola wsiadania do ciagnikow stojacych na parkingu: tylko gracz na sluzbie z prawem jazdy.
stock Truck_CheckVehicle(playerid, now) {
	new veh = GetPlayerVehicleID(playerid), spot, user;

	if(veh == 0) return 0;

	spot = Truck_SpotByVehicle(veh, TRUCK_SPOT_CAB);

	if(spot == -1) return 0;

	if(GetPlayerVehicleSeat(playerid) != 0) {
		RemovePlayerFromVehicle(playerid);
		Truck_Notice(playerid, now, "Truck: Do ciagnika moze wsiasc tylko kierowca na sluzbie.");
		return 1;
	}

	if(!TruckPlayer[playerid][tkpDuty]) {
		RemovePlayerFromVehicle(playerid);
		Truck_Notice(playerid, now, "Truck: Ten ciagnik jest dla kierowcow na sluzbie. Zglos sie w bazie: /tir start.");
		return 1;
	}

	if(!Truck_HasLicense(playerid)) {
		RemovePlayerFromVehicle(playerid);
		Truck_Notice(playerid, now, "Truck: Nie masz uprawnien (prawa jazdy) do prowadzenia ciagnika.");
		return 1;
	}

	user = TruckSpots[spot][tksUser];

	if(user != 0 && user != playerid + 1) {
		RemovePlayerFromVehicle(playerid);
		Truck_Notice(playerid, now, "Truck: Ten ciagnik jest juz zajety przez innego kierowce.");
		return 1;
	}

	// gracz ma zlecenie w innym ciagniku
	if(TruckPlayer[playerid][tkpCab] != -1 && TruckPlayer[playerid][tkpCab] != spot) {
		if(TruckPlayer[playerid][tkpPhase] != 0) {
			RemovePlayerFromVehicle(playerid);
			Truck_Notice(playerid, now, "Truck: Masz zlecenie w innym ciagniku.");
			return 1;
		}

		// bez zlecenia moze zmienic ciagnik - stary zwalniamy
		TruckSpots[TruckPlayer[playerid][tkpCab]][tksUser] = 0;
	}

	TruckSpots[spot][tksUser] = playerid + 1;
	TruckPlayer[playerid][tkpCab] = spot;
	TruckPlayer[playerid][tkpAbsentSince] = 0;
	return 1;
}

stock Truck_Tick(playerid, now) {
	new cab = TruckPlayer[playerid][tkpCab], phase = TruckPlayer[playerid][tkpPhase], veh, inCab, ts, tveh, bay, dest, Float:px, Float:py, Float:pz, Float:remain;

	if(cab < 0 || cab >= MAX_TRUCK_SPOTS || !TruckSpots[cab][tksUsed]) return 0;

	veh = TruckSpots[cab][tksVehicle];
	inCab = (GetPlayerVehicleID(playerid) == veh);

	// gracz poza ciagnikiem zbyt dlugo
	if(!inCab) {
		if(TruckPlayer[playerid][tkpAbsentSince] == 0) {
			TruckPlayer[playerid][tkpAbsentSince] = now;
		} else if(now - TruckPlayer[playerid][tkpAbsentSince] >= TRUCK_MAX_ABSENT) {
			if(phase != 0) Truck_EndJob(playerid, "Truck: Zbyt dlugo byles poza ciagnikiem - zlecenie przepadlo.");
			else SendClientMessage(playerid, COLOR_YELLOW, "Truck: Oddales ciagnik - wroci na parking.");

			Truck_ReleaseCab(playerid, 1);
			return 0;
		}
		return 1;
	}

	TruckPlayer[playerid][tkpAbsentSince] = 0;
	Truck_Refuel(veh);

	if(phase == 1) {
		bay = TruckPlayer[playerid][tkpBay];

		if(bay >= 0 && IsPlayerInRangeOfPoint(playerid, TRUCK_BAY_RADIUS, TruckSpots[bay][tksX], TruckSpots[bay][tksY], TruckSpots[bay][tksZ])) {
			Truck_DoAttach(playerid, now);
		}
	} else if(phase == 2) {
		ts = TruckPlayer[playerid][tkpTrailer];
		dest = TruckPlayer[playerid][tkpDest];
		tveh = TruckSpots[ts][tksVehicle];

		// naczepa odczepiona: czas na ponowne doczepienie (pierwsze sekundy po doczepieniu pomijamy)
		if(now - TruckPlayer[playerid][tkpAttachedAt] >= 3) {
			if(GetVehicleTrailer(veh) != tveh) {
				if(TruckPlayer[playerid][tkpDetachSince] == 0) {
					TruckPlayer[playerid][tkpDetachSince] = now;
					SendClientMessage(playerid, COLOR_LIGHTRED, "Truck: Naczepa sie odczepila! Podjedz do niej i doczep ja ponownie, masz na to ograniczony czas.");
				} else if(now - TruckPlayer[playerid][tkpDetachSince] >= TRUCK_DETACH_TIME) {
					Truck_EndJob(playerid, "Truck: Nie doczepiles naczepy na czas - zlecenie nieudane.");
					return 0;
				}
				return 1;
			}

			TruckPlayer[playerid][tkpDetachSince] = 0;
		}

		GetPlayerPos(playerid, px, py, pz);

		// kontrabanda: policja moze wypatrzec ladunek mniej wiecej w jednej trzeciej trasy
		if(TruckPlayer[playerid][tkpSmuggle] == 1) {
			remain = Truck_Dist2D(px, py, TruckSpots[dest][tksX], TruckSpots[dest][tksY]);

			if(remain <= float(TruckPlayer[playerid][tkpRouteM]) * 0.65 / (float(TRUCK_ROUTE_FACTOR) / 100.0)) {
				TruckPlayer[playerid][tkpSmuggle] = 2;

				WantedPoints[playerid] += TruckCargoWanted[TruckPlayer[playerid][tkpCargo]];
				SetPlayerCriminal(playerid, 255, "Smuggling Contraband");

				SendClientMessage(playerid, COLOR_LIGHTRED, "Truck: Patrol wypatrzyl Twoj ladunek! Jestes poszukiwany - dostarcz towar, zanim Cie zlapia.");
			}
		}

		// na miejscu
		if(IsPlayerInRangeOfPoint(playerid, TRUCK_DEST_RADIUS, TruckSpots[dest][tksX], TruckSpots[dest][tksY], TruckSpots[dest][tksZ])) {
			Truck_Complete(playerid, now);
		}
	}
	return 1;
}

task TruckTimer[250]() {
	new now = gettime();

	for(new i = 0; i < MAX_PLAYERS; i++) {
		if(!IsPlayerConnected(i) || !gPlayerLogged[i]) {
			// po wyjsciu z serwera: sprzatanie ciagnika i naczepy
			if(TruckPlayer[i][tkpDuty] || TruckPlayer[i][tkpCab] != -1 || TruckPlayer[i][tkpTrailer] != -1) {
				Truck_Cleanup(i);
				Truck_ResetPlayer(i);
			}
			continue;
		}

		Truck_CheckVehicle(i, now);

		if(TruckPlayer[i][tkpDuty]) Truck_Tick(i, now);
	}
}

// ---------------------------------------------------------------------------
// Wczytanie z bazy
// ---------------------------------------------------------------------------
// Wywolaj w OnGameModeInit() zaraz PO InitVehicleData() (ciagniki i naczepy dostaja indeksy po pojazdach z bazy).
stock Truck_Load() {
	new row[128], count;

	for(new i = 0; i < MAX_TRUCK_SPOTS; i++) TruckSpots[i][tksUsed] = 0;
	for(new i = 0; i < MAX_PLAYERS; i++) Truck_ResetPlayer(i);

	// UWAGA: w petli po wynikach nie wolno wywolywac mysql_query() - nowe zapytanie zastepuje wynik.
	mysql_query("SELECT `ID`, `Type`, `Model`, `PosX`, `PosY`, `PosZ`, `PosA` FROM `TruckSpots`");
	mysql_store_result();

	if(mysql_result_stored()) {
		while(mysql_fetch_row(row, "|")) {
			if(count >= MAX_TRUCK_SPOTS) break;

			new id, type, model, Float:x, Float:y, Float:z, Float:a;

			sscanf(row, "p<|>iiiffff", id, type, model, x, y, z, a);

			if(type < 0 || type >= TRUCK_SPOT_TYPES) continue;

			TruckSpots[count][tksUsed] = 1;
			TruckSpots[count][tksSQL] = id;
			TruckSpots[count][tksType] = type;
			TruckSpots[count][tksModel] = model;
			TruckSpots[count][tksX] = x;
			TruckSpots[count][tksY] = y;
			TruckSpots[count][tksZ] = z;
			TruckSpots[count][tksA] = a;
			TruckSpots[count][tksVehicle] = 0;
			count++;
		}
	}

	mysql_free_result();

	// pojazdy i napisy tworzymy dopiero po zwolnieniu wyniku zapytania
	for(new i = 0; i < MAX_TRUCK_SPOTS; i++) {
		if(TruckSpots[i][tksUsed]) Truck_SpotCreate(i);
	}

	printf("[TIR] Wczytano punktow: %d.", count);
}

// ---------------------------------------------------------------------------
// Komendy gracza: /tir
// ---------------------------------------------------------------------------
stock Truck_Usage(playerid) {
	SendClientMessage(playerid, COLOR_GRAD1, "Uzycie: /tir [start | koniec | towary | ladunek nr | status | anuluj]");
	return 1;
}

stock Truck_CmdStart(playerid) {
	if(TruckPlayer[playerid][tkpDuty]) {
		SendClientMessage(playerid, COLOR_GREY, "Truck: Jestes juz na sluzbie. Wsiadz do ciagnika, a potem /tir ladunek [nr].");
		return 1;
	}

	if(!Truck_NearDepot(playerid)) {
		SendClientMessage(playerid, COLOR_GREY, "Truck: Zglos sie w bazie kierowcow.");
		return 1;
	}

	if(!Truck_HasLicense(playerid)) {
		SendClientMessage(playerid, COLOR_GREY, "Truck: Do tej pracy potrzebujesz prawa jazdy.");
		return 1;
	}

	TruckPlayer[playerid][tkpDuty] = 1;
	TruckPlayer[playerid][tkpRuns] = 0;
	TruckPlayer[playerid][tkpEarned] = 0;

	SendClientMessage(playerid, COLOR_GREEN, "Truck: Jestes na sluzbie. Wsiadz do wolnego ciagnika na parkingu, potem wybierz ladunek: /tir ladunek [nr] (lista: /tir towary).");
	return 1;
}

stock Truck_CmdEnd(playerid) {
	new runs = TruckPlayer[playerid][tkpRuns], earned = TruckPlayer[playerid][tkpEarned], str[144];

	if(!TruckPlayer[playerid][tkpDuty]) {
		SendClientMessage(playerid, COLOR_GREY, "Truck: Nie jestes na sluzbie.");
		return 1;
	}

	Truck_Cleanup(playerid);
	Truck_ResetPlayer(playerid);

	SendClientMessage(playerid, COLOR_YELLOW, "Truck: Konczysz sluzbe. Ciagnik wraca na parking.");

	if(runs > 0) {
		format(str, sizeof(str), "Truck: Podsumowanie sluzby: dostaw: %d, zarobek: $%d.", runs, earned);
		SendClientMessage(playerid, COLOR_WHITE, str);
	}
	return 1;
}

stock Truck_CmdCargos(playerid) {
	new list[1024], line[128], kind[16], risk[8];

	strcat(list, "Nr\tLadunek\tTyp\tStawka za km\tRyzyko\n");

	for(new c = 0; c < TRUCK_CARGOS; c++) {
		if(TruckCargoLegal[c]) {
			format(kind, sizeof(kind), "legalny");
			format(risk, sizeof(risk), "brak");
		} else {
			format(kind, sizeof(kind), "kontrabanda");
			format(risk, sizeof(risk), "%d%%", TruckCargoRisk[c]);
		}

		format(line, sizeof(line), "%d\t%s\t%s\t$%d\t%s\n", c + 1, TruckCargoName[c], kind, TruckCargoRate[c] * TRUCK_PAY_PERCENT / 100, risk);
		strcat(list, line);
	}

	osrp_ShowPlayerDialog(playerid, DIALOG_TRUCK_CARGO, DIALOG_STYLE_TABLIST_HEADERS, "Ladunki tirowca (wybierz: /tir ladunek [nr])", list, "Zamknij", "");
	return 1;
}

stock Truck_CmdCargo(playerid, const arg[]) {
	new cab = TruckPlayer[playerid][tkpCab], cargo = strval(arg) - 1, ts = -1, bay = -1, veh, destType, destCount, Float:px, Float:py, Float:pz, Float:best = 999999.0, Float:dist, str[160];

	if(!TruckPlayer[playerid][tkpDuty]) {
		SendClientMessage(playerid, COLOR_GREY, "Truck: Najpierw wejdz na sluzbe w bazie kierowcow: /tir start.");
		return 1;
	}

	if(TruckPlayer[playerid][tkpPhase] != 0) {
		SendClientMessage(playerid, COLOR_GREY, "Truck: Masz juz zlecenie. Anuluj je: /tir anuluj.");
		return 1;
	}

	if(isnull(arg) || cargo < 0 || cargo >= TRUCK_CARGOS) {
		SendClientMessage(playerid, COLOR_GRAD1, "Uzycie: /tir ladunek [nr]  (lista ladunkow: /tir towary)");
		return 1;
	}

	if(cab < 0 || !TruckSpots[cab][tksUsed]) {
		SendClientMessage(playerid, COLOR_GREY, "Truck: Najpierw wsiadz do ciagnika.");
		return 1;
	}

	veh = TruckSpots[cab][tksVehicle];

	if(GetPlayerVehicleID(playerid) != veh || GetPlayerVehicleSeat(playerid) != 0) {
		SendClientMessage(playerid, COLOR_GREY, "Truck: Musisz siedziec za kierownica swojego ciagnika.");
		return 1;
	}

	// wolna naczepa odpowiedniego modelu
	for(new i = 0; i < MAX_TRUCK_SPOTS; i++) {
		if(TruckSpots[i][tksUsed] && TruckSpots[i][tksType] == TRUCK_SPOT_TRAILER && TruckSpots[i][tksModel] == TruckCargoTrailer[cargo] && TruckSpots[i][tksUser] == 0 && TruckSpots[i][tksVehicle] > 0) {
			ts = i;
			break;
		}
	}

	if(ts == -1) {
		SendClientMessage(playerid, COLOR_GREY, "Truck: Brak wolnej naczepy do tego ladunku - sprobuj innego albo poczekaj.");
		return 1;
	}

	// najblizsze stanowisko doczepiania
	GetPlayerPos(playerid, px, py, pz);

	for(new i = 0; i < MAX_TRUCK_SPOTS; i++) {
		if(!TruckSpots[i][tksUsed] || TruckSpots[i][tksType] != TRUCK_SPOT_BAY) continue;

		dist = Truck_Dist2D(px, py, TruckSpots[i][tksX], TruckSpots[i][tksY]);

		if(dist < best) {
			best = dist;
			bay = i;
		}
	}

	if(bay == -1) {
		SendClientMessage(playerid, COLOR_GREY, "Truck: Administrator nie ustawil jeszcze stanowiska doczepiania naczep.");
		return 1;
	}

	// czy sa punkty dostawy dla tego ladunku
	if(TruckCargoLegal[cargo]) destType = TRUCK_SPOT_LEGAL;
	else destType = TRUCK_SPOT_CONTRA;

	for(new i = 0; i < MAX_TRUCK_SPOTS; i++) {
		if(TruckSpots[i][tksUsed] && TruckSpots[i][tksType] == destType) destCount++;
	}

	if(destCount == 0) {
		SendClientMessage(playerid, COLOR_GREY, "Truck: Administrator nie ustawil jeszcze punktow dostawy dla tego ladunku.");
		return 1;
	}

	TruckPlayer[playerid][tkpCargo] = cargo;
	TruckPlayer[playerid][tkpTrailer] = ts;
	TruckPlayer[playerid][tkpBay] = bay;
	TruckPlayer[playerid][tkpPhase] = 1;
	TruckPlayer[playerid][tkpDetachSince] = 0;
	TruckSpots[ts][tksUser] = playerid + 1;

	Truck_SetMarkers(playerid, TruckSpots[bay][tksX], TruckSpots[bay][tksY], TruckSpots[bay][tksZ]);

	format(str, sizeof(str), "Truck: Wybrales ladunek: %s. Podjedz ciagnikiem do checkpointu doczepiania naczepy (oznaczony na mapie).", TruckCargoName[cargo]);
	SendClientMessage(playerid, COLOR_GREEN, str);
	return 1;
}

stock Truck_CmdStatus(playerid) {
	new phase = TruckPlayer[playerid][tkpPhase], cargo = TruckPlayer[playerid][tkpCargo], dest = TruckPlayer[playerid][tkpDest], left, Float:px, Float:py, Float:pz, str[160];

	if(!TruckPlayer[playerid][tkpDuty]) {
		SendClientMessage(playerid, COLOR_GREY, "Truck: Nie jestes na sluzbie.");
		return 1;
	}

	format(str, sizeof(str), "Sluzba: dostaw: %d, zarobek: $%d.", TruckPlayer[playerid][tkpRuns], TruckPlayer[playerid][tkpEarned]);
	SendClientMessage(playerid, COLOR_YELLOW, str);

	if(phase == 0) {
		SendClientMessage(playerid, COLOR_WHITE, "Brak zlecenia. Wybierz ladunek: /tir ladunek [nr].");
	} else if(phase == 1) {
		format(str, sizeof(str), "Ladunek: %s - jedz do checkpointu doczepiania naczepy.", TruckCargoName[cargo]);
		SendClientMessage(playerid, COLOR_WHITE, str);
	} else {
		GetPlayerPos(playerid, px, py, pz);
		left = TruckPlayer[playerid][tkpLimit] - (gettime() - TruckPlayer[playerid][tkpAttachedAt]);

		format(str, sizeof(str), "Ladunek: %s | do celu: %.1f km | czas: %d s (limit %d s).", TruckCargoName[cargo], Truck_Dist2D(px, py, TruckSpots[dest][tksX], TruckSpots[dest][tksY]) / 1000.0, left, TruckPlayer[playerid][tkpLimit]);
		SendClientMessage(playerid, COLOR_WHITE, str);
	}
	return 1;
}

stock Truck_CmdCancel(playerid) {
	if(!TruckPlayer[playerid][tkpDuty] || TruckPlayer[playerid][tkpPhase] == 0) {
		SendClientMessage(playerid, COLOR_GREY, "Truck: Nie masz zadnego zlecenia.");
		return 1;
	}

	Truck_EndJob(playerid, "Truck: Zlecenie anulowane (bez wyplaty). Naczepa wraca na parking.");
	return 1;
}

CMD:tir(playerid, params[]) {
	new sub[16], arg[16], pos;

	if(!gPlayerLogged[playerid]) return 1;

	Truck_NextToken(params, sub, sizeof(sub), pos);
	Truck_NextToken(params, arg, sizeof(arg), pos);

	if(isnull(sub)) return Truck_Usage(playerid);

	if(!strcmp(sub, "start", true)) return Truck_CmdStart(playerid);
	if(!strcmp(sub, "koniec", true)) return Truck_CmdEnd(playerid);
	if(!strcmp(sub, "towary", true)) return Truck_CmdCargos(playerid);
	if(!strcmp(sub, "ladunek", true)) return Truck_CmdCargo(playerid, arg);
	if(!strcmp(sub, "status", true)) return Truck_CmdStatus(playerid);
	if(!strcmp(sub, "anuluj", true)) return Truck_CmdCancel(playerid);

	return Truck_Usage(playerid);
}

// ---------------------------------------------------------------------------
// Komenda administracyjna: /tirpunkt [dodaj typ [model] | usun id | najblizszy | lista [typ]]
// typy: 0 baza, 1 ciagnik, 2 naczepa (parking), 3 stanowisko doczepiania, 4 dostawa legalna, 5 dostawa kontrabandy
// ---------------------------------------------------------------------------
stock Truck_AdminUsage(playerid) {
	SendClientMessage(playerid, COLOR_GRAD1, "Uzycie: /tirpunkt [dodaj typ [model] | usun ID | najblizszy | lista [typ]]");
	SendClientMessage(playerid, COLOR_GRAD1, "Typy: 0 baza, 1 ciagnik (model 403/514/515), 2 naczepa (435/450/591/584), 3 stanowisko doczepiania, 4 dostawa legalna, 5 dostawa kontrabandy");
	SendClientMessage(playerid, COLOR_GRAD1, "Pojazdy (typ 1 i 2) pojawia sie tam, gdzie stoisz, i w tym kierunku, w ktorym patrzysz.");
	return 1;
}

CMD:tirpunkt(playerid, params[]) {
	new sub[16], tokA[16], tokB[16], pos, str[160];

	if(!Truck_IsAdmin(playerid)) return 1;

	Truck_NextToken(params, sub, sizeof(sub), pos);
	Truck_NextToken(params, tokA, sizeof(tokA), pos);
	Truck_NextToken(params, tokB, sizeof(tokB), pos);

	if(isnull(sub)) return Truck_AdminUsage(playerid);

	// ---- dodaj ----
	if(!strcmp(sub, "dodaj", true)) {
		new type, model, slot, newId, Float:x, Float:y, Float:z, Float:a;

		if(isnull(tokA) || tokA[0] < '0' || tokA[0] > '9') return Truck_AdminUsage(playerid);

		type = strval(tokA);

		if(type < 0 || type >= TRUCK_SPOT_TYPES) return Truck_AdminUsage(playerid);

		if(type == TRUCK_SPOT_CAB) {
			if(isnull(tokB)) model = 403;
			else model = strval(tokB);

			if(!Truck_IsCabModel(model)) {
				SendClientMessage(playerid, COLOR_GREY, "Truck: Model ciagnika: 403 (Linerunner), 514 (Tanker) lub 515 (Roadtrain).");
				return 1;
			}
		} else if(type == TRUCK_SPOT_TRAILER) {
			if(isnull(tokB)) model = 435;
			else model = strval(tokB);

			if(!Truck_IsTrailerModel(model)) {
				SendClientMessage(playerid, COLOR_GREY, "Truck: Model naczepy: 435, 450, 591 lub 584 (cysterna).");
				return 1;
			}
		}

		if(IsPlayerInAnyVehicle(playerid) || GetPlayerVirtualWorld(playerid) != 0 || GetPlayerInterior(playerid) != 0) {
			SendClientMessage(playerid, COLOR_GREY, "Truck: Stan na zewnatrz (swiat 0, interior 0), na nogach.");
			return 1;
		}

		slot = Truck_FindFreeSpot();

		if(slot == -1) {
			SendClientMessage(playerid, COLOR_GREY, "Truck: Osiagnieto maksymalna liczbe punktow (MAX_TRUCK_SPOTS).");
			return 1;
		}

		GetPlayerPos(playerid, x, y, z);
		GetPlayerFacingAngle(playerid, a);

		queryStr[0] = EOS;
		format(queryStr, sizeof(queryStr), "INSERT INTO `TruckSpots` (`Type`, `Model`, `PosX`, `PosY`, `PosZ`, `PosA`) VALUES ('%d', '%d', '%.4f', '%.4f', '%.4f', '%.2f')", type, model, x, y, z, a);
		mysql_query(queryStr);

		newId = mysql_insert_id();

		if(!newId) {
			SendClientMessage(playerid, COLOR_GREY, "Truck: Nie udalo sie zapisac punktu w bazie.");
			return 1;
		}

		TruckSpots[slot][tksUsed] = 1;
		TruckSpots[slot][tksSQL] = newId;
		TruckSpots[slot][tksType] = type;
		TruckSpots[slot][tksModel] = model;
		TruckSpots[slot][tksX] = x;
		TruckSpots[slot][tksY] = y;
		TruckSpots[slot][tksZ] = z;
		TruckSpots[slot][tksA] = a;

		Truck_SpotCreate(slot);

		// pojazd nie powstal (np. brak wolnego indeksu w systemie pojazdow) - wycofujemy punkt
		if((type == TRUCK_SPOT_CAB || type == TRUCK_SPOT_TRAILER) && TruckSpots[slot][tksVehicle] == 0) {
			queryStr[0] = EOS;
			format(queryStr, sizeof(queryStr), "DELETE FROM `TruckSpots` WHERE `ID` = '%d' LIMIT 1", newId);
			mysql_query(queryStr);

			TruckSpots[slot][tksUsed] = 0;

			SendClientMessage(playerid, COLOR_GREY, "Truck: Nie udalo sie utworzyc pojazdu - punkt nie zostal dodany (szczegoly w logu serwera: [TIR]).");
			return 1;
		}

		format(str, sizeof(str), "Truck: Dodano punkt ID %d (%s).", newId, TruckSpotName[type]);
		SendClientMessage(playerid, COLOR_GREEN, str);
		return 1;
	}

	// ---- usun ----
	if(!strcmp(sub, "usun", true)) {
		new spot;

		if(isnull(tokA)) return Truck_AdminUsage(playerid);

		spot = Truck_SpotBySQL(strval(tokA));

		if(spot == -1) {
			SendClientMessage(playerid, COLOR_GREY, "Truck: Nie ma punktu o takim ID (sprawdz /tirpunkt najblizszy lub lista).");
			return 1;
		}

		// gracze, ktorzy uzywaja tego punktu, tracza zlecenie
		for(new i = 0; i < MAX_PLAYERS; i++) {
			if(!IsPlayerConnected(i) || !TruckPlayer[i][tkpDuty]) continue;

			if(TruckPlayer[i][tkpCab] == spot) {
				Truck_EndJob(i, "Truck: Administrator usunal Twoj ciagnik - zlecenie przerwane.");
				TruckPlayer[i][tkpCab] = -1;
			} else if(TruckPlayer[i][tkpTrailer] == spot || TruckPlayer[i][tkpBay] == spot || TruckPlayer[i][tkpDest] == spot) {
				Truck_EndJob(i, "Truck: Administrator zmienil punkty tego zlecenia - zlecenie przerwane.");
			}
		}

		Truck_SpotDestroy(spot);

		queryStr[0] = EOS;
		format(queryStr, sizeof(queryStr), "DELETE FROM `TruckSpots` WHERE `ID` = '%d' LIMIT 1", TruckSpots[spot][tksSQL]);
		mysql_query(queryStr);

		TruckSpots[spot][tksUsed] = 0;

		SendClientMessage(playerid, COLOR_GREEN, "Truck: Usunieto punkt.");
		return 1;
	}

	// ---- najblizszy ----
	if(!strcmp(sub, "najblizszy", true)) {
		new best = -1, Float:bestDist = 25.0, Float:dist;

		for(new i = 0; i < MAX_TRUCK_SPOTS; i++) {
			if(!TruckSpots[i][tksUsed]) continue;

			dist = GetPlayerDistanceFromPoint(playerid, TruckSpots[i][tksX], TruckSpots[i][tksY], TruckSpots[i][tksZ]);

			if(dist < bestDist) {
				bestDist = dist;
				best = i;
			}
		}

		if(best == -1) {
			SendClientMessage(playerid, COLOR_GREY, "Truck: W promieniu 25 m nie ma zadnego punktu.");
			return 1;
		}

		format(str, sizeof(str), "Truck: Najblizszy punkt: ID %d, %s, model %d, %.1f m.", TruckSpots[best][tksSQL], TruckSpotName[TruckSpots[best][tksType]], TruckSpots[best][tksModel], bestDist);
		SendClientMessage(playerid, COLOR_YELLOW, str);
		return 1;
	}

	// ---- lista ----
	if(!strcmp(sub, "lista", true)) {
		new counts[TRUCK_SPOT_TYPES], filter = -1, shown;

		if(!isnull(tokA) && tokA[0] >= '0' && tokA[0] <= '9') filter = strval(tokA);

		for(new i = 0; i < MAX_TRUCK_SPOTS; i++) {
			if(TruckSpots[i][tksUsed]) counts[TruckSpots[i][tksType]]++;
		}

		format(str, sizeof(str), "Truck: Punktow: baza %d, ciagniki %d, naczepy %d, doczepianie %d, dostawy legalne %d, dostawy kontrabandy %d.", counts[0], counts[1], counts[2], counts[3], counts[4], counts[5]);
		SendClientMessage(playerid, COLOR_YELLOW, str);

		if(filter < 0 || filter >= TRUCK_SPOT_TYPES) {
			SendClientMessage(playerid, COLOR_GRAD1, "Szczegoly danego typu: /tirpunkt lista [typ 0-5]");
			return 1;
		}

		for(new i = 0; i < MAX_TRUCK_SPOTS; i++) {
			if(!TruckSpots[i][tksUsed] || TruckSpots[i][tksType] != filter) continue;

			if(shown >= 20) break;

			format(str, sizeof(str), "ID: %d | %s | model %d | %.0f m od Ciebie", TruckSpots[i][tksSQL], TruckSpotName[filter], TruckSpots[i][tksModel], GetPlayerDistanceFromPoint(playerid, TruckSpots[i][tksX], TruckSpots[i][tksY], TruckSpots[i][tksZ]));
			SendClientMessage(playerid, COLOR_WHITE, str);
			shown++;
		}
		return 1;
	}

	return Truck_AdminUsage(playerid);
}
