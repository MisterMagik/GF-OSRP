/*
	Project: GodFather
	File name: systems/corners.inc
	Desc: System cornerow - miejsc sprzedazy towaru przypisanych do organizacji przestepczych.

	- administrator ustawia corner w miejscu, w ktorym stoi, i przypisuje go organizacji,
	- sprzedawac moga tylko czlonkowie tej organizacji, stojac przy cornerze (/corner start),
	- klient (aktor widoczny dla wszystkich) PODCHODZI do gracza, ma losowe imie, nazwisko i plec,
	- gracz ROZMAWIA z klientem zwyklym czatem: podaje cene za sztuke (liczba), zgadza sie (tak) lub
	  odmawia (nie) - klient rozumie, ze rozmowa jest do niego, i odpowiada / targuje sie,
	- czesc utargu trafia do skarbca organizacji,
	- klient moze okazac sie policjantem po cywilnemu: konfiskata towaru i zgloszenie przestepstwa.

	Towary: katalog (CornerItem*) ma rozne ceny bazowe, a klient szuka konkretnego towaru. Skad towar
	pochodzi, wiedza tylko Corner_ItemCount() i Corner_ItemTake() - po wprowadzeniu systemu itemow
	wystarczy podmienic te dwie funkcje.

	Wymaga: orgs.inc (dolaczony PRZED tym plikiem), streamer (aktorzy), PlayerInfo[][pDrugs].

	Gracz: /corner [start | stop | info]  oraz rozmowa na czacie z klientem
	Admin: /cornerstworz, /cornerorg, /cornerusun, /cornerlista
*/

// ---------------------------------------------------------------------------
// Ustawienia
// ---------------------------------------------------------------------------
#define MAX_CORNERS					50
#define CORNER_ADMIN_LEVEL			1			// minimalny pAdmin do komend admina (ustaw wyzszy, jesli masz poziomy)

#define CORNER_RADIUS				8.0			// z jakiej odleglosci mozna zaczac sprzedaz przy cornerze
#define CORNER_LEAVE_EXTRA			6.0			// o ile metrow dalej gracz moze odejsc, zanim sprzedaz sie przerwie
#define CORNER_MIN_DISTANCE			15.0		// minimalna odleglosc miedzy cornerami

#define CORNER_SPAWN_DIST			9.0			// klient pojawia sie 9-13 m od gracza i podchodzi
#define CORNER_TALK_DIST			1.6			// klient zatrzymuje sie w takiej odleglosci od gracza
#define CORNER_WALK_STEP			0.17		// krok klienta co 100 ms (ok. 1,7 m/s)
#define CORNER_LEAVE_STEP			0.20		// krok klienta odchodzacego
#define CORNER_HEAR_DIST			6.0			// klient slyszy gracza z takiej odleglosci
#define CORNER_SAY_DIST				15.0		// wypowiedzi klienta widza gracze w takim promieniu

#define CORNER_FIRST_WAIT			10			// sekundy do pierwszego klienta po /corner start
#define CORNER_WAIT_MIN				25			// kolejny klient po min. tylu sekundach...
#define CORNER_WAIT_RANGE			35			// ...plus losowo 0..RANGE sekund
#define CORNER_TALK_TIME			75			// ile sekund klient czeka na rozmowe po podejsciu
#define CORNER_LEAVE_TIME			8			// ile sekund klient odchodzi, zanim zniknie
#define CORNER_REPLY_DELAY			1200		// pauza (ms) zanim klient odpowie na wypowiedz gracza

#define CORNER_PATIENCE				4			// ile razy klient zniesie zbyt wysoka cene, zanim odejdzie
#define CORNER_ORG_CUT				20			// % utargu, ktory trafia do skarbca organizacji

#define CORNER_BUST_CHANCE			7			// % szans, ze klient to policjant po cywilnemu
#define CORNER_BUST_COOLDOWN		300			// sekundy blokady sprzedazy po wpadce
#define CORNER_BUST_WANTED_POINTS	3			// punkty poszukiwania dodawane przy wpadce (3 = 1 gwiazdka)

// ---------------------------------------------------------------------------
// Katalog towarow (rozne ceny). Dodanie towaru = nowa pozycja w kazdej z ponizszych tablic
// i zwiekszenie CORNER_ITEMS.
// ---------------------------------------------------------------------------
#define CORNER_ITEMS				3
#define CORNER_TEST_STOCK			0			// 1 = tymczasowy magazyn testowy dla towarow 1+ i komenda /cornertowar (wylacz po wdrozeniu itemow)

new const CornerItemName[CORNER_ITEMS][] = {"Marihuana", "Amfetamina", "Kokaina"};		// nazwy przykladowe
new const CornerItemPrice[CORNER_ITEMS] = {40, 90, 150};		// bazowa cena za sztuke; klient placi maksymalnie 80-140% tej kwoty
new const CornerItemMaxQty[CORNER_ITEMS] = {5, 4, 3};			// ile sztuk naraz chce kupic jeden klient (max)
new const CornerItemWeight[CORNER_ITEMS] = {50, 30, 20};		// popularnosc: szansa, ze klient poprosi wlasnie o ten towar
new const CornerItemId[CORNER_ITEMS] = {0, 1, 2};				// ID towaru w przyszlym systemie itemow (na razie numery z katalogu)

// Imiona i nazwiska (bez polskich znakow - kodowanie cp1250). Nazwiska M i K maja po tyle samo pozycji.
new const CornerMaleNames[][] = {
	"Henry", "Peter", "Noah", "Thomas", "Adam", "Alex", "Liam", "Paul",
	"Lukas", "Jack", "Michael", "James", "Leo", "Andrew", "Jacob"
};

new const CornerFemaleNames[][] = {
	"Sarah", "Maria", "Catherine", "Elizabeth", "Eva", "Mia", "Chloe", "Lily",
	"Caroline", "Natalie", "Alice", "Aleksandra", "Gabriella", "Beaty", "Julia"
};

new const CornerSurnamesM[][] = {
	"Smith", "Wiliams", "Brown", "Jones", "Johnson", "Davis", "Anderson", "Harris",
	"White", "Martin", "Jackson", "Bailey", "Irving", "Miller", "Taylor"
};

new const CornerSurnamesF[][] = {
	"Smith", "Wiliams", "Brown", "Jones", "Johnson", "Davis", "Anderson", "Harris",
	"White", "Martin", "Jackson", "Bailey", "Irving", "Miller", "Taylor"
};

// Skiny cywilow
new const CornerSkinsMale[] = {7, 14, 15, 17, 20, 21, 22, 23, 29, 30, 33, 34, 45, 46, 47, 48, 60};
new const CornerSkinsFemale[] = {9, 10, 11, 12, 13, 31, 38, 39, 40, 41, 53, 54, 55, 56, 65, 69, 76, 77, 88, 89, 90, 91, 92, 93};

// Teksty klientow - bezosobowe, zeby pasowaly do kobiet i mezczyzn. %s = nazwa towaru, %d = liczba sztuk.
new const CornerGreetings[][] = {
	"Hej. Szukam czegos na wieczor: %s. Biore %d szt. Ile chcesz za sztuke?",
	"Czesc. Slyszalem, ze tu mozna cos zalatwic - potrzebuje: %s, %d szt. Za ile?",
	"Psst... Masz towar? Interesuje mnie %s, wezme %d szt. Ile za sztuke?",
	"Stoj, stoj. Szukam: %s, %d szt. Jaka cena?"
};

new const CornerThanks[][] = {
	"Dzieki, do zobaczenia.",
	"Git. Polece Cie znajomym.",
	"Elegancko. Jeszcze wroce."
};

