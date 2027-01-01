/*
	Project: Old School Role Play
	File name: atm.inc
	Desc: System bankowy: banki (zakladanie konta) + bankomaty (ATM).

	Zasada: z bankomatu moze korzystac tylko gracz POSIADAJACY KONTO BANKOWE.
	Konto zaklada sie w banku (/bank) - oplata ATM_ACCOUNT_FEE z gotowki.
	Przelewy mozna wykonac tylko na konto gracza, ktory tez ma konto.

	Wymaga tabel `bankaccount` i `atmlog` (patrz atm.sql, zgodne z osrp.sql).
	Gotowka: GetPlayerMoney / GivePlayerMoney.
	Saldo konta: PlayerInfo[playerid][pAccount] (kolumna `Bank` w `Characters`).

	Include w main.pwn: #include "src\systems\atm"  (juz masz ta linie)
	Komendy graczy: /bank (przy banku), /bankomat (przy bankomacie), /konto (gdziekolwiek)
	Komendy admina (poziom ATM_ADMIN_LVL): /atmdodaj, /atmusun, /atmedytuj, /atmprzenies,
		/bankdodaj, /bankusun, /bankprzenies
	Wymaga tabel `atm` i `bank` + wywolania InitAtmData() w OnGameModeInit.
*/

#include <YSI_Coding\y_hooks>

// ---------------------------------------------------------------------------
// Ustawienia
// ---------------------------------------------------------------------------
#define MAX_ATMS 64
#define MAX_BANKS 8
#define ATM_MODEL 2942 // model obiektu bankomatu
#define ATM_RANGE 2.0 // zasieg interakcji z bankomatem
#define BANK_RANGE 3.0 // zasieg interakcji z bankiem
#define ATM_LABEL_DISTANCE 8.0
#define ATM_ADMIN_LVL 3 // minimalny poziom admina do stawiania/usuwania bankomatow i bankow
#define ATM_REMOVE_RANGE 5.0 // w jakiej odleglosci /atmusun i /bankusun szukaja obiektu
#define ATM_PLACE_DISTANCE 1.0 // bankomat jest stawiany tyle metrow przed adminem
#define ATM_Z_OFFSET -0.3 // korekta wysokosci obiektu bankomatu wzgledem pozycji admina (dostosuj w grze)
#define ATM_ROT_OFFSET 180.0 // domyslny obrot wzgledem kierunku admina (dostosuj w grze)
#define BANK_Z_OFFSET -0.8 // korekta wysokosci pickupa banku wzgledem pozycji admina
#define ATM_ACCOUNT_FEE 100 // koszt zalozenia konta (z gotowki)
#define ATM_MAX_OPERATION 5000000 // maks. kwota jednej operacji
#define ATM_MAX_BALANCE 2000000000 // maks. stan konta / gotowki (ochrona przed overflow)
#define ATM_TRANSFER_FEE_PERCENT 0 // prowizja od przelewu w % (0 = brak)
#define ATM_COOLDOWN 1000 // ms miedzy operacjami (anty-spam)
#define ATM_HISTORY_ROWS 10

#define DIALOG_ATM_MENU 310
#define DIALOG_ATM_DEPOSIT 311
#define DIALOG_ATM_WITHDRAW 312
#define DIALOG_ATM_TRANSFER 313
#define DIALOG_ATM_HISTORY 314
#define DIALOG_BANK_OPEN 315
#define DIALOG_BANK_INFO 316

#define ATM_LOG_DEPOSIT 1
#define ATM_LOG_WITHDRAW 2
#define ATM_LOG_TRANSFER_OUT 3
#define ATM_LOG_TRANSFER_IN 4

// ---------------------------------------------------------------------------
// Dane
// ---------------------------------------------------------------------------
enum E_ATM_DATA {
	AtmDbId, // ID wiersza w tabeli `atm`
	Float:AtmX,
	Float:AtmY,
	Float:AtmZ,
	AtmObject,
	Text3D:AtmLabel
};

enum E_BANK_DATA {
	BankDbId, // ID wiersza w tabeli `bank`
	BankName[32],
	Float:BankX,
	Float:BankY,
	Float:BankZ,
	BankPickup,
	Text3D:BankLabel
};

static
	AtmData[MAX_ATMS][E_ATM_DATA],
	AtmCount,
	BankData[MAX_BANKS][E_BANK_DATA],
	BankCount,
	AtmLastUse[MAX_PLAYERS],
	// cache konta bankowego (ladowany leniwie przy pierwszym uzyciu):
	BankCachedPID[MAX_PLAYERS], // dla jakiej postaci (pID) cache jest wazny (-1 = brak)
	BankAccountNumber[MAX_PLAYERS], // 0 = brak konta
	PlayerEditAtm[MAX_PLAYERS]; // indeks edytowanego bankomatu + 1 (0 = gracz nic nie edytuje)

// ---------------------------------------------------------------------------
// API: tworzenie bankomatow i bankow (obiekty w swiecie, bez zapisu do bazy)
// ---------------------------------------------------------------------------
stock CreateATM(Float:x, Float:y, Float:z, Float:rz = 0.0, dbId = 0) {
	if(AtmCount >= MAX_ATMS) {
		return -1;
	}

	new id = AtmCount++;

	AtmData[id][AtmDbId] = dbId;
	AtmData[id][AtmX] = x;
	AtmData[id][AtmY] = y;
	AtmData[id][AtmZ] = z;
	AtmData[id][AtmObject] = CreateDynamicObject(ATM_MODEL, x, y, z, 0.0, 0.0, rz);
	AtmData[id][AtmLabel] = CreateDynamic3DTextLabel("{33AA33}[ Bankomat ]\n{FFFFFF}Uzyj {FFCC00}/bankomat", 0xFFFFFFFF, x, y, z + 0.9, ATM_LABEL_DISTANCE);
	return id;
}

