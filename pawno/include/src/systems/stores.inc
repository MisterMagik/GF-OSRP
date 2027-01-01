/*
	Project: GodFather
	File name: systems/sklep.inc
	Desc: Sklepy z kasjerem NPC. Kupione rzeczy trafiaja do ekwipunku (item.inc).

	Gracz: ENTER/F przy drzwiach (wejscie i wyjscie), /kup przy kasjerze
	Admin: /addsklep [typ], /sklepnpc (w srodku, tam gdzie ma stac kasjer), /usunsklep (przy wejsciu)

	Wymaga tabeli z sklepy.sql oraz Sklep_Load() w OnGameModeInit.
*/

#include <YSI_Coding\y_hooks>

#define SKLEP_ADMIN_LEVEL	1
#define MAX_SKLEPY			30
#define SKLEP_VW			20000		// VirtualWorld sklepu = SKLEP_VW + ID z bazy
#define SKLEP_MAX_QTY		50

#define DIALOG_SKLEP_LIST	450
#define DIALOG_SKLEP_QTY	451

enum eSklepTyp {
	stName[24],
	stSkin,			// skin kasjera
	stInt,
	Float:stX,		// punkt pojawienia sie w srodku (to tez wyjscie)
	Float:stY,
	Float:stZ
};

new const SklepTyp[][eSklepTyp] = {
	{"Sklep 24/7",	217, 6,  -27.3123, -29.2776, 1003.5573},	// 0
	{"Apteka",		70,  17, -25.8845, -185.8690, 1003.5469}	// 1
};

// { typ sklepu, nr przedmiotu z item.inc, cena za sztuke }
new const SklepOferta[][3] = {
	{0, 3, 15},		// Hamburger
	{0, 4, 30},		// Pizza
	{0, 5, 5},		// Woda
	{0, 6, 40},		// Bandaz
	{0, 9, 150},	// Kanister
	{1, 5, 8},		// Woda
	{1, 6, 30},		// Bandaz
	{1, 7, 200}		// Apteczka
};

enum eSklep {
	skSQL,			// 0 = wolny slot
	skTyp,
	Float:skX,
	Float:skY,
	Float:skZ,
	Float:skA,
	skEntInt,
	skEntVW,
	Float:skNpcX,	// 0.0, 0.0 = kasjer jeszcze nie ustawiony
	Float:skNpcY,
	Float:skNpcZ,
	Float:skNpcA,
	skActor,
	bool:skHasActor,
	STREAMER_TAG_PICKUP:skPickup,
	STREAMER_TAG_3D_TEXT_LABEL:skLabel,
	STREAMER_TAG_3D_TEXT_LABEL:skNpcLabel
};

new Sklep[MAX_SKLEPY][eSklep];
new SklepInside[MAX_PLAYERS];	// indeks sklepu + 1
new SklepItem[MAX_PLAYERS];		// indeks w SklepOferta

stock Sklep_Msg(playerid, const msg[]) {
	SendClientMessage(playerid, COLOR_GREY, msg);
	return 1;
}

stock Sklep_CreateActor(s) {
	if(Sklep[s][skNpcX] == 0.0 && Sklep[s][skNpcY] == 0.0) return;

	new t = Sklep[s][skTyp], vw = SKLEP_VW + Sklep[s][skSQL];

	Sklep[s][skActor] = CreateActor(SklepTyp[t][stSkin], Sklep[s][skNpcX], Sklep[s][skNpcY], Sklep[s][skNpcZ], Sklep[s][skNpcA]);
	SetActorVirtualWorld(Sklep[s][skActor], vw);
	Sklep[s][skHasActor] = true;

	Sklep[s][skNpcLabel] = CreateDynamic3DTextLabel("Kasjer\n{AAAAAA}/kup", COLOR_WHITE, Sklep[s][skNpcX], Sklep[s][skNpcY], Sklep[s][skNpcZ] + 1.1,
		8.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 0, vw, SklepTyp[t][stInt]);
}

stock Sklep_DestroyActor(s) {
	if(!Sklep[s][skHasActor]) return;

	DestroyActor(Sklep[s][skActor]);
	DestroyDynamic3DTextLabel(Sklep[s][skNpcLabel]);
	Sklep[s][skHasActor] = false;
}