new const CornerRefusals[][] = {
	"Nie to nie. Poszukam gdzie indziej.",
	"Jak chcesz, Twoja strata.",
	"Dobra, nie ma sprawy. Czesc."
};

// ---------------------------------------------------------------------------
// Dane
// ---------------------------------------------------------------------------
enum eCorner {
	cnrUsed,
	cnrSQL,
	cnrOrg,				// ID organizacji z tabeli Orgs (0 = brak)
	Float:cnrX,
	Float:cnrY,
	Float:cnrZ,
	cnrLabel
};

enum eCornerPlayer {
	cnpActive,			// 1 = gracz sprzedaje
	cnpCorner,			// indeks cornera
	cnpPhase,			// 0 = czeka na klienta, 1 = klient podchodzi, 2 = rozmowa, 3 = klient odchodzi
	cnpNextAt,
	cnpTalkUntil,
	cnpLeaveAt,
	cnpActor,
	cnpLabel,
	Float:cnpAX,		// pozycja klienta
	Float:cnpAY,
	Float:cnpAZ,
	Float:cnpDirX,		// kierunek odejscia
	Float:cnpDirY,
	cnpName[32],		// imie i nazwisko klienta
	cnpItem,			// indeks towaru z katalogu, o ktory prosi klient
	cnpQty,
	cnpMaxPrice,		// najwiecej, ile klient jest w stanie zaplacic za sztuke
	cnpCounter,			// aktualna oferta klienta za sztuke (0 = jeszcze nie bylo)
	cnpPatience,
	cnpConfused,		// ile razy klient nie zrozumial gracza
	cnpUndercover,
	cnpReplyAt,			// GetTickCount() kiedy klient odpowie
	cnpReply[128],
	cnpBustUntil,
	cnpSold,			// statystyki sesji
	cnpEarned
};

new CornerData[MAX_CORNERS][eCorner];
new CornerPlayer[MAX_PLAYERS][eCornerPlayer];

// ---------------------------------------------------------------------------
// Dzielenie i rozumienie tekstu
// ---------------------------------------------------------------------------
stock Corner_NextToken(const src[], dest[], size, &pos) {
	new len = strlen(src), start;

	dest[0] = EOS;

	while(pos < len && src[pos] == ' ') pos++;

	start = pos;

	while(pos < len && src[pos] != ' ') pos++;

	if(pos - start > 0) strmid(dest, src, start, pos, size);
	return pos - start;
}

stock Corner_IsLetter(c) {
	if(c >= 'a' && c <= 'z') return 1;
	if(c >= 'A' && c <= 'Z') return 1;
	if(c >= '0' && c <= '9') return 1;
	if(c > 127) return 1;				// znaki spoza ASCII (polskie litery) traktujemy jak litery
	return 0;
}

// Czy tekst zawiera slowo / fraze (bez rozrozniania wielkosci liter, z granicami slow).
// prefix = 1: wystarczy, ze slowo zaczyna sie od frazy (np. "cze" w "czesc" i w "czesc" z polskim znakiem).
stock Corner_HasWord(const text[], const word[], prefix = 0) {
	new pos, wlen = strlen(word), tlen = strlen(text), before, after;

	while((pos = strfind(text, word, true, pos)) != -1) {
		if(pos == 0) before = 0;
		else before = Corner_IsLetter(text[pos - 1]);

		if(pos + wlen >= tlen) after = 0;
		else after = Corner_IsLetter(text[pos + wlen]);

		if(!before && (prefix || !after)) return 1;

		pos++;
	}
	return 0;
}

// Ostatnia liczba w tekscie (np. "daje 3 sztuki za 80" -> 80) albo -1.
stock Corner_LastNumber(const text[]) {
	new len = strlen(text), result = -1, i, value, digits;

	while(i < len) {
		if(text[i] >= '0' && text[i] <= '9') {
			value = 0;
			digits = 0;

			while(i < len && text[i] >= '0' && text[i] <= '9') {
				if(digits < 9) {
					value = value * 10 + (text[i] - '0');
					digits++;
				}
				i++;
			}

			result = value;
		} else {
			i++;
		}
	}
	return result;
}

stock Corner_IsYes(const text[]) {
	if(Corner_HasWord(text, "tak")) return 1;
	if(Corner_HasWord(text, "ok")) return 1;
	if(Corner_HasWord(text, "okej")) return 1;
	if(Corner_HasWord(text, "dobra")) return 1;
	if(Corner_HasWord(text, "dobrze")) return 1;
	if(Corner_HasWord(text, "zgoda")) return 1;
	if(Corner_HasWord(text, "pasuje")) return 1;
	if(Corner_HasWord(text, "umowa")) return 1;
	if(Corner_HasWord(text, "bierz")) return 1;
	if(Corner_HasWord(text, "git")) return 1;
	if(Corner_HasWord(text, "jasne")) return 1;
	if(Corner_HasWord(text, "moze byc")) return 1;
	if(Corner_HasWord(text, "stoi")) return 1;
	return 0;
}

stock Corner_IsNo(const text[]) {
	if(Corner_HasWord(text, "nie")) return 1;
	if(Corner_HasWord(text, "spadaj")) return 1;
	if(Corner_HasWord(text, "zapomnij")) return 1;
	if(Corner_HasWord(text, "nigdy")) return 1;
	if(Corner_HasWord(text, "odmawiam")) return 1;
	if(Corner_HasWord(text, "nic z tego")) return 1;
	return 0;
}

stock Corner_IsHello(const text[]) {
	if(Corner_HasWord(text, "cze", 1)) return 1;
	if(Corner_HasWord(text, "hej", 1)) return 1;
	if(Corner_HasWord(text, "siema", 1)) return 1;
	if(Corner_HasWord(text, "witaj", 1)) return 1;
	if(Corner_HasWord(text, "elo", 1)) return 1;
	if(Corner_HasWord(text, "dzien dobry", 1)) return 1;
	if(Corner_HasWord(text, "dobry wieczor", 1)) return 1;

	// pytania gracza do klienta ("a ile dasz?", "czego szukasz?") - klient powtarza, czego chce
	if(Corner_HasWord(text, "ile")) return 1;
	if(Corner_HasWord(text, "szukasz")) return 1;
	if(Corner_HasWord(text, "potrzebujesz")) return 1;
	if(Corner_HasWord(text, "chcesz")) return 1;
	return 0;
}

// Gracz pyta klienta o jego oferte ("ile dasz?").
stock Corner_IsAskPrice(const text[]) {
	if(Corner_HasWord(text, "ile dasz")) return 1;
	if(Corner_HasWord(text, "ile dajesz")) return 1;
	if(Corner_HasWord(text, "ile oferujesz")) return 1;
	if(Corner_HasWord(text, "co oferujesz")) return 1;
	if(Corner_HasWord(text, "jaka cena")) return 1;
	if(Corner_HasWord(text, "podaj cene")) return 1;
	if(Corner_HasWord(text, "twoja cena")) return 1;
	if(Corner_HasWord(text, "jaka oferta")) return 1;
	return 0;
}

// ---------------------------------------------------------------------------
// Funkcje pomocnicze
// ---------------------------------------------------------------------------
stock Corner_IsAdmin(playerid) {
	return (gPlayerLogged[playerid] && PlayerInfo[playerid][pAdmin] >= CORNER_ADMIN_LEVEL);
}

stock Corner_FindFree() {
	for(new i = 0; i < MAX_CORNERS; i++) {
		if(!CornerData[i][cnrUsed]) return i;
	}
	return -1;
}