stock CreateBank(const name[], Float:x, Float:y, Float:z, dbId = 0) {
	if(BankCount >= MAX_BANKS) {
		return -1;
	}

	new id = BankCount++;
	new label[96];

	BankData[id][BankDbId] = dbId;
	format(BankData[id][BankName], 32, "%s", name);
	BankData[id][BankX] = x;
	BankData[id][BankY] = y;
	BankData[id][BankZ] = z;
	BankData[id][BankPickup] = CreateDynamicPickup(1239, 1, x, y, z);

	format(label, sizeof(label), "{33AA33}[ %s ]\n{FFFFFF}Konto bankowe: {FFCC00}/bank", name);
	BankData[id][BankLabel] = CreateDynamic3DTextLabel(label, 0xFFFFFFFF, x, y, z + 0.6, ATM_LABEL_DISTANCE);
	return id;
}

// ---------------------------------------------------------------------------
// Zapis i odczyt bankomatow oraz bankow w bazie (tabele `atm` i `bank`)
// ---------------------------------------------------------------------------

// Wywolaj RAZ w OnGameModeInit (callbacks.inc), PO ConnectingMySQL(),
// obok InitGasStationData();
stock InitAtmData() {
	new row[160], posStr[64], name[32], Float:pos[3], Float:rot, dbId;

	printf("[BANK] laduje bankomaty i banki...");

	mysql_query("SELECT `ID`, `Pos`, `Rot` FROM `atm`");
	mysql_store_result();

	if(mysql_result_stored()) {
		while(mysql_fetch_row(row, "|")) {
			if(sscanf(row, "p<|>is[64]f", dbId, posStr, rot)) {
				continue;
			}

			if(sscanf(posStr, "p<,>fff", pos[0], pos[1], pos[2])) {
				continue;
			}

			CreateATM(pos[0], pos[1], pos[2], rot, dbId);
		}
	}

	mysql_free_result();

	mysql_query("SELECT `ID`, `Name`, `Pos` FROM `bank`");
	mysql_store_result();

	if(mysql_result_stored()) {
		while(mysql_fetch_row(row, "|")) {
			if(sscanf(row, "p<|>is[32]s[64]", dbId, name, posStr)) {
				continue;
			}

			if(sscanf(posStr, "p<,>fff", pos[0], pos[1], pos[2])) {
				continue;
			}

			CreateBank(name, pos[0], pos[1], pos[2], dbId);
		}
	}

	mysql_free_result();

	printf("[BANK] Wczytano %i bankomatow i %i bankow.", AtmCount, BankCount);
	return 1;
}

// Tworzy bankomat w swiecie i zapisuje go w bazie. Zwraca indeks lub -1.
static Atm_PlaceAndSave(Float:x, Float:y, Float:z, Float:rz) {
	if(AtmCount >= MAX_ATMS) {
		return -1;
	}

	new query[200];

	format(query, sizeof(query), "INSERT INTO `atm` (`Pos`, `Rot`) VALUES ('%.4f,%.4f,%.4f', '%.4f')", x, y, z, rz);
	mysql_query(query);

	return CreateATM(x, y, z, rz, mysql_insert_id());
}

static Bank_PlaceAndSave(const name[], Float:x, Float:y, Float:z) {
	if(BankCount >= MAX_BANKS) {
		return -1;
	}

	new query[256], escaped[72];

	mysql_real_escape_string(name, escaped);
	format(query, sizeof(query), "INSERT INTO `bank` (`Name`, `Pos`) VALUES ('%s', '%.4f,%.4f,%.4f')", escaped, x, y, z);
	mysql_query(query);

	return CreateBank(name, x, y, z, mysql_insert_id());
}

// Usuwa bankomat ze swiata i z bazy (ostatni z tablicy trafia na zwolnione miejsce).
static Atm_RemoveAndDelete(id) {
	new query[64];

	// indeksy w tablicy sie przesuwaja, wiec przerywamy wszystkie trwajace edycje
	foreach(new i : Player) {
		if(PlayerEditAtm[i] != 0) {
			CancelEdit(i);
			PlayerEditAtm[i] = 0;
		}
	}

	format(query, sizeof(query), "DELETE FROM `atm` WHERE `ID`='%d'", AtmData[id][AtmDbId]);
	mysql_query(query);

	DestroyDynamicObject(AtmData[id][AtmObject]);
	DestroyDynamic3DTextLabel(AtmData[id][AtmLabel]);

	new last = AtmCount - 1;

	if(id != last) {
		AtmData[id] = AtmData[last];
	}

	AtmCount--;
	return 1;
}

static Bank_RemoveAndDelete(id) {
	new query[64];

	format(query, sizeof(query), "DELETE FROM `bank` WHERE `ID`='%d'", BankData[id][BankDbId]);
	mysql_query(query);

	DestroyDynamicPickup(BankData[id][BankPickup]);
	DestroyDynamic3DTextLabel(BankData[id][BankLabel]);

	new last = BankCount - 1;

	if(id != last) {
		BankData[id] = BankData[last];
	}

	BankCount--;
	return 1;
}

// Najblizszy bankomat / bank w zadanym promieniu (-1 = brak).
static Atm_GetClosest(playerid, Float:range) {
	new closest = -1, Float:best = range * range, Float:px, Float:py, Float:pz;

	GetPlayerPos(playerid, px, py, pz);

	for(new i = 0; i < AtmCount; i++) {
		new Float:dist = Distance(px, py, pz, AtmData[i][AtmX], AtmData[i][AtmY], AtmData[i][AtmZ]);

		if(dist < best) {
			best = dist;
			closest = i;
		}
	}
	return closest;
}

static Bank_GetClosest(playerid, Float:range) {
	new closest = -1, Float:best = range * range, Float:px, Float:py, Float:pz;

	GetPlayerPos(playerid, px, py, pz);

	for(new i = 0; i < BankCount; i++) {
		new Float:dist = Distance(px, py, pz, BankData[i][BankX], BankData[i][BankY], BankData[i][BankZ]);

		if(dist < best) {
			best = dist;
			closest = i;
		}
	}
	return closest;
}

