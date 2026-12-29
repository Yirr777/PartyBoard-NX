# Generates src/port/mp4_achievements_defs.inc: the 57 achievements in EN, DE, FR, ES, IT.
import sys

out_path = sys.argv[1]
A = []  # (key, raId, badge, points, cat, titles[5], descs[5])

def add(key, ra, badge, pts, cat, titles, descs):
    assert len(titles) == 5 and len(descs) == 5, key
    A.append((key, ra, badge, pts, cat, titles, descs))

# --- Story Mode boards
hosts = [
    # key, ra, badge, EN board name, host names EN DE FR ES IT
    ("story_toad", 424134, "479327", "Toad's Midway Madness", ("Toad", "Toad", "Toad", "Toad", "Toad")),
    ("story_goomba", 424135, "479328", "Goomba's Greedy Gala", ("Goomba", "Gumba", "Goomba", "Goomba", "Goomba")),
    ("story_shyguy", 424136, "479329", "Shy Guy's Jungle Jam", ("Shy Guy", "Shy Guy", "Maskass", "Shy Guy", "Tipo Timido")),
    ("story_boo", 424137, "479330", "Boo's Haunted Bash", ("Boo", "Buu Huu", "Boo", "Boo", "Boo")),
    ("story_koopa", 424138, "479331", "Koopa's Seaside Soiree", ("Koopa", "Koopa", "Koopa", "Koopa", "Koopa")),
]
HOST = {}
for key, ra, badge, board, h in hosts:
    HOST[key.split("_")[1]] = (board, h)
    add(key, ra, badge, 5, "STORY",
        [board, f"Das Geschenk von {h[1]}", f"Le cadeau de {h[2]}", f"El regalo de {h[3]}", f"Il regalo di {h[4]}"],
        [f"Clear {board} in Story Mode and receive {h[0]}'s gift.",
         f"Schließe das Spielbrett von {h[1]} im Story-Modus ab und erhalte das Geschenk von {h[1]}.",
         f"Termine le plateau de {h[2]} en mode Histoire et reçois le cadeau de {h[2]}.",
         f"Completa el tablero de {h[3]} en el modo Historia y recibe el regalo de {h[3]}.",
         f"Completa il tabellone di {h[4]} in modalità Storia e ricevi il regalo di {h[4]}."])

# --- Story Mode with each character
chars = [
    ("story_mario", 424093, "479286", "Mario", ["Mario Number One!", "Mario ist die Nummer eins!", "Mario numéro un !", "¡Mario es el número uno!", "Mario numero uno!"]),
    ("story_luigi", 424094, "479287", "Luigi", ["Ha Ha Ha! I'm the Best!", "Ha ha ha! Ich bin der Beste!", "Ha ha ha ! Je suis le meilleur !", "¡Ja, ja, ja! ¡Soy el mejor!", "Ah ah ah! Sono il migliore!"]),
    ("story_peach", 424095, "479288", "Peach", ["Yeah, Peach Is the Winner!", "Ja, Peach hat gewonnen!", "Ouais, Peach a gagné !", "¡Sí, Peach es la ganadora!", "Sì, Peach ha vinto!"]),
    ("story_yoshi", 424096, "479289", "Yoshi", ["Yoshiii!", "Yoshiii!", "Yoshiii !", "¡Yoshiii!", "Yoshiii!"]),
    ("story_wario", 424097, "479290", "Wario", ["Yeah! I'm-a Gonna Win!", "Jaaa! Ich gewinne!", "Ouais ! Je vais gagner !", "¡Sí! ¡Voy a ganar!", "Sì! Vincerò io!"]),
    ("story_dk", 424098, "479291", "DK", ["(Monke Sounds)", "(Affengeräusche)", "(Bruits de singe)", "(Sonidos de mono)", "(Versi di scimmia)"]),
    ("story_daisy", 424099, "479292", "Daisy", ["Yay! I Got It!", "Juhu! Geschafft!", "Youpi ! J'ai réussi !", "¡Bien! ¡Lo logré!", "Evviva! Ce l'ho fatta!"]),
    ("story_waluigi", 424100, "479293", "Waluigi", ["Wah Heh Heh Heh!", "Wah he he he!", "Wah hé hé hé !", "¡Wa je je je!", "Wah eh eh eh!"]),
]
for key, ra, badge, name, titles in chars:
    add(key, ra, badge, 25, "STORY", titles,
        [f"Complete Story Mode with {name}.", f"Schließe den Story-Modus mit {name} ab.", f"Termine le mode Histoire avec {name}.",
         f"Completa el modo Historia con {name}.", f"Completa la modalità Storia con {name}."])