stock Corner_GetBySQL(sqlid) {
	for(new i = 0; i < MAX_CORNERS; i++) {
		if(CornerData[i][cnrUsed] && CornerData[i][cnrSQL] == sqlid) return i;
	}
	return -1;
}

// Corner organizacji gracza, przy ktorym stoi (w promieniu radius), albo -1.
stock Corner_FindNear(playerid, Float:radius) {
	new oidx = Org_Idx(playerid);

	if(oidx == -1) return -1;
	if(GetPlayerVirtualWorld(playerid) != 0 || GetPlayerInterior(playerid) != 0) return -1;

	for(new i = 0; i < MAX_CORNERS; i++) {
		if(!CornerData[i][cnrUsed] || CornerData[i][cnrOrg] != OrgData[oidx][oSQL]) continue;

		if(IsPlayerInRangeOfPoint(playerid, radius, CornerData[i][cnrX], CornerData[i][cnrY], CornerData[i][cnrZ])) return i;
	}
	return -1;
}

stock Corner_UpdateLabel(c) {
	new text[96], oidx = Org_GetBySQL(CornerData[c][cnrOrg]), color = 0xCCCCCCFF;

	if(CornerData[c][cnrLabel]) DestroyDynamic3DTextLabel(Text3D:CornerData[c][cnrLabel]);

	if(oidx == -1) {
		format(text, sizeof(text), "Corner (ID: %d)\n(wolny)", CornerData[c][cnrSQL]);
	} else {
		format(text, sizeof(text), "Corner (ID: %d)\n%s", CornerData[c][cnrSQL], OrgData[oidx][oName]);
		color = (OrgData[oidx][oColor] << 8) | 0xFF;
	}

	CornerData[c][cnrLabel] = _:CreateDynamic3DTextLabel(text, color, CornerData[c][cnrX], CornerData[c][cnrY], CornerData[c][cnrZ] + 0.6, 12.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 0, 0, 0);
}

// ---------------------------------------------------------------------------
// Towary: dostep do ekwipunku gracza
// ---------------------------------------------------------------------------
#if CORNER_TEST_STOCK
new CornerTestStock[MAX_PLAYERS][CORNER_ITEMS];
#endif

// PUNKT INTEGRACJI Z SYSTEMEM ITEMOW: tylko te dwie funkcje wiedza, skad pochodzi towar.
// Po wprowadzeniu systemu itemow zastap ich tresc, np.:
//     Corner_ItemCount: return Item_Count(playerid, CornerItemId[item]);
//     Corner_ItemTake:  return Item_Remove(playerid, CornerItemId[item], qty);   (zwraca ile zabrano)
// Tymczasowo towar 0 to pole pDrugs, a towary 1+ czytaja testowy magazyn (CORNER_TEST_STOCK).
stock Corner_ItemCount(playerid, item) {
	if(item < 0 || item >= CORNER_ITEMS) return 0;
	return Item_Count(playerid, CornerItemId[item]);
}

// Zabiera towar z ekwipunku, zwraca ile sztuk faktycznie zabrano.
stock Corner_ItemTake(playerid, item, qty) {
	if(item < 0 || item >= CORNER_ITEMS) return 0;
	return Item_Remove(playerid, CornerItemId[item], qty);
}
stock Corner_TotalStock(playerid) {
	new total;

	for(new i = 0; i < CORNER_ITEMS; i++) total += Corner_ItemCount(playerid, i);
	return total;
}

// Losuje towar, o ktory poprosi klient - tylko spomiedzy tych, ktore gracz ma (wazone popularnoscia).
stock Corner_PickItem(playerid) {
	new total, roll;

	for(new i = 0; i < CORNER_ITEMS; i++) {
		if(Corner_ItemCount(playerid, i) > 0) total += CornerItemWeight[i];
	}

	if(total <= 0) return -1;

	roll = random(total);

	for(new i = 0; i < CORNER_ITEMS; i++) {
		if(Corner_ItemCount(playerid, i) <= 0) continue;

		if(roll < CornerItemWeight[i]) return i;
		roll -= CornerItemWeight[i];
	}
	return -1;
}

// ---------------------------------------------------------------------------
// Klient: pojawienie sie, wypowiedzi, odejscie
// ---------------------------------------------------------------------------
stock Corner_RemoveCustomer(playerid) {
	if(CornerPlayer[playerid][cnpActor]) DestroyDynamicActor(CornerPlayer[playerid][cnpActor]);
	if(CornerPlayer[playerid][cnpLabel]) DestroyDynamic3DTextLabel(Text3D:CornerPlayer[playerid][cnpLabel]);

	CornerPlayer[playerid][cnpActor] = 0;
	CornerPlayer[playerid][cnpLabel] = 0;
	CornerPlayer[playerid][cnpPhase] = 0;
	CornerPlayer[playerid][cnpReplyAt] = 0;
}

stock Corner_Reset(playerid) {
	Corner_RemoveCustomer(playerid);

	CornerPlayer[playerid][cnpActive] = 0;
	CornerPlayer[playerid][cnpCorner] = -1;
	CornerPlayer[playerid][cnpNextAt] = 0;
	CornerPlayer[playerid][cnpTalkUntil] = 0;
	CornerPlayer[playerid][cnpLeaveAt] = 0;
	CornerPlayer[playerid][cnpQty] = 0;
	CornerPlayer[playerid][cnpMaxPrice] = 0;
	CornerPlayer[playerid][cnpCounter] = 0;
	CornerPlayer[playerid][cnpPatience] = 0;
	CornerPlayer[playerid][cnpConfused] = 0;
	CornerPlayer[playerid][cnpUndercover] = 0;
	CornerPlayer[playerid][cnpBustUntil] = 0;
	CornerPlayer[playerid][cnpSold] = 0;
	CornerPlayer[playerid][cnpEarned] = 0;
	CornerPlayer[playerid][cnpName][0] = EOS;
	CornerPlayer[playerid][cnpReply][0] = EOS;
}

stock Corner_Stop(playerid, const reason[]) {
	new sold = CornerPlayer[playerid][cnpSold], earned = CornerPlayer[playerid][cnpEarned], str[144];

	Corner_Reset(playerid);

	SendClientMessage(playerid, COLOR_YELLOW, reason);

	if(sold > 0) {
		format(str, sizeof(str), "Corner: Podsumowanie sprzedazy: %d szt., zarobek: $%d.", sold, earned);
		SendClientMessage(playerid, COLOR_WHITE, str);
	}
}

// Klient "mowi": widza to wszyscy gracze w poblizu, a nad aktorem aktualizuje sie napis.
stock Corner_Say(playerid, const text[]) {
	new str[220], Float:ax = CornerPlayer[playerid][cnpAX], Float:ay = CornerPlayer[playerid][cnpAY], Float:az = CornerPlayer[playerid][cnpAZ];

	format(str, sizeof(str), "%s mowi: %s", CornerPlayer[playerid][cnpName], text);

	for(new i = 0; i < MAX_PLAYERS; i++) {
		if(IsPlayerConnected(i) && gPlayerLogged[i] && IsPlayerInRangeOfPoint(i, CORNER_SAY_DIST, ax, ay, az)) {
			SendClientMessage(i, 0xFFFF99FF, str);
		}
	}

	if(CornerPlayer[playerid][cnpLabel]) {
		format(str, sizeof(str), "%s\n{FFFFFF}%s", CornerPlayer[playerid][cnpName], text);
		UpdateDynamic3DTextLabelText(Text3D:CornerPlayer[playerid][cnpLabel], 0xFFFF99FF, str);
	}
}