// ---------------------------------------------------------------------------
// Przenoszenie bankomatow i bankow (zmiana pozycji + zapis w bazie)
// ---------------------------------------------------------------------------
static Atm_Relocate(id, Float:x, Float:y, Float:z, Float:rz) {
	new query[200];

	AtmData[id][AtmX] = x;
	AtmData[id][AtmY] = y;
	AtmData[id][AtmZ] = z;

	SetDynamicObjectPos(AtmData[id][AtmObject], x, y, z);
	SetDynamicObjectRot(AtmData[id][AtmObject], 0.0, 0.0, rz);

	DestroyDynamic3DTextLabel(AtmData[id][AtmLabel]);
	AtmData[id][AtmLabel] = CreateDynamic3DTextLabel("{33AA33}[ Bankomat ]\n{FFFFFF}Uzyj {FFCC00}/bankomat", 0xFFFFFFFF, x, y, z + 0.9, ATM_LABEL_DISTANCE);

	format(query, sizeof(query), "UPDATE `atm` SET `Pos`='%.4f,%.4f,%.4f', `Rot`='%.4f' WHERE `ID`='%d'", x, y, z, rz, AtmData[id][AtmDbId]);
	mysql_query(query);
	return 1;
}

static Bank_Relocate(id, Float:x, Float:y, Float:z) {
	new query[200], label[96];

	BankData[id][BankX] = x;
	BankData[id][BankY] = y;
	BankData[id][BankZ] = z;

	DestroyDynamicPickup(BankData[id][BankPickup]);
	DestroyDynamic3DTextLabel(BankData[id][BankLabel]);

	BankData[id][BankPickup] = CreateDynamicPickup(1239, 1, x, y, z);

	format(label, sizeof(label), "{33AA33}[ %s ]\n{FFFFFF}Konto bankowe: {FFCC00}/bank", BankData[id][BankName]);
	BankData[id][BankLabel] = CreateDynamic3DTextLabel(label, 0xFFFFFFFF, x, y, z + 0.6, ATM_LABEL_DISTANCE);

	format(query, sizeof(query), "UPDATE `bank` SET `Pos`='%.4f,%.4f,%.4f' WHERE `ID`='%d'", x, y, z, BankData[id][BankDbId]);
	mysql_query(query);
	return 1;
}

// ---------------------------------------------------------------------------
// Konto bankowe
// ---------------------------------------------------------------------------

// Numer konta gracza (0 = brak). Dane laduja sie z bazy raz na postac.
stock GetPlayerBankAccount(playerid) {
	if(!IsPlayerConnected(playerid) || !gPlayerLogged[playerid]) {
		return 0;
	}

	new pid = PlayerInfo[playerid][pID];

	if(BankCachedPID[playerid] == pid) {
		return BankAccountNumber[playerid];
	}

	new query[128], row[32];

	format(query, sizeof(query), "SELECT `Number` FROM `bankaccount` WHERE `CharID`='%d' LIMIT 1", pid);
	mysql_query(query);
	mysql_store_result();

	BankAccountNumber[playerid] = 0;

	if(mysql_result_stored() && mysql_num_rows() > 0) {
		if(mysql_fetch_row(row, "|")) {
			BankAccountNumber[playerid] = strval(row);
		}
	}

	mysql_free_result();

	BankCachedPID[playerid] = pid;
	return BankAccountNumber[playerid];
}

stock bool:HasPlayerBankAccount(playerid) {
	return GetPlayerBankAccount(playerid) != 0;
}

static Atm_AccountNumberTaken(number) {
	new query[96], taken;

	format(query, sizeof(query), "SELECT `ID` FROM `bankaccount` WHERE `Number`='%d' LIMIT 1", number);
	mysql_query(query);
	mysql_store_result();

	if(mysql_result_stored() && mysql_num_rows() > 0) {
		taken = 1;
	}

	mysql_free_result();
	return taken;
}

static Atm_CreateAccount(playerid) {
	if(HasPlayerBankAccount(playerid)) {
		return SendClientMessage(playerid, COLOR_LIGHTRED, "Posiadasz juz konto bankowe.");
	}

	if(GetPlayerMoney(playerid) < ATM_ACCOUNT_FEE) {
		new string[96];

		format(string, sizeof(string), "Zalozenie konta kosztuje $%d (z gotowki). Nie masz tyle przy sobie.", ATM_ACCOUNT_FEE);
		return SendClientMessage(playerid, COLOR_LIGHTRED, string);
	}

	// Losowy, unikalny 8-cyfrowy numer konta.
	new number, tries;

	do {
		number = 10000000 + random(90000000);
		tries++;
	} while(Atm_AccountNumberTaken(number) && tries < 20);

	if(Atm_AccountNumberTaken(number)) {
		return SendClientMessage(playerid, COLOR_LIGHTRED, "Nie udalo sie wygenerowac numeru konta. Sprobuj ponownie.");
	}

	new query[160];

	format(query, sizeof(query), "INSERT INTO `bankaccount` (`CharID`, `Number`) VALUES ('%d', '%d')", PlayerInfo[playerid][pID], number);
	mysql_query(query);

	GivePlayerMoney(playerid, -ATM_ACCOUNT_FEE);

	BankAccountNumber[playerid] = number;
	BankCachedPID[playerid] = PlayerInfo[playerid][pID];

	SavePlayerData(playerid);

	new string[128];

	format(string, sizeof(string), "Zalozyles konto bankowe. Numer Twojego konta: {FFCC00}%d{33AA33}. Mozesz korzystac z bankomatow.", number);
	return SendClientMessage(playerid, COLOR_GREEN, string);
}

// ---------------------------------------------------------------------------
// Funkcje pomocnicze
// ---------------------------------------------------------------------------
static Atm_GetNearest(playerid) {
	for(new i = 0; i < AtmCount; i++) {
		if(IsPlayerInRangeOfPoint(playerid, ATM_RANGE, AtmData[i][AtmX], AtmData[i][AtmY], AtmData[i][AtmZ])) {
			return i;
		}
	}
	return -1;
}