add("story_hard", 424145, "479338", 25, "STORY",
    ["You Are the Party Star!", "Du bist der Party-Star!", "Tu es la Superstar !", "¡Eres la Superestrella!", "Sei la Superstar!"],
    ["Complete Story Mode on Hard.", "Schließe den Story-Modus auf Schwer ab.", "Termine le mode Histoire en Difficile.",
     "Completa el modo Historia en difícil.", "Completa la modalità Storia a livello Difficile."])

# --- Party Mode against three Expert CPUs
experts = [
    ("expert_toad", 424139, "479332", "toad", ["Toad's Extreme Carnival", "Der Extrem-Karneval von Toad", "Le carnaval extrême de Toad", "El carnaval extremo de Toad", "Il carnevale estremo di Toad"]),
    ("expert_goomba", 424140, "479333", "goomba", ["Goomba's Ludicrous Revel", "Das irre Fest von Gumba", "La fête insensée de Goomba", "La juerga absurda de Goomba", "La baldoria assurda di Goomba"]),
    ("expert_shyguy", 424141, "479334", "shyguy", ["Shy Guy's Savage Expedition", "Die wilde Expedition von Shy Guy", "L'expédition sauvage de Maskass", "La expedición salvaje de Shy Guy", "La spedizione selvaggia di Tipo Timido"]),
    ("expert_boo", 424142, "479335", "boo", ["Boo's Mischievous Masquerade", "Der schelmische Maskenball von Buu Huu", "La mascarade espiègle de Boo", "La mascarada traviesa de Boo", "La mascherata dispettosa di Boo"]),
    ("expert_koopa", 424143, "479336", "koopa", ["Koopa's Royal Invitational", "Das königliche Turnier von Koopa", "Le tournoi royal de Koopa", "La invitación real de Koopa", "Il torneo reale di Koopa"]),
    ("expert_bowser", 424144, "479337", "bowser", ["Bowser's Ferocious Festivity", "Das wilde Fest von Bowser", "La fête féroce de Bowser", "La feroz festividad de Bowser", "La festa feroce di Bowser"]),
]
HOST["bowser"] = ("Bowser's Gnarly Party", ("Bowser",) * 5)
for key, ra, badge, host, titles in experts:
    board, h = HOST[host]
    add(key, ra, badge, 10, "PARTY", titles,
        [f"Win on {board} in Party Mode against 3 Expert CPUs (no handicap, no teams, all mini-games).",
         f"Gewinne auf dem Spielbrett von {h[1]} im Party-Modus gegen 3 COMs auf Experte (ohne Handicap, ohne Teams, alle Minispiele).",
         f"Gagne sur le plateau de {h[2]} en mode Party contre 3 ordinateurs Expert (sans handicap, sans équipes, tous les mini-jeux).",
         f"Gana en el tablero de {h[3]} en el modo Fiesta contra 3 CPU expertas (sin ventaja, sin equipos, todos los minijuegos).",
         f"Vinci sul tabellone di {h[4]} in modalità Party contro 3 CPU Esperto (senza handicap, senza squadre, tutti i minigiochi)."])

# --- Mini-game mode boards
for key, ra, badge, mode, titles in [
    ("mega_board", 424146, "479339", "Mega Board Mayhem", ["Squishing the Competition", "Die Konkurrenz zerquetschen", "Écraser la concurrence", "Aplastando a la competencia", "Schiacciare la concorrenza"]),
    ("mini_board", 424147, "479340", "Mini Board Mad-Dash", ["Sneaky Mouse", "Schlaue Maus", "Souris sournoise", "Ratón sigiloso", "Topo furtivo"]),
]:
    add(key, ra, badge, 10, "PARTY", titles,
        [f"Win {mode} against 3 Hard CPUs without a single tie.",
         f"Gewinne {mode} gegen 3 COMs auf Schwer ohne ein einziges Unentschieden.",
         f"Gagne {mode} contre 3 ordinateurs Difficile sans aucune égalité.",
         f"Gana {mode} contra 3 CPU difíciles sin ningún empate.",
         f"Vinci {mode} contro 3 CPU Difficile senza alcun pareggio."])