// Odpowiedz klienta po krotkiej pauzie, jak w prawdziwej rozmowie.
stock Corner_QueueReply(playerid, const text[]) {
	format(CornerPlayer[playerid][cnpReply], 128, "%s", text);

	CornerPlayer[playerid][cnpReplyAt] = GetTickCount() + CORNER_REPLY_DELAY;

	if(CornerPlayer[playerid][cnpReplyAt] == 0) CornerPlayer[playerid][cnpReplyAt] = 1;
}

// Zdanie, w ktorym klient przypomina, czego chce, i pyta o cene.
stock Corner_AskText(playerid, dest[], size = sizeof(dest)) {
	format(dest, size, "Szukam: %s. Biore %d szt. Ile chcesz za sztuke?", CornerItemName[CornerPlayer[playerid][cnpItem]], CornerPlayer[playerid][cnpQty]);
}

// Nastepna oferta klienta: pierwsza to 75-85% jego maksimum, kazda kolejna zbliza sie o polowe drogi do maksimum.
stock Corner_NextBid(playerid) {
	new maxPrice = CornerPlayer[playerid][cnpMaxPrice], bid = CornerPlayer[playerid][cnpCounter];

	if(bid <= 0) bid = maxPrice * (75 + random(11)) / 100;
	else bid = bid + (maxPrice - bid + 1) / 2;

	if(bid > maxPrice) bid = maxPrice;
	if(bid < 1) bid = 1;
	return bid;
}

stock Corner_SpawnCustomer(playerid) {
	new Float:px, Float:py, Float:pz, Float:ang, Float:dist, Float:ax, Float:ay, Float:face, female, skin, first, last;
	new vw = GetPlayerVirtualWorld(playerid), interior = GetPlayerInterior(playerid), item = Corner_PickItem(playerid), qty;

	// gracz nie ma zadnego towaru - klient sie nie pojawia
	if(item == -1) return 0;

	GetPlayerPos(playerid, px, py, pz);

	// klient pojawia sie w losowym kierunku, kilka metrow od gracza
	ang = float(random(360));
	dist = CORNER_SPAWN_DIST + float(random(5));

	ax = px + dist * floatsin(ang, degrees);
	ay = py + dist * floatcos(ang, degrees);

	face = atan2(py - ay, px - ax) - 90.0;

	female = random(2);
	first = random(sizeof(CornerMaleNames));
	last = random(sizeof(CornerSurnamesM));

	if(female) {
		skin = CornerSkinsFemale[random(sizeof(CornerSkinsFemale))];
		format(CornerPlayer[playerid][cnpName], 32, "%s %s", CornerFemaleNames[first], CornerSurnamesF[last]);
	} else {
		skin = CornerSkinsMale[random(sizeof(CornerSkinsMale))];
		format(CornerPlayer[playerid][cnpName], 32, "%s %s", CornerMaleNames[first], CornerSurnamesM[last]);
	}

	// aktor bez playerid = widoczny dla wszystkich graczy
	CornerPlayer[playerid][cnpActor] = _:CreateDynamicActor(skin, ax, ay, pz, face, true, 100.0, vw, interior);
	ApplyDynamicActorAnimation(CornerPlayer[playerid][cnpActor], "PED", "WALK_player", 4.1, 1, 1, 1, 1, 0);

	CornerPlayer[playerid][cnpAX] = ax;
	CornerPlayer[playerid][cnpAY] = ay;
	CornerPlayer[playerid][cnpAZ] = pz;

	qty = 1 + random(CornerItemMaxQty[item]);
	if(qty > Corner_ItemCount(playerid, item)) qty = Corner_ItemCount(playerid, item);

	CornerPlayer[playerid][cnpItem] = item;
	CornerPlayer[playerid][cnpQty] = qty;
	CornerPlayer[playerid][cnpMaxPrice] = CornerItemPrice[item] * (80 + random(61)) / 100;
	CornerPlayer[playerid][cnpCounter] = 0;
	CornerPlayer[playerid][cnpPatience] = CORNER_PATIENCE;
	CornerPlayer[playerid][cnpConfused] = 0;
	CornerPlayer[playerid][cnpUndercover] = (random(100) < CORNER_BUST_CHANCE) ? 1 : 0;
	CornerPlayer[playerid][cnpPhase] = 1;
	CornerPlayer[playerid][cnpReplyAt] = 0;

	if(CornerPlayer[playerid][cnpMaxPrice] < 1) CornerPlayer[playerid][cnpMaxPrice] = 1;
	return 1;
}

// Klient podchodzi do gracza krok po kroku (wywolywane co 100 ms).
stock Corner_Approach(playerid, now) {
	new Float:px, Float:py, Float:pz, Float:dx, Float:dy, Float:dist, Float:ang, actor = CornerPlayer[playerid][cnpActor], str[160], label[48];

	GetPlayerPos(playerid, px, py, pz);

	dx = px - CornerPlayer[playerid][cnpAX];
	dy = py - CornerPlayer[playerid][cnpAY];
	dist = floatsqroot(dx * dx + dy * dy);
	ang = atan2(dy, dx) - 90.0;

	if(dist <= CORNER_TALK_DIST) {
		// doszedl: staje twarza do gracza i zaczyna rozmowe
		SetDynamicActorFacingAngle(actor, ang);
		ApplyDynamicActorAnimation(actor, "PED", "IDLE_chat", 4.1, 1, 0, 0, 0, 0);

		format(label, sizeof(label), "%s", CornerPlayer[playerid][cnpName]);
		CornerPlayer[playerid][cnpLabel] = _:CreateDynamic3DTextLabel(label, 0xFFFF99FF, CornerPlayer[playerid][cnpAX], CornerPlayer[playerid][cnpAY], CornerPlayer[playerid][cnpAZ] + 1.0, 12.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 0, GetPlayerVirtualWorld(playerid), GetPlayerInterior(playerid));

		CornerPlayer[playerid][cnpPhase] = 2;
		CornerPlayer[playerid][cnpTalkUntil] = now + CORNER_TALK_TIME;

		format(str, sizeof(str), CornerGreetings[random(sizeof(CornerGreetings))], CornerItemName[CornerPlayer[playerid][cnpItem]], CornerPlayer[playerid][cnpQty]);
		Corner_Say(playerid, str);

		SendClientMessage(playerid, COLOR_GRAD1, "Corner: Rozmawiaj z klientem na czacie: podaj cene za sztuke (liczba), zgodz sie (tak) albo odmow (nie).");
		return 1;
	}

	CornerPlayer[playerid][cnpAX] += CORNER_WALK_STEP * dx / dist;
	CornerPlayer[playerid][cnpAY] += CORNER_WALK_STEP * dy / dist;
	CornerPlayer[playerid][cnpAZ] = pz;

	SetDynamicActorPos(actor, CornerPlayer[playerid][cnpAX], CornerPlayer[playerid][cnpAY], CornerPlayer[playerid][cnpAZ]);
	SetDynamicActorFacingAngle(actor, ang);
	return 1;
}

// Klient odchodzi: obraca sie, idzie przed siebie, po chwili znika (wywolywane co 100 ms).
stock Corner_WalkAway(playerid, now) {
	CornerPlayer[playerid][cnpAX] += CORNER_LEAVE_STEP * CornerPlayer[playerid][cnpDirX];
	CornerPlayer[playerid][cnpAY] += CORNER_LEAVE_STEP * CornerPlayer[playerid][cnpDirY];

	SetDynamicActorPos(CornerPlayer[playerid][cnpActor], CornerPlayer[playerid][cnpAX], CornerPlayer[playerid][cnpAY], CornerPlayer[playerid][cnpAZ]);

	if(now >= CornerPlayer[playerid][cnpLeaveAt]) {
		Corner_RemoveCustomer(playerid);
		CornerPlayer[playerid][cnpNextAt] = now + CORNER_WAIT_MIN + random(CORNER_WAIT_RANGE);
	}
}

