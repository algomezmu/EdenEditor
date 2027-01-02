// EN / ES interface language. The source strings are English; in Spanish mode every text the UI draws
// goes through Tr(), which swaps known phrases (longest first, whole words only) and keeps the rest.
class EDN_Lang
{
	static bool s_bSpanish;
	protected static bool s_bLoaded;
	protected static ref array<string> s_aEn = new array<string>();
	protected static ref array<string> s_aEs = new array<string>();
	protected static ref map<string, string> s_mCache = new map<string, string>();
	protected static const string LANG_FILE = "$profile:EdenScenarios/lang.txt";

	//------------------------------------------------------------------------------------------------
	static bool IsSpanish()
	{
		if (!s_bLoaded)
			Load();
		return s_bSpanish;
	}

	//------------------------------------------------------------------------------------------------
	protected static void Load()
	{
		s_bLoaded = true;
		FileHandle fh = FileIO.OpenFile(LANG_FILE, FileMode.READ);
		if (!fh)
			return;
		string line;
		if (fh.ReadLine(line) >= 0)
			s_bSpanish = line == "es";
		fh.Close();
	}

	//------------------------------------------------------------------------------------------------
	static void Toggle()
	{
		if (!s_bLoaded)
			Load();
		s_bSpanish = !s_bSpanish;
		s_mCache.Clear();

		FileIO.MakeDirectory("$profile:EdenScenarios");
		FileHandle fh = FileIO.OpenFile(LANG_FILE, FileMode.WRITE);
		if (!fh)
			return;
		if (s_bSpanish)
			fh.WriteLine("es");
		else
			fh.WriteLine("en");
		fh.Close();
	}

	//------------------------------------------------------------------------------------------------
	static string ButtonLabel()
	{
		if (IsSpanish())
			return "IDIOMA: ES";
		return "LANG: EN";
	}

	//------------------------------------------------------------------------------------------------
	// A text that begins with RAW is a name of the game or of the user: it is shown as it is.
	static const string RAW = "~";

	//------------------------------------------------------------------------------------------------
	// A text in both languages, without the table.
	static string Say(string english, string spanish)
	{
		if (IsSpanish())
			return RAW + spanish;
		return RAW + english;
	}