static Atm_GetNearestBank(playerid) {
	for(new i = 0; i < BankCount; i++) {
		if(IsPlayerInRangeOfPoint(playerid, BANK_RANGE, BankData[i][BankX], BankData[i][BankY], BankData[i][BankZ])) {
			return i;
		}
	}
	return -1;
}

// Sprawdza, czy gracz moze nadal korzystac z bankomatu (uzywane w kazdej odpowiedzi dialogu).
static bool:Atm_CanUse(playerid) {
	if(!gPlayerLogged[playerid] || GetPlayerState(playerid) != PLAYER_STATE_ONFOOT) {
		return false;
	}

	if(Atm_GetNearest(playerid) == -1) {
		SendClientMessage(playerid, COLOR_LIGHTRED, "Oddaliles sie od bankomatu.");
		return false;
	}

	if(!HasPlayerBankAccount(playerid)) {
		SendClientMessage(playerid, COLOR_LIGHTRED, "Nie posiadasz konta bankowego. Zaloz je w banku (/bank).");
		return false;
	}

	return true;
}

static bool:Atm_Cooldown(playerid) {
	new tick = GetTickCount();

	if(tick - AtmLastUse[playerid] < ATM_COOLDOWN) {
		return true;
	}

	AtmLastUse[playerid] = tick;
	return false;
}

static bool:Atm_IsNumber(const str[]) {
	new len = strlen(str);

	if(len < 1 || len > 9) {
		return false;
	}

	for(new i = 0; i < len; i++) {
		if(str[i] < '0' || str[i] > '9') {
			return false;
		}
	}
	return true;
}

// 1234567 -> "1 234 567"
static Atm_FormatMoney(amount, dest[], size = sizeof(dest)) {
	new raw[16], out[24], j;

	format(raw, sizeof(raw), "%d", (amount < 0) ? -amount : amount);

	new len = strlen(raw);

	for(new i = 0; i < len; i++) {
		if(i > 0 && (len - i) % 3 == 0) {
			out[j++] = ' ';
		}
		out[j++] = raw[i];
	}
	out[j] = EOS;

	format(dest, size, "%s%s", (amount < 0) ? ("-") : (""), out);
	return 1;
}

static Atm_Log(playerid, type, amount, balance, const target[] = "") {
	new query[256];

	format(query, sizeof(query),
		"INSERT INTO `atmlog` (`CharID`, `Type`, `Amount`, `Balance`, `Target`) VALUES ('%d', '%d', '%d', '%d', '%s')",
		PlayerInfo[playerid][pID], type, amount, balance, target);
	mysql_query(query);
	return 1;
}

static Atm_Action(playerid, const text[]) {
	new string[128], senderName[MAX_PLAYER_NAME];

	GetPlayerName(playerid, senderName, sizeof(senderName));
	format(string, sizeof(string), "* %s %s", senderName, text);
	ProxDetector(10.0, playerid, string, COLOR_PURPLE, COLOR_PURPLE, COLOR_PURPLE, COLOR_PURPLE, COLOR_PURPLE);
	return 1;
}

static Atm_ShowMenu(playerid) {
	new money[24], content[256], title[48];

	Atm_FormatMoney(PlayerInfo[playerid][pAccount], money);

	format(title, sizeof(title), "Bankomat - konto %d", GetPlayerBankAccount(playerid));
	format(content, sizeof(content),
		"{FFFFFF}Stan konta\t{33AA33}$%s\n{FFFFFF}Wyplata gotowki\n{FFFFFF}Wplata gotowki\n{FFFFFF}Przelew na konto gracza\n{FFFFFF}Historia operacji",
		money);

	return ShowPlayerDialog(playerid, DIALOG_ATM_MENU, DIALOG_STYLE_LIST, title, content, "Wybierz", "Zamknij");
}

static Atm_ShowHistory(playerid) {
	new query[256], row[128], content[1024], line[128];
	new type, amount, balance, target[MAX_PLAYER_NAME], date[24];
	new count;

	format(query, sizeof(query),
		"SELECT `Type`, `Amount`, `Balance`, `Target`, DATE_FORMAT(`Date`, '%%d.%%m %%H:%%i') FROM `atmlog` WHERE `CharID`='%d' ORDER BY `ID` DESC LIMIT %d",
		PlayerInfo[playerid][pID], ATM_HISTORY_ROWS);
	mysql_query(query);
	mysql_store_result();

	if(mysql_result_stored()) {
		while(mysql_fetch_row(row, "|")) {
			target[0] = EOS;

			if(sscanf(row, "p<|>iiis[24]s[24]", type, amount, balance, target, date)) {
				continue;
			}

			new amountStr[24], balanceStr[24];

			Atm_FormatMoney(amount, amountStr);
			Atm_FormatMoney(balance, balanceStr);

			switch(type) {
				case ATM_LOG_DEPOSIT: format(line, sizeof(line), "{AAAAAA}%s {33AA33}+$%s {FFFFFF}wplata (saldo: $%s)\n", date, amountStr, balanceStr);
				case ATM_LOG_WITHDRAW: format(line, sizeof(line), "{AAAAAA}%s {FF6347}-$%s {FFFFFF}wyplata (saldo: $%s)\n", date, amountStr, balanceStr);
				case ATM_LOG_TRANSFER_OUT: format(line, sizeof(line), "{AAAAAA}%s {FF6347}-$%s {FFFFFF}przelew do %s (saldo: $%s)\n", date, amountStr, target, balanceStr);
				case ATM_LOG_TRANSFER_IN: format(line, sizeof(line), "{AAAAAA}%s {33AA33}+$%s {FFFFFF}przelew od %s (saldo: $%s)\n", date, amountStr, target, balanceStr);
				default: continue;
			}

			strcat(content, line, sizeof(content));
			count++;
		}
	}

	mysql_free_result();

	if(count == 0) {
		strcat(content, "{AAAAAA}Brak operacji na koncie.", sizeof(content));
	}

	return ShowPlayerDialog(playerid, DIALOG_ATM_HISTORY, DIALOG_STYLE_MSGBOX, "Historia operacji", content, "Wstecz", "Zamknij");
}