stock Sklep_Create(s) {
	new str[96], t = Sklep[s][skTyp];

	format(str, sizeof(str), "%s\n{AAAAAA}ENTER / F", SklepTyp[t][stName]);

	Sklep[s][skPickup] = CreateDynamicPickup(1239, 1, Sklep[s][skX], Sklep[s][skY], Sklep[s][skZ], Sklep[s][skEntVW], Sklep[s][skEntInt]);
	Sklep[s][skLabel] = CreateDynamic3DTextLabel(str, COLOR_WHITE, Sklep[s][skX], Sklep[s][skY], Sklep[s][skZ] + 0.5, 12.0,
		INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 0, Sklep[s][skEntVW], Sklep[s][skEntInt]);

	Sklep_CreateActor(s);
}

stock Sklep_Load() {
	new row[192], n;

	mysql_query("SELECT `ID`, `Type`, `PosX`, `PosY`, `PosZ`, `PosA`, `EntInt`, `EntWorld`, `NpcX`, `NpcY`, `NpcZ`, `NpcA` FROM `Shops` ORDER BY `ID`");
	mysql_store_result();

	if(mysql_result_stored()) {
		while(n < MAX_SKLEPY && mysql_fetch_row(row, "|")) {
			sscanf(row, "p<|>iiffffiiffff", Sklep[n][skSQL], Sklep[n][skTyp], Sklep[n][skX], Sklep[n][skY], Sklep[n][skZ], Sklep[n][skA],
				Sklep[n][skEntInt], Sklep[n][skEntVW], Sklep[n][skNpcX], Sklep[n][skNpcY], Sklep[n][skNpcZ], Sklep[n][skNpcA]);
			if(Sklep[n][skTyp] < 0 || Sklep[n][skTyp] >= sizeof(SklepTyp)) Sklep[n][skTyp] = 0;
			n++;
		}
	}
	mysql_free_result();

	for(new s = 0; s < n; s++) Sklep_Create(s);
	printf("[SKLEPY] Wczytano sklepow: %d.", n);
}

// sklep, w ktorym gracz faktycznie jest; -1 = zaden
stock Sklep_Current(playerid) {
	new s = SklepInside[playerid] - 1;

	if(s < 0 || !Sklep[s][skSQL] || GetPlayerVirtualWorld(playerid) != SKLEP_VW + Sklep[s][skSQL]) return -1;
	return s;
}

stock Sklep_AtDoor(playerid) {
	for(new s = 0; s < MAX_SKLEPY; s++) {
		if(Sklep[s][skSQL] && IsPlayerInRangeOfPoint(playerid, 1.8, Sklep[s][skX], Sklep[s][skY], Sklep[s][skZ])
			&& GetPlayerInterior(playerid) == Sklep[s][skEntInt] && GetPlayerVirtualWorld(playerid) == Sklep[s][skEntVW]) return s;
	}
	return -1;
}

stock Sklep_Enter(playerid, s) {
	new t = Sklep[s][skTyp];

	SklepInside[playerid] = s + 1;
	SetPlayerVirtualWorld(playerid, SKLEP_VW + Sklep[s][skSQL]);
	SetPlayerInterior(playerid, SklepTyp[t][stInt]);
	SetPlayerPos(playerid, SklepTyp[t][stX], SklepTyp[t][stY], SklepTyp[t][stZ]);
}

stock Sklep_Exit(playerid) {
	new s = SklepInside[playerid] - 1;

	if(s < 0) return;

	SklepInside[playerid] = 0;
	SetPlayerVirtualWorld(playerid, Sklep[s][skEntVW]);
	SetPlayerInterior(playerid, Sklep[s][skEntInt]);
	SetPlayerPos(playerid, Sklep[s][skX], Sklep[s][skY], Sklep[s][skZ]);
	SetPlayerFacingAngle(playerid, Sklep[s][skA]);
}

stock bool:Sklep_AtCashier(playerid, s) {
	return s >= 0 && Sklep[s][skHasActor]
		&& IsPlayerInRangeOfPoint(playerid, 3.5, Sklep[s][skNpcX], Sklep[s][skNpcY], Sklep[s][skNpcZ]);
}

stock Sklep_ShowList(playerid, s) {
	new list[512], line[64];

	strcat(list, "Towar\tCena\n");

	for(new i = 0; i < sizeof(SklepOferta); i++) {
		if(SklepOferta[i][0] != Sklep[s][skTyp]) continue;

		format(line, sizeof(line), "%s\t$%d\n", ItemDefs[SklepOferta[i][1]][idName], SklepOferta[i][2]);
		strcat(list, line);
	}
	return osrp_ShowPlayerDialog(playerid, DIALOG_SKLEP_LIST, DIALOG_STYLE_TABLIST_HEADERS, SklepTyp[Sklep[s][skTyp]][stName], list, "Kup", "Zamknij");
}