	//------------------------------------------------------------------------------------------------
	static string Tr(string text)
	{
		if (text.StartsWith(RAW))
			return text.Substring(1, text.Length() - 1);

		if (text.IsEmpty() || !IsSpanish())
			return text;

		string cached;
		if (s_mCache.Find(text, cached))
			return cached;

		if (s_aEn.IsEmpty())
			BuildTable();

		string result = text;
		for (int e = 0; e < s_aEn.Count(); e++)
			result = ReplaceWord(result, s_aEn[e], s_aEs[e]);

		s_mCache.Insert(text, result);
		return result;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool IsLetter(string c)
	{
		string lower = c;
		lower.ToLower();
		return "abcdefghijklmnopqrstuvwxyz".Contains(lower);
	}

	//------------------------------------------------------------------------------------------------
	protected static string UpperEs(string text)
	{
		string up = text;
		up.ToUpper();
		up.Replace("á", "Á");
		up.Replace("é", "É");
		up.Replace("í", "Í");
		up.Replace("ó", "Ó");
		up.Replace("ú", "Ú");
		up.Replace("ñ", "Ñ");
		return up;
	}

	//------------------------------------------------------------------------------------------------
	protected static string ReplaceWord(string text, string key, string es)
	{
		string lowerText = text;
		lowerText.ToLower();
		if (lowerText.IndexOf(key) < 0)
			return text;

		int keyLen = key.Length();
		bool leftWord = IsLetter(key.Substring(0, 1));
		bool rightWord = IsLetter(key.Substring(keyLen - 1, 1));

		int from = 0;
		int guard = 0;
		while (guard < 40)
		{
			guard++;
			int at = lowerText.IndexOfFrom(from, key);
			if (at < 0)
				break;

			int end = at + keyLen;
			bool ok = true;
			if (leftWord && at > 0 && IsLetter(lowerText.Substring(at - 1, 1)))
				ok = false;
			if (rightWord && end < lowerText.Length() && IsLetter(lowerText.Substring(end, 1)))
				ok = false;
			if (!ok)
			{
				from = at + 1;
				continue;
			}

			string orig = text.Substring(at, keyLen);
			string origUp = orig;
			origUp.ToUpper();
			string origLow = orig;
			origLow.ToLower();

			string rep = es;
			if (orig == origUp && orig != origLow)
			{
				rep = UpperEs(es);
			}
			else
			{
				string first = orig.Substring(0, 1);
				string firstUp = first;
				firstUp.ToUpper();
				string firstLow = first;
				firstLow.ToLower();
				if (first == firstUp && first != firstLow)
				{
					string head = rep.Substring(0, 1);
					head.ToUpper();
					rep = head + rep.Substring(1, rep.Length() - 1);
				}
			}

			text = text.Substring(0, at) + rep + text.Substring(end, text.Length() - end);
			lowerText = text;
			lowerText.ToLower();
			from = at + rep.Length();
		}
		return text;
	}

	//------------------------------------------------------------------------------------------------
	// Keeps the table ordered by length (longest first) so whole sentences win over their words.
	protected static void Add(string en, string es)
	{
		string key = en;
		key.ToLower();
		int len = key.Length();
		int at = s_aEn.Count();
		for (int i = 0; i < s_aEn.Count(); i++)
		{
			if (s_aEn[i].Length() < len)
			{
				at = i;
				break;
			}
		}
		s_aEn.InsertAt(key, at);
		s_aEs.InsertAt(es, at);
	}

	//------------------------------------------------------------------------------------------------
	protected static void BuildTable()
	{
		// Whole sentences first: the single words below would translate parts of them.
		Add("switches on:", "activa:");
		Add("switches off:", "desactiva:");
		Add("completes:", "cumple:");
		Add("that vehicle has no driver: press driver + gunners first.", "Ese vehículo no tiene conductor: pulsa antes CONDUCTOR + ARTILLEROS.");
		Add("seat: auto", "asiento: automático");
		Add("select an object first.", "Selecciona antes un objeto.");
		Add("lines: selection", "líneas: selección");
		Add("lines: all", "líneas: todas");
		Add("lines: off", "líneas: ninguna");
		Add("only the lines of what you select are shown.", "Solo se ven las líneas de lo que selecciones.");
		Add("the lines are hidden.", "Las líneas están ocultas.");
		Add("all the lines are shown.", "Se ven todas las líneas.");
		Add("the selected object is not linked to anything.", "El objeto seleccionado no está enlazado a nada.");
		Add("linked to (", "enlazado a (");
		Add("next:", "siguiente:");
		Add("previous:", "anterior:");
		Add("order for:", "orden para:");
		Add("fired by:", "lo activa:");
		Add("releases:", "libera:");
		Add("launches:", "lanza:");
		Add("shows:", "muestra:");
		Add("empties:", "vacía:");
		Add("they board:", "suben a:");
		Add("boards:", "hace subir a:");
		Add("inside of:", "dentro de:");
		Add("waypoint:", "waypoint:");
		Add("on board:", "a bordo:");
		Add("trigger:", "trigger:");
		Add("same group:", "mismo grupo:");
		Add("%1 is editing too.", "%1 también está editando.");
		Add("%1 stopped editing.", "%1 ha dejado de editar.");
		Add("%1 started the mission.", "%1 ha iniciado la misión.");
		Add("%1 stopped the mission.", "%1 ha parado la misión.");
		Add("%1 is working on that object. Click it again to take it.", "%1 está trabajando con ese objeto. Haz clic otra vez para cogerlo tú.");
		Add("%1 has that object now.", "%1 tiene ahora ese objeto.");
		Add("You took the object from %1.", "Le has cogido el objeto a %1.");
		Add("undone, except what somebody else changed after you.", "Deshecho, salvo lo que otra persona cambió después.");
		Add("redone, except what somebody else changed.", "Rehecho, salvo lo que otra persona ha cambiado.");
		Add("another editor is trying a unit: wait, or press stop.", "Otro editor está probando una unidad: espera o pulsa PARAR.");
		Add("you are not an editor any more.", "Ya no eres editor.");
		Add("you can edit the mission now: double-press backspace to open the editor.", "Ya puedes editar la misión: pulsa RETROCESO dos veces para abrir el editor.");
		Add("somebody else is editing too: press new again to empty the mission for everybody.", "Hay otra persona editando: pulsa NUEVO otra vez para vaciar la misión para todos.");
		Add("somebody else is editing too: press load again to change the mission for everybody.", "Hay otra persona editando: pulsa CARGAR otra vez para cambiar la misión para todos.");
		Add("the admins of the server edit the mission together.", "Los administradores del servidor editan la misión juntos.");
		Add("choose which players may edit the mission with you.", "Elige qué jugadores pueden editar la misión contigo.");
		Add("what somebody has selected cannot be changed by the others.", "Lo que uno tiene seleccionado no lo pueden cambiar los demás.");
		Add("nobody else is here.", "No hay nadie más.");
		Add("editor, in the game", "EDITOR, EN LA PARTIDA");
		Add("can edit: no", "PUEDE EDITAR: NO");
		Add("can edit: yes", "PUEDE EDITAR: SÍ");
		Add("mission files: copy the .edn file to the folder below and press refresh.", "Archivos de misión: copia el .edn en la carpeta de abajo y pulsa ACTUALIZAR.");
		Add("the clipboard has no mission: copy the whole text of the file first.", "El portapapeles no tiene una misión: copia antes todo el texto del archivo.");
		Add("the mission you have open will be replaced: press again to go on.", "Se sustituirá la misión que tienes abierta: pulsa otra vez para seguir.");
		Add("to launch it later, pick it in the window of a trigger.", "Para lanzarlo más tarde, elígelo en la ventana de un trigger.");
		Add("the mission is running: press stop first.", "La misión está en marcha: pulsa PARAR antes.");
		Add("stop the mission first (it is running).", "Para antes la misión (está en marcha).");
		Add("stop the mission first.", "Para antes la misión.");
		Add("paste the text in a message or a file.", "Pega el texto en un mensaje o un archivo.");
		Add("documents/my games/armareforger/profile/edenscenarios", "Documentos/My Games/ArmaReforger/profile/EdenScenarios");
		Add("one grenade (about a minute)", "UNA GRANADA (un minuto más o menos)");
		Add("only by hand or a trigger", "SOLO A MANO O CON UN TRIGGER");
		Add("until the mission ends", "HASTA QUE ACABE LA MISIÓN");
		Add("when its trigger fires", "CUANDO SALTE SU TRIGGER");
		Add("with the mission", "CON LA MISIÓN");
		Add("import and share", "Importar y compartir");
		Add("sample mission", "MISIÓN DE EJEMPLO");
		Add("paste mission", "PEGAR MISIÓN");
		Add("copy mission", "COPIAR MISIÓN");
		Add("imported mission", "Misión importada");
		Add("effects removed.", "Efectos quitados.");
		Add("live edit", "EDICIÓN EN VIVO");
		Add("smoke lasts", "EL HUMO DURA");
		Add("stays there:", "SE QUEDA:");
		Add("as usual", "LO NORMAL");
		Add("save keeps it.", "GUARDAR la conserva.");
		Add("starts", "EMPIEZA");
		Add("always", "SIEMPRE");
		Add("click the vehicle and the units or groups that get into it. the vehicle waits for them. click empty ground (or right-click) when done.", "Haz clic en el vehículo y en las unidades o grupos que suben a él. El vehículo los espera. Clic en suelo vacío (o clic derecho) al terminar.");
		Add("no soldiers yet. press new, choose a character on the right and change what he wears and carries.", "Aún no hay soldados. Pulsa NUEVO, elige un personaje a la derecha y cambia lo que viste y lleva.");
		Add("the files are on this pc, in profile/edensoldiers. importing adds to the list and changes nothing that is there.", "Los archivos están en este PC, en profile/EdenSoldiers. Importar añade a la lista y no cambia lo que ya hay.");
		Add("there are no configured soldiers yet: make one with soldiers (top bar).", "Aún no hay soldados configurados: crea uno con SOLDADOS (barra superior).");
		Add("things do not fit: give him a bigger backpack or fewer things.", "cosas no caben: dale una mochila mayor o menos cosas.");
		Add("that file exists. press the same button again to overwrite it.", "Ese archivo existe. Pulsa otra vez el mismo botón para sobrescribirlo.");
		Add("soldiers copied as text. send it to anybody who edits.", "soldados copiados como texto. Envíaselo a quien edite.");
		Add("reading the equipment of the game and the mods:", "Leyendo el equipo del juego y de los mods:");
		Add("has no seat for the whole group: the rest stays outside.", "no tiene asiento para todo el grupo: el resto se queda fuera.");
		Add("his character belongs to a mod that is not loaded.", "Su personaje es de un mod que no está cargado.");
		Add("click the terrain. hold shift to place several.", "haz clic en el terreno. Mantén Mayús para colocar varios.");
		Add("things belong to mods that are not loaded.", "cosas son de mods que no están cargados.");
		Add("part of the equipment could not be taken.", "No se ha podido coger parte del equipo.");
		Add("nothing added to what he already carries.", "Nada añadido a lo que ya lleva.");
		Add("soldier deleted. undo brings him back.", "Soldado borrado. DESHACER lo recupera.");
		Add("there are no soldiers to export.", "No hay soldados que exportar.");
		Add("there are no soldiers in it.", "No contiene soldados.");
		Add("the list of soldiers is full.", "La lista de soldados está llena.");
		Add("type a name for the file first.", "Escribe antes un nombre para el archivo.");
		Add("the file cannot be written.", "No se puede escribir el archivo.");
		Add("the file cannot be read.", "No se puede leer el archivo.");
		Add("left out: the list is full.", "fuera: la lista está llena.");
		Add("one of the two has to stay on.", "Una de las dos tiene que seguir activa.");
		Add("pick a unit, a group or the vehicle.", "Elige una unidad, un grupo o el vehículo.");
		Add("they will get into", "Subirán a");
		Add("will get in when the trigger fires", "subirá cuando salte el disparador");
		Add("will get in. now click the vehicle.", "subirá. Ahora haz clic en el vehículo.");
		Add("now click the units.", "Ahora haz clic en las unidades.");
		Add("in the list", "en la lista");
		Add("this box does not offer that.", "Esta caja no ofrece eso.");
		Add("you are too far from the box.", "Estás demasiado lejos de la caja.");
		Add("you are now equipped as:", "Ahora vas equipado como:");
		Add("your squad is full.", "Tu escuadra está llena.");
		Add("not possible now.", "Ahora no es posible.");
		Add("joins you.", "se une a ti.");
		Add("were already here.", "ya estaban.");
		Add("soldiers added.", "soldados añadidos.");
		Add("%1 of your groups added.", "%1 grupos tuyos añadidos.");
		Add("%1 of them belong to mods that are not loaded.", "%1 son de mods que no están cargados.");
		Add("Your group %1 is placed: %2 soldiers.", "Grupo %1 colocado: %2 soldados.");
		Add("Shift: click again to place another one.", "Mayús: haz clic otra vez para colocar otro.");
		Add("exported:", "Exportado:");
		Add("what the players find in it", "LO QUE ENCUENTRAN LOS JUGADORES");
		Add("add things", "AÑADIR");
		Add("soldier joins the player:", "EL SOLDADO SE UNE:");
		Add("take the equipment:", "COGER EL EQUIPO:");
		Add("take his equipment", "COGER SU EQUIPO");
		Add("he comes with me", "QUE VENGA CONMIGO");
		Add("what he has", "LO QUE LLEVA");
		Add("all he has", "TODO LO QUE LLEVA");
		Add("choose a soldier", "ELIGE UN SOLDADO");
		Add("getting dressed...", "Vistiéndose...");
		Add("soldiers in the box:", "SOLDADOS EN LA CAJA:");
		Add("change his equipment...", "CAMBIAR SU EQUIPO...");
		Add("configured soldiers", "SOLDADOS CONFIGURADOS");
		Add("configured soldier:", "SOLDADO CONFIGURADO:");
		Add("the vehicle is missing:", "FALTA EL VEHÍCULO:");
		Add("pick units and vehicle", "ELEGIR UNIDADES Y VEHÍCULO");
		Add("units get in", "SUBEN UNIDADES");
		Add("export / import", "EXPORTAR / IMPORTAR");
		Add("export the chosen one", "EXPORTAR EL ELEGIDO");
		Add("export to a file", "EXPORTAR A UN ARCHIVO");
		Add("export all", "EXPORTAR TODOS");
		Add("without files", "SIN ARCHIVOS");
		Add("copy all as text", "COPIAR COMO TEXTO");
		Add("paste soldiers", "PEGAR SOLDADOS");
		Add("import: click a file", "IMPORTAR: clic en un archivo");
		Add("no files yet.", "Aún no hay archivos.");
		Add("my soldiers", "Mis soldados");
		Add("offer all", "OFRECER TODOS");
		Add("offer none", "NO OFRECER");
		Add("in the box", "En la caja");
		Add("place on the map", "COLOCAR EN EL MAPA");
		Add("as the character", "COMO EL PERSONAJE");
		Add("(nothing)", "(nada)");
		Add("(none)", "(ninguno)");
		Add("soldiers", "SOLDADOS");
		Add("crew: only soldiers get out", "TRIPULACIÓN: SOLO BAJAN LOS SOLDADOS");
		Add("crew: stay inside", "TRIPULACIÓN: SE QUEDA DENTRO");
		Add("crew: ai decides", "TRIPULACIÓN: DECIDE LA IA");
		Add("in a vehicle: get out in combat", "EN VEHÍCULO: BAJA EN COMBATE");
		Add("in a vehicle: as the vehicle", "EN VEHÍCULO: LO QUE DIGA EL VEHÍCULO");
		Add("in a vehicle: stay inside", "EN VEHÍCULO: SE QUEDA DENTRO");
		Add("add driver and gunners", "AÑADIR CONDUCTOR Y ARTILLEROS");
		Add("driver + gunners", "CONDUCTOR + ARTILLEROS");
		Add("fill all seats", "LLENAR ASIENTOS");
		Add("everybody out", "QUE BAJEN TODOS");
		Add("get out now", "BAJAR AHORA");
		Add("go to (f)", "IR ALLÍ (F)");
		Add("soldiers get out", "BAJAN LOS SOLDADOS");
		Add("pick vehicles in view", "ELEGIR VEHÍCULOS EN VISTA");
		Add("people inside", "personas dentro");
		Add("its mod is not loaded", "Su mod no está cargado");
		Add("mod not loaded", "mod no cargado");
		Add("search placed objects", "Buscar objetos colocados");
		Add("search every category and mod", "Buscar en todas las categorías y mods");
		Add("type here", "Escribe aquí");
		Add("mod: all", "MOD: TODOS");
		Add("(in", "(en");
		Add("all mods", "TODOS LOS MODS");
		Add("favour.", "FAVOR.");
		Add("recent", "RECIENTE");
		Add("add to favourites", "AÑADIR A FAVORITOS");
		Add("remove favourite", "QUITAR FAVORITO");
		Add("point at an entry to see it here", "Pasa el ratón por un objeto para verlo aquí");
		Add("no picture for this entry", "Sin imagen para este elemento");
		Add("no favourites yet. pick an entry and press add to favourites.", "Aún no hay favoritos. Elige un elemento y pulsa AÑADIR A FAVORITOS.");
		Add("nothing placed yet.", "Aún no has colocado nada.");
		Add("added to the favourites:", "Añadido a favoritos:");
		Add("removed from the favourites:", "Quitado de favoritos:");
		Add("pick an entry of the list first.", "Elige antes un elemento de la lista.");
		Add("reading mods...", "Leyendo mods...");
		Add("entries", "elementos");
		Add("soldiers added to the vehicle.", "soldados añadidos al vehículo.");
		Add("no free seat for them.", "No quedan asientos libres para ellos.");
		Add("more: add another word", "más: añade otra palabra");
		Add("more: open that tab", "más: abre esa pestaña");
		Add("right click: menu   hold: look   del: delete", "Clic derecho: menú   Mantener: mirar   Supr: borrar");
		Add("ctrl+z / ctrl+y: undo / redo   f: go to", "Ctrl+Z / Ctrl+Y: deshacer / rehacer   F: ir allí");
		Add("nothing to undo.", "Nada que deshacer.");
		Add("nothing to redo.", "Nada que rehacer.");
		Add("undone.", "Deshecho.");
		Add("redone.", "Rehecho.");
		Add("undo", "DESHACER");
		Add("redo", "REHACER");
		Add(": click the terrain. hold shift to place several.", ": haz clic en el terreno. Mantén Mayús para colocar varios.");
		Add("shift: click again to place another one.", "Mayús: haz clic otra vez para colocar otro.");
		Add("nobody leaves this vehicle, and the driver follows his waypoints even under fire.", "Nadie sale de este vehículo y el conductor sigue sus waypoints incluso bajo fuego.");
		Add("the ai of the game decides when they get out.", "La IA del juego decide cuándo bajan.");
		Add("in combat the soldiers get out; driver and gunners never do, and the driver keeps following his waypoints.", "En combate bajan los soldados; conductor y artilleros nunca, y el conductor sigue sus waypoints.");
		Add("they stay inside in combat and stop to fight; they leave a vehicle that burns or cannot move.", "En combate siguen dentro y paran a luchar; solo salen si el vehículo arde o no puede moverse.");
		Add("in combat this soldier gets out when he is a passenger; a driver or gunner stays.", "En combate este soldado baja si es pasajero; el conductor o artillero se queda.");
		Add("click vehicles: their soldiers get out when the trigger fires, driver and gunners stay. click empty ground (or right-click) when done.", "Haz clic en vehículos: sus soldados bajan al dispararse, conductor y artilleros se quedan. Clic en suelo vacío (o clic derecho) al terminar.");
		Add("will get out when the trigger fires", "bajarán cuando se dispare");
		Add("the soldiers of", "Los soldados de");
		Add("pick a vehicle.", "Elige un vehículo.");
		Add("seat: any", "ASIENTO: CUALQUIERA");
		Add("seat: driver", "ASIENTO: CONDUCTOR");
		Add("seat: gunner", "ASIENTO: ARTILLERO");
		Add("seat: passenger", "ASIENTO: PASAJERO");
		Add("move, ignore enemies", "Mover sin parar por enemigos");
		Add("get in nearest vehicle", "Subir al vehículo más cercano");
		Add("observation post", "Puesto de observación");
		Add("smoke cover", "Cortina de humo");

		// Top bar and general
		Add("save", "guardar");
		Add("leave the game?", "¿SALIR DE LA PARTIDA?");
		Add("what is not saved in a mission is lost.", "Lo que no esté guardado en una misión se pierde.");
		Add("the mission is running: it ends for all the players.", "La misión está en marcha: termina para todos los jugadores.");
		Add("save first", "GUARDAR ANTES");
		Add("editors", "EDITORES");
		Add("only plays", "SOLO JUEGA");
		Add("nothing", "NADA");
		Add("leave", "SALIR");
		Add("stay", "QUEDARME");
		Add("exit", "SALIR");
		Add("drag to turn him", "Arrastra para girarlo");
		Add("stop: what was changed during the mission was removed. redo brings it back.", "STOP: se ha quitado lo que cambiaste durante la misión. REHACER lo recupera.");
		Add("missions", "misiones");
		Add("mission", "misión");
		Add("new scenario.", "Escenario nuevo.");
		Add("new", "nuevo");
		Add("export", "exportar");
		Add("(not saved)", "(sin guardar)");
		Add("play as", "jugar como");
		Add("start", "iniciar");
		Add("stop", "parar");
		Add("join", "unirse");
		Add("editing", "editando");
		Add("playing", "jugando");
		Add("entities", "entidades");
		Add("selection", "selección");
		Add("create", "crear");
		Add("up", "sub");
		Add("dn", "baj");
		Add("load", "cargar");
		Add("refresh", "actualizar");
		Add("copy", "copiar");
		Add("delete", "borrar");
		Add("deleted", "eliminados");
		Add("copied", "copiados");
		Add("close", "cerrar");
		Add("done", "hecho");
		Add("name", "nombre");
		Add("multi", "multi");
		Add("ready.", "Listo.");

		// Left panel and selection
		Add("nothing placed yet. pick an item in create, then click the terrain.", "Aún no hay nada. Elige algo en CREAR y haz clic en el terreno.");
		Add("no entity matches the search.", "Ninguna entidad coincide con la búsqueda.");
		Add("nothing in this category.", "Nada en esta categoría.");
		Add("no entry matches the search.", "Ninguna entrada coincide con la búsqueda.");
		Add("nothing selected", "Nada seleccionado");
		Add("linked to", "enlazado a");
		Add("destroy trigger:", "Disparador de destrucción:");
		Add("object(s) to destroy", "objeto(s) a destruir");
		Add("area trigger", "Disparador de área");
		Add("unit filter:", "filtro de unidades:");
		Add("in vehicle", "en vehículo");
		Add("yaw", "rumbo");
		Add("group", "grupo");
		Add("dead", "muerto");
		Add("locked by", "bloqueado por");
		Add("locked", "bloqueado");
		Add("(not linked)", "(sin enlazar)");
		Add("click: select", "clic: seleccionar");
		Add("drag: move", "arrastrar: mover");
		Add("alt + drag: change altitude", "Alt + arrastrar: cambiar altitud");
		Add("drop a unit on a vehicle: sit inside", "Suelta una unidad en un vehículo: sube");
		Add("orange handle: rotate (shift: 15 deg)", "Asa naranja: girar (Mayús: 15 grados)");
		Add("shift+click or multi: multi-select", "Mayús+clic o MULTI: selección múltiple");
		Add("rmb click: menu", "clic der.: menú");
		Add("rmb hold: look", "mantener der.: mirar");
		Add("del: delete", "Supr: borrar");

		// Sections, tabs, categories
		Add("units", "unidades");
		Add("groups", "grupos");
		Add("vehicles", "vehículos");
		Add("objects", "objetos");
		Add("triggers", "disparadores");
		Add("effects", "efectos");
		Add("markers", "marcadores");
		Add("systems", "sistemas");
		Add("civilian", "civil");
		Add("independent present", "Independiente presente");
		Add("independent", "independiente");
		Add("any faction", "cualquier facción");
		Add("BACK TO SOLDIER", "VOLVER AL SOLDADO");
		Add("PLAY AS only works while editing: press STOP first, or play as your own soldier.", "JUGAR COMO solo funciona al editar: pulsa PARAR antes, o juega con tu propio soldado.");
		Add("BOX:", "CAJA:");
		Add("PLACE THIS BOX ON THE MAP", "COLOCAR ESTA CAJA EN EL MAPA");
		Add("The players take the configured soldiers from it. Press BOX to choose another type.", "Los jugadores cogen de ella los soldados configurados. Pulsa CAJA para elegir otro tipo.");
		Add("TYPES OF BOX", "TIPOS DE CAJA");
		Add("Make a soldier first (NEW): the box offers the configured soldiers.", "Crea antes un soldado (NUEVO): la caja ofrece los soldados configurados.");
		Add("Placing the box: click the terrain.", "Colocando la caja: haz clic en el terreno.");
		Add("It offers every configured soldier: right-click it to change that.", "Ofrece todos los soldados configurados: clic derecho en ella para cambiarlo.");
		Add("Right click: menu (in this list: go there)   Del: delete", "Clic der.: menú (en esta lista: ir allí)   Supr: borrar");
		Add("default", "predeterminado");
		Add("custom", "personalizado");
		Add("spawn point", "Punto de aparición");
		Add("vanilla", "Vanilla");

		// Right panel
		Add("tool: none (click objects to select)", "Herramienta: ninguna (clic en objetos para seleccionar)");
		Add("no tool: click an object to select it.", "Sin herramienta: haz clic en un objeto para seleccionarlo.");
		Add("no tool", "sin herram.");
		Add("placing", "Colocando");
		Add(": click the terrain to place it once.", ": haz clic en el terreno para colocarlo una vez.");

		// Context menu
		Add("role:", "ROL:");
		Add("state: dead", "ESTADO: MUERTO");
		Add("state: alive", "ESTADO: VIVO");
		Add("vehicle: locked", "VEHÍCULO: BLOQUEADO");
		Add("vehicle: unlocked", "VEHÍCULO: DESBLOQUEADO");
		Add("select crew", "SELECCIONAR TRIPULACIÓN");
		Add("edit...", "EDITAR...");
		Add("fire now (test)", "DISPARAR YA (prueba)");
		Add("fire now", "DISPARAR YA");
		Add("get out", "BAJAR");
		Add("link wp", "ENLAZAR WP");
		Add("sel grp", "SEL. GRUPO");
		Add("rot +15", "GIRAR +15");
		Add("rot -15", "GIRAR -15");
		Add("ungroup", "DESAGRUPAR");
		Add("stand", "de pie");
		Add("crouch", "agachado");
		Add("prone", "tumbado");
		Add("sprint", "esprintar");
		Add("stance", "postura");
		Add("speed", "velocidad");
		Add("behaviour", "comportamiento");
		Add("behavior", "comportamiento");
		Add("walk", "caminar");
		Add("run", "correr");
		Add("return fire", "devolver fuego");
		Add("hold fire", "alto el fuego");
		Add("fire at will", "fuego libre");

		// Statuses
		Add("quick menu:", "Menú rápido:");
		Add("rotating: drag around the object, release to confirm.", "Girando: arrastra alrededor del objeto y suelta para confirmar.");
		Add("altitude: drag up / down, release to confirm.", "Altitud: arrastra arriba / abajo y suelta para confirmar.");
		Add("selection cleared.", "Selección borrada.");
		Add("nothing under the cursor.", "No hay nada bajo el cursor.");
		Add("select a unit or group first (click it), then click the terrain to place its waypoint.", "Selecciona antes una unidad o grupo (haz clic) y luego haz clic en el terreno para colocar su waypoint.");
		Add("could not place", "No se pudo colocar");
		Add("(see log).", "(ver registro).");
		Add("not assigned: select a unit first next time, or use link wp.", "Sin asignar: la próxima vez selecciona antes una unidad o usa ENLAZAR WP.");
		Add("link cancelled (no unit or group under the cursor).", "Enlace cancelado (no hay unidad ni grupo bajo el cursor).");
		Add("link cancelled.", "Enlace cancelado.");
		Add("selection finished.", "Selección terminada.");
		Add("placed", "Colocado");
		Add("objects selected.", "objetos seleccionados.");
		Add("objects selected", "objetos seleccionados");
		Add("selected", "seleccionado");
		Add("drag to move.", "arrastra para mover.");
		Add("object(s) updated.", "objeto(s) actualizado(s).");
		Add("unit(s) moved into", "unidad(es) movida(s) a");
		Add("unit(s) got out of their vehicle.", "unidad(es) bajaron de su vehículo.");
		Add("object(s) (delete key).", "objeto(s) (tecla Supr).");
		Add("object(s).", "objeto(s).");
		Add("rotated", "Girado");
		Add("grouped", "Agrupadas");
		Add("units (group", "unidades (grupo");
		Add("removed", "Quitadas");
		Add("units from their groups.", "unidades de sus grupos.");
		Add("the selected object is not in a group.", "El objeto seleccionado no está en un grupo.");
		Add("select two or more units (shift+click or multi) to group them.", "Selecciona dos o más unidades (Mayús+clic o MULTI) para agruparlas.");
		Add("play as: first select a character or group (click it in the viewport or in the entities list).", "JUGAR COMO: primero selecciona un personaje o grupo (clic en la vista o en la lista de ENTIDADES).");
		Add("multi on: clicks add / remove objects from the selection.", "MULTI activo: los clics añaden / quitan objetos de la selección.");
		Add("multi off.", "MULTI desactivado.");
		Add("the mission is running: press stop to edit.", "La misión está en marcha: pulsa PARAR para editar.");
		Add("start: place a spawn point first (systems tab), players need one to join.", "INICIAR: coloca antes un punto de aparición (pestaña SISTEMAS), los jugadores lo necesitan para entrar.");
		Add("mission started: players are deploying.", "Misión iniciada: los jugadores están desplegando.");
		Add("only the host can start the mission.", "Solo el anfitrión puede iniciar la misión.");
		Add("only the host can stop the mission.", "Solo el anfitrión puede parar la misión.");
		Add("only the host can join from the editor.", "Solo el anfitrión puede unirse desde el editor.");
		Add("loadout: pick a faction first.", "EQUIPO: elige antes una facción.");
		Add("this vehicle has no crew.", "Este vehículo no tiene tripulación.");
		Add("crew member(s) selected.", "tripulante(s) seleccionado(s).");
		Add("effect fired (remove leftovers clears smoke and wrecks).", "Efecto lanzado (QUITAR RESTOS limpia humo y restos).");
		Add("effect fired.", "Efecto lanzado.");
		Add("click units, vehicles or objects to add / remove them. click empty ground (or right-click) when done.", "Haz clic en unidades, vehículos u objetos para añadirlos / quitarlos. Haz clic en suelo vacío (o clic derecho) al terminar.");
		Add("click the waypoint this trigger unlocks: its group waits there until the trigger fires.", "Haz clic en el waypoint que libera este disparador: su grupo espera allí hasta que se dispare.");
		Add("click effect markers to add / remove them. click empty ground (or right-click) when done.", "Haz clic en marcadores de efecto para añadirlos / quitarlos. Haz clic en suelo vacío (o clic derecho) al terminar.");
		Add("click the waypoint this trigger should release (anything else cancels).", "Haz clic en el waypoint que debe liberar este disparador (cualquier otra cosa cancela).");
		Add("click the unit or group that should follow this waypoint (anything else cancels).", "Haz clic en la unidad o grupo que debe seguir este waypoint (cualquier otra cosa cancela).");
		Add("link wp: select a waypoint (or a trigger) first.", "ENLAZAR WP: selecciona antes un waypoint (o un disparador).");
		Add("select a waypoint or a trigger first.", "Selecciona antes un waypoint o un disparador.");
		Add("a trigger can only be linked to a waypoint (it releases it when it fires).", "Un disparador solo se enlaza a un waypoint (lo libera al dispararse).");
		Add("a waypoint can only be linked to a unit or a group.", "Un waypoint solo se enlaza a una unidad o a un grupo.");
		Add("select a trigger first.", "Selecciona antes un disparador.");
		Add("pick a unit, group, vehicle or object.", "Elige una unidad, grupo, vehículo u objeto.");
		Add("pick an effect marker (create one in the effects tab).", "Elige un marcador de efecto (créalo en la pestaña EFECTOS).");
		Add("trigger", "disparador");
		Add("will release waypoint", "liberará el waypoint");
		Add("already playing.", "Ya se está jugando.");
		Add("already editing.", "Ya se está editando.");
		Add("save failed: type a name first.", "Error al guardar: escribe antes un nombre.");
		Add("save failed: \"mission\" is reserved for export, pick another name.", "Error al guardar: \"mission\" está reservado para EXPORTAR, elige otro nombre.");
		Add("save failed: cannot write", "Error al guardar: no se puede escribir");
		Add("export failed: cannot write", "Error al exportar: no se puede escribir");
		Add("load failed: cannot read", "Error al cargar: no se puede leer");
		Add("nothing to delete.", "Nada que borrar.");
		Add("baked into the addon", "incluido en el addon");

		// Missions dialog
		Add("saved missions", "misiones guardadas");
		Add("no saved missions yet. type a name and press save.", "Aún no hay misiones guardadas. Escribe un nombre y pulsa GUARDAR.");
		Add("click a mission to select it. saving over an existing name asks first.", "Haz clic en una misión para seleccionarla. Guardar sobre un nombre existente pregunta antes.");
		Add("list refreshed:", "Lista actualizada:");
		Add("mission(s).", "misión(es).");
		Add("type a name first.", "Escribe antes un nombre.");
		Add("already exists: press save again to overwrite it.", "ya existe: pulsa GUARDAR otra vez para sobrescribirla.");
		Add("pick a saved mission in the list first.", "Elige antes una misión guardada de la lista.");
		Add("stop the test first (it is running).", "Detén antes la prueba (se está ejecutando).");
		Add("press delete again to erase", "Pulsa BORRAR otra vez para eliminar");
		Add("for good", "definitivamente");
		Add("(open now)", "(abierta ahora)");

		// Trigger / effect / marker windows
		Add("map marker:", "Marcador de mapa:");
		Add("map marker", "marcador de mapa");
		Add("effect", "efecto");
		Add("type", "tipo");
		Add("kind", "clase");
		Add("area radius", "radio de área");
		Add("activated by", "activado por");
		Add("(replaced by the unit filter)", "(sustituido por el filtro de unidades)");
		Add("unit filter", "filtro de unidades");
		Add("objects to destroy", "objetos a destruir");
		Add("area (units inside)", "ÁREA (unidades dentro)");
		Add("destroyed objects", "objetos destruidos");
		Add("clear list", "vaciar lista");
		Add("pick in view", "elegir en vista");
		Add("remove leftovers", "quitar restos");
		Add("match", "coincidir");
		Add("any one of the list", "cualquiera de la lista");
		Add("all of the list", "todos de la lista");
		Add("repeat", "repetir");
		Add("every time the condition starts", "cada vez que empieza la condición");
		Add("only once", "solo una vez");
		Add("no delay", "sin retraso");
		Add("delay", "retraso");
		Add("then", "entonces");
		Add("pick the waypoint in view", "elegir el waypoint en vista");
		Add("unlocks waypoint", "libera waypoint");
		Add("(change)", "(cambiar)");
		Add("preset message", "mensaje predefinido");
		Add("or your own text", "o tu propio texto");
		Add("launch effects", "lanzar efectos");
		Add("create effects in the create panel (effects tab), then pick them here.", "Crea efectos en el panel CREAR (pestaña EFECTOS) y elígelos aquí.");
		Add("a trigger launches this effect when it fires (pick it in the trigger window).", "Un disparador lanza este efecto al dispararse (elígelo en su ventana).");
		Add("shells", "proyectiles");
		Add("spread radius", "radio de dispersión");
		Add("test", "prueba");
		Add("text on the map", "texto en el mapa");
		Add("the marker appears on the map (m) while the scenario runs. empty text = kind name.", "El marcador aparece en el mapa (M) durante el escenario. Texto vacío = nombre de la clase.");

		// Trigger types, effects, markers
		Add("blufor present", "BLUFOR presente");
		Add("opfor present", "OPFOR presente");
		Add("civilian present", "Civil presente");
		Add("anyone present", "Cualquiera presente");
		Add("player present", "Jugador presente");
		Add("unit / object destroyed", "Unidad / objeto destruido");
		Add("message only", "Solo mensaje");
		Add("release waypoint", "Liberar waypoint");
		Add("end scenario", "Terminar escenario");
		Add("objective completed", "Objetivo completado");
		Add("area secured", "Zona asegurada");
		Add("enemy contact", "Contacto enemigo");
		Add("reinforcements are on their way", "Los refuerzos están en camino");
		Add("mission accomplished", "Misión cumplida");
		Add("mission failed", "Misión fallida");
		Add("(no message)", "(sin mensaje)");
		Add("smoke screen (shells)", "Cortina de humo (proyectiles)");
		Add("smoke (white)", "Humo (blanco)");
		Add("smoke (red)", "Humo (rojo)");
		Add("smoke (green)", "Humo (verde)");
		Add("smoke (yellow)", "Humo (amarillo)");
		Add("smoke (purple)", "Humo (morado)");
		Add("artillery strike", "Ataque de artillería");
		Add("flare", "Bengala");
		Add("explosion", "Explosión");
		Add("objective", "Objetivo");
		Add("enemy", "Enemigo");
		Add("friendly", "Aliado");

		// Equipment window, reveal units, spawn point loadout
		Add("faction:", "FACCIÓN:");
		Add("loadout:", "EQUIPO:");
		Add("equipment...", "EQUIPAMIENTO...");
		Add("equipment", "equipamiento");
		Add("reveal units", "REVELAR UNIDADES");
		Add("search", "buscar");
		Add("more", "más");
		Add("catalog:", "CATÁLOGO:");
		Add("catalog", "catálogo");
		Add("items", "elementos");
		Add("< page", "< PÁG.");
		Add("page >", "PÁG. >");
		Add("page", "página");
		Add("of", "de");
		Add("no equipment list found for this scenario.", "No hay lista de equipamiento en este escenario.");
		Add("in the box (at the start of the mission)", "EN LA CAJA (al inicio de la misión)");
		Add("empty the box", "VACIAR LA CAJA");
		Add("copy list (as text)", "COPIAR LISTA (como texto)");
		Add("paste list (adds)", "PEGAR LISTA (añade)");
		Add("copy puts the list on the clipboard and in profile/edenequipment.txt; paste reads the clipboard (or that file).", "COPIAR deja la lista en el portapapeles y en profile/EdenEquipment.txt; PEGAR lee el portapapeles (o ese archivo).");
		Add("click an item to add one. the prop needs an inventory; the items appear when the mission starts.", "Haz clic en un elemento para añadirlo. El objeto necesita un inventario; los elementos aparecen al iniciar la misión.");
		Add("listed units / groups are hidden when the mission starts and appear where they were placed when this trigger fires.", "Las unidades / grupos de la lista están ocultos al iniciar la misión y aparecen donde se colocaron cuando se dispara este disparador.");
		Add("click units or groups to hide them until the trigger fires. click empty ground (or right-click) when done.", "Haz clic en unidades o grupos para ocultarlos hasta que se dispare el disparador. Haz clic en suelo vacío (o clic derecho) al terminar.");
		Add("select a prop first.", "Selecciona antes un objeto.");
		Add("pick a unit or a group.", "Elige una unidad o un grupo.");
		Add("this prop has no inventory: the list is ignored.", "Este objeto no tiene inventario: la lista se ignora.");
		Add("players cannot see this prop's storage (arsenal box). use a crate to hand out items.", "Los jugadores no ven el almacén de este objeto (caja de arsenal). Usa una caja para repartir objetos.");
		Add("inventory found (capacity", "Inventario encontrado (capacidad");
		Add(": players can open it.", ": los jugadores pueden abrirlo.");
		Add("is already in the list of", "ya está en la lista de");
		Add("added to", "añadido a");
		Add("kinds of equipment copied", "tipos de equipamiento copiados");
		Add("lines of equipment added.", "líneas de equipamiento añadidas.");
		Add("clipboard", "portapapeles");
		Add("kinds", "tipos");

		// Run, save and export statuses
		Add("play:", "INICIO:");
		Add("objects running.", "objetos en marcha.");
		Add("stop:", "PARADA:");
		Add("restored", "restaurados");
		Add("saved", "Guardados");
		Add("objects as", "objetos como");
		Add("exported", "Exportados");
		Add("spawn points", "puntos de aparición");
		Add("warning: no spawn point placed, players cannot join.", "Aviso: no hay punto de aparición, los jugadores no pueden entrar.");
		Add("does not exist.", "no existe.");
		Add("loaded", "Cargados");
		Add("objects from", "objetos de");
		Add("assigned to", "asignado a");
		Add("click again for the next waypoint (cycle closes the loop), right-click or no tool to stop.", "Haz clic otra vez para el siguiente waypoint (CYCLE cierra el bucle), clic derecho o SIN HERRAM. para terminar.");
		Add("cannot sit in", "no puede sentarse en");
		Add("has no free seat.", "no tiene asiento libre.");
		Add("removed from the trigger.", "quitado del disparador.");
		Add("explosions and artillery fire only while the mission runs (start).", "Las explosiones y la artillería solo funcionan con la misión en marcha (INICIAR).");

		// Session messages
		Add("mission started", "Misión iniciada");
		Add("mission ended.", "Misión terminada.");
		Add("mission ended", "Misión terminada");
		Add("mission stopped: the host is editing", "Misión parada: el anfitrión está editando");
		Add("mission stopped.", "Misión parada.");
		Add("waiting for the host to start the mission...", "Esperando a que el anfitrión inicie la misión...");
		Add("you died. returning to the editor...", "Has muerto. Volviendo al editor...");
		Add("you died.", "Has muerto.");
		Add("play as: first select a character or group.", "JUGAR COMO: primero selecciona un personaje o grupo.");
		Add("is not a character or group. select a unit.", "no es un personaje ni un grupo. Selecciona una unidad.");
		Add("play as: the selected object is not part of the scenario.", "JUGAR COMO: el objeto seleccionado no forma parte del escenario.");
		Add("play as: the selected object has no entity (see log).", "JUGAR COMO: el objeto seleccionado no tiene entidad (ver registro).");
		Add("play as: no player controller.", "JUGAR COMO: no hay controlador de jugador.");
		Add("play as: the unit was not found on the server.", "JUGAR COMO: la unidad no se encontró en el servidor.");
		Add("has no character to control.", "no tiene personaje que controlar.");
		Add("backspace: return to the editor. if you joined as a player (join): double-press backspace.", "RETROCESO: volver al editor. Si entraste como jugador (UNIRSE): pulsa RETROCESO dos veces.");
		Add("backspace: return to the editor.", "RETROCESO: volver al editor.");
		Add("no player controller.", "No hay controlador de jugador.");
		Add("join: no player controller or spawn logic.", "UNIRSE: no hay controlador de jugador ni lógica de aparición.");
		Add("join: no spawn logic on the server.", "UNIRSE: el servidor no tiene lógica de aparición.");
		Add("nothing to start: place something first.", "Nada que iniciar: coloca algo antes.");
		Add("sent to the server...", "Enviado al servidor...");
		Add("another admin is editing the mission.", "Otro administrador está editando la misión.");
		Add("the server received no scenario, try again.", "El servidor no recibió ningún escenario, inténtalo de nuevo.");
		Add("already stopped.", "Ya está parado.");
		Add("clean map", "LIMPIAR MAPA");
		Add("text always visible", "TEXTO SIEMPRE VISIBLE");
		Add("yes", "SÍ");
		Add("map cleaned:", "Mapa limpiado:");
		Add("leftovers removed.", "restos eliminados.");
		Add("stop the mission first.", "Para antes la misión.");
		Add("list", "LISTA");
	}
}