stock Corner_CustomerLeaves(playerid, now) {
	new Float:px, Float:py, Float:pz, Float:dx, Float:dy, Float:len;

	GetPlayerPos(playerid, px, py, pz);

	dx = CornerPlayer[playerid][cnpAX] - px;
	dy = CornerPlayer[playerid][cnpAY] - py;
	len = floatsqroot(dx * dx + dy * dy);

	if(len < 0.1) {
		dx = 1.0;
		dy = 0.0;
		len = 1.0;
	}

	CornerPlayer[playerid][cnpDirX] = dx / len;
	CornerPlayer[playerid][cnpDirY] = dy / len;
	CornerPlayer[playerid][cnpPhase] = 3;
	CornerPlayer[playerid][cnpLeaveAt] = now + CORNER_LEAVE_TIME;

	if(CornerPlayer[playerid][cnpLabel]) DestroyDynamic3DTextLabel(Text3D:CornerPlayer[playerid][cnpLabel]);
	CornerPlayer[playerid][cnpLabel] = 0;

	SetDynamicActorFacingAngle(CornerPlayer[playerid][cnpActor], atan2(CornerPlayer[playerid][cnpDirY], CornerPlayer[playerid][cnpDirX]) - 90.0);
	ApplyDynamicActorAnimation(CornerPlayer[playerid][cnpActor], "PED", "WALK_player", 4.1, 1, 1, 1, 1, 0);
}

stock Corner_Bust(playerid, now) {
	new item = CornerPlayer[playerid][cnpItem], taken, str[144];

	Corner_Say(playerid, "Policja po cywilnemu! Nie ruszaj sie!");

	taken = Corner_ItemTake(playerid, item, CornerPlayer[playerid][cnpQty]);

	WantedPoints[playerid] += CORNER_BUST_WANTED_POINTS;
	SetPlayerCriminal(playerid, 255, "Drug Dealing");

	format(str, sizeof(str), "Corner: Klient okazal sie policjantem! Skonfiskowano %d szt. (%s) i zgloszono przestepstwo.", taken, CornerItemName[item]);
	Corner_Stop(playerid, str);

	CornerPlayer[playerid][cnpBustUntil] = now + CORNER_BUST_COOLDOWN;
}

// ---------------------------------------------------------------------------
// Rozmowa i targowanie
// ---------------------------------------------------------------------------
// Transakcja po zgodzie obu stron na cene price (za sztuke).
stock Corner_Deal(playerid, price, now) {
	new item = CornerPlayer[playerid][cnpItem], qty, total, cut, payout, c = CornerPlayer[playerid][cnpCorner], oidx = Org_Idx(playerid), str[160];

	// klient po cywilnemu: wpadka zamiast transakcji
	if(CornerPlayer[playerid][cnpUndercover]) {
		Corner_Bust(playerid, now);
		return 1;
	}

	qty = Corner_ItemTake(playerid, item, CornerPlayer[playerid][cnpQty]);

	if(qty <= 0) {
		Corner_QueueReply(playerid, "Co? Nie masz juz tego towaru? Czesc.");
		Corner_CustomerLeaves(playerid, now);
		return 1;
	}

	total = qty * price;
	cut = total * CORNER_ORG_CUT / 100;

	if(oidx != -1 && OrgData[oidx][oSQL] == CornerData[c][cnrOrg] && OrgData[oidx][oMoney] <= ORG_MAX_MONEY - cut) {
		OrgData[oidx][oMoney] += cut;
		Org_SaveMoney(oidx);
	} else {
		cut = 0;
	}

	payout = total - cut;

	GivePlayerMoney(playerid, payout);
	ConsumingMoney[playerid] = 1;

	CornerPlayer[playerid][cnpSold] += qty;
	CornerPlayer[playerid][cnpEarned] += payout;

	format(str, sizeof(str), "Dobra, umowa stoi: %d szt. po $%d. %s", qty, price, CornerThanks[random(sizeof(CornerThanks))]);
	Corner_QueueReply(playerid, str);

	format(str, sizeof(str), "Corner: Sprzedales %d szt. (%s) po $%d (razem $%d). Dla Ciebie: $%d, do skarbca organizacji: $%d.", qty, CornerItemName[item], price, total, payout, cut);
	SendClientMessage(playerid, COLOR_GREEN, str);

	Corner_CustomerLeaves(playerid, now);
	return 1;
}

// Gracz podal cene za sztuke - klient ocenia oferte, targuje sie albo przyjmuje.
stock Corner_Offer(playerid, offer, now) {
	new maxPrice = CornerPlayer[playerid][cnpMaxPrice], ratio, bid, str[144];

	if(offer > 100000) offer = 100000;

	// cena nie przekracza mozliwosci klienta: bierze od razu
	if(offer <= maxPrice) return Corner_Deal(playerid, offer, now);

	ratio = offer * 100 / maxPrice;

	if(ratio > 200) {
		CornerPlayer[playerid][cnpPatience] -= 2;
		Corner_QueueReply(playerid, "Chyba zartujesz! Tyle?!");
	} else {
		// za drogo: klient podnosi swoja oferte w kierunku swojego maksimum
		bid = Corner_NextBid(playerid);

		CornerPlayer[playerid][cnpCounter] = bid;
		CornerPlayer[playerid][cnpPatience]--;

		if(bid >= maxPrice) format(str, sizeof(str), "To moja ostatnia cena: $%d za sztuke. Bierzesz czy nie?", bid);
		else format(str, sizeof(str), "Za drogo. Dam $%d za sztuke. Pasuje?", bid);

		Corner_QueueReply(playerid, str);
	}

	if(CornerPlayer[playerid][cnpPatience] <= 0) {
		Corner_QueueReply(playerid, "Mam dosc, nie bede tracil czasu. Czesc.");
		Corner_CustomerLeaves(playerid, now);
	}
	return 1;
}

// Gracz cos powiedzial na czacie, gdy klient stoi przy nim - klient probuje to zrozumiec.
stock Corner_Understand(playerid, const text[], now) {
	new offer = Corner_LastNumber(text), str[144];

	// odmowa (jesli nie ma liczby; "nie, 80" traktujemy jako nowa oferte)
	if(offer < 1 && Corner_IsNo(text)) {
		Corner_QueueReply(playerid, CornerRefusals[random(sizeof(CornerRefusals))]);
		Corner_CustomerLeaves(playerid, now);
		return 1;
	}

	if(offer >= 1) return Corner_Offer(playerid, offer, now);

	if(Corner_IsYes(text)) {
		// zgoda na aktualna oferte klienta
		if(CornerPlayer[playerid][cnpCounter] > 0) return Corner_Deal(playerid, CornerPlayer[playerid][cnpCounter], now);

		Corner_AskText(playerid, str);
		Corner_QueueReply(playerid, str);
		return 1;
	}

	// "ile dasz?" - klient przedstawia swoja oferte
	if(Corner_IsAskPrice(text)) {
		if(CornerPlayer[playerid][cnpCounter] <= 0) {
			CornerPlayer[playerid][cnpCounter] = Corner_NextBid(playerid);
		} else {
			// kolejne pytanie nie podnosi oferty, tylko nuzy klienta
			CornerPlayer[playerid][cnpConfused]++;

			if(CornerPlayer[playerid][cnpConfused] >= 3) {
				Corner_QueueReply(playerid, "Powtarzam sie: tyle, ile powiedzialem. Albo bierzesz, albo nie. Czesc.");
				Corner_CustomerLeaves(playerid, now);
				return 1;
			}
		}

		format(str, sizeof(str), "Moge dac $%d za sztuke. Pasuje?", CornerPlayer[playerid][cnpCounter]);
		Corner_QueueReply(playerid, str);
		return 1;
	}

	if(Corner_IsHello(text)) {
		Corner_AskText(playerid, str);
		Corner_QueueReply(playerid, str);
		return 1;
	}

	// klient nie zrozumial
	CornerPlayer[playerid][cnpConfused]++;

	if(CornerPlayer[playerid][cnpConfused] >= 3) {
		Corner_QueueReply(playerid, "Nie dogadamy sie. Czesc.");
		Corner_CustomerLeaves(playerid, now);
		return 1;
	}

	Corner_QueueReply(playerid, "Nie zrozumialem. Ile chcesz za sztuke?");
	return 1;
}