# --- Most of something in a party against three CPUs
most = [
    ("most_blue", 424148, "479341", 2, ["So Normal, So Blue", "So normal, so blau", "Si normal, si bleu", "Tan normal, tan azul", "Così normale, così blu"],
     ["Blue Spaces", "blauen Feldern", "cases bleues", "casillas azules", "caselle blu"]),
    ("most_red", 424149, "479342", 1, ["Having a Bad Day", "Ein schlechter Tag", "Une mauvaise journée", "Un mal día", "Una brutta giornata"],
     ["Red Spaces", "roten Feldern", "cases rouges", "casillas rojas", "caselle rosse"]),
    ("most_happening", 424150, "479343", 2, ["Board Manipulator", "Spielbrett-Manipulator", "Manipulateur de plateau", "Manipulador del tablero", "Manipolatore del tabellone"],
     ["Happening Spaces", "Ereignisfeldern", "cases Événement", "casillas de suceso", "caselle Evento"]),
    ("most_fortune", 424151, "479344", 5, ["Friendship Destroyer", "Freundschaftszerstörer", "Briseur d'amitiés", "Destructor de amistades", "Distruttore di amicizie"],
     ["Fortune Spaces", "Glücksfeldern", "cases Chance", "casillas de fortuna", "caselle Fortuna"]),
    ("most_bowser", 424152, "479345", 3, ["Bowser's Frequent Visitor", "Bowsers Stammgast", "Habitué de Bowser", "Visitante frecuente de Bowser", "Ospite fisso di Bowser"],
     ["Bowser Spaces", "Bowser-Feldern", "cases Bowser", "casillas de Bowser", "caselle Bowser"]),
    ("most_battle", 424153, "479346", 2, ["Xplodin' Personality", "Explosive Persönlichkeit", "Personnalité explosive", "Personalidad explosiva", "Personalità esplosiva"],
     ["Battle Spaces", "Kampffeldern", "cases Bataille", "casillas de batalla", "caselle Battaglia"]),
    ("most_mushroom", 424154, "479347", 2, ["Item Hoarder", "Item-Sammler", "Amasseur d'objets", "Acaparador de objetos", "Accumulatore di oggetti"],
     ["Mushroom Spaces", "Pilzfeldern", "cases Champignon", "casillas de champiñón", "caselle Fungo"]),
    ("most_warp", 424155, "479348", 3, ["Keep Moving", "Immer in Bewegung", "Toujours en mouvement", "Sin parar", "Sempre in movimento"],
     ["Warp Spaces", "Warpfeldern", "cases Téléport", "casillas de teletransporte", "caselle Teletrasporto"]),
]
for key, ra, badge, pts, titles, sp in most:
    add(key, ra, badge, pts, "PARTY", titles,
        [f"Finish a party against 3 CPUs having landed on the most {sp[0]} (no ties).",
         f"Beende eine Party gegen 3 COMs mit den meisten {sp[1]} (ohne Gleichstand).",
         f"Termine une partie contre 3 ordinateurs avec le plus de {sp[2]} (sans égalité).",
         f"Termina una partida contra 3 CPU con más {sp[3]} que nadie (sin empates).",
         f"Termina una partita contro 3 CPU con il maggior numero di {sp[4]} (senza pareggi)."])
add("most_mg_coins", 424156, "479349", 1, "PARTY",
    ["Mini-Game Expert", "Minispiel-Experte", "Expert des mini-jeux", "Experto en minijuegos", "Esperto di minigiochi"],
    ["Finish a party against 3 CPUs with the most coins won in mini-games (no ties).",
     "Beende eine Party gegen 3 COMs mit den meisten in Minispielen gewonnenen Münzen (ohne Gleichstand).",
     "Termine une partie contre 3 ordinateurs avec le plus de pièces gagnées en mini-jeux (sans égalité).",
     "Termina una partida contra 3 CPU con más monedas ganadas en minijuegos que nadie (sin empates).",
     "Termina una partita contro 3 CPU con il maggior numero di monete vinte nei minigiochi (senza pareggi)."])