hook OnDialogResponse(playerid, dialogid, response, listitem, inputtext[]) {
	if(dialogid != DIALOG_SKLEP_LIST && dialogid != DIALOG_SKLEP_QTY) return Y_HOOKS_CONTINUE_RETURN_1;
	if(PlayerInfo[playerid][pDialog] != dialogid || !response) return Y_HOOKS_BREAK_RETURN_1;

	new s = Sklep_Current(playerid);

	if(!Sklep_AtCashier(playerid, s)) {
		Sklep_Msg(playerid, "Sklep: Podejdz do kasjera.");
		return Y_HOOKS_BREAK_RETURN_1;
	}

	if(dialogid == DIALOG_SKLEP_LIST) {
		new n;

		for(new i = 0; i < sizeof(SklepOferta); i++) {
			if(SklepOferta[i][0] != Sklep[s][skTyp]) continue;
			if(n++ != listitem) continue;

			SklepItem[playerid] = i;
			osrp_ShowPlayerDialog(playerid, DIALOG_SKLEP_QTY, DIALOG_STYLE_INPUT, ItemDefs[SklepOferta[i][1]][idName], "Ile sztuk?", "Kup", "Anuluj");
			break;
		}
		return Y_HOOKS_BREAK_RETURN_1;
	}

	new i = SklepItem[playerid], qty = strval(inputtext), str[128];

	if(SklepOferta[i][0] != Sklep[s][skTyp] || !Item_CanAct(playerid)) return Y_HOOKS_BREAK_RETURN_1;

	if(qty < 1 || qty > SKLEP_MAX_QTY) {
		format(str, sizeof(str), "Sklep: Mozesz kupic od 1 do %d sztuk.", SKLEP_MAX_QTY);
		Sklep_Msg(playerid, str);
		return Y_HOOKS_BREAK_RETURN_1;
	}

	new price = SklepOferta[i][2] * qty, item = SklepOferta[i][1];

	if(GetPlayerMoney(playerid) < price) {
		Sklep_Msg(playerid, "Sklep: Nie stac Cie.");
		return Y_HOOKS_BREAK_RETURN_1;
	}

	// pieniadze pobieramy dopiero, gdy przedmiot zmiescil sie w ekwipunku
	if(!Item_Add(playerid, item, qty)) {
		Sklep_Msg(playerid, "Sklep: Nie udzwigniesz tego.");
		return Y_HOOKS_BREAK_RETURN_1;
	}
	GivePlayerMoney(playerid, -price);

	format(str, sizeof(str), "Sklep: Kupiles %s x%d za $%d.", ItemDefs[item][idName], qty, price);
	SendClientMessage(playerid, COLOR_GREEN, str);
	return Y_HOOKS_BREAK_RETURN_1;
}

hook OnPlayerKeyStateChange(playerid, newkeys, oldkeys) {
	if(!(newkeys & KEY_SECONDARY_ATTACK) || (oldkeys & KEY_SECONDARY_ATTACK)) return Y_HOOKS_CONTINUE_RETURN_1;
	if(!gPlayerLogged[playerid] || GetPlayerState(playerid) != PLAYER_STATE_ONFOOT) return Y_HOOKS_CONTINUE_RETURN_1;

	new s = Sklep_Current(playerid);

	if(s >= 0) {
		new t = Sklep[s][skTyp];

		if(IsPlayerInRangeOfPoint(playerid, 2.5, SklepTyp[t][stX], SklepTyp[t][stY], SklepTyp[t][stZ])) Sklep_Exit(playerid);
	}
	else {
		s = Sklep_AtDoor(playerid);
		if(s >= 0) Sklep_Enter(playerid, s);
	}
	return Y_HOOKS_CONTINUE_RETURN_1;
}

hook OnPlayerConnect(playerid) {
	SklepInside[playerid] = 0;
	return Y_HOOKS_CONTINUE_RETURN_1;
}

hook OnPlayerSpawn(playerid) {
	if(SklepInside[playerid]) {	// smierc albo /relog w sklepie
		SklepInside[playerid] = 0;
		SetPlayerVirtualWorld(playerid, 0);
		SetPlayerInterior(playerid, 0);
	}
	return Y_HOOKS_CONTINUE_RETURN_1;
}