// Wywolaj na poczatku OnPlayerText() (callbacks.inc), po sprawdzeniu wyciszenia:
//     Corner_OnText(playerid, text);
// Nie blokuje zwyklego czatu - klient reaguje na to, co gracz mowi do niego.
stock Corner_OnText(playerid, const text[]) {
	if(!gPlayerLogged[playerid] || !CornerPlayer[playerid][cnpActive] || CornerPlayer[playerid][cnpPhase] != 2) return 0;

	// wiadomosci OOC w nawiasach nie sa kierowane do klienta
	if(text[0] == '(' || text[0] == '@') return 0;

	if(!IsPlayerInRangeOfPoint(playerid, CORNER_HEAR_DIST, CornerPlayer[playerid][cnpAX], CornerPlayer[playerid][cnpAY], CornerPlayer[playerid][cnpAZ])) return 0;

	Corner_Understand(playerid, text, gettime());
	return 1;
}

// ---------------------------------------------------------------------------
// Petla sesji (timer 100 ms)
// ---------------------------------------------------------------------------
stock Corner_Tick(playerid, now, tick) {
	new c = CornerPlayer[playerid][cnpCorner], oidx = Org_Idx(playerid), phase = CornerPlayer[playerid][cnpPhase], Float:dist;

	if(c < 0 || c >= MAX_CORNERS || !CornerData[c][cnrUsed]) {
		Corner_Stop(playerid, "Corner: Ten corner juz nie istnieje - sprzedaz przerwana.");
		return 0;
	}

	if(oidx == -1 || OrgData[oidx][oSQL] != CornerData[c][cnrOrg]) {
		Corner_Stop(playerid, "Corner: Nie nalezysz juz do organizacji tego cornera - sprzedaz przerwana.");
		return 0;
	}

	if(IsPlayerInAnyVehicle(playerid) || GetPlayerVirtualWorld(playerid) != 0 || GetPlayerInterior(playerid) != 0) {
		Corner_Stop(playerid, "Corner: Sprzedaz przerwana.");
		return 0;
	}

	dist = GetPlayerDistanceFromPoint(playerid, CornerData[c][cnrX], CornerData[c][cnrY], CornerData[c][cnrZ]);

	if(dist > CORNER_RADIUS + CORNER_LEAVE_EXTRA) {
		Corner_Stop(playerid, "Corner: Oddaliles sie od cornera - sprzedaz przerwana.");
		return 0;
	}

	if(Corner_TotalStock(playerid) <= 0 && phase == 0) {
		Corner_Stop(playerid, "Corner: Skonczyl Ci sie towar - sprzedaz zakonczona.");
		return 0;
	}

	// odpowiedz klienta po krotkiej pauzie
	if(CornerPlayer[playerid][cnpReplyAt] != 0 && tick - CornerPlayer[playerid][cnpReplyAt] >= 0) {
		CornerPlayer[playerid][cnpReplyAt] = 0;

		if(CornerPlayer[playerid][cnpActor]) Corner_Say(playerid, CornerPlayer[playerid][cnpReply]);
	}

	if(phase == 0) {
		if(now >= CornerPlayer[playerid][cnpNextAt]) {
			if(!Corner_SpawnCustomer(playerid)) CornerPlayer[playerid][cnpNextAt] = now + 5;
		}
	} else if(phase == 1) {
		Corner_Approach(playerid, now);
	} else if(phase == 2) {
		if(now >= CornerPlayer[playerid][cnpTalkUntil]) {
			Corner_QueueReply(playerid, "Nie mam czasu... Czesc.");
			Corner_CustomerLeaves(playerid, now);
		}
	} else if(phase == 3) {
		Corner_WalkAway(playerid, now);
	}
	return 1;
}

task CornerTimer[100]() {
	new now = gettime(), tick = GetTickCount();

	for(new i = 0; i < MAX_PLAYERS; i++) {
		if(!IsPlayerConnected(i) || !gPlayerLogged[i]) {
			if(CornerPlayer[i][cnpActive] || CornerPlayer[i][cnpActor] || CornerPlayer[i][cnpBustUntil]) Corner_Reset(i);

			#if CORNER_TEST_STOCK
			for(new it = 0; it < CORNER_ITEMS; it++) CornerTestStock[i][it] = 0;
			#endif
			continue;
		}

		if(CornerPlayer[i][cnpActive]) Corner_Tick(i, now, tick);
	}
}

// ---------------------------------------------------------------------------
// Wczytanie z bazy
// ---------------------------------------------------------------------------
// Wywolaj w OnGameModeInit() po ConnectingMySQL() i PO Org_Load().
stock Corner_Load() {
	new row[128], count;

	for(new i = 0; i < MAX_CORNERS; i++) CornerData[i][cnrUsed] = 0;
	for(new i = 0; i < MAX_PLAYERS; i++) Corner_Reset(i);

	// UWAGA: w petli po wynikach nie wolno wywolywac mysql_query() - nowe zapytanie zastepuje wynik.
	mysql_query("SELECT `ID`, IFNULL(`OrgID`, 0), `PosX`, `PosY`, `PosZ` FROM `Corners`");
	mysql_store_result();

	if(mysql_result_stored()) {
		while(mysql_fetch_row(row, "|")) {
			if(count >= MAX_CORNERS) break;

			new id, orgid, Float:x, Float:y, Float:z;

			sscanf(row, "p<|>iifff", id, orgid, x, y, z);

			CornerData[count][cnrUsed] = 1;
			CornerData[count][cnrSQL] = id;
			CornerData[count][cnrOrg] = orgid;
			CornerData[count][cnrX] = x;
			CornerData[count][cnrY] = y;
			CornerData[count][cnrZ] = z;
			CornerData[count][cnrLabel] = 0;
			count++;
		}
	}

	mysql_free_result();

	for(new i = 0; i < MAX_CORNERS; i++) {
		if(CornerData[i][cnrUsed]) Corner_UpdateLabel(i);
	}

	printf("[CORNER] Wczytano cornerow: %d.", count);
}

// ---------------------------------------------------------------------------
// Komendy gracza: /corner
// ---------------------------------------------------------------------------
stock Corner_Usage(playerid) {
	SendClientMessage(playerid, COLOR_GRAD1, "Uzycie: /corner [start | stop | info]  (klienta obslugujesz rozmowa na czacie)");
	return 1;
}

