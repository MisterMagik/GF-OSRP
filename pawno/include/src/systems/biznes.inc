/*
	Project: GodFather
	File name: business_system.inc
*/

stock UpdateBusinessLabel(idx) {
	if(BusinessData[idx][bID] == 0) return 0;

	if(BusinessData[idx][bLabel] != Text3D:INVALID_3DTEXT_ID) Delete3DTextLabel(BusinessData[idx][bLabel]);

	queryStr[0] = EOS;
	format(queryStr, sizeof(queryStr), "{33CCFF}%s{FFFFFF}\nWłaściciel: %s\nStatus: %s\n{FFFF00}Wpisz /wejdz", 
		BusinessData[idx][bName], BusinessData[idx][bOwner], (BusinessData[idx][bOpen] == 1 ? ("{00FF00}Otwarty") : ("{FF0000}Zamknięty")));

	BusinessData[idx][bLabel] = Create3DTextLabel(queryStr, -1, BusinessData[idx][bPosEnt][0], BusinessData[idx][bPosEnt][1], BusinessData[idx][bPosEnt][2] + 0.5, 15.0, 0, 0);
	return 1;
}

stock InitBusinessData() {
	printf("[BIZNES] Ladowanie danych...");
	new id = 0;
	queryStr[0] = EOS;
	format(queryStr, sizeof(queryStr), "SELECT `id`,`name`,`owner`,`type`,`ent_x`,`ent_y`,`ent_z`,`ext_x`,`ext_y`,`ext_z`,`vault`,`products`,`open`,`interior` FROM `businesses` LIMIT %d", MAX_BUSINESSES);
	mysql_query(queryStr);
	mysql_store_result();

	if(mysql_result_stored()) {
		while(mysql_fetch_row(queryStr, "|")) {
			sscanf(queryStr, "p<|>is[64]s[24]iffffffiiii",
				BusinessData[id][bID], BusinessData[id][bName], BusinessData[id][bOwner], BusinessData[id][bType],
				BusinessData[id][bPosEnt][0], BusinessData[id][bPosEnt][1], BusinessData[id][bPosEnt][2],
				BusinessData[id][bPosExt][0], BusinessData[id][bPosExt][1], BusinessData[id][bPosExt][2],
				BusinessData[id][bVault], BusinessData[id][bProducts], BusinessData[id][bOpen], BusinessData[id][bInterior]);

			BusinessData[id][bWorld] = BusinessData[id][bID];
			BusinessData[id][bPickup] = CreatePickup(1239, 1, BusinessData[id][bPosEnt][0], BusinessData[id][bPosEnt][1], BusinessData[id][bPosEnt][2], 0);
			UpdateBusinessLabel(id);
			id++;
		}
	}
	mysql_free_result();
	return 1;
}

stock SaveBusinessData(idx) {
	queryStr[0] = EOS;
	format(queryStr, sizeof(queryStr), "UPDATE `businesses` SET `vault`='%d',`products`='%d',`open`='%d' WHERE `id`='%d'",
		BusinessData[idx][bVault], BusinessData[idx][bProducts], BusinessData[idx][bOpen], BusinessData[idx][bID]);
	mysql_query(queryStr);
	return 1;
}