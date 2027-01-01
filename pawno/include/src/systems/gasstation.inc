#define MAX_GAS_STATIONS 50
#define MAX_GAS_PUMPS 200


enum stationInfo {
	gsId,
	gsOwnerId,
	gsOwnerType,
	gsName[32],
	gsPrice,
	gsPetrolPrice,
	gsDieselPrice,
	gsCash,
	gsTax,
	gsEarn,
	Float:gsPos[3],
	gsPickupId

};

enum gaspumpInfo {
	gpId,
	gpStationId,
	bool:gpIsActive,
	Float:gpPos[3]
};

new GasStationInfo[MAX_GAS_STATIONS][stationInfo];
new GasPumpInfo[MAX_GAS_PUMPS][gaspumpInfo];


stock InitGasStationData() {
	printf("[STACJE PALIW] laduje stacje paliw...");
	
	new id;
	new posStr[24];
	
	queryStr[0] = EOS;
	format(queryStr, sizeof(queryStr), "SELECT `ID`, `OwnerID`, `OwnerType`, `Name`, `Price`, `PetrolPrice`, `DieselPrice`, `Cash`, `Tax`, `Earn`, `Pos` FROM `GasStation`");
	mysql_query(queryStr);

	mysql_store_result();
	
	if(mysql_result_stored()) {
		while(mysql_fetch_row(queryStr, "|")) {
			id++;

			sscanf(queryStr, "p<|>iiis[32]iiiiiis[24]",
			GasStationInfo[id][gsId],
			GasStationInfo[id][gsOwnerId],
			GasStationInfo[id][gsOwnerType],
			GasStationInfo[id][gsName],
			GasStationInfo[id][gsPrice],
			GasStationInfo[id][gsPetrolPrice],
			GasStationInfo[id][gsDieselPrice],
			GasStationInfo[id][gsCash],
			GasStationInfo[id][gsTax],
			GasStationInfo[id][gsEarn],
			posStr);
		
			sscanf(posStr, "p<,>fff", GasStationInfo[id][gsPos][0], GasStationInfo[id][gsPos][1],  GasStationInfo[id][gsPos][2]);
			GasStationInfo[id][gsPickupId] = CreateDynamicPickup(1239, 1, GasStationInfo[id][gsPos][0], GasStationInfo[id][gsPos][1], GasStationInfo[id][gsPos][2], 0, 0, -1, 100.0);
			
			
		
		}
	}

	printf("[STACJE PALIW] Wczytano %i stacji paliw.", id);

	mysql_free_result();

	return 1;
}

stock InitGasPumpData() {
	printf("[STACJE PALIW] laduje dystrybutory...");
	
	new id;
	new posStr[24];
	
	queryStr[0] = EOS;
	format(queryStr, sizeof(queryStr), "SELECT `ID`, `stationId`, `isActive`, `Pos` FROM `GasPump`");
	mysql_query(queryStr);

	mysql_store_result();
	
	if(mysql_result_stored()) {
		while(mysql_fetch_row(queryStr, "|")) {
			id++;

			sscanf(queryStr, "p<|>iiis[24]",
			GasPumpInfo[id][gpId],
			GasPumpInfo[id][gpStationId],
			GasPumpInfo[id][gpIsActive],
			posStr);
		
			sscanf(posStr, "p<,>fff", GasStationInfo[id][gsPos][0], GasStationInfo[id][gsPos][1],  GasStationInfo[id][gsPos][2]);
			
			
			Iter_Add(GasPumpItter, id);
		
		}
	}

	printf("[STACJE PALIW] Wczytano %i dystrybutorow.", id);

	mysql_free_result();

	return 1;
}

stock GetClosestGasPump(playerid) {
	new gaspumpid = -1;
	new Float:distance = 5.0;
	new Float:X[2], Float:Y[2], Float:Z[2];

	GetPlayerPos(playerid, X[0], Y[0], Z[0]);

	foreach(new i : GasPump_Iter) {
		if(!IsDynamicObjectStreamedIn(i, playerid)) {
			continue;
		}

		GetDynamicObjectPos(i, X[1], Y[1], Z[1]);

		new Float:current_dist = Distance(X[0], Y[0], Z[0], X[1], Y[1], Z[1]);

		if(distance > current_dist) {
			distance = current_dist;
			gaspumpid = i;
		}
	}
	return gaspumpid;
}
