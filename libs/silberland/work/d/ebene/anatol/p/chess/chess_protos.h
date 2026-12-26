 /* 
  * Unbekanntes Brettspiel, keine Ahnung wer das erfunden hat...
  *
  *                 .         ,       __       oo       _+
  *        |~       /)       (+       II       ()       []  
  *     -----------------------------------------------------
  *     --     see chess.h for full header information.    --
  *
  * Tja, hier haengen alle (wirklich alle) Methodendeklarationen,
  * teilweise weil es noetig ist, teilweise nur der Vollstaendigkeit
  * halber, aufgefuehrt. 
  *
  */


// Von "aussen" aufrufbare nicht-ererbte Methoden

public void UpdateSchemes();
public int AddListener(object o);
public int RemoveListener(object o);
public string * QueryListener();
public varargs void View(int force);
public varargs void ViewFormular(int flags, int last,int nonansi);

// oeffentliche Methoden, die vom Standard-Raum vererbt werden.
/*
public void create();
public int query_prevent_shadow(); 
public int clean_up(int refs);
public int remove();
public string GetExits();
public void heart_beat();
public void BecomesNetDead(object pl);
public string short();
public string _query_int_long();
public string long();
public varargs string GetDetail(mixed key, mixed race);
public varargs string GetSound(mixed key, mixed race);
public varargs string GetSmell(mixed key, mixed race);
public varargs int PreventInsert(object ob);
*/
// Special Details

protected string detailUhr();
protected string detailPartie();
protected string detailAuf();
protected string detailFormular();
protected string detailBefehle();

// Kommandos

protected int cmdZug(string str);
protected int cmdHilfe(string str);
protected int cmdSetze(string str);
protected int cmdStehe(string str);
protected int cmdSpiel(string str);

// Kommando "Spiel ..."

private int doSpielAnzeige(string * args);
private int doSpielAufraeumen();
private int doSpielAufstellen(string str);
private int doSpielUnterbrechen();
private int doSpielFreigeben();
private int doSpielAufgeben();
private int doSpielFarbe(string str);

// Hi-Level-Handhabe

private void doMessage(mixed msg);
private varargs int boardInit(int without, int * blitz);
private int checkOnSuspend(int who);
private void saveGame();
private int restoreGame();
private void fileGame();
private varargs int endGame(int suspension);

// Lowlevel-Schach

private int is_board_remis();
private varargs int mate(int pl,int stalemate);
private int impossible_move(int fig, int from, int to);
private varargs string * getFormularLines(int flags, int lines);
private int * possible_moves(int fig, int from);
private int is_threated(int pos, int by_col);
private int * findThreatFigure(int fig, int to);
private int is_check(int pl);
private varargs int deniedRochade(int pl, int which);
private varargs void killRochade(int pl, int which);
private mapping changeMapping(int move_int);
private string parseZug(string str, int pl);
private varargs void evalMove(mapping move_map, int move_int);
private void finishMove(int mv);
private int tryMove(string str);

// Die Schachuhr...

private varargs int getTime(int pl,int single);
private varargs string getClockString(int pl,int single, int flags);
private void switchClock(int to);

// Schemata-Geschichten

private varargs void printSample(int col, int sty, int which, int e);
private string getChosenColors();
private int * getPositionArray(mixed * t);
private int colorChooseFail();
private int colorChooseSuccess(object * pl);

// Grafik

private varargs string * getTableStrings(int flags, int which);
private varargs string getTitleString(int flags, int nonansi);
private string getStatusString(int flags, int which);
private varargs string getView(int flags, int which);
private varargs string getMoveString(int i, int alg);
private varargs string figName(int fig, int casus, int demon);
private varargs string getBlitzString(int * blitz);
private int getPlayerFlags(object pl);

// Hilfesmethoden...

void cleanUp();
private varargs int writelog(string file, string log_txt, 
    int total_backups, int size_to_break);
private varargs int fail(string s, int damneditisnotaboutthegame);
private string objectsToString(object * arr, int casus);
private object * presentLivings();
private void checkPlayerObjects(object o);