add("most_coins", 424157, "479350", 1, "PARTY",
    ["Money Maker", "Geldmacher", "Faiseur d'argent", "Hacedor de dinero", "Fabbrica di soldi"],
    ["Finish a party against 3 CPUs having held the most coins at once (no ties).",
     "Beende eine Party gegen 3 COMs mit den meisten Münzen auf einmal (ohne Gleichstand).",
     "Termine une partie contre 3 ordinateurs en ayant eu le plus de pièces en même temps (sans égalité).",
     "Termina una partida contra 3 CPU habiendo tenido más monedas a la vez que nadie (sin empates).",
     "Termina una partita contro 3 CPU avendo avuto il maggior numero di monete in una volta (senza pareggi)."])

# --- Mini-game records
T = {  # durations
    "60": ["1 minute", "1 Minute", "1 minute", "1 minuto", "1 minuto"],
    "90": ["1 minute 30 seconds", "1 Minute 30 Sekunden", "1 minute 30 secondes", "1 minuto y 30 segundos", "1 minuto e 30 secondi"],
    "120": ["2 minutes", "2 Minuten", "2 minutes", "2 minutos", "2 minuti"],
    "180": ["3 minutes", "3 Minuten", "3 minutes", "3 minutos", "3 minuti"],
    "45": ["45 seconds", "45 Sekunden", "45 secondes", "45 segundos", "45 secondi"],
    "10": ["10 seconds", "10 Sekunden", "10 secondes", "10 segundos", "10 secondi"],
}
def within(game, secs):
    t = T[secs]
    return [f"Clear {game} within {t[0]}.", f"Schaffe {game} in höchstens {t[1]}.", f"Termine {game} en {t[2]} maximum.",
            f"Completa {game} en {t[3]} o menos.", f"Completa {game} in {t[4]} o meno."]
def jigsaw(pieces, secs):
    t = T[secs]
    return [f"Complete a {pieces}-piece puzzle in Jigsaw Jitters within {t[0]}.",
            f"Löse ein Puzzle mit {pieces} Teilen in Jigsaw Jitters in höchstens {t[1]}.",
            f"Termine un puzzle de {pieces} pièces dans Jigsaw Jitters en {t[2]} maximum.",
            f"Completa un rompecabezas de {pieces} piezas en Jigsaw Jitters en {t[3]} o menos.",
            f"Completa un puzzle da {pieces} pezzi in Jigsaw Jitters in {t[4]} o meno."]

add("jigsaw_30_120", 424115, "479308", 5, "MINIGAME", ["Puzzle Pioneer", "Puzzle-Pionier", "Pionnier du puzzle", "Pionero del rompecabezas", "Pioniere del puzzle"], jigsaw(30, "120"))
add("jigsaw_40_180", 424109, "479302", 10, "MINIGAME", ["Jigsaw Juggernaut", "Puzzle-Koloss", "Colosse du puzzle", "Coloso del rompecabezas", "Colosso del puzzle"], jigsaw(40, "180"))
add("booksquirm", 424110, "479303", 5, "MINIGAME", ["Goomba Reader", "Lesender Gumba", "Goomba lecteur", "Goomba lector", "Goomba lettore"],
    ["Get through 15 pages or more in Booksquirm.", "Schaffe 15 Seiten oder mehr in Booksquirm.", "Passe 15 pages ou plus dans Booksquirm.",
     "Supera 15 páginas o más en Booksquirm.", "Supera 15 pagine o più in Booksquirm."])
add("dungeon_duos", 424111, "479304", 5, "MINIGAME", ["Dungeon Explorer", "Verlies-Entdecker", "Explorateur de donjon", "Explorador de mazmorras", "Esploratore di sotterranei"], within("Dungeon Duos", "90"))
add("take_breather", 424112, "479305", 2, "MINIGAME", ["Balloon Fish", "Kugelfisch", "Poisson-ballon", "Pez globo", "Pesce palla"],
    ["Stay under water for more than 7 seconds in Take a Breather and get the Boo plate.",
     "Bleib in Take a Breather mehr als 7 Sekunden unter Wasser und erhalte den Buu-Huu-Teller.",
     "Reste plus de 7 secondes sous l'eau dans Take a Breather et obtiens l'assiette Boo.",
     "Aguanta más de 7 segundos bajo el agua en Take a Breather y consigue el plato de Boo.",
     "Resta sott'acqua per più di 7 secondi in Take a Breather e ottieni il piatto di Boo."])