// ---------------------------------------------------------------------------
// Operacje na pieniadzach
// ---------------------------------------------------------------------------
static Atm_Withdraw(playerid, amount) {
	if(amount < 1 || amount > ATM_MAX_OPERATION) {
		return SendClientMessage(playerid, COLOR_LIGHTRED, "Niepoprawna kwota.");
	}

	if(amount > PlayerInfo[playerid][pAccount]) {
		return SendClientMessage(playerid, COLOR_LIGHTRED, "Nie masz tyle srodkow na koncie.");
	}

	if(GetPlayerMoney(playerid) + amount > ATM_MAX_BALANCE) {
		return SendClientMessage(playerid, COLOR_LIGHTRED, "Nie uniesiesz tyle gotowki.");
	}

	PlayerInfo[playerid][pAccount] -= amount;
	GivePlayerMoney(playerid, amount);
	SavePlayerData(playerid);
	Atm_Log(playerid, ATM_LOG_WITHDRAW, amount, PlayerInfo[playerid][pAccount]);
	Atm_Action(playerid, "wyplaca gotowke z bankomatu.");

	new string[96], money[24];

	Atm_FormatMoney(amount, money);
	format(string, sizeof(string), "Wyplaciles $%s z konta.", money);
	return SendClientMessage(playerid, COLOR_GREEN, string);
}

static Atm_Deposit(playerid, amount) {
	if(amount < 1 || amount > ATM_MAX_OPERATION) {
		return SendClientMessage(playerid, COLOR_LIGHTRED, "Niepoprawna kwota.");
	}

	if(amount > GetPlayerMoney(playerid)) {
		return SendClientMessage(playerid, COLOR_LIGHTRED, "Nie masz przy sobie tyle gotowki.");
	}

	if(PlayerInfo[playerid][pAccount] + amount > ATM_MAX_BALANCE) {
		return SendClientMessage(playerid, COLOR_LIGHTRED, "Na koncie nie zmiesci sie taka kwota.");
	}

	GivePlayerMoney(playerid, -amount);
	PlayerInfo[playerid][pAccount] += amount;
	SavePlayerData(playerid);
	Atm_Log(playerid, ATM_LOG_DEPOSIT, amount, PlayerInfo[playerid][pAccount]);
	Atm_Action(playerid, "wplaca gotowke do bankomatu.");

	new string[96], money[24];

	Atm_FormatMoney(amount, money);
	format(string, sizeof(string), "Wplaciles $%s na konto.", money);
	return SendClientMessage(playerid, COLOR_GREEN, string);
}

static Atm_Transfer(playerid, targetid, amount) {
	if(targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid) || !gPlayerLogged[targetid]) {
		return SendClientMessage(playerid, COLOR_LIGHTRED, "Nie znaleziono takiego gracza online.");
	}

	if(targetid == playerid) {
		return SendClientMessage(playerid, COLOR_LIGHTRED, "Nie mozesz zrobic przelewu samemu sobie.");
	}

	if(!HasPlayerBankAccount(targetid)) {
		return SendClientMessage(playerid, COLOR_LIGHTRED, "Ten gracz nie posiada konta bankowego.");
	}

	if(amount < 1 || amount > ATM_MAX_OPERATION) {
		return SendClientMessage(playerid, COLOR_LIGHTRED, "Niepoprawna kwota.");
	}

	new fee = (amount * ATM_TRANSFER_FEE_PERCENT) / 100;
	new total = amount + fee;

	if(total > PlayerInfo[playerid][pAccount]) {
		return SendClientMessage(playerid, COLOR_LIGHTRED, "Nie masz tyle srodkow na koncie (wliczajac prowizje).");
	}

	if(PlayerInfo[targetid][pAccount] + amount > ATM_MAX_BALANCE) {
		return SendClientMessage(playerid, COLOR_LIGHTRED, "Konto odbiorcy nie moze przyjac takiej kwoty.");
	}

	new senderName[MAX_PLAYER_NAME], tName[MAX_PLAYER_NAME];

	GetPlayerName(playerid, senderName, sizeof(senderName));
	GetPlayerName(targetid, tName, sizeof(tName));

	PlayerInfo[playerid][pAccount] -= total;
	PlayerInfo[targetid][pAccount] += amount;

	SavePlayerData(playerid);
	SavePlayerData(targetid);

	Atm_Log(playerid, ATM_LOG_TRANSFER_OUT, total, PlayerInfo[playerid][pAccount], tName);
	Atm_Log(targetid, ATM_LOG_TRANSFER_IN, amount, PlayerInfo[targetid][pAccount], senderName);

	new string[128], money[24];

	Atm_FormatMoney(amount, money);
	format(string, sizeof(string), "Przelales $%s na konto gracza %s.", money, tName);
	SendClientMessage(playerid, COLOR_GREEN, string);

	format(string, sizeof(string), "Otrzymales przelew $%s od gracza %s.", money, senderName);
	SendClientMessage(targetid, COLOR_GREEN, string);
	return 1;
}

// ---------------------------------------------------------------------------
// Hooki
// ---------------------------------------------------------------------------
hook OnPlayerConnect(playerid) {
	AtmLastUse[playerid] = 0;
	PlayerEditAtm[playerid] = 0;
	BankCachedPID[playerid] = -1;
	BankAccountNumber[playerid] = 0;
	return Y_HOOKS_CONTINUE_RETURN_1;
}

hook OnPlayerDisconnect(playerid, reason) {
	PlayerEditAtm[playerid] = 0;
	BankCachedPID[playerid] = -1;
	BankAccountNumber[playerid] = 0;
	return Y_HOOKS_CONTINUE_RETURN_1;
}

