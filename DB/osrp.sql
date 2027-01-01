-- phpMyAdmin SQL Dump
-- version 5.2.3
-- https://www.phpmyadmin.net/
--
-- Host: 127.0.0.1
-- Generation Time: Sty 01, 2027 at 03:41 PM
-- Wersja serwera: 10.11.19-MariaDB
-- Wersja PHP: 8.5.13

SET SQL_MODE = "NO_AUTO_VALUE_ON_ZERO";
START TRANSACTION;
SET time_zone = "+00:00";


/*!40101 SET @OLD_CHARACTER_SET_CLIENT=@@CHARACTER_SET_CLIENT */;
/*!40101 SET @OLD_CHARACTER_SET_RESULTS=@@CHARACTER_SET_RESULTS */;
/*!40101 SET @OLD_COLLATION_CONNECTION=@@COLLATION_CONNECTION */;
/*!40101 SET NAMES utf8mb4 */;

--
-- Baza danych: `osrp`
--

-- --------------------------------------------------------

--
-- Struktura tabeli dla tabeli `accounts`
--

CREATE TABLE `accounts` (
  `ID` int(3) NOT NULL,
  `Name` varchar(24) CHARACTER SET latin1 COLLATE latin1_swedish_ci NOT NULL DEFAULT 'Brak',
  `Password` varchar(65) CHARACTER SET latin1 COLLATE latin1_swedish_ci NOT NULL DEFAULT 'Brak',
  `Salt` varchar(17) CHARACTER SET latin1 COLLATE latin1_swedish_ci NOT NULL DEFAULT 'Brak',
  `IP` varchar(16) NOT NULL DEFAULT '127.0.0.1',
  `Recommender` varchar(25) CHARACTER SET latin1 COLLATE latin1_swedish_ci NOT NULL DEFAULT 'Brak',
  `Date` varchar(64) CHARACTER SET latin1 COLLATE latin1_swedish_ci NOT NULL DEFAULT 'Brak',
  `LastDate` varchar(64) CHARACTER SET latin1 COLLATE latin1_swedish_ci NOT NULL DEFAULT '''Brak''',
  `AntiCrash` int(1) NOT NULL DEFAULT 0,
  `LastCrash` int(1) NOT NULL DEFAULT 0,
  `PP` int(9) NOT NULL DEFAULT 0,
  `PendingPP` int(9) NOT NULL DEFAULT 0
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci;

-- --------------------------------------------------------

--
-- Struktura tabeli dla tabeli `atm`
--

CREATE TABLE `atm` (
  `ID` int(11) UNSIGNED NOT NULL,
  `Pos` varchar(64) NOT NULL DEFAULT '0.0,0.0,0.0',
  `Rot` float NOT NULL DEFAULT 0
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- --------------------------------------------------------

--
-- Struktura tabeli dla tabeli `atmlog`
--

CREATE TABLE `atmlog` (
  `ID` int(11) UNSIGNED NOT NULL,
  `CharID` int(11) NOT NULL,
  `Type` tinyint(3) UNSIGNED NOT NULL,
  `Amount` int(11) NOT NULL DEFAULT 0,
  `Balance` int(11) NOT NULL DEFAULT 0,
  `Target` varchar(24) NOT NULL DEFAULT '',
  `Date` timestamp NOT NULL DEFAULT current_timestamp()
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- --------------------------------------------------------

--
-- Struktura tabeli dla tabeli `bank`
--

CREATE TABLE `bank` (
  `ID` int(11) UNSIGNED NOT NULL,
  `Name` varchar(32) NOT NULL DEFAULT '',
  `Pos` varchar(64) NOT NULL DEFAULT '0.0,0.0,0.0'
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- --------------------------------------------------------

--
-- Struktura tabeli dla tabeli `bankaccount`
--

CREATE TABLE `bankaccount` (
  `ID` int(11) UNSIGNED NOT NULL,
  `CharID` int(11) NOT NULL,
  `Number` int(11) UNSIGNED NOT NULL,
  `Created` timestamp NOT NULL DEFAULT current_timestamp()
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- --------------------------------------------------------

--
-- Struktura tabeli dla tabeli `characters`
--

CREATE TABLE `characters` (
  `ID` int(11) NOT NULL,
  `AID` int(11) DEFAULT NULL,
  `Name` varchar(24) CHARACTER SET latin1 COLLATE latin1_swedish_ci NOT NULL,
  `Date` varchar(32) CHARACTER SET latin1 COLLATE latin1_swedish_ci NOT NULL DEFAULT '00/00/0000',
  `Level` int(3) NOT NULL DEFAULT 0,
  `AdminLevel` int(4) NOT NULL DEFAULT 0,
  `DonateRank` int(1) NOT NULL DEFAULT 0,
  `UpgradePoints` int(1) NOT NULL DEFAULT 0,
  `ConnectedTime` int(3) NOT NULL DEFAULT 0,
  `Registered` int(1) NOT NULL DEFAULT 0,
  `Sex` int(1) NOT NULL DEFAULT 0,
  `Age` int(2) NOT NULL DEFAULT 0,
  `Continent` int(1) NOT NULL DEFAULT 0,
  `Origin` int(1) NOT NULL DEFAULT 0,
  `CK` int(1) NOT NULL DEFAULT 0,
  `Muted` int(3) NOT NULL DEFAULT 0,
  `Respect` int(3) NOT NULL DEFAULT 0,
  `Money` int(9) NOT NULL DEFAULT 0,
  `Bank` int(9) NOT NULL DEFAULT 0,
  `Crimes` int(3) NOT NULL DEFAULT 0,
  `Kills` int(5) NOT NULL DEFAULT 0,
  `Deaths` int(5) NOT NULL DEFAULT 0,
  `Arrested` int(5) NOT NULL DEFAULT 0,
  `WantedDeaths` int(3) NOT NULL DEFAULT 0,
  `Phonebook` int(1) NOT NULL DEFAULT 0,
  `LottoNr` int(5) NOT NULL DEFAULT 0,
  `Fishes` int(9) NOT NULL DEFAULT 0,
  `BiggestFish` int(3) NOT NULL DEFAULT 0,
  `Job` int(2) NOT NULL DEFAULT 0,
  `Paycheck` int(4) NOT NULL DEFAULT 0,
  `HeadValue` int(3) NOT NULL DEFAULT 0,
  `Jailed` int(1) NOT NULL DEFAULT 0,
  `JailTime` int(3) NOT NULL DEFAULT 0,
  `Materials` int(3) NOT NULL DEFAULT 0,
  `Drugs` int(3) NOT NULL DEFAULT 0,
  `Leader` int(2) NOT NULL DEFAULT 0,
  `Member` int(2) NOT NULL DEFAULT 0,
  `FMember` int(3) NOT NULL DEFAULT 0,
  `Rank` int(3) NOT NULL DEFAULT 0,
  `Char` int(3) NOT NULL DEFAULT 0,
  `ContractTime` int(1) NOT NULL DEFAULT 0,
  `DetSkill` int(5) NOT NULL DEFAULT 0,
  `SexSkill` int(5) NOT NULL DEFAULT 0,
  `BoxSkill` int(5) NOT NULL DEFAULT 0,
  `LawSkill` int(5) NOT NULL DEFAULT 0,
  `MechSkill` int(5) NOT NULL DEFAULT 0,
  `JackSkill` int(5) NOT NULL DEFAULT 0,
  `CarSkill` int(5) NOT NULL DEFAULT 0,
  `NewsSkill` int(5) NOT NULL DEFAULT 0,
  `DrugsSkill` int(5) NOT NULL DEFAULT 0,
  `CookSkill` int(5) NOT NULL DEFAULT 0,
  `FishSkill` int(5) NOT NULL DEFAULT 0,
  `pSHealth` float NOT NULL,
  `pHealth` float NOT NULL,
  `Int` int(3) NOT NULL DEFAULT 0,
  `Local` int(3) NOT NULL DEFAULT 0,
  `Team` int(3) NOT NULL DEFAULT 0,
  `Model` int(3) NOT NULL DEFAULT 0,
  `PhoneNr` int(4) NOT NULL DEFAULT 0,
  `House` int(2) NOT NULL DEFAULT 0,
  `Bizz` int(2) NOT NULL DEFAULT 0,
  `Pos_x` float NOT NULL DEFAULT 0,
  `Pos_y` float NOT NULL DEFAULT 0,
  `Pos_z` float NOT NULL DEFAULT 0,
  `CarLic` int(1) NOT NULL DEFAULT 0,
  `FlyLic` int(1) NOT NULL DEFAULT 0,
  `BoatLic` int(1) NOT NULL DEFAULT 0,
  `FishLic` int(1) NOT NULL DEFAULT 0,
  `GunLic` int(1) NOT NULL DEFAULT 0,
  `Gun1` int(3) NOT NULL DEFAULT 0,
  `Gun2` int(3) NOT NULL DEFAULT 0,
  `Gun3` int(3) NOT NULL DEFAULT 0,
  `Gun4` int(3) NOT NULL DEFAULT 0,
  `Ammo1` int(3) NOT NULL DEFAULT 0,
  `Ammo2` int(3) NOT NULL DEFAULT 0,
  `Ammo3` int(3) NOT NULL DEFAULT 0,
  `Ammo4` int(3) NOT NULL DEFAULT 0,
  `CarTime` int(3) NOT NULL DEFAULT 0,
  `PayDay` int(5) NOT NULL DEFAULT 0,
  `PayDayHad` int(1) NOT NULL DEFAULT 0,
  `CDPlayer` int(1) NOT NULL DEFAULT 0,
  `Wins` int(3) NOT NULL DEFAULT 0,
  `Loses` int(3) NOT NULL DEFAULT 0,
  `AlcoholPerk` int(3) NOT NULL DEFAULT 0,
  `DrugPerk` int(3) NOT NULL DEFAULT 0,
  `MiserPerk` int(3) NOT NULL DEFAULT 0,
  `PainPerk` int(3) NOT NULL DEFAULT 0,
  `TraderPerk` int(3) NOT NULL DEFAULT 0,
  `Tutorial` int(1) NOT NULL DEFAULT 0,
  `Mission` int(3) NOT NULL DEFAULT 0,
  `Warnings` int(3) NOT NULL DEFAULT 0,
  `Adjustable` int(3) NOT NULL DEFAULT 0,
  `Fuel` int(3) NOT NULL DEFAULT 0,
  `Married` int(3) NOT NULL DEFAULT 0,
  `MarriedTo` varchar(24) CHARACTER SET latin1 COLLATE latin1_swedish_ci NOT NULL DEFAULT 'Brak'
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci;

-- --------------------------------------------------------

--
-- Struktura tabeli dla tabeli `corners`
--

CREATE TABLE `corners` (
  `ID` int(11) UNSIGNED NOT NULL,
  `OrgID` int(11) UNSIGNED DEFAULT NULL,
  `PosX` float NOT NULL DEFAULT 0,
  `PosY` float NOT NULL DEFAULT 0,
  `PosZ` float NOT NULL DEFAULT 0,
  `Created` int(11) UNSIGNED NOT NULL DEFAULT 0
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- --------------------------------------------------------

--
-- Struktura tabeli dla tabeli `gaspump`
--

CREATE TABLE `gaspump` (
  `ID` int(11) UNSIGNED NOT NULL,
  `stationId` int(11) UNSIGNED NOT NULL DEFAULT 0,
  `isActive` tinyint(1) UNSIGNED NOT NULL DEFAULT 1,
  `Pos` varchar(64) NOT NULL,
  `Model` int(11) NOT NULL DEFAULT 0,
  `Rot` float NOT NULL DEFAULT 0
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- --------------------------------------------------------

--
-- Struktura tabeli dla tabeli `gasstation`
--

CREATE TABLE `gasstation` (
  `ID` int(11) UNSIGNED NOT NULL,
  `OwnerID` int(11) UNSIGNED NOT NULL DEFAULT 0,
  `OwnerType` tinyint(3) UNSIGNED NOT NULL DEFAULT 0,
  `Name` varchar(32) NOT NULL DEFAULT '',
  `Price` int(11) UNSIGNED NOT NULL DEFAULT 0,
  `PetrolPrice` int(11) UNSIGNED NOT NULL DEFAULT 0,
  `DieselPrice` int(11) UNSIGNED NOT NULL DEFAULT 0,
  `Cash` int(11) NOT NULL DEFAULT 0,
  `Tax` int(11) UNSIGNED NOT NULL DEFAULT 0,
  `Earn` int(11) UNSIGNED NOT NULL DEFAULT 0,
  `Pos` varchar(64) NOT NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- --------------------------------------------------------

--
-- Struktura tabeli dla tabeli `grounditems`
--

CREATE TABLE `grounditems` (
  `ID` int(11) NOT NULL,
  `ItemID` int(11) NOT NULL,
  `Qty` int(11) NOT NULL,
  `PosX` float NOT NULL,
  `PosY` float NOT NULL,
  `PosZ` float NOT NULL,
  `Interior` int(11) NOT NULL,
  `World` int(11) NOT NULL,
  `Dropped` int(11) NOT NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci;

-- --------------------------------------------------------

--
-- Struktura tabeli dla tabeli `houseobjects`
--

CREATE TABLE `houseobjects` (
  `ID` int(11) NOT NULL,
  `HouseID` int(11) NOT NULL,
  `Model` int(11) NOT NULL,
  `X` float NOT NULL,
  `Y` float NOT NULL,
  `Z` float NOT NULL,
  `RX` float NOT NULL,
  `RY` float NOT NULL,
  `RZ` float NOT NULL,
  `Yard` int(11) NOT NULL DEFAULT 0
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci;

-- --------------------------------------------------------

--
-- Struktura tabeli dla tabeli `houses`
--

CREATE TABLE `houses` (
  `ID` int(11) NOT NULL,
  `OwnerID` int(11) NOT NULL DEFAULT 0,
  `OwnerName` varchar(24) NOT NULL DEFAULT '',
  `Price` int(11) NOT NULL,
  `Locked` int(11) NOT NULL DEFAULT 0,
  `InteriorType` int(11) NOT NULL DEFAULT 0,
  `PosX` float NOT NULL,
  `PosY` float NOT NULL,
  `PosZ` float NOT NULL,
  `PosA` float NOT NULL,
  `EntInt` int(11) NOT NULL DEFAULT 0,
  `EntWorld` int(11) NOT NULL DEFAULT 0,
  `YardMinX` float NOT NULL DEFAULT 0,
  `YardMinY` float NOT NULL DEFAULT 0,
  `YardMaxX` float NOT NULL DEFAULT 0,
  `YardMaxY` float NOT NULL DEFAULT 0,
  `Debt` int(11) NOT NULL DEFAULT 0
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci;

-- --------------------------------------------------------

--
-- Struktura tabeli dla tabeli `items`
--

CREATE TABLE `items` (
  `ID` int(5) NOT NULL,
  `OwnerID` int(5) NOT NULL DEFAULT 0,
  `OwnerType` int(1) NOT NULL DEFAULT 0,
  `Name` varchar(64) NOT NULL DEFAULT 'Brak',
  `Type` int(2) NOT NULL DEFAULT 0,
  `SubType` int(2) NOT NULL DEFAULT 0,
  `Amount` int(9) NOT NULL DEFAULT 0,
  `Pos` varchar(32) NOT NULL DEFAULT '0.0,0.0,0.0',
  `Used` tinyint(1) NOT NULL DEFAULT 0,
  `Vw` int(5) NOT NULL DEFAULT 0,
  `Int` int(5) NOT NULL DEFAULT 0
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci;

-- --------------------------------------------------------

--
-- Struktura tabeli dla tabeli `jobstats`
--

CREATE TABLE `jobstats` (
  `CharID` int(11) UNSIGNED NOT NULL,
  `JobID` int(11) UNSIGNED NOT NULL,
  `XP` int(11) UNSIGNED NOT NULL DEFAULT 0,
  `Delivered` int(11) UNSIGNED NOT NULL DEFAULT 0,
  `Earned` int(11) UNSIGNED NOT NULL DEFAULT 0,
  `QuestDay` int(11) UNSIGNED NOT NULL DEFAULT 0,
  `QuestProgress` int(11) UNSIGNED NOT NULL DEFAULT 0,
  `QuestDone` tinyint(1) UNSIGNED NOT NULL DEFAULT 0
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- --------------------------------------------------------

--
-- Struktura tabeli dla tabeli `orgmembers`
--

CREATE TABLE `orgmembers` (
  `CharID` int(11) UNSIGNED NOT NULL,
  `OrgID` int(11) UNSIGNED NOT NULL,
  `Rank` tinyint(3) UNSIGNED NOT NULL DEFAULT 1,
  `Joined` int(11) UNSIGNED NOT NULL DEFAULT 0,
  `InsideHQ` tinyint(1) UNSIGNED NOT NULL DEFAULT 0
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- --------------------------------------------------------

--
-- Struktura tabeli dla tabeli `orgranks`
--

CREATE TABLE `orgranks` (
  `OrgID` int(11) UNSIGNED NOT NULL,
  `Rank` tinyint(3) UNSIGNED NOT NULL,
  `Name` varchar(24) NOT NULL,
  `Perms` int(11) UNSIGNED NOT NULL DEFAULT 0
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- --------------------------------------------------------

--
-- Struktura tabeli dla tabeli `orgs`
--

CREATE TABLE `orgs` (
  `ID` int(11) UNSIGNED NOT NULL,
  `Name` varchar(32) NOT NULL,
  `Color` int(11) UNSIGNED NOT NULL DEFAULT 16777215,
  `Money` int(11) NOT NULL DEFAULT 0,
  `Motd` varchar(96) NOT NULL DEFAULT 'Brak',
  `HQSet` tinyint(1) UNSIGNED NOT NULL DEFAULT 0,
  `HQX` float NOT NULL DEFAULT 0,
  `HQY` float NOT NULL DEFAULT 0,
  `HQZ` float NOT NULL DEFAULT 0,
  `HQA` float NOT NULL DEFAULT 0,
  `Created` int(11) UNSIGNED NOT NULL DEFAULT 0
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- --------------------------------------------------------

--
-- Struktura tabeli dla tabeli `plants`
--

CREATE TABLE `plants` (
  `ID` int(11) NOT NULL,
  `OwnerID` int(11) NOT NULL,
  `PosX` float NOT NULL,
  `PosY` float NOT NULL,
  `PosZ` float NOT NULL,
  `RotZ` float NOT NULL DEFAULT 0,
  `Grown` int(11) NOT NULL DEFAULT 0,
  `WateredUntil` int(11) NOT NULL DEFAULT 0,
  `LastUpdate` int(11) NOT NULL DEFAULT 0,
  `Planted` int(11) NOT NULL DEFAULT 0
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci;

-- --------------------------------------------------------

--
-- Struktura tabeli dla tabeli `playeritems`
--

CREATE TABLE `playeritems` (
  `CharID` int(11) NOT NULL,
  `ItemID` int(11) NOT NULL,
  `Qty` int(11) NOT NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci;

-- --------------------------------------------------------

--
-- Struktura tabeli dla tabeli `playerweapons`
--

CREATE TABLE `playerweapons` (
  `CharID` int(11) NOT NULL,
  `Slot` int(11) NOT NULL,
  `ItemID` int(11) NOT NULL,
  `Ammo` int(11) NOT NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci;

-- --------------------------------------------------------

--
-- Struktura tabeli dla tabeli `scrapmarket`
--

CREATE TABLE `scrapmarket` (
  `Material` tinyint(3) UNSIGNED NOT NULL,
  `Roll` int(11) NOT NULL DEFAULT 1000,
  `Pressure` int(11) UNSIGNED NOT NULL DEFAULT 0,
  `Updated` int(11) UNSIGNED NOT NULL DEFAULT 0
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- --------------------------------------------------------

--
-- Struktura tabeli dla tabeli `scrapspots`
--

CREATE TABLE `scrapspots` (
  `ID` int(11) UNSIGNED NOT NULL,
  `Zone` tinyint(3) UNSIGNED NOT NULL DEFAULT 0,
  `PosX` float NOT NULL DEFAULT 0,
  `PosY` float NOT NULL DEFAULT 0,
  `PosZ` float NOT NULL DEFAULT 0
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- --------------------------------------------------------

--
-- Struktura tabeli dla tabeli `shops`
--

CREATE TABLE `shops` (
  `ID` int(11) NOT NULL,
  `Type` int(11) NOT NULL DEFAULT 0,
  `PosX` float NOT NULL,
  `PosY` float NOT NULL,
  `PosZ` float NOT NULL,
  `PosA` float NOT NULL,
  `EntInt` int(11) NOT NULL DEFAULT 0,
  `EntWorld` int(11) NOT NULL DEFAULT 0,
  `NpcX` float NOT NULL DEFAULT 0,
  `NpcY` float NOT NULL DEFAULT 0,
  `NpcZ` float NOT NULL DEFAULT 0,
  `NpcA` float NOT NULL DEFAULT 0
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci;

-- --------------------------------------------------------

--
-- Struktura tabeli dla tabeli `truckspots`
--

CREATE TABLE `truckspots` (
  `ID` int(11) UNSIGNED NOT NULL,
  `Type` tinyint(3) UNSIGNED NOT NULL DEFAULT 0,
  `Model` smallint(5) UNSIGNED NOT NULL DEFAULT 0,
  `PosX` float NOT NULL DEFAULT 0,
  `PosY` float NOT NULL DEFAULT 0,
  `PosZ` float NOT NULL DEFAULT 0,
  `PosA` float NOT NULL DEFAULT 0
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- --------------------------------------------------------

--
-- Struktura tabeli dla tabeli `vehicleitems`
--

CREATE TABLE `vehicleitems` (
  `VehID` int(11) NOT NULL,
  `ItemID` int(11) NOT NULL,
  `Qty` int(11) NOT NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci;

-- --------------------------------------------------------

--
-- Struktura tabeli dla tabeli `vehicles`
--

CREATE TABLE `vehicles` (
  `ID` int(5) NOT NULL,
  `OwnerID` int(5) NOT NULL DEFAULT 0,
  `OwnerType` int(1) NOT NULL DEFAULT 0,
  `BizID` int(5) NOT NULL DEFAULT 0,
  `AccessID` varchar(32) CHARACTER SET latin1 COLLATE latin1_swedish_ci NOT NULL DEFAULT 'Brak',
  `RentID` int(5) NOT NULL DEFAULT 0,
  `ModelID` int(3) NOT NULL DEFAULT 0,
  `EngineType` int(1) NOT NULL DEFAULT 0,
  `Color` varchar(8) CHARACTER SET latin1 COLLATE latin1_swedish_ci NOT NULL DEFAULT 'Brak',
  `Pos` varchar(32) CHARACTER SET latin1 COLLATE latin1_swedish_ci NOT NULL DEFAULT 'Brak',
  `Fuel` float NOT NULL DEFAULT 0,
  `Locked` tinyint(1) NOT NULL DEFAULT 0,
  `Engine` tinyint(1) NOT NULL DEFAULT 0,
  `EngineHp` float NOT NULL DEFAULT 0,
  `Spawned` tinyint(1) NOT NULL DEFAULT 0,
  `LightsOn` tinyint(1) NOT NULL DEFAULT 0,
  `Window` varchar(8) CHARACTER SET latin1 COLLATE latin1_swedish_ci NOT NULL DEFAULT 'Brak',
  `Accessories` int(1) NOT NULL DEFAULT 0,
  `Panels` int(4) NOT NULL DEFAULT 0,
  `Doors` int(4) NOT NULL DEFAULT 0,
  `Lights` int(4) NOT NULL DEFAULT 0,
  `Tires` int(4) NOT NULL DEFAULT 0,
  `Vw` int(9) NOT NULL DEFAULT 0,
  `Int` int(9) NOT NULL DEFAULT 0,
  `Paintjob` int(1) NOT NULL DEFAULT 0,
  `Nitro` int(4) NOT NULL DEFAULT -1,
  `Components` varchar(82) CHARACTER SET latin1 COLLATE latin1_swedish_ci NOT NULL DEFAULT 'Brak',
  `Repair` float NOT NULL DEFAULT 0,
  `Mileage` float NOT NULL DEFAULT 0,
  `Block` tinyint(1) NOT NULL DEFAULT 0,
  `Plate` varchar(32) CHARACTER SET latin1 COLLATE latin1_swedish_ci NOT NULL DEFAULT 'Brak',
  `Desc` varchar(128) NOT NULL DEFAULT 'Brak'
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci;

--
-- Indeksy dla zrzutów tabel
--

--
-- Indeksy dla tabeli `accounts`
--
ALTER TABLE `accounts`
  ADD PRIMARY KEY (`ID`);

--
-- Indeksy dla tabeli `atm`
--
ALTER TABLE `atm`
  ADD PRIMARY KEY (`ID`);

--
-- Indeksy dla tabeli `atmlog`
--
ALTER TABLE `atmlog`
  ADD PRIMARY KEY (`ID`),
  ADD KEY `idx_char` (`CharID`,`ID`);

--
-- Indeksy dla tabeli `bank`
--
ALTER TABLE `bank`
  ADD PRIMARY KEY (`ID`);

--
-- Indeksy dla tabeli `bankaccount`
--
ALTER TABLE `bankaccount`
  ADD PRIMARY KEY (`ID`),
  ADD UNIQUE KEY `uq_char` (`CharID`),
  ADD UNIQUE KEY `uq_number` (`Number`);

--
-- Indeksy dla tabeli `characters`
--
ALTER TABLE `characters`
  ADD PRIMARY KEY (`ID`),
  ADD KEY `AID` (`AID`);

--
-- Indeksy dla tabeli `corners`
--
ALTER TABLE `corners`
  ADD PRIMARY KEY (`ID`),
  ADD KEY `idx_org` (`OrgID`);

--
-- Indeksy dla tabeli `gaspump`
--
ALTER TABLE `gaspump`
  ADD PRIMARY KEY (`ID`),
  ADD KEY `idx_station` (`stationId`);

--
-- Indeksy dla tabeli `gasstation`
--
ALTER TABLE `gasstation`
  ADD PRIMARY KEY (`ID`),
  ADD KEY `idx_owner` (`OwnerType`,`OwnerID`);

--
-- Indeksy dla tabeli `grounditems`
--
ALTER TABLE `grounditems`
  ADD PRIMARY KEY (`ID`);

--
-- Indeksy dla tabeli `houseobjects`
--
ALTER TABLE `houseobjects`
  ADD PRIMARY KEY (`ID`);

--
-- Indeksy dla tabeli `houses`
--
ALTER TABLE `houses`
  ADD PRIMARY KEY (`ID`);

--
-- Indeksy dla tabeli `items`
--
ALTER TABLE `items`
  ADD PRIMARY KEY (`ID`);

--
-- Indeksy dla tabeli `jobstats`
--
ALTER TABLE `jobstats`
  ADD PRIMARY KEY (`CharID`,`JobID`);

--
-- Indeksy dla tabeli `orgmembers`
--
ALTER TABLE `orgmembers`
  ADD PRIMARY KEY (`CharID`),
  ADD KEY `idx_org_rank` (`OrgID`,`Rank`);

--
-- Indeksy dla tabeli `orgranks`
--
ALTER TABLE `orgranks`
  ADD PRIMARY KEY (`OrgID`,`Rank`);

--
-- Indeksy dla tabeli `orgs`
--
ALTER TABLE `orgs`
  ADD PRIMARY KEY (`ID`),
  ADD UNIQUE KEY `uq_org_name` (`Name`);

--
-- Indeksy dla tabeli `plants`
--
ALTER TABLE `plants`
  ADD PRIMARY KEY (`ID`),
  ADD KEY `OwnerID` (`OwnerID`);

--
-- Indeksy dla tabeli `playeritems`
--
ALTER TABLE `playeritems`
  ADD PRIMARY KEY (`CharID`,`ItemID`);

--
-- Indeksy dla tabeli `playerweapons`
--
ALTER TABLE `playerweapons`
  ADD PRIMARY KEY (`CharID`,`Slot`);

--
-- Indeksy dla tabeli `scrapmarket`
--
ALTER TABLE `scrapmarket`
  ADD PRIMARY KEY (`Material`);

--
-- Indeksy dla tabeli `scrapspots`
--
ALTER TABLE `scrapspots`
  ADD PRIMARY KEY (`ID`),
  ADD KEY `idx_zone` (`Zone`);

--
-- Indeksy dla tabeli `shops`
--
ALTER TABLE `shops`
  ADD PRIMARY KEY (`ID`);

--
-- Indeksy dla tabeli `truckspots`
--
ALTER TABLE `truckspots`
  ADD PRIMARY KEY (`ID`),
  ADD KEY `idx_type` (`Type`);

--
-- Indeksy dla tabeli `vehicleitems`
--
ALTER TABLE `vehicleitems`
  ADD PRIMARY KEY (`VehID`,`ItemID`);

--
-- Indeksy dla tabeli `vehicles`
--
ALTER TABLE `vehicles`
  ADD PRIMARY KEY (`ID`);

--
-- AUTO_INCREMENT dla zrzuconych tabel
--

--
-- AUTO_INCREMENT dla tabeli `accounts`
--
ALTER TABLE `accounts`
  MODIFY `ID` int(3) NOT NULL AUTO_INCREMENT;

--
-- AUTO_INCREMENT dla tabeli `atm`
--
ALTER TABLE `atm`
  MODIFY `ID` int(11) UNSIGNED NOT NULL AUTO_INCREMENT;

--
-- AUTO_INCREMENT dla tabeli `atmlog`
--
ALTER TABLE `atmlog`
  MODIFY `ID` int(11) UNSIGNED NOT NULL AUTO_INCREMENT;

--
-- AUTO_INCREMENT dla tabeli `bank`
--
ALTER TABLE `bank`
  MODIFY `ID` int(11) UNSIGNED NOT NULL AUTO_INCREMENT;

--
-- AUTO_INCREMENT dla tabeli `bankaccount`
--
ALTER TABLE `bankaccount`
  MODIFY `ID` int(11) UNSIGNED NOT NULL AUTO_INCREMENT;

--
-- AUTO_INCREMENT dla tabeli `characters`
--
ALTER TABLE `characters`
  MODIFY `ID` int(11) NOT NULL AUTO_INCREMENT;

--
-- AUTO_INCREMENT dla tabeli `corners`
--
ALTER TABLE `corners`
  MODIFY `ID` int(11) UNSIGNED NOT NULL AUTO_INCREMENT;

--
-- AUTO_INCREMENT dla tabeli `gaspump`
--
ALTER TABLE `gaspump`
  MODIFY `ID` int(11) UNSIGNED NOT NULL AUTO_INCREMENT;

--
-- AUTO_INCREMENT dla tabeli `gasstation`
--
ALTER TABLE `gasstation`
  MODIFY `ID` int(11) UNSIGNED NOT NULL AUTO_INCREMENT;

--
-- AUTO_INCREMENT dla tabeli `grounditems`
--
ALTER TABLE `grounditems`
  MODIFY `ID` int(11) NOT NULL AUTO_INCREMENT;

--
-- AUTO_INCREMENT dla tabeli `houseobjects`
--
ALTER TABLE `houseobjects`
  MODIFY `ID` int(11) NOT NULL AUTO_INCREMENT;

--
-- AUTO_INCREMENT dla tabeli `houses`
--
ALTER TABLE `houses`
  MODIFY `ID` int(11) NOT NULL AUTO_INCREMENT;

--
-- AUTO_INCREMENT dla tabeli `items`
--
ALTER TABLE `items`
  MODIFY `ID` int(5) NOT NULL AUTO_INCREMENT;

--
-- AUTO_INCREMENT dla tabeli `orgs`
--
ALTER TABLE `orgs`
  MODIFY `ID` int(11) UNSIGNED NOT NULL AUTO_INCREMENT;

--
-- AUTO_INCREMENT dla tabeli `plants`
--
ALTER TABLE `plants`
  MODIFY `ID` int(11) NOT NULL AUTO_INCREMENT;

--
-- AUTO_INCREMENT dla tabeli `scrapspots`
--
ALTER TABLE `scrapspots`
  MODIFY `ID` int(11) UNSIGNED NOT NULL AUTO_INCREMENT;

--
-- AUTO_INCREMENT dla tabeli `shops`
--
ALTER TABLE `shops`
  MODIFY `ID` int(11) NOT NULL AUTO_INCREMENT;

--
-- AUTO_INCREMENT dla tabeli `truckspots`
--
ALTER TABLE `truckspots`
  MODIFY `ID` int(11) UNSIGNED NOT NULL AUTO_INCREMENT;

--
-- AUTO_INCREMENT dla tabeli `vehicles`
--
ALTER TABLE `vehicles`
  MODIFY `ID` int(5) NOT NULL AUTO_INCREMENT;

--
-- Ograniczenia dla zrzutów tabel
--

--
-- Ograniczenia dla tabeli `atmlog`
--
ALTER TABLE `atmlog`
  ADD CONSTRAINT `atmlog_ibfk_1` FOREIGN KEY (`CharID`) REFERENCES `characters` (`ID`) ON DELETE CASCADE;

--
-- Ograniczenia dla tabeli `bankaccount`
--
ALTER TABLE `bankaccount`
  ADD CONSTRAINT `bankaccount_ibfk_1` FOREIGN KEY (`CharID`) REFERENCES `characters` (`ID`) ON DELETE CASCADE;

--
-- Ograniczenia dla tabeli `characters`
--
ALTER TABLE `characters`
  ADD CONSTRAINT `Characters_ibfk_1` FOREIGN KEY (`AID`) REFERENCES `accounts` (`ID`);

--
-- Ograniczenia dla tabeli `plants`
--
ALTER TABLE `plants`
  ADD CONSTRAINT `Trees_ibfk_1` FOREIGN KEY (`OwnerID`) REFERENCES `characters` (`ID`) ON DELETE CASCADE;
COMMIT;

/*!40101 SET CHARACTER_SET_CLIENT=@OLD_CHARACTER_SET_CLIENT */;
/*!40101 SET CHARACTER_SET_RESULTS=@OLD_CHARACTER_SET_RESULTS */;
/*!40101 SET COLLATION_CONNECTION=@OLD_COLLATION_CONNECTION */;
