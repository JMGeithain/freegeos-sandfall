##############################################################################
#
#  PROJEKT:   Sandfall 1.0.3 fuer FreeGEOS
#  DATEI:     sandfall.gp  -  Geode-Parameter fuer den GLUE-Linker
#
##############################################################################

name     sandfall.app
longname "Sandfall"

# Kennung SFAL mit eigener Hersteller-ID 16506 (Programm und Icon)
tokenchars "SFAL"
tokenid    16506

type   appl, process, single
class  SFProcessClass
appobj SFApp

# Feld, Anzeige-Kopie und Warteschlange liegen in dgroup (rund 24 KB)
heapspace 3000
stack     4000

library geos
library ui
library ansic
library sound

resource AppResource  ui-object
resource Interface    ui-object
# Spielfeld laeuft im UI-Thread; der Prozess-Thread spielt die Klaenge.
resource Content      ui-object
resource ICONRESOURCE ui-object
resource StringsUI    lmem read-only shared
resource DrawCode     code read-only shared

export SFContentClass
export SFFieldClass