// Edytor obiektow (/atmedytuj): zapis po kliknieciu dyskietki, ESC anuluje.
hook OnPlayerEditDynamicObject(playerid, STREAMER_TAG_OBJECT:objectid, response, Float:x, Float:y, Float:z, Float:rx, Float:ry, Float:rz) {
	 if(Dom_OnEdit(playerid, objectid, response, x, y, z, rx, ry, rz)) {
		return Y_HOOKS_CONTINUE_RETURN_1;
	}
	new idx = PlayerEditAtm[playerid] - 1;

	if(idx < 0) {
		return Y_HOOKS_CONTINUE_RETURN_1;
	}

	if(idx >= AtmCount || _:objectid != AtmData[idx][AtmObject]) {
		PlayerEditAtm[playerid] = 0;
		return Y_HOOKS_CONTINUE_RETURN_1;
	}

	switch(response) {
		case EDIT_RESPONSE_FINAL: {
			PlayerEditAtm[playerid] = 0;

			if(PlayerInfo[playerid][pAdmin] < ATM_ADMIN_LVL) {
				// utrata uprawnien w trakcie edycji: wracamy do starej pozycji
				SetDynamicObjectPos(AtmData[idx][AtmObject], AtmData[idx][AtmX], AtmData[idx][AtmY], AtmData[idx][AtmZ]);
				return Y_HOOKS_CONTINUE_RETURN_1;
			}

			// zapisujemy tylko obrot wokol osi Z (bankomat ma stac prosto)
			Atm_Relocate(idx, x, y, z, rz);

			new string[80];

			format(string, sizeof(string), "Zapisano nowa pozycje bankomatu (ID bazy: %d).", AtmData[idx][AtmDbId]);
			SendClientMessage(playerid, COLOR_GREEN, string);
		}

		case EDIT_RESPONSE_CANCEL: {
			PlayerEditAtm[playerid] = 0;

			// przywracamy stara pozycje i obrot
			new Float:oldRot, query[64];

			format(query, sizeof(query), "SELECT `Rot` FROM `atm` WHERE `ID`='%d'", AtmData[idx][AtmDbId]);
			mysql_query(query);
			mysql_store_result();

			if(mysql_result_stored() && mysql_num_rows() > 0) {
				new row[24];

				if(mysql_fetch_row(row, "|")) {
					oldRot = floatstr(row);
				}
			}

			mysql_free_result();

			SetDynamicObjectPos(AtmData[idx][AtmObject], AtmData[idx][AtmX], AtmData[idx][AtmY], AtmData[idx][AtmZ]);
			SetDynamicObjectRot(AtmData[idx][AtmObject], 0.0, 0.0, oldRot);

			SendClientMessage(playerid, COLOR_GRAD2, "Anulowano edycje bankomatu.");
		}
	}

	return Y_HOOKS_CONTINUE_RETURN_1;
}

hook OnDialogResponse(playerid, dialogid, response, listitem, inputtext[]) {
	switch(dialogid) {
		case DIALOG_BANK_OPEN: {
			if(!response || !gPlayerLogged[playerid]) {
				return Y_HOOKS_BREAK_RETURN_1;
			}

			if(Atm_GetNearestBank(playerid) == -1) {
				SendClientMessage(playerid, COLOR_LIGHTRED, "Oddaliles sie od banku.");
				return Y_HOOKS_BREAK_RETURN_1;
			}

			if(Atm_Cooldown(playerid)) {
				return Y_HOOKS_BREAK_RETURN_1;
			}

			Atm_CreateAccount(playerid);
			return Y_HOOKS_BREAK_RETURN_1;
		}

		case DIALOG_ATM_MENU: {
			if(!response) {
				return Y_HOOKS_BREAK_RETURN_1;
			}

			if(!Atm_CanUse(playerid)) {
				return Y_HOOKS_BREAK_RETURN_1;
			}

			switch(listitem) {
				case 0: Atm_ShowMenu(playerid); // odswiez stan konta
				case 1: ShowPlayerDialog(playerid, DIALOG_ATM_WITHDRAW, DIALOG_STYLE_INPUT, "Wyplata", "Podaj kwote do wyplaty:", "Wyplac", "Wstecz");
				case 2: ShowPlayerDialog(playerid, DIALOG_ATM_DEPOSIT, DIALOG_STYLE_INPUT, "Wplata", "Podaj kwote do wplaty:", "Wplac", "Wstecz");
				case 3: ShowPlayerDialog(playerid, DIALOG_ATM_TRANSFER, DIALOG_STYLE_INPUT, "Przelew", "Podaj: {FFCC00}ID/nick kwota\n{AAAAAA}np. 12 5000\n{AAAAAA}Odbiorca musi miec konto bankowe.", "Wyslij", "Wstecz");
				case 4: Atm_ShowHistory(playerid);
			}
			return Y_HOOKS_BREAK_RETURN_1;
		}

		case DIALOG_ATM_WITHDRAW, DIALOG_ATM_DEPOSIT: {
			if(!Atm_CanUse(playerid)) {
				return Y_HOOKS_BREAK_RETURN_1;
			}

			if(!response) {
				Atm_ShowMenu(playerid);
				return Y_HOOKS_BREAK_RETURN_1;
			}

			if(Atm_Cooldown(playerid)) {
				return Y_HOOKS_BREAK_RETURN_1;
			}

			if(!Atm_IsNumber(inputtext)) {
				SendClientMessage(playerid, COLOR_LIGHTRED, "Podaj poprawna kwote (same cyfry).");
			} else if(dialogid == DIALOG_ATM_WITHDRAW) {
				Atm_Withdraw(playerid, strval(inputtext));
			} else {
				Atm_Deposit(playerid, strval(inputtext));
			}

			Atm_ShowMenu(playerid);
			return Y_HOOKS_BREAK_RETURN_1;
		}

		case DIALOG_ATM_TRANSFER: {
			if(!Atm_CanUse(playerid)) {
				return Y_HOOKS_BREAK_RETURN_1;
			}

			if(!response) {
				Atm_ShowMenu(playerid);
				return Y_HOOKS_BREAK_RETURN_1;
			}

			if(Atm_Cooldown(playerid)) {
				return Y_HOOKS_BREAK_RETURN_1;
			}

			new targetid, amount;

			if(sscanf(inputtext, "ui", targetid, amount)) {
				SendClientMessage(playerid, COLOR_LIGHTRED, "Uzyj formatu: ID/nick kwota");
			} else {
				Atm_Transfer(playerid, targetid, amount);
			}

			Atm_ShowMenu(playerid);
			return Y_HOOKS_BREAK_RETURN_1;
		}

		case DIALOG_ATM_HISTORY: {
			if(response && Atm_CanUse(playerid)) {
				Atm_ShowMenu(playerid);
			}
			return Y_HOOKS_BREAK_RETURN_1;
		}
	}

	return Y_HOOKS_CONTINUE_RETURN_0;
}