stock Corner_CmdStart(playerid) {
	new c = Corner_FindNear(playerid, CORNER_RADIUS), now = gettime(), str[144];

	if(Org_Idx(playerid) == -1) {
		SendClientMessage(playerid, COLOR_GREY, "Corner: Sprzedawac moga tylko czlonkowie organizacji przestepczej.");
		return 1;
	}

	if(CornerPlayer[playerid][cnpActive]) {
		SendClientMessage(playerid, COLOR_GREY, "Corner: Juz sprzedajesz. Zakonczysz: /corner stop.");
		return 1;
	}

	if(CornerPlayer[playerid][cnpBustUntil] > now) {
		format(str, sizeof(str), "Corner: Jestes spalony - poczekaj jeszcze %d s zanim wrocisz na corner.", CornerPlayer[playerid][cnpBustUntil] - now);
		SendClientMessage(playerid, COLOR_GREY, str);
		return 1;
	}

	if(IsPlayerInAnyVehicle(playerid) || GetPlayerState(playerid) != PLAYER_STATE_ONFOOT) {
		SendClientMessage(playerid, COLOR_GREY, "Corner: Musisz stac na nogach.");
		return 1;
	}

	if(c == -1) {
		SendClientMessage(playerid, COLOR_GREY, "Corner: Nie stoisz przy cornerze swojej organizacji.");
		return 1;
	}

	if(Corner_TotalStock(playerid) <= 0) {
		SendClientMessage(playerid, COLOR_GREY, "Corner: Nie masz towaru do sprzedania.");
		return 1;
	}

	CornerPlayer[playerid][cnpActive] = 1;
	CornerPlayer[playerid][cnpCorner] = c;
	CornerPlayer[playerid][cnpPhase] = 0;
	CornerPlayer[playerid][cnpNextAt] = now + CORNER_FIRST_WAIT;
	CornerPlayer[playerid][cnpSold] = 0;
	CornerPlayer[playerid][cnpEarned] = 0;

	SendClientMessage(playerid, COLOR_GREEN, "Corner: Zaczynasz sprzedaz. Stoj przy cornerze - klienci beda do Ciebie podchodzic.");
	SendClientMessage(playerid, COLOR_GRAD1, "Rozmawiaj z klientem na czacie: podaj cene za sztuke (liczba), zgodz sie (tak) albo odmow (nie). Zakonczysz: /corner stop.");
	return 1;
}

stock Corner_CmdStop(playerid) {
	if(!CornerPlayer[playerid][cnpActive]) {
		SendClientMessage(playerid, COLOR_GREY, "Corner: Nie sprzedajesz.");
		return 1;
	}

	Corner_Stop(playerid, "Corner: Konczysz sprzedaz.");
	return 1;
}

stock Corner_CmdInfo(playerid) {
	new c = Corner_FindNear(playerid, CORNER_RADIUS + 20.0), str[160], count;

	SendClientMessage(playerid, COLOR_YELLOW, "------ Corner ------");

	if(CornerPlayer[playerid][cnpActive]) {
		format(str, sizeof(str), "Sprzedajesz. W tej sesji: %d szt., zarobek: $%d.", CornerPlayer[playerid][cnpSold], CornerPlayer[playerid][cnpEarned]);
	} else {
		format(str, sizeof(str), "Nie sprzedajesz. Rozpocznij sprzedaz przy cornerze: /corner start.");
	}
	SendClientMessage(playerid, COLOR_WHITE, str);

	for(new i = 0; i < CORNER_ITEMS; i++) {
		if(Corner_ItemCount(playerid, i) <= 0) continue;

		format(str, sizeof(str), "Towar: %s - %d szt.", CornerItemName[i], Corner_ItemCount(playerid, i));
		SendClientMessage(playerid, COLOR_WHITE, str);
		count++;
	}

	if(!count) SendClientMessage(playerid, COLOR_GREY, "Nie masz zadnego towaru do sprzedania.");

	if(c != -1) {
		format(str, sizeof(str), "Corner twojej organizacji w poblizu: ID %d (%.0f m).", CornerData[c][cnrSQL], GetPlayerDistanceFromPoint(playerid, CornerData[c][cnrX], CornerData[c][cnrY], CornerData[c][cnrZ]));
		SendClientMessage(playerid, COLOR_WHITE, str);
	}

	format(str, sizeof(str), "Udzial organizacji w utargu: %d%%. Ceny negocjujesz rozmowa z klientem (liczba = cena za sztuke, tak / nie, ile dasz?).", CORNER_ORG_CUT);
	SendClientMessage(playerid, COLOR_GRAD1, str);
	return 1;
}

CMD:corner(playerid, params[]) {
	new sub[16], pos;

	if(!gPlayerLogged[playerid]) return 1;

	Corner_NextToken(params, sub, sizeof(sub), pos);

	if(isnull(sub)) return Corner_Usage(playerid);

	if(!strcmp(sub, "start", true)) return Corner_CmdStart(playerid);
	if(!strcmp(sub, "stop", true)) return Corner_CmdStop(playerid);
	if(!strcmp(sub, "info", true)) return Corner_CmdInfo(playerid);

	return Corner_Usage(playerid);
}

// ---------------------------------------------------------------------------
// Komendy administracyjne
// ---------------------------------------------------------------------------
CMD:cornerstworz(playerid, params[]) {
	new tok[16], pos, orgSql, oidx, slot, newId, Float:x, Float:y, Float:z, str[144];

	if(!Corner_IsAdmin(playerid)) return 1;

	Corner_NextToken(params, tok, sizeof(tok), pos);

	if(isnull(tok)) {
		SendClientMessage(playerid, COLOR_GRAD1, "Uzycie: /cornerstworz [ID organizacji] (ID z /orglista) - corner powstanie tam, gdzie stoisz");
		return 1;
	}

	orgSql = strval(tok);
	oidx = Org_GetBySQL(orgSql);

	if(oidx == -1) {
		SendClientMessage(playerid, COLOR_GREY, "Corner: Nie ma organizacji o takim ID (sprawdz /orglista).");
		return 1;
	}

	if(IsPlayerInAnyVehicle(playerid) || GetPlayerVirtualWorld(playerid) != 0 || GetPlayerInterior(playerid) != 0) {
		SendClientMessage(playerid, COLOR_GREY, "Corner: Stan na zewnatrz (swiat 0, interior 0), na nogach.");
		return 1;
	}

	for(new i = 0; i < MAX_CORNERS; i++) {
		if(CornerData[i][cnrUsed] && IsPlayerInRangeOfPoint(playerid, CORNER_MIN_DISTANCE, CornerData[i][cnrX], CornerData[i][cnrY], CornerData[i][cnrZ])) {
			SendClientMessage(playerid, COLOR_GREY, "Corner: W poblizu jest juz inny corner.");
			return 1;
		}
	}

	slot = Corner_FindFree();

	if(slot == -1) {
		SendClientMessage(playerid, COLOR_GREY, "Corner: Osiagnieto maksymalna liczbe cornerow (MAX_CORNERS).");
		return 1;
	}

	GetPlayerPos(playerid, x, y, z);

	queryStr[0] = EOS;
	format(queryStr, sizeof(queryStr), "INSERT INTO `Corners` (`OrgID`, `PosX`, `PosY`, `PosZ`, `Created`) VALUES ('%d', '%.4f', '%.4f', '%.4f', '%d')", orgSql, x, y, z, gettime());
	mysql_query(queryStr);

	newId = mysql_insert_id();

	if(!newId) {
		SendClientMessage(playerid, COLOR_GREY, "Corner: Nie udalo sie zapisac cornera w bazie.");
		return 1;
	}

	CornerData[slot][cnrUsed] = 1;
	CornerData[slot][cnrSQL] = newId;
	CornerData[slot][cnrOrg] = orgSql;
	CornerData[slot][cnrX] = x;
	CornerData[slot][cnrY] = y;
	CornerData[slot][cnrZ] = z;
	CornerData[slot][cnrLabel] = 0;

	Corner_UpdateLabel(slot);

	format(str, sizeof(str), "Corner: Utworzono corner ID %d dla organizacji %s.", newId, OrgData[oidx][oName]);
	SendClientMessage(playerid, COLOR_GREEN, str);
	return 1;
}

