// The mission of the SAMPLE MISSION button. Made with the editor: the lines are those of its .edn file.
class EDN_SampleMission
{
	static const string NAME = "Operation Red Smoke";

	//------------------------------------------------------------------------------------------------
	static string Text()
	{
		array<string> lines = {};
		Fill(lines);
		string text;
		foreach (string line : lines)
		{
			text += line + "\n";
		}
		if (EDN_Lang.IsSpanish())
			Spanish(text);
		return text;
	}

	//------------------------------------------------------------------------------------------------
	protected static void Spanish(inout string text)
	{
		text.Replace("OPERATION RED SMOKE: take the depot north of the runway, then destroy the two trucks at the harbour", "OPERACIÓN HUMO ROJO: tomad el depósito al norte de la pista y destruid los dos camiones del muelle");
		text.Replace("Bravo: we are moving, we cover the gate with smoke", "Bravo: avanzamos, cubrimos la puerta con humo");
		text.Replace("They have seen us! Flare over the depot", "¡Nos han visto! Bengala sobre el depósito");
		text.Replace("Depot secured. Enemy column coming from the north and the east: hold!", "Depósito asegurado. Llegan refuerzos enemigos por el norte y el este: ¡aguantad!");
		text.Replace("Enemy infantry on the road!", "¡Infantería enemiga en la carretera!");
		text.Replace("Red smoke marks the trucks at the harbour. Destroy them", "El humo rojo marca los camiones del muelle. Destruidlos");
		text.Replace("The trucks are on the quay: use the M72 or the machine gun of the HMMWV", "Los camiones están en el muelle: usad el M72 o la ametralladora del HMMWV");
		text.Replace("Both trucks destroyed!", "¡Los dos camiones destruidos!");
		text.Replace("MISSION ACCOMPLISHED", "MISIÓN CUMPLIDA");
		text.Replace("1. Take the depot", "1. Tomar el depósito");
		text.Replace("2. Destroy the trucks", "2. Destruir los camiones");
		text.Replace("Road patrol", "Patrulla");
		text.Replace("Truck hunter", "Cazacamiones");
		text.Replace("Field medic", "Medico de campo");
	}