// ---------------------------------------------------------------------------
// Komendy
// ---------------------------------------------------------------------------
CMD:bank(playerid, params[]) {
	if(!gPlayerLogged[playerid]) {
		return 0;
	}

	if(Atm_GetNearestBank(playerid) == -1) {
		return SendClientMessage(playerid, COLOR_LIGHTRED, "Nie jestes w banku.");
	}

	new number = GetPlayerBankAccount(playerid);

	if(number != 0) {
		new money[24], content[160];

		Atm_FormatMoney(PlayerInfo[playerid][pAccount], money);
		format(content, sizeof(content), "{FFFFFF}Numer konta: {FFCC00}%d\n{FFFFFF}Saldo: {33AA33}$%s\n\n{AAAAAA}Wplaty, wyplaty i przelewy wykonasz w bankomacie.", number, money);
		return ShowPlayerDialog(playerid, DIALOG_BANK_INFO, DIALOG_STYLE_MSGBOX, "Twoje konto bankowe", content, "Zamknij", "");
	}

	new content[200];

	format(content, sizeof(content), "{FFFFFF}Nie posiadasz jeszcze konta bankowego.\n\nKoszt zalozenia: {FFCC00}$%d {FFFFFF}(z gotowki).\nKonto jest wymagane, aby korzystac z bankomatow.", ATM_ACCOUNT_FEE);
	return ShowPlayerDialog(playerid, DIALOG_BANK_OPEN, DIALOG_STYLE_MSGBOX, "Zaloz konto bankowe", content, "Zaloz", "Anuluj");
}

CMD:konto(playerid, params[]) {
	if(!gPlayerLogged[playerid]) {
		return 0;
	}

	new number = GetPlayerBankAccount(playerid);

	if(number == 0) {
		return SendClientMessage(playerid, COLOR_LIGHTRED, "Nie posiadasz konta bankowego. Zaloz je w banku (/bank).");
	}

	new string[96], money[24];

	Atm_FormatMoney(PlayerInfo[playerid][pAccount], money);
	format(string, sizeof(string), "Konto bankowe nr %d | Saldo: $%s", number, money);
	return SendClientMessage(playerid, COLOR_YELLOW2, string);
}

CMD:bankomat(playerid, params[]) {
	if(!gPlayerLogged[playerid]) {
		return 0;
	}

	if(GetPlayerState(playerid) != PLAYER_STATE_ONFOOT) {
		return SendClientMessage(playerid, COLOR_LIGHTRED, "Z bankomatu mozesz korzystac tylko pieszo.");
	}

	if(Atm_GetNearest(playerid) == -1) {
		return SendClientMessage(playerid, COLOR_LIGHTRED, "Nie jestes przy bankomacie.");
	}

	if(!HasPlayerBankAccount(playerid)) {
		return SendClientMessage(playerid, COLOR_LIGHTRED, "Nie posiadasz konta bankowego. Zaloz je w banku (/bank).");
	}

	return Atm_ShowMenu(playerid);
}

// ---------------------------------------------------------------------------
// Komendy admina: stawianie i usuwanie bankomatow oraz bankow
// ---------------------------------------------------------------------------
CMD:atmdodaj(playerid, params[]) {
	if(!gPlayerLogged[playerid] || PlayerInfo[playerid][pAdmin] < ATM_ADMIN_LVL) {
		return 0;
	}

	if(GetPlayerState(playerid) != PLAYER_STATE_ONFOOT) {
		return SendClientMessage(playerid, COLOR_LIGHTRED, "Bankomat mozesz postawic tylko pieszo.");
	}

	new Float:adjust;

	if(sscanf(params, "F(0.0)", adjust)) {
		return SendClientMessage(playerid, COLOR_GRAD2, "Uzycie: /atmdodaj [korekta obrotu w stopniach, np. 90]");
	}

	new Float:x, Float:y, Float:z, Float:a;

	GetPlayerPos(playerid, x, y, z);
	GetPlayerFacingAngle(playerid, a);

	// bankomat stoi kawalek przed adminem i jest zwrocony w jego strone
	x += ATM_PLACE_DISTANCE * floatsin(-a, degrees);
	y += ATM_PLACE_DISTANCE * floatcos(-a, degrees);
	z += ATM_Z_OFFSET;

	new id = Atm_PlaceAndSave(x, y, z, a + ATM_ROT_OFFSET + adjust);

	if(id == -1) {
		return SendClientMessage(playerid, COLOR_LIGHTRED, "Osiagnieto limit bankomatow (MAX_ATMS).");
	}

	new string[128];

	format(string, sizeof(string), "Postawiono bankomat (ID bazy: %d). Jesli stoi krzywo/zle zwrocony: /atmusun i postaw ponownie z korekta obrotu.", AtmData[id][AtmDbId]);
	return SendClientMessage(playerid, COLOR_GREEN, string);
}

CMD:atmusun(playerid, params[]) {
	if(!gPlayerLogged[playerid] || PlayerInfo[playerid][pAdmin] < ATM_ADMIN_LVL) {
		return 0;
	}

	new id = Atm_GetClosest(playerid, ATM_REMOVE_RANGE);

	if(id == -1) {
		return SendClientMessage(playerid, COLOR_LIGHTRED, "Nie ma bankomatu w poblizu.");
	}

	new string[64], dbId = AtmData[id][AtmDbId];

	Atm_RemoveAndDelete(id);

	format(string, sizeof(string), "Usunieto bankomat (ID bazy: %d).", dbId);
	return SendClientMessage(playerid, COLOR_GREEN, string);
}