// /cornerorg [ID cornera] [ID organizacji lub 0 = wolny]
CMD:cornerorg(playerid, params[]) {
	new tokC[16], tokO[16], pos, c, orgSql, oidx, str[144];

	if(!Corner_IsAdmin(playerid)) return 1;

	Corner_NextToken(params, tokC, sizeof(tokC), pos);
	Corner_NextToken(params, tokO, sizeof(tokO), pos);

	if(isnull(tokC) || isnull(tokO)) {
		SendClientMessage(playerid, COLOR_GRAD1, "Uzycie: /cornerorg [ID cornera] [ID organizacji, 0 = wolny]");
		return 1;
	}

	c = Corner_GetBySQL(strval(tokC));
	orgSql = strval(tokO);

	if(c == -1) {
		SendClientMessage(playerid, COLOR_GREY, "Corner: Nie ma cornera o takim ID (sprawdz /cornerlista).");
		return 1;
	}

	if(orgSql != 0 && Org_GetBySQL(orgSql) == -1) {
		SendClientMessage(playerid, COLOR_GREY, "Corner: Nie ma organizacji o takim ID (sprawdz /orglista).");
		return 1;
	}

	queryStr[0] = EOS;

	if(orgSql == 0) format(queryStr, sizeof(queryStr), "UPDATE `Corners` SET `OrgID` = NULL WHERE `ID` = '%d' LIMIT 1", CornerData[c][cnrSQL]);
	else format(queryStr, sizeof(queryStr), "UPDATE `Corners` SET `OrgID` = '%d' WHERE `ID` = '%d' LIMIT 1", orgSql, CornerData[c][cnrSQL]);

	mysql_query(queryStr);

	CornerData[c][cnrOrg] = orgSql;
	Corner_UpdateLabel(c);

	oidx = Org_GetBySQL(orgSql);

	if(oidx == -1) format(str, sizeof(str), "Corner: Corner ID %d jest teraz wolny.", CornerData[c][cnrSQL]);
	else format(str, sizeof(str), "Corner: Corner ID %d nalezy teraz do organizacji %s.", CornerData[c][cnrSQL], OrgData[oidx][oName]);

	SendClientMessage(playerid, COLOR_GREEN, str);
	return 1;
}

CMD:cornerusun(playerid, params[]) {
	new tok[16], pos, c;

	if(!Corner_IsAdmin(playerid)) return 1;

	Corner_NextToken(params, tok, sizeof(tok), pos);

	if(isnull(tok)) {
		SendClientMessage(playerid, COLOR_GRAD1, "Uzycie: /cornerusun [ID cornera]");
		return 1;
	}

	c = Corner_GetBySQL(strval(tok));

	if(c == -1) {
		SendClientMessage(playerid, COLOR_GREY, "Corner: Nie ma cornera o takim ID (sprawdz /cornerlista).");
		return 1;
	}

	// gracze sprzedajacy przy tym cornerze zostaja wypisani
	for(new i = 0; i < MAX_PLAYERS; i++) {
		if(IsPlayerConnected(i) && CornerPlayer[i][cnpActive] && CornerPlayer[i][cnpCorner] == c) {
			Corner_Stop(i, "Corner: Ten corner zostal usuniety - sprzedaz przerwana.");
		}
	}

	queryStr[0] = EOS;
	format(queryStr, sizeof(queryStr), "DELETE FROM `Corners` WHERE `ID` = '%d' LIMIT 1", CornerData[c][cnrSQL]);
	mysql_query(queryStr);

	if(CornerData[c][cnrLabel]) DestroyDynamic3DTextLabel(Text3D:CornerData[c][cnrLabel]);

	CornerData[c][cnrUsed] = 0;
	CornerData[c][cnrLabel] = 0;

	SendClientMessage(playerid, COLOR_GREEN, "Corner: Usunieto corner.");
	return 1;
}

CMD:cornerlista(playerid, params[]) {
	new str[144], oidx, count;

	if(!Corner_IsAdmin(playerid)) return 1;

	SendClientMessage(playerid, COLOR_YELLOW, "------ Cornery ------");

	for(new i = 0; i < MAX_CORNERS; i++) {
		if(!CornerData[i][cnrUsed]) continue;

		oidx = Org_GetBySQL(CornerData[i][cnrOrg]);

		if(oidx == -1) {
			format(str, sizeof(str), "ID: %d | wolny | %.0f m od Ciebie", CornerData[i][cnrSQL], GetPlayerDistanceFromPoint(playerid, CornerData[i][cnrX], CornerData[i][cnrY], CornerData[i][cnrZ]));
		} else {
			format(str, sizeof(str), "ID: %d | organizacja: %s (ID %d) | %.0f m od Ciebie", CornerData[i][cnrSQL], OrgData[oidx][oName], CornerData[i][cnrOrg], GetPlayerDistanceFromPoint(playerid, CornerData[i][cnrX], CornerData[i][cnrY], CornerData[i][cnrZ]));
		}

		SendClientMessage(playerid, COLOR_WHITE, str);
		count++;
	}

	if(!count) SendClientMessage(playerid, COLOR_GREY, "Brak cornerow. Dodaj: /cornerstworz [ID organizacji].");
	return 1;
}

#if CORNER_TEST_STOCK
// TYMCZASOWE do czasu systemu itemow: /cornertowar [ID gracza] [nr towaru 1+] [ilosc] - daje towar do magazynu testowego
// (nie zapisuje sie w bazie; towar 0 to pole pDrugs, wiec dostaje sie go zwyklymi sposobami).
CMD:cornertowar(playerid, params[]) {
	new tokP[16], tokI[16], tokQ[16], pos, target, item, qty, str[144];

	if(!Corner_IsAdmin(playerid)) return 1;

	Corner_NextToken(params, tokP, sizeof(tokP), pos);
	Corner_NextToken(params, tokI, sizeof(tokI), pos);
	Corner_NextToken(params, tokQ, sizeof(tokQ), pos);

	if(isnull(tokP) || isnull(tokI) || isnull(tokQ) || sscanf(tokP, "u", target)) {
		SendClientMessage(playerid, COLOR_GRAD1, "Uzycie: /cornertowar [ID gracza] [nr towaru 1+] [ilosc]  (towar 0 = pDrugs)");

		for(new i = 0; i < CORNER_ITEMS; i++) {
			format(str, sizeof(str), "Towar %d: %s (cena bazowa $%d)", i, CornerItemName[i], CornerItemPrice[i]);
			SendClientMessage(playerid, COLOR_GRAD1, str);
		}
		return 1;
	}

	item = strval(tokI);
	qty = strval(tokQ);

	if(target == INVALID_PLAYER_ID || !gPlayerLogged[target]) {
		SendClientMessage(playerid, COLOR_GREY, "Corner: Nie ma takiego gracza.");
		return 1;
	}

	if(item < 1 || item >= CORNER_ITEMS || qty < 1 || qty > 100) {
		format(str, sizeof(str), "Corner: Numer towaru 1-%d, ilosc 1-100 (towar 0 to pDrugs - nie dodaje sie go tutaj).", CORNER_ITEMS - 1);
		SendClientMessage(playerid, COLOR_GREY, str);
		return 1;
	}

	CornerTestStock[target][item] += qty;

	format(str, sizeof(str), "Corner: Dodano %s x%d do magazynu testowego gracza %s.", CornerItemName[item], qty, PlayerInfo[target][pName]);
	SendClientMessage(playerid, COLOR_GREEN, str);
	return 1;
}
#endif