add("right_oar", 424113, "479306", 3, "MINIGAME", ["Rapid Paddler", "Schneller Paddler", "Pagayeur rapide", "Remero veloz", "Rematore rapido"], within("Right Oar Left?", "45"))
add("mario_medley", 424114, "479307", 2, "MINIGAME", ["Like a Cheep-Cheep", "Wie ein Cheep-Cheep", "Comme un Cheep-Cheep", "Como un Cheep-Cheep", "Come un Cheep-Cheep"], within("Mario Medley", "60"))
add("domination", 424117, "479310", 5, "MINIGAME", ["Whomper", "Whomper", "Whomper", "Whomper", "Whomper"],
    ["Knock down 100 or more dominoes in Domination.", "Wirf in Domination 100 oder mehr Dominosteine um.", "Renverse 100 dominos ou plus dans Domination.",
     "Derriba 100 fichas de dominó o más en Domination.", "Abbatti 100 tessere del domino o più in Domination."])
add("speedwagons", 424118, "479311", 1, "MINIGAME", ["Mario Kart Lite", "Mario Kart light", "Mario Kart allégé", "Mario Kart ligero", "Mario Kart light"], within("Mario Speedwagons", "10"))
add("beach_volley", 424116, "479309", 25, "MINIGAME", ["Happy Volley-Day to You!", "Alles Gute zum Volley-Tag!", "Joyeux Volley-Day !", "¡Feliz día del voleibol!", "Buon Volley-Day!"],
    ["Clear the Battle Mode of Beach Volley Folley.", "Schließe den Kampfmodus von Beach Volley Folley ab.", "Termine le mode Bataille de Beach Volley Folley.",
     "Supera el modo Batalla de Beach Volley Folley.", "Completa la modalità Battaglia di Beach Volley Folley."])
add("jigsaw_20_60", 424119, "479312", 5, "MINIGAME", ["Puzzle Pacemaker", "Puzzle-Schrittmacher", "Meneur du puzzle", "Marcapasos del rompecabezas", "Lepre del puzzle"], jigsaw(20, "60"))
add("jigsaw_30_90", 424121, "479314", 10, "MINIGAME", ["Jigsaw Jet-Setter", "Puzzle-Jetsetter", "Puzzle à réaction", "Rompecabezas a reacción", "Puzzle a reazione"], jigsaw(30, "90"))
add("jigsaw_40_120", 424120, "479313", 10, "MINIGAME", ["Puzzle Star", "Puzzle-Star", "Star du puzzle", "Estrella del rompecabezas", "Stella del puzzle"], jigsaw(40, "120"))