CMD:bankdodaj(playerid, params[]) {
	if(!gPlayerLogged[playerid] || PlayerInfo[playerid][pAdmin] < ATM_ADMIN_LVL) {
		return 0;
	}

	if(GetPlayerState(playerid) != PLAYER_STATE_ONFOOT) {
		return SendClientMessage(playerid, COLOR_LIGHTRED, "Bank mozesz postawic tylko pieszo.");
	}

	if(isnull(params) || strlen(params) > 31) {
		return SendClientMessage(playerid, COLOR_GRAD2, "Uzycie: /bankdodaj [nazwa banku, max 31 znakow]");
	}

	if(strfind(params, "|") != -1) {
		return SendClientMessage(playerid, COLOR_LIGHTRED, "Nazwa nie moze zawierac znaku |.");
	}

	new Float:x, Float:y, Float:z;

	GetPlayerPos(playerid, x, y, z);

	new id = Bank_PlaceAndSave(params, x, y, z + BANK_Z_OFFSET);

	if(id == -1) {
		return SendClientMessage(playerid, COLOR_LIGHTRED, "Osiagnieto limit bankow (MAX_BANKS).");
	}

	new string[96];

	format(string, sizeof(string), "Postawiono bank \"%s\" (ID bazy: %d).", BankData[id][BankName], BankData[id][BankDbId]);
	return SendClientMessage(playerid, COLOR_GREEN, string);
}

CMD:bankusun(playerid, params[]) {
	if(!gPlayerLogged[playerid] || PlayerInfo[playerid][pAdmin] < ATM_ADMIN_LVL) {
		return 0;
	}

	new id = Bank_GetClosest(playerid, ATM_REMOVE_RANGE);

	if(id == -1) {
		return SendClientMessage(playerid, COLOR_LIGHTRED, "Nie ma banku w poblizu.");
	}

	new string[96], name[32], dbId = BankData[id][BankDbId];

	format(name, sizeof(name), "%s", BankData[id][BankName]);
	Bank_RemoveAndDelete(id);

	format(string, sizeof(string), "Usunieto bank \"%s\" (ID bazy: %d).", name, dbId);
	return SendClientMessage(playerid, COLOR_GREEN, string);
}

CMD:atmedytuj(playerid, params[]) {
	if(!gPlayerLogged[playerid] || PlayerInfo[playerid][pAdmin] < ATM_ADMIN_LVL) {
		return 0;
	}

	if(PlayerEditAtm[playerid] != 0) {
		return SendClientMessage(playerid, COLOR_LIGHTRED, "Juz edytujesz bankomat.");
	}

	new id = Atm_GetClosest(playerid, ATM_REMOVE_RANGE);

	if(id == -1) {
		return SendClientMessage(playerid, COLOR_LIGHTRED, "Nie ma bankomatu w poblizu.");
	}

	PlayerEditAtm[playerid] = id + 1;
	EditDynamicObject(playerid, AtmData[id][AtmObject]);

	return SendClientMessage(playerid, COLOR_YELLOW2, "Edytor: przeciagaj strzalki. Dyskietka = zapisz, ESC = anuluj.");
}

CMD:atmprzenies(playerid, params[]) {
	if(!gPlayerLogged[playerid] || PlayerInfo[playerid][pAdmin] < ATM_ADMIN_LVL) {
		return 0;
	}

	if(GetPlayerState(playerid) != PLAYER_STATE_ONFOOT) {
		return SendClientMessage(playerid, COLOR_LIGHTRED, "Bankomat mozesz przeniesc tylko pieszo.");
	}

	new Float:adjust;

	if(sscanf(params, "F(0.0)", adjust)) {
		return SendClientMessage(playerid, COLOR_GRAD2, "Uzycie: /atmprzenies [korekta obrotu w stopniach]");
	}

	new id = Atm_GetClosest(playerid, ATM_REMOVE_RANGE);

	if(id == -1) {
		return SendClientMessage(playerid, COLOR_LIGHTRED, "Nie ma bankomatu w poblizu.");
	}

	new Float:x, Float:y, Float:z, Float:a;

	GetPlayerPos(playerid, x, y, z);
	GetPlayerFacingAngle(playerid, a);

	x += ATM_PLACE_DISTANCE * floatsin(-a, degrees);
	y += ATM_PLACE_DISTANCE * floatcos(-a, degrees);
	z += ATM_Z_OFFSET;

	Atm_Relocate(id, x, y, z, a + ATM_ROT_OFFSET + adjust);

	new string[64];

	format(string, sizeof(string), "Przeniesiono bankomat (ID bazy: %d).", AtmData[id][AtmDbId]);
	return SendClientMessage(playerid, COLOR_GREEN, string);
}

CMD:bankprzenies(playerid, params[]) {
	if(!gPlayerLogged[playerid] || PlayerInfo[playerid][pAdmin] < ATM_ADMIN_LVL) {
		return 0;
	}

	if(GetPlayerState(playerid) != PLAYER_STATE_ONFOOT) {
		return SendClientMessage(playerid, COLOR_LIGHTRED, "Bank mozesz przeniesc tylko pieszo.");
	}

	new id = Bank_GetClosest(playerid, ATM_REMOVE_RANGE);

	if(id == -1) {
		return SendClientMessage(playerid, COLOR_LIGHTRED, "Nie ma banku w poblizu.");
	}

	new Float:x, Float:y, Float:z;

	GetPlayerPos(playerid, x, y, z);
	Bank_Relocate(id, x, y, z + BANK_Z_OFFSET);

	new string[96];

	format(string, sizeof(string), "Przeniesiono bank \"%s\" (ID bazy: %d).", BankData[id][BankName], BankData[id][BankDbId]);
	return SendClientMessage(playerid, COLOR_GREEN, string);
}