	//------------------------------------------------------------------------------------------------
	protected static void Fill(notnull array<string> lines)
	{
		lines.Insert("SOLDIER;1;Truck hunter;0;Prefabs/Characters/Factions/BLUFOR/US_Army/Character_US_Rifleman.et;,,,,,,,,,,;Prefabs/Weapons/Launchers/M72/Launcher_M72A3.et:2,Prefabs/Weapons/Grenades/Smoke_ANM8HC.et:2");
		lines.Insert("SOLDIER;2;Field medic;0;Prefabs/Characters/Factions/BLUFOR/US_Army/Character_US_Medic.et;,,,,,,,,,,;Prefabs/Items/Medicine/SalineBag_01/SalineBag_US_01.et:2,Prefabs/Weapons/Grenades/M18/Smoke_M18_Green.et:2");
		lines.Insert("1;{5392C4D80E4B18F8}Prefabs/MP/Spawning/SpawnPoint_FFA.et;Spawn Point (BLUFOR);1262;39;2127;40;5;0;0;0;0;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;;;0;0;;;0;0;;0;;0;;3");
		lines.Insert("2;{5392C4D80E4B18F8}Prefabs/MP/Spawning/SpawnPoint_FFA.et;Spawn Point (BLUFOR);1267;39;2121;40;5;0;0;0;0;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;;;0;0;;;0;0;;0;;0;;3");
		lines.Insert("3;{0FC1D6E9B592F75D}Prefabs/Props/Military/Arsenal/AmmoBoxes/US/AmmoBoxArsenal_Equipment_US.et;Equipment box;1271;39;2132;40;3;4;0;0;0;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;;;0;0;;;0;0;;0;;0;1,2;3");
		lines.Insert("4;{1A942A9E6D0CD0F2}Prefabs/Props/Military/Arsenal/AmmoBoxes/US/AmmoBoxArsenal_Explosives_US.et;Explosives box;1275;39;2128;40;3;4;0;0;0;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;;;0;0;;Prefabs/Weapons/Launchers/M72/Launcher_M72A3.et:1,Prefabs/Weapons/Grenades/Grenade_M67.et:1;0;0;;0;;0;;3");
		lines.Insert("5;{3EA6F47D95867114}Prefabs/Vehicles/Wheeled/M998/M1025_armed_M2HB.et;Armed HMMWV;1284;39;2138;40;2;0;0;0;0;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;;;0;0;;;0;0;;0;;0;;3");
		lines.Insert("6;{F649585ABB3706C4}Prefabs/Vehicles/Wheeled/M151A2/M151A2.et;Jeep;1293;39;2130;40;2;0;0;0;0;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;;;0;0;;;0;0;;0;;0;;3");
		lines.Insert("7;{84E5BBAB25EA23E5}Prefabs/Groups/BLUFOR/Group_US_FireTeam.et;Bravo;1318;39;2152;60;1;0;0;0;0;25;0;0;0;1;0;2;0;0;;0;0;0;;0;0;;;0;0;;;0;0;;0;;0;;3");
		lines.Insert("8;{750A8D1695BD6998}Prefabs/AI/Waypoints/AIWaypoint_Move.et;Move;1418;38.4375;2192;0;4;4;0;7;0;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;;;0;0;;;0;0;;0;;0;;3");
		lines.Insert("9;{750A8D1695BD6998}Prefabs/AI/Waypoints/AIWaypoint_Move.et;Move;1452;36.125;2262;0;4;4;0;7;0;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;;;0;0;;;0;0;;0;;0;;3");
		lines.Insert("10;{750A8D1695BD6998}Prefabs/AI/Waypoints/AIWaypoint_Move.et;Move;1418;36.0625;2288;0;4;4;0;7;0;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;;;0;0;;;0;0;;0;;0;;3");
		lines.Insert("11;{CE97215CE55CF734}Prefabs/AI/Waypoints/AIWaypoint_DeploySmokeCover.et;DeploySmokeCover;1402;36.1875;2322;0;4;4;0;7;0;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;;;0;0;;;0;0;;0;;0;;3");
		lines.Insert("12;{1B0E3436C30FA211}Prefabs/AI/Waypoints/AIWaypoint_Attack.et;Attack;1396;36.0312;2352;0;4;4;0;7;0;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;;;0;0;;;0;0;;0;;0;;3");
		lines.Insert("13;{36ED7C150D5BB654}Prefabs/AI/Waypoints/AIWaypoint_Heal.et;Heal;1386;36.2188;2366;0;4;4;0;7;0;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;;;0;0;;;0;0;;0;;0;;3");
		lines.Insert("14;{93291E72AC23930F}Prefabs/AI/Waypoints/AIWaypoint_Defend.et;Defend;1384;36.3125;2374;0;4;4;0;7;0;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;;;0;0;;;0;0;;0;;0;;3");
		lines.Insert("15;{CB58D90EA14430AD}Prefabs/Groups/OPFOR/Group_USSR_SentryTeam.et;Gate guards;1403;36.0312;2339;180;1;1;0;0;0;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;;;0;0;;;0;0;;0;;0;;3");
		lines.Insert("16;{657590C1EC9E27D3}Prefabs/Groups/OPFOR/Group_USSR_LightFireTeam.et;Yard guards;1368;36.8125;2388;180;1;1;0;0;0;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;;;0;0;;;0;0;;0;;0;;3");
		lines.Insert("17;{93291E72AC23930F}Prefabs/AI/Waypoints/AIWaypoint_Defend.et;Defend;1376;36.375;2378;0;4;4;0;16;0;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;;;0;0;;;0;0;;0;;0;;3");
		lines.Insert("18;{A2F75E45C66B1C0A}Prefabs/Groups/OPFOR/Group_USSR_MachineGunTeam.et;Machine gun;1391;36.1875;2364;180;1;1;0;0;0;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;;;0;0;;;0;0;;0;;0;;3");
		lines.Insert("19;{93291E72AC23930F}Prefabs/AI/Waypoints/AIWaypoint_Defend.et;Defend;1392;36.1562;2358;0;4;4;0;18;0;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;;;0;0;;;0;0;;0;;0;;3");
		lines.Insert("20;{CB58D90EA14430AD}Prefabs/Groups/OPFOR/Group_USSR_SentryTeam.et;Road patrol;1436;36.4688;2408;180;1;1;0;0;0;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;;;0;0;;;0;0;;0;;0;;3");
		lines.Insert("21;{22A875E30470BD4F}Prefabs/AI/Waypoints/AIWaypoint_Patrol.et;Patrol;1438;36.5312;2350;0;4;4;0;20;0;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;;;0;0;;;0;0;;0;;0;;3");
		lines.Insert("22;{22A875E30470BD4F}Prefabs/AI/Waypoints/AIWaypoint_Patrol.et;Patrol;1436;36.5938;2425;0;4;4;0;20;0;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;;;0;0;;;0;0;;0;;0;;3");
		lines.Insert("23;{35BD6541CBB8AC08}Prefabs/AI/Waypoints/AIWaypoint_Cycle.et;Cycle;1437;36.8594;2428;0;4;4;0;20;0;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;;;0;0;;;0;0;;0;;0;;3");
		lines.Insert("24;{30ED11AA4F0D41E5}Prefabs/Groups/OPFOR/Group_USSR_FireGroup.et;Counterattack;1530;39.875;2345;270;1;1;0;0;0;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;;;0;0;;;0;0;;0;;0;;3");
		lines.Insert("25;{B3E7B8DC2BAB8ACC}Prefabs/AI/Waypoints/AIWaypoint_SearchAndDestroy.et;SearchAndDestroy;1398;35.8438;2362;0;4;4;0;24;0;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;;;0;0;;;0;0;;0;;0;;3");
		lines.Insert("26;{16C1F16C9B053801}Prefabs/Vehicles/Wheeled/Ural4320/Ural4320_transport.et;QRF truck;1455;37.5781;2440;180;2;1;0;0;0;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;;;0;0;;;0;0;;0;;0;;3");
		lines.Insert("27;{9FFEF10757E742EB}Prefabs/Characters/Factions/OPFOR/USSR_Army/Character_USSR_Crew.et;Crew;1455;37.5781;2440;180;0;1;1;0;26;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;;;0;0;;;0;1;;0;;0;;3");
		lines.Insert("28;{DCB41B3746FDD1BE}Prefabs/Characters/Factions/OPFOR/USSR_Army/Character_USSR_Rifleman.et;Rifleman;1455;37.5781;2440;180;0;1;1;0;26;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;;;0;0;;;0;3;;0;;0;;3");
		lines.Insert("29;{DCB41B3746FDD1BE}Prefabs/Characters/Factions/OPFOR/USSR_Army/Character_USSR_Rifleman.et;Rifleman;1455;37.5781;2440;180;0;1;1;0;26;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;;;0;0;;;0;3;;0;;0;;3");
		lines.Insert("30;{DCB41B3746FDD1BE}Prefabs/Characters/Factions/OPFOR/USSR_Army/Character_USSR_Rifleman.et;Rifleman;1455;37.5781;2440;180;0;1;1;0;26;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;;;0;0;;;0;3;;0;;0;;3");
		lines.Insert("31;{DCB41B3746FDD1BE}Prefabs/Characters/Factions/OPFOR/USSR_Army/Character_USSR_Rifleman.et;Rifleman;1455;37.5781;2440;180;0;1;1;0;26;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;;;0;0;;;0;3;;0;;0;;3");
		lines.Insert("32;{DCB41B3746FDD1BE}Prefabs/Characters/Factions/OPFOR/USSR_Army/Character_USSR_Rifleman.et;Rifleman;1455;37.5781;2440;180;0;1;1;0;26;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;;;0;0;;;0;3;;0;;0;;3");
		lines.Insert("33;{DCB41B3746FDD1BE}Prefabs/Characters/Factions/OPFOR/USSR_Army/Character_USSR_Rifleman.et;Rifleman;1455;37.5781;2440;180;0;1;1;0;26;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;;;0;0;;;0;3;;0;;0;;3");
		lines.Insert("34;{DCB41B3746FDD1BE}Prefabs/Characters/Factions/OPFOR/USSR_Army/Character_USSR_Rifleman.et;Rifleman;1455;37.5781;2440;180;0;1;1;0;26;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;;;0;0;;;0;3;;0;;0;;3");
		lines.Insert("35;{DCB41B3746FDD1BE}Prefabs/Characters/Factions/OPFOR/USSR_Army/Character_USSR_Rifleman.et;Rifleman;1455;37.5781;2440;180;0;1;1;0;26;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;;;0;0;;;0;3;;0;;0;;3");
		lines.Insert("36;{DCB41B3746FDD1BE}Prefabs/Characters/Factions/OPFOR/USSR_Army/Character_USSR_Rifleman.et;Rifleman;1455;37.5781;2440;180;0;1;1;0;26;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;;;0;0;;;0;3;;0;;0;;3");
		lines.Insert("37;{DCB41B3746FDD1BE}Prefabs/Characters/Factions/OPFOR/USSR_Army/Character_USSR_Rifleman.et;Rifleman;1455;37.5781;2440;180;0;1;1;0;26;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;;;0;0;;;0;3;;0;;0;;3");
		lines.Insert("38;{DCB41B3746FDD1BE}Prefabs/Characters/Factions/OPFOR/USSR_Army/Character_USSR_Rifleman.et;Rifleman;1455;37.5781;2440;180;0;1;1;0;26;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;;;0;0;;;0;3;;0;;0;;3");
		lines.Insert("39;{DCB41B3746FDD1BE}Prefabs/Characters/Factions/OPFOR/USSR_Army/Character_USSR_Rifleman.et;Rifleman;1455;37.5781;2440;180;0;1;1;0;26;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;;;0;0;;;0;3;;0;;0;;3");
		lines.Insert("40;{DCB41B3746FDD1BE}Prefabs/Characters/Factions/OPFOR/USSR_Army/Character_USSR_Rifleman.et;Rifleman;1455;37.5781;2440;180;0;1;1;0;26;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;;;0;0;;;0;3;;0;;0;;3");
		lines.Insert("41;{DCB41B3746FDD1BE}Prefabs/Characters/Factions/OPFOR/USSR_Army/Character_USSR_Rifleman.et;Rifleman;1455;37.5781;2440;180;0;1;1;0;26;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;;;0;0;;;0;3;;0;;0;;3");
		lines.Insert("42;{D9B91FAB817A6033}Prefabs/Vehicles/Wheeled/Ural4320/Ural4320_transport_covered.et;Supply truck 1;1478;1.125;1850;60;2;1;0;0;0;25;0;0;0;1;0;0;0;0;;0;1;0;;0;0;;;0;0;;;0;0;;0;;0;;3");
		lines.Insert("43;{D9B91FAB817A6033}Prefabs/Vehicles/Wheeled/Ural4320/Ural4320_transport_covered.et;Supply truck 2;1456;1.125;1812;30;2;1;0;0;0;25;0;0;0;1;0;0;0;0;;0;1;0;;0;0;;;0;0;;;0;0;;0;;0;;3");
		lines.Insert("44;{4BE795374BE3D67E}Prefabs/Props/Industrial/BarrelFuel_01_closed.et;Fuel;1474;1.125;1847;0;3;4;0;0;0;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;;;0;0;;;0;0;;0;;0;;3");
		lines.Insert("45;{4BE795374BE3D67E}Prefabs/Props/Industrial/BarrelFuel_01_closed.et;Fuel;1475;1.125;1846;0;3;4;0;0;0;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;;;0;0;;;0;0;;0;;0;;3");
		lines.Insert("46;{4BE795374BE3D67E}Prefabs/Props/Industrial/BarrelFuel_01_closed.et;Fuel;1459;1.125;1810;0;3;4;0;0;0;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;;;0;0;;;0;0;;0;;0;;3");
		lines.Insert("47;{657590C1EC9E27D3}Prefabs/Groups/OPFOR/Group_USSR_LightFireTeam.et;Harbour patrol;1468;1.125;1834;30;1;1;0;0;0;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;;;0;0;;;0;0;;0;;0;;3");
		lines.Insert("48;{22A875E30470BD4F}Prefabs/AI/Waypoints/AIWaypoint_Patrol.et;Patrol;1486;1.84375;1866;0;4;4;0;47;0;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;;;0;0;;;0;0;;0;;0;;3");
		lines.Insert("49;{22A875E30470BD4F}Prefabs/AI/Waypoints/AIWaypoint_Patrol.et;Patrol;1464;1.125;1832;0;4;4;0;47;0;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;;;0;0;;;0;0;;0;;0;;3");
		lines.Insert("50;{35BD6541CBB8AC08}Prefabs/AI/Waypoints/AIWaypoint_Cycle.et;Cycle;1465;1.125;1834;0;4;4;0;47;0;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;;;0;0;;;0;0;;0;;0;;3");
		lines.Insert("51;{CB58D90EA14430AD}Prefabs/Groups/OPFOR/Group_USSR_SentryTeam.et;Harbour guards;1466;9.6875;1902;0;1;1;0;0;0;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;;;0;0;;;0;0;;0;;0;;3");
		lines.Insert("52;{93291E72AC23930F}Prefabs/AI/Waypoints/AIWaypoint_Defend.et;Defend;1468;8.875;1900;0;4;4;0;51;0;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;;;0;0;;;0;0;;0;;0;;3");
		lines.Insert("53;;Alarm flare;1385;36.3125;2372;0;7;4;0;0;0;40;1;0;0;1;0;0;0;0;;0;0;0;;0;0;;;7;6;;;0;0;;0;;0;;3");
		lines.Insert("54;;Depot secured;1386;36.2812;2352;0;7;4;0;0;0;40;1;0;0;1;0;0;0;0;;0;0;0;;0;0;;;2;6;;;0;0;;0;;0;;3");
		lines.Insert("55;;Red smoke: truck 1;1483;1.125;1856;0;7;4;0;0;0;40;1;0;0;1;0;0;0;0;;0;0;0;;0;0;;;1;6;;;0;0;;0;;0;;3");
		lines.Insert("56;;Red smoke: truck 2;1452;1.125;1806;0;7;4;0;0;0;40;1;0;0;1;0;0;0;0;;0;0;0;;0;0;;;1;6;;;0;0;;0;;0;;3");
		lines.Insert("57;;Artillery;1470;37.5625;2330;0;7;4;0;0;0;35;1;0;0;1;0;0;0;0;;0;0;0;;0;0;;;5;6;;;0;0;;0;;0;;3");
		lines.Insert("58;;Fuel explosion;1475;1.125;1846;0;7;4;0;0;0;40;1;0;0;1;0;0;0;0;;0;0;0;;0;0;;;8;6;;;0;0;;0;;0;;3");
		lines.Insert("59;;Briefing;1270;39;2128;0;6;4;0;0;0;40;5;0;0;1;0;0;0;0;;0;0;0;;0;6;OPERATION RED SMOKE: take the depot north of the runway, then destroy the two trucks at the harbour;;0;0;;;0;0;;0;;0;;3");
		lines.Insert("60;;Bravo advances;1395;39;2190;0;6;4;0;8;0;45;5;1;0;1;0;0;0;0;;0;0;0;;0;0;Bravo: we are moving, we cover the gate with smoke;;0;0;;;0;0;;0;;0;;3");
		lines.Insert("61;;Alarm;1400;36.0312;2350;0;6;4;0;0;0;62;0;0;0;1;0;0;0;0;;0;0;0;;0;0;They have seen us! Flare over the depot;53;0;0;;;0;0;;0;;0;;3");
		lines.Insert("62;;Depot taken;1360;36.6562;2330;0;6;4;0;63;0;5;0;1;0;1;0;0;0;0;;0;0;1;15,16,18;1;2;Depot secured. Enemy column coming from the north and the east: hold!;54,57,55,56;0;0;24;;0;0;;0;;0;;3");
		lines.Insert("63;{750A8D1695BD6998}Prefabs/AI/Waypoints/AIWaypoint_Move.et;Move;1452;37.5625;2345;0;4;4;0;27;0;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;;;0;0;;;0;0;;0;;0;;3");
		lines.Insert("64;;QRF gets out;1452;37.5938;2352;0;6;4;0;0;0;25;1;0;0;1;0;0;0;0;;0;0;0;26;0;0;Enemy infantry on the road!;;0;0;;;0;0;26;0;;0;;3");
		lines.Insert("65;;Red smoke;1365;36.5625;2330;0;6;4;0;0;0;5;0;0;0;1;0;0;0;0;;0;0;1;15,16,18;1;25;Red smoke marks the trucks at the harbour. Destroy them;;0;0;;;0;0;;0;;0;;3");
		lines.Insert("66;;Harbour;1470;6.96875;1890;0;6;4;0;0;0;45;5;0;0;1;0;0;0;0;;0;0;0;;0;0;The trucks are on the quay: use the M72 or the machine gun of the HMMWV;;0;0;;;0;0;;0;;0;;3");
		lines.Insert("67;;Trucks destroyed;1440;14.1562;1830;0;6;4;0;0;0;5;0;0;0;1;0;0;0;0;;0;0;1;42,43;1;1;Both trucks destroyed!;58;0;0;;;0;0;;0;;0;;3");
		lines.Insert("68;;End;1445;11.2812;1830;0;6;4;0;0;0;5;0;2;0;1;0;0;0;0;;0;0;1;42,43,15,16,18;1;14;MISSION ACCOMPLISHED;;0;0;;;0;0;;0;;0;;3");
		lines.Insert("69;;Map marker;1262;39;2125;0;8;4;0;0;0;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;Base;;2;0;;;0;0;;0;;0;;3");
		lines.Insert("70;;Map marker;1385;36.2344;2365;0;8;4;0;0;0;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;1. Take the depot;;0;0;;;0;0;;0;;0;;3");
		lines.Insert("71;;Map marker;1470;1.125;1840;0;8;4;0;0;0;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;2. Destroy the trucks;;0;0;;;0;0;;0;;0;;3");
		lines.Insert("72;;Map marker;1438;36.8438;2400;0;8;4;0;0;0;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;Road patrol;;1;0;;;0;0;;0;;0;;3");
		lines.Insert("73;;Map marker;1318;39;2152;0;8;4;0;0;0;25;0;0;0;1;0;0;0;0;;0;0;0;;0;0;Bravo;;2;0;;;0;0;;0;;0;;3");
	}
}