# --- Every mini-game of a type
for key, ra, badge, pts, titles, kind in [
    ("all_4p", 424122, "479315", 10, ["Free 4 All", "Jeder gegen jeden", "Chacun pour soi", "Todos contra todos", "Tutti contro tutti"],
     ["4-player mini-game", "4-Spieler-Minispiele", "mini-jeux 4 joueurs", "minijuegos de 4 jugadores", "minigiochi a 4 giocatori"]),
    ("all_1v3", 424123, "479316", 10, ["Come at Me!", "Kommt nur her!", "Venez vous battre !", "¡Venid a por mí!", "Fatevi sotto!"],
     ["1-vs-3 mini-game", "1-gegen-3-Minispiele", "mini-jeux 1 contre 3", "minijuegos de 1 contra 3", "minigiochi 1 contro 3"]),
    ("all_2v2", 424124, "479317", 10, ["Teamwork is Half the Battle", "Teamwork ist der halbe Sieg", "L'union fait la force", "El trabajo en equipo es media batalla", "L'unione fa la forza"],
     ["2-vs-2 mini-game", "2-gegen-2-Minispiele", "mini-jeux 2 contre 2", "minijuegos de 2 contra 2", "minigiochi 2 contro 2"]),
    ("all_battle", 424125, "479318", 10, ["Let's Settle This!", "Klären wir das!", "Réglons ça !", "¡Resolvamos esto!", "Risolviamola!"],
     ["Battle mini-game", "Kampf-Minispiele", "mini-jeux Bataille", "minijuegos de batalla", "minigiochi Battaglia"]),
    ("all_bowser", 424126, "479319", 3, ["Gwa Ha Ha Ha!", "Gwa ha ha ha!", "Gwa ha ha ha !", "¡Gua ja ja ja!", "Gwa ah ah ah!"],
     ["Bowser mini-game", "Bowser-Minispiele", "mini-jeux Bowser", "minijuegos de Bowser", "minigiochi Bowser"]),
    ("all_story", 424127, "480030", 5, ["Our Host's Speciality", "Die Spezialität des Gastgebers", "La spécialité de l'hôte", "La especialidad del anfitrión", "La specialità del padrone di casa"],
     ["Story mini-game", "Story-Minispiele", "mini-jeux du mode Histoire", "minijuegos del modo Historia", "minigiochi della modalità Storia"]),
    ("all_etc", 424128, "479321", 3, ["Big Boy Games", "Spiele für Große", "Jeux de grands", "Juegos de mayores", "Giochi da grandi"],
     ["Etc. mini-game", "sonstigen Minispiele", "mini-jeux Divers", "minijuegos de la categoría Otros", "minigiochi Vari"]),
]:
    add(key, ra, badge, pts, "COLLECTION", titles,
        [f"Unlock every {kind[0]}.", f"Schalte alle {kind[1]} frei.", f"Débloque tous les {kind[2]}.",
         f"Desbloquea todos los {kind[3]}.", f"Sblocca tutti i {kind[4]}."])

# --- Extra Room titles
for key, ra, badge, pts, star, game, titles in [
    ("title_oil", 424129, "479322", 25, "Oil Star", "Barrel Baron", ["Oil Star", "Öl-Star", "Star du pétrole", "Estrella del petróleo", "Stella del petrolio"]),
    ("title_doctor", 424130, "479323", 25, "Doctor Star", "Mushroom Medic", ["Doctor Star", "Doktor-Star", "Star docteur", "Estrella doctora", "Stella dottore"]),
    ("title_door", 424131, "479324", 25, "Door Star", "Doors of Doom", ["Door Star", "Tür-Star", "Star des portes", "Estrella de las puertas", "Stella delle porte"]),
    ("title_splodey", 424132, "479325", 50, "'Splodey Star", "Bob-omb X-ing", ["'Splodey Star", "Explosions-Star", "Star explosive", "Estrella explosiva", "Stella esplosiva"]),
    ("title_stomp", 424133, "479326", 25, "Stomping Star", "Goomba Stomp", ["Stomping Star", "Stampf-Star", "Star du piétinement", "Estrella pisotona", "Stella pestona"]),
]:
    add(key, ra, badge, pts, "MINIGAME", titles,
        [f"Earn the {star} title in {game}.", f"Erhalte in {game} den Titel {star}.", f"Obtiens le titre {star} dans {game}.",
         f"Consigue el título {star} en {game}.", f"Ottieni il titolo {star} in {game}."])

assert len(A) == 57, len(A)
assert len({a[0] for a in A}) == 57 and len({a[1] for a in A}) == 57

def c(s):
    return '"' + s.replace("\\", "\\\\").replace('"', '\\"') + '"'

with open(out_path, "w", encoding="utf-8", newline="\n") as f:
    f.write("// Generated by tools/switch/gen_achievements.py: the 57 achievements in English, German, French, Spanish and Italian. Titles and goals\n")
    f.write("// follow the RetroAchievements Mario Party 4 set (game 25450, by lordpsycho).\n")
    f.write("// clang-format off\n")
    for key, ra, badge, pts, cat, titles, descs in A:
        f.write(f"{{{c(key)}, {ra}, {c(badge)}, {pts}, PB_ACH_CAT_{cat},\n")
        f.write("    {" + ", ".join(c(t) for t in titles) + "},\n")
        f.write("    {" + ",\n     ".join(c(d) for d in descs) + "}},\n")
    f.write("// clang-format on\n")
print("ok", len(A))