CMD:kup(playerid, params[]) {
	new s = Sklep_Current(playerid);

	if(!gPlayerLogged[playerid]) return 1;
	if(!Sklep_AtCashier(playerid, s)) return Sklep_Msg(playerid, "Sklep: Podejdz do kasjera.");

	Sklep_ShowList(playerid, s);
	return 1;
}

CMD:addsklep(playerid, params[]) {
	new type, s, query[256];

	if(!gPlayerLogged[playerid] || PlayerInfo[playerid][pAdmin] < SKLEP_ADMIN_LEVEL) return 1;
	if(sscanf(params, "i", type) || type < 0 || type >= sizeof(SklepTyp)) return Sklep_Msg(playerid, "Uzycie: /addsklep [0 = 24/7, 1 = apteka]");

	while(s < MAX_SKLEPY && Sklep[s][skSQL]) s++;
	if(s == MAX_SKLEPY) return Sklep_Msg(playerid, "Sklep: Limit sklepow.");

	GetPlayerPos(playerid, Sklep[s][skX], Sklep[s][skY], Sklep[s][skZ]);
	GetPlayerFacingAngle(playerid, Sklep[s][skA]);
	Sklep[s][skEntInt] = GetPlayerInterior(playerid);
	Sklep[s][skEntVW] = GetPlayerVirtualWorld(playerid);

	format(query, sizeof(query), "INSERT INTO `Shops` (`Type`, `PosX`, `PosY`, `PosZ`, `PosA`, `EntInt`, `EntWorld`) VALUES ('%d', '%f', '%f', '%f', '%f', '%d', '%d')",
		type, Sklep[s][skX], Sklep[s][skY], Sklep[s][skZ], Sklep[s][skA], Sklep[s][skEntInt], Sklep[s][skEntVW]);
	mysql_query(query);

	Sklep[s][skSQL] = mysql_insert_id();
	if(!Sklep[s][skSQL]) return Sklep_Msg(playerid, "Sklep: Blad bazy danych.");

	Sklep[s][skTyp] = type;
	Sklep[s][skNpcX] = 0.0;
	Sklep[s][skNpcY] = 0.0;
	Sklep_Create(s);
	return Sklep_Msg(playerid, "Sklep: Dodano. Wejdz (ENTER), stan za lada i wpisz /sklepnpc.");
}

CMD:sklepnpc(playerid, params[]) {
	new s = Sklep_Current(playerid), query[192];

	if(!gPlayerLogged[playerid] || PlayerInfo[playerid][pAdmin] < SKLEP_ADMIN_LEVEL) return 1;
	if(s < 0) return Sklep_Msg(playerid, "Sklep: Musisz byc w srodku sklepu.");

	Sklep_DestroyActor(s);

	GetPlayerPos(playerid, Sklep[s][skNpcX], Sklep[s][skNpcY], Sklep[s][skNpcZ]);
	GetPlayerFacingAngle(playerid, Sklep[s][skNpcA]);

	format(query, sizeof(query), "UPDATE `Shops` SET `NpcX` = '%f', `NpcY` = '%f', `NpcZ` = '%f', `NpcA` = '%f' WHERE `ID` = '%d'",
		Sklep[s][skNpcX], Sklep[s][skNpcY], Sklep[s][skNpcZ], Sklep[s][skNpcA], Sklep[s][skSQL]);
	mysql_query(query);

	Sklep_CreateActor(s);
	return Sklep_Msg(playerid, "Sklep: Ustawiono kasjera. Odsun sie, zeby go zobaczyc.");
}

CMD:usunsklep(playerid, params[]) {
	new s = Sklep_AtDoor(playerid), query[96];

	if(!gPlayerLogged[playerid] || PlayerInfo[playerid][pAdmin] < SKLEP_ADMIN_LEVEL) return 1;
	if(s < 0) return Sklep_Msg(playerid, "Sklep: Stan przy wejsciu sklepu.");

	for(new p = 0; p < MAX_PLAYERS; p++) if(IsPlayerConnected(p) && SklepInside[p] == s + 1) Sklep_Exit(p);

	Sklep_DestroyActor(s);
	DestroyDynamicPickup(Sklep[s][skPickup]);
	DestroyDynamic3DTextLabel(Sklep[s][skLabel]);

	format(query, sizeof(query), "DELETE FROM `Shops` WHERE `ID` = '%d'", Sklep[s][skSQL]);
	mysql_query(query);
	Sklep[s][skSQL] = 0;

	return Sklep_Msg(playerid, "Sklep: Usunieto.");
}
