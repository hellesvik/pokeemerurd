#!/usr/bin/env python3
"""Generate the biome encounter species catalog and its ODT rendition.

This catalog uses canonical National Dex species plus explicitly supported
wild forms, rather than automatically including every cosmetic, battle-only,
or regional form entry. The generated CSV is the implementation-oriented
source of truth for Pokémon-to-biome assignments.
"""

from __future__ import annotations

import csv
import re
import sys
from collections import defaultdict
from dataclasses import dataclass
from pathlib import Path


REPO_ROOT = Path(__file__).resolve().parents[1]
SPECIES_INFO_DIR = REPO_ROOT / "src/data/pokemon/species_info"
OUTPUT_CSV = REPO_ROOT / "docs/fork/reference/biome_species_catalog.csv"


# The species data records Mythicals, Ultra Beasts and Paradox Pokémon with
# flags.  It has no equivalent Legendary flag, so Legendary species are kept
# here explicitly.  Forms resolve to their base species before this list is
# applied.
LEGENDARY_SPECIES = {
    "ARTICUNO", "ZAPDOS", "MOLTRES", "MEWTWO",
    "RAIKOU", "ENTEI", "SUICUNE", "LUGIA", "HO_OH",
    "REGIROCK", "REGICE", "REGISTEEL", "LATIAS", "LATIOS", "KYOGRE", "GROUDON", "RAYQUAZA",
    "UXIE", "MESPRIT", "AZELF", "DIALGA", "PALKIA", "HEATRAN", "REGIGIGAS", "GIRATINA", "CRESSELIA",
    "COBALION", "TERRAKION", "VIRIZION", "TORNADUS", "THUNDURUS", "RESHIRAM", "ZEKROM", "LANDORUS", "KYUREM",
    "XERNEAS", "YVELTAL", "ZYGARDE",
    "TYPE_NULL", "SILVALLY", "COSMOG", "COSMOEM", "SOLGALEO", "LUNALA", "TAPU_KOKO", "TAPU_LELE", "TAPU_BULU", "TAPU_FINI", "NECROZMA",
    "KUBFU", "URSHIFU", "ZACIAN", "ZAMAZENTA", "ETERNATUS", "REGIELEKI", "REGIDRAGO", "GLASTRIER", "SPECTRIER", "CALYREX", "ENAMORUS",
    "WO_CHIEN", "CHIEN_PAO", "TING_LU", "CHI_YU", "KORAIDON", "MIRAIDON", "OGERPON", "TERAPAGOS",
}


# A species belongs to the union of the biomes associated with its one or two
# types. This deliberately broad first-pass assignment gives later encounter
# table curation a defined, auditable candidate set without claiming that all
# listed species will occupy every route or every encounter method.
BIOME_ORDER = (
    "City",
    "Grassland",
    "Forest",
    "Mountain",
    "Cave",
    "Desert",
    "Volcanic",
    "Snow and Ice",
    "Marsh and Swamp",
    "Freshwater",
    "Ocean",
    "Beach and Coast",
    "Underwater",
    "Early Land",
    "Early Water",
    "Snow Land",
    "Snow Water",
    "Mountain Land",
    "Mountain Water",
    "Fairy Cave",
    "Rainy Land",
    "Rainy Water",
    "Bug Forest",
    "Woodland",
    "Damp Grassland",
    "Coastal Land",
    "Coastal Surf",
    "Coastal Fishing",
)

# Curated habitats for eligible species with a BST of 290 or less, using
# the current species stats. Amphibious and shoreline species can use both.
EARLY_LAND_SPECIES = frozenset(
    """
    APPLIN AZURILL BIDOOF BLIPBUG BONSLY BOUNSWEET BRAMBLIN BUDEW BUNNELBY BURMY_PLANT
    BURMY_SANDY BURMY_TRASH CASCOON CATERPIE CHARCADET CHERUBI CHEWTLE CHINGLING CLEFFA
    COMBEE COTTONEE DEWPIDER DIGLETT DIGLETT_ALOLA DITTO DREEPY EKANS FLETCHLING FLITTLE
    FOMANTIS GOSSIFLEUR GOTHITA GREAVARD HAPPINY HATENNA HELIOPTILE HOOTHOOT HOPPIP
    IGGLYBUFF IMPIDIMP INKAY JIGGLYPUFF KAKUNA KIRLIA KRICKETOT LECHONK LEDYBA LILLIPUP
    LITWICK LOTAD MAKUHITA MAREEP MARILL MEDITITE MEOWTH MEOWTH_ALOLA MEOWTH_GALAR
    METAPOD MILCERY MORELULL NACLI NICKIT NIDORAN_F NIDORAN_M NINCADA NOIBAT NYMBLE PARAS
    PATRAT PAWMI PETILIL PICHU PIDGEY PIDOVE PIKIPEK PINECO POOCHYENA PURRLOIN RALTS
    RATTATA RATTATA_ALOLA RELLOR RIOLU ROCKRUFF ROCKRUFF_OWN_TEMPO ROGGENROLA ROLYCOLY
    ROOKIDEE SCATTERBUG SEEDOT SENTRET SHEDINJA SHINX SHROODLE SILCOON SKITTY SKWOVET
    SLAKOTH SLUGMA SMEARGLE SMOLIV SNOM SOLOSIS SPEAROW SPEWPA SPHEAL SPINARAK STARLY
    STEENEE SUNKERN SURSKIT SWINUB TADBULB TAILLOW TAROUNTULA TOGEPI TOXEL TRAPINCH
    TYNAMO TYROGUE VENIPEDE WATTREL WEEDLE WHISMUR WIGLETT WIMPOD WINGULL WOOLOO WOOPER
    WOOPER_PALDEA WURMPLE WYNAUT YAMPER YUNGOOS ZIGZAGOON ZIGZAGOON_GALAR ZUBAT
    """.split()
)
EARLY_WATER_SPECIES = frozenset(
    """
    ARROKUDA AZURILL BARBOACH BIDOOF CHEWTLE DEWPIDER DREEPY FEEBAS INKAY LOTAD MAGIKARP
    MARILL SPHEAL SURSKIT TADBULB TYNAMO WATTREL WIGLETT WIMPOD WINGULL WOOPER
    WOOPER_PALDEA
    """.split()
)

# Unlike the broad type-derived biomes, Underwater is intentionally curated.
# It combines aquatic species with ice-cavern, dragon, fossil, ruin, abyssal,
# and freshwater species to make Dive encounters feel like a distinct biome.
SNOW_LAND_SPECIES = frozenset(
    """
    ABOMASNOW AMAURA ARCTIBAX ARCTOZOLT AURORUS AVALUGG BAXCALIBUR BEARTIC
    BERGMITE CETITAN CETODDLE CRABOMINABLE CRYOGONAL CUBCHOO DELIBIRD DEWGONG
    EISCUE_ICE FRIGIBAX FROSLASS FROSMOTH GLACEON GLALIE JYNX MAMOSWINE MR_RIME
    PILOSWINE SEALEO SMOOCHUM SNEASEL SNOM SNORUNT SNOVER SPHEAL SWINUB VANILLISH
    VANILLITE VANILLUXE WALREIN WEAVILE
    SEEL PIPLUP PRINPLUP EMPOLEON TEDDIURSA URSARING URSALUNA STANTLER WYRDEER
    DEERLING_WINTER POOCHYENA MIGHTYENA HOOTHOOT NOCTOWL BUNNELBY DIGGERSBY
    WOOLOO DUBWOOL NICKIT THIEVUL
    """.split()
)

SNOW_WATER_SPECIES = frozenset(
    """
    SEEL DEWGONG SHELLDER CLOYSTER LAPRAS SPHEAL SEALEO WALREIN ARCTOVISH
    PIPLUP PRINPLUP EMPOLEON REMORAID OCTILLERY CHINCHOU LANTURN MAGIKARP
    GYARADOS FEEBAS MILOTIC WINGULL PELIPPER DUCKLETT SWANNA
    """.split()
)

MOUNTAIN_LAND_SPECIES = frozenset(
    """
    GEODUDE GRAVELER GOLEM ONIX STEELIX NOSEPASS PROBOPASS ROGGENROLA BOLDORE
    GIGALITH BONSLY SUDOWOODO ROLYCOLY CARKOL COALOSSAL NACLI NACLSTACK GARGANACL
    LARVITAR PUPITAR TYRANITAR ARON LAIRON AGGRON BAGON SHELGON SALAMENCE GIBLE
    GABITE GARCHOMP AXEW FRAXURE HAXORUS JANGMO_O HAKAMO_O KOMMO_O DURALUDON ARCHALUDON
    DIGLETT DIGLETT_ALOLA DUGTRIO SANDSHREW SANDSLASH DRILBUR EXCADRILL BUNNELBY
    DIGGERSBY SILICOBRA SANDACONDA MANKEY PRIMEAPE ANNIHILAPE MACHOP MACHOKE MACHAMP
    MAKUHITA HARIYAMA MEDITITE MEDICHAM RIOLU LUCARIO TIMBURR GURDURR CONKELDURR SCRAGGY SCRAFTY
    POOCHYENA MIGHTYENA PHANPY DONPHAN SHINX LUXIO LUXRAY ROCKRUFF ROCKRUFF_OWN_TEMPO
    LYCANROC_MIDDAY SKIDDO GOGOAT MUDBRAY MUDSDALE WOOLOO DUBWOOL TEDDIURSA URSARING
    URSALUNA STANTLER WYRDEER ABSOL SPEAROW FEAROW TAILLOW SWELLOW SWABLU ALTARIA
    STARLY STARAVIA STARAPTOR RUFFLET BRAVIARY VULLABY MANDIBUZZ FLETCHLING FLETCHINDER
    TALONFLAME ROOKIDEE CORVISQUIRE CORVIKNIGHT SKARMORY ZUBAT GOLBAT CROBAT WHISMUR
    LOUDRED EXPLOUD NOIBAT NOIVERN SABLEYE MAWILE CLEFFA CLEFAIRY CLEFABLE NUMEL
    CAMERUPT SHUCKLE GLIGAR GLISCOR DWEBBLE CRUSTLE BINACLE BARBARACLE KLAWF
    TINKATINK TINKATUFF TINKATON
    """.split()
)

MOUNTAIN_WATER_SPECIES = frozenset(
    """
    MAGIKARP GYARADOS FEEBAS MILOTIC GOLDEEN SEAKING BARBOACH WHISCASH BASCULIN_RED_STRIPED
    POLIWAG POLIWHIRL POLIWRATH POLITOED PSYDUCK GOLDUCK WOOPER QUAGSIRE AZURILL MARILL
    AZUMARILL BUIZEL FLOATZEL TYMPOLE PALPITOAD SEISMITOAD CORPHISH CRAWDAUNT CHEWTLE
    DREDNAW BINACLE BARBARACLE SURSKIT MASQUERAIN DEWPIDER ARAQUANID DUCKLETT SWANNA
    SQUIRTLE WARTORTLE BLASTOISE MUDKIP MARSHTOMP SWAMPERT DRATINI DRAGONAIR DRAGONITE
    """.split()
)

# Mt. Moon's fairies, psychic and ghost residents, fungi and cave dwellers.
FAIRY_CAVE_SPECIES = frozenset(
    """
    CLEFFA CLEFAIRY CLEFABLE IGGLYBUFF JIGGLYPUFF WIGGLYTUFF TOGEPI TOGETIC TOGEKISS
    MARILL AZUMARILL SNUBBULL GRANBULL RALTS KIRLIA GARDEVOIR COTTONEE WHIMSICOTT
    MORELULL SHIINOTIC IMPIDIMP MORGREM GRIMMSNARL MILCERY ALCREMIE TINKATINK TINKATUFF
    TINKATON CARBINK CHINGLING CHIMECHO MUNNA MUSHARNA GOTHITA GOTHORITA GOTHITELLE
    HATENNA HATTREM HATTERENE BALTOY CLAYDOL BRONZOR BRONZONG LUNATONE SOLROCK
    DUSKULL DUSCLOPS DUSKNOIR LITWICK LAMPENT CHANDELURE MISMAGIUS MISDREAVUS
    PARAS PARASECT SHROOMISH BRELOOM FOONGUS AMOONGUSS ZUBAT GOLBAT CROBAT
    GEODUDE GRAVELER GOLEM WHISMUR LOUDRED EXPLOUD NOIBAT NOIVERN ROGGENROLA
    BOLDORE GIGALITH SABLEYE
    """.split()
)

RAINY_SHARED_SPECIES = frozenset(
    """
    POLIWAG POLIWHIRL POLIWRATH POLITOED PSYDUCK GOLDUCK MARILL AZUMARILL WOOPER QUAGSIRE
    LOTAD LOMBRE LUDICOLO SURSKIT MASQUERAIN MUDKIP MARSHTOMP SWAMPERT WINGULL PELIPPER BUIZEL
    FLOATZEL SHELLOS_WEST GASTRODON_WEST TYMPOLE PALPITOAD SEISMITOAD DUCKLETT SWANNA FROAKIE
    FROGADIER GRENINJA DEWPIDER ARAQUANID CHEWTLE DREDNAW WATTREL KILOWATTREL
    """.split()
)

RAINY_LAND_SPECIES = RAINY_SHARED_SPECIES | frozenset(
    """
    ODDISH GLOOM VILEPLUME BELLOSSOM BELLSPROUT WEEPINBELL VICTREEBEL PARAS PARASECT
    SHROOMISH BRELOOM ELECTRIKE MANECTRIC CASTFORM_NORMAL BUDEW ROSELIA ROSERADE
    CROAGUNK TOXICROAK SEWADDLE SWADLOON LEAVANNY PETILIL LILLIGANT FOONGUS AMOONGUSS
    GOOMY SLIGGOO GOODRA GRUBBIN MORELULL SHIINOTIC
    """.split()
)

RAINY_WATER_SPECIES = RAINY_SHARED_SPECIES | frozenset(
    """
    GOLDEEN SEAKING MAGIKARP GYARADOS BARBOACH WHISCASH CORPHISH CRAWDAUNT FEEBAS MILOTIC
    BASCULIN_RED_STRIPED
    """.split()
)

BUG_FOREST_SPECIES = frozenset(
    """
    CATERPIE METAPOD WEEDLE KAKUNA PARAS LEDYBA SPINARAK PINECO WURMPLE SILCOON
    CASCOON NINCADA BURMY_PLANT COMBEE KRICKETOT VENIPEDE SCATTERBUG SPEWPA BLIPBUG
    TAROUNTULA
    PICHU PIDGEY HOOTHOOT SEEDOT BUDEW MORELULL
    """.split()
)

WOODLAND_SPECIES = frozenset(
    """
    BULBASAUR PIDGEY PIDGEOTTO RATTATA SPEAROW EKANS PIKACHU NIDORAN_F NIDORINA NIDORAN_M
    NIDORINO CLEFAIRY VULPIX JIGGLYPUFF ODDISH PARAS VENONAT DIGLETT MEOWTH MANKEY GROWLITHE
    ABRA BELLSPROUT FARFETCHD DODUO DROWZEE EXEGGCUTE CUBONE DITTO EEVEE CHIKORITA CYNDAQUIL
    HOOTHOOT LEDYBA SPINARAK NATU MAREEP FLAAFFY HOPPIP SKIPLOOM AIPOM PINECO SNUBBULL
    TEDDIURSA HOUNDOUR PHANPY SMEARGLE TREECKO TORCHIC NUZLEAF TAILLOW KIRLIA SHROOMISH
    SLAKOTH NINCADA SKITTY ELECTRIKE GULPIN SPOINK SPINDA SWABLU WYNAUT TURTWIG CHIMCHAR
    STARAVIA BIDOOF SHINX LUXIO BUDEW CHERUBI DRIFLOON BUNEARY GLAMEOW CHINGLING STUNKY BONSLY
    MIME_JR RIOLU SNIVY TEPIG PATRAT LILLIPUP HERDIER PURRLOIN PANSAGE PANSEAR PANPOUR MUNNA
    PIDOVE TRANQUILL BLITZLE DRILBUR TIMBURR SEWADDLE SWADLOON VENIPEDE WHIRLIPEDE COTTONEE
    PETILIL ZORUA MINCCINO DEERLING_SPRING KARRABLAST FOONGUS JOLTIK AXEW SHELMET MIENFOO
    PAWNIARD RUFFLET CHESPIN FENNEKIN FLETCHLING LITLEO FLABEBE FLOETTE SKIDDO PANCHAM ESPURR
    SPRITZEE SWIRLIX PHANTUMP PUMPKABOO_AVERAGE ROWLET PIKIPEK TRUMBEAK YUNGOOS GRUBBIN
    CUTIEFLY ROCKRUFF FOMANTIS MORELULL STUFFUL STEENEE GROOKEY SCORBUNNY SKWOVET CORVISQUIRE
    DOTTLER GOSSIFLEUR WOOLOO YAMPER APPLIN SIZZLIPEDE HATENNA HATTREM IMPIDIMP MORGREM
    MILCERY CUFANT SPRIGATITO LECHONK PAWMO TANDEMAUS FIDOUGH SMOLIV DOLLIV MASCHIFF SHROODLE
    TOEDSCOOL FLITTLE GREAVARD
    """.split()
)

DAMP_GRASSLAND_SPECIES = WOODLAND_SPECIES | RAINY_LAND_SPECIES

COASTAL_SHARED_SPECIES = frozenset(
    """
    SQUIRTLE WARTORTLE BLASTOISE PSYDUCK GOLDUCK SLOWPOKE SLOWBRO SLOWKING
    SEEL DEWGONG KRABBY KINGLER WINGULL PELIPPER SPHEAL SEALEO WALREIN
    PIPLUP PRINPLUP EMPOLEON BUIZEL FLOATZEL SHELLOS_WEST GASTRODON_WEST
    OSHAWOTT DEWOTT SAMUROTT TIRTOUGA CARRACOSTA BINACLE BARBARACLE
    POPPLIO BRIONNE PRIMARINA WIMPOD GOLISOPOD CRAMORANT CHEWTLE DREDNAW
    QUAXLY QUAXWELL QUAQUAVAL WATTREL KILOWATTREL WIGLETT WUGTRIO
    """.split()
)

COASTAL_LAND_SPECIES = COASTAL_SHARED_SPECIES | frozenset(
    """
    PIDGEY PIDGEOTTO PIDGEOT RATTATA RATICATE RATTATA_ALOLA SPEAROW FEAROW
    SANDSHREW SANDSLASH MEOWTH PERSIAN MACHOP MACHOKE MACHAMP MAGNEMITE MAGNETON
    MAGNEZONE GRIMER MUK VOLTORB ELECTRODE EXEGGCUTE EXEGGUTOR SHUCKLE
    ZIGZAGOON LINOONE MAKUHITA HARIYAMA PLUSLE MINUN TAILLOW SWELLOW
    CHATOT PIDOVE TRANQUILL UNFEZANT TIMBURR GURDURR CONKELDURR DWEBBLE CRUSTLE
    TRUBBISH GARBODOR INKAY MALAMAR CRABRAWLER CRABOMINABLE SANDYGAST PALOSSAND
    CLOBBOPUS GRAPPLOCT PINCURCHIN CUFANT COPPERAJAH NACLI NACLSTACK GARGANACL
    BOMBIRDIER FLAMIGO
    """
    # Tide pools, rocky shores and estuary mudflats
    """
    SHELLDER CLOYSTER STARYU STARMIE CORSOLA MAREANIE TOXAPEX PYUKUMUKU
    KABUTO KABUTOPS ANORITH ARMALDO KLAWF EISCUE_ICE
    MUDKIP MARSHTOMP SWAMPERT WOOPER QUAGSIRE MARILL AZUMARILL CORPHISH CRAWDAUNT
    TOTODILE CROCONAW FERALIGATR STUNFISK WOOPER_PALDEA CLODSIRE
    """
    # Shore birds, scavengers and windswept bluffs
    """
    DUCKLETT SWANNA FARFETCHD MURKROW HONCHKROW STARLY STARAVIA STARAPTOR
    ROOKIDEE CORVISQUIRE CORVIKNIGHT FLETCHLING FLETCHINDER TALONFLAME
    RUFFLET BRAVIARY SQUAWKABILLY_GREEN DRIFLOON DRIFBLIM
    """
    # Dunes and coastal vegetation
    """
    DIGLETT DIGLETT_ALOLA DUGTRIO BURMY_SANDY ROCKRUFF LYCANROC_MIDDAY
    HELIOPTILE HELIOLISK SILICOBRA SANDACONDA
    HOPPIP SKIPLOOM JUMPLUFF COTTONEE WHIMSICOTT GOSSIFLEUR ELDEGOSS
    TANGELA TANGROWTH ODDISH GLOOM BELLOSSOM TROPIUS SMOLIV DOLLIV ARBOLIVA
    BUTTERFREE CUTIEFLY RIBOMBEE VIVILLON
    """
    # Port neighborhoods, warehouses and working docks
    """
    MEOWTH_ALOLA MEOWTH_GALAR PERRSERKER GLAMEOW PURUGLY SKITTY DELCATTY
    PURRLOIN LIEPARD YUNGOOS GUMSHOOS POOCHYENA MIGHTYENA GROWLITHE ARCANINE
    LILLIPUP HERDIER STOUTLAND MASCHIFF MABOSSTIFF SNUBBULL GRANBULL
    TANDEMAUS MAUSHOLD_THREE ZIGZAGOON_GALAR OBSTAGOON NICKIT THIEVUL
    KOFFING WEEZING GULPIN SWALOT SCRAGGY SCRAFTY KLINK KLANG KLINKLANG
    ELEKID ELECTABUZZ ELECTIVIRE AMPHAROS VAROOM REVAVROOM DURALUDON ARCHALUDON
    """.split()
)

# Reef, estuary and seabed species that can be encountered by either method.
COASTAL_AQUATIC_SPECIES = frozenset(
    """
    TENTACOOL TENTACRUEL SHELLDER CLOYSTER HORSEA SEADRA KINGDRA STARYU STARMIE
    MAGIKARP GYARADOS LAPRAS VAPOREON OMANYTE OMASTAR KABUTO KABUTOPS CHINCHOU
    LANTURN QWILFISH CORSOLA REMORAID OCTILLERY MANTYKE MANTINE CARVANHA SHARPEDO
    WAILMER WAILORD CLAMPERL HUNTAIL GOREBYSS RELICANTH LUVDISC FINNEON LUMINEON
    FRILLISH JELLICENT ALOMOMOLA SKRELP DRAGALGE CLAUNCHER CLAWITZER WISHIWASHI_SOLO
    MAREANIE TOXAPEX PYUKUMUKU BRUXISH ARROKUDA BARRASKEWDA FINIZEN PALAFIN_ZERO VELUZA
    INKAY MALAMAR CLOBBOPUS GRAPPLOCT PINCURCHIN DHELMISE CRABRAWLER
    LILEEP CRADILY ANORITH ARMALDO CORPHISH CRAWDAUNT STUNFISK FEEBAS MILOTIC
    DRATINI DRAGONAIR DREEPY DRAKLOAK DRAGAPULT
    """.split()
)

COASTAL_SURF_SPECIES = COASTAL_SHARED_SPECIES | COASTAL_AQUATIC_SPECIES | frozenset(
    """
    MARILL AZUMARILL AZURILL WOOPER QUAGSIRE MUDKIP MARSHTOMP SWAMPERT
    TOTODILE CROCONAW FERALIGATR DUCKLETT SWANNA FLAMIGO EISCUE_ICE
    DRAGONITE DRIFLOON DRIFBLIM BOMBIRDIER FARFETCHD SURSKIT MASQUERAIN
    DEWPIDER ARAQUANID SOBBLE DRIZZILE INTELEON
    """.split()
)

COASTAL_FISHING_SPECIES = COASTAL_AQUATIC_SPECIES | frozenset(
    """
    KRABBY KINGLER SHELLOS_WEST GASTRODON_WEST BINACLE BARBARACLE
    WIMPOD GOLISOPOD WIGLETT WUGTRIO CHEWTLE DREDNAW SLOWPOKE SLOWBRO SLOWKING
    SQUIRTLE WARTORTLE BLASTOISE TIRTOUGA CARRACOSTA BUIZEL FLOATZEL
    MUDKIP MARSHTOMP SWAMPERT WOOPER QUAGSIRE TOTODILE CROCONAW FERALIGATR
    BARBOACH WHISCASH GOLDEEN SEAKING BASCULIN_RED_STRIPED BASCULEGION_M
    TYNAMO EELEKTRIK EELEKTROSS OVERQWIL TATSUGIRI_CURLY
    """.split()
)

UNDERWATER_SPECIES = frozenset(
    """
    MAGIKARP GYARADOS HORSEA SEADRA KINGDRA TENTACOOL TENTACRUEL SHELLDER
    CLOYSTER STARYU STARMIE CHINCHOU LANTURN CORSOLA REMORAID OCTILLERY
    WAILMER WAILORD RELICANTH CLAMPERL HUNTAIL GOREBYSS LUVDISC FINNEON
    LUMINEON FRILLISH JELLICENT ALOMOMOLA SKRELP DRAGALGE CLAUNCHER
    CLAWITZER MAREANIE TOXAPEX WISHIWASHI_SOLO PYUKUMUKU BRUXISH DHELMISE
    ARROKUDA BARRASKEWDA CRAMORANT CHEWTLE DREDNAW FINIZEN PALAFIN_ZERO VELUZA
    DONDOZO TATSUGIRI_CURLY LAPRAS MANTYKE MANTINE WIMPOD GOLISOPOD BINACLE
    BARBARACLE INKAY MALAMAR DEWPIDER ARAQUANID CRABRAWLER CRABOMINABLE
    CORPHISH CRAWDAUNT CARVANHA SHARPEDO QWILFISH OVERQWIL DREEPY DRAKLOAK
    DRAGAPULT EISCUE_ICE STUNFISK GRAPPLOCT ORTHWORM SHUCKLE OMANYTE OMASTAR
    KABUTO KABUTOPS ARCHEN
    GOLDEEN SEAKING KRABBY KINGLER CLOBBOPUS PINCURCHIN WIGLETT WUGTRIO
    SANDYGAST PALOSSAND TIRTOUGA CARRACOSTA LILEEP CRADILY ANORITH ARMALDO
    CURSOLA STONJOURNER MIMIKYU_DISGUISED MINIOR SPHEAL SEALEO WALREIN SEEL DEWGONG
    SNOVER ABOMASNOW SNORUNT GLALIE FROSLASS BERGMITE AVALUGG CUBCHOO
    BEARTIC SNOM FROSMOTH CETODDLE CETITAN DELIBIRD VANILLITE DRATINI
    DRAGONAIR DRAGONITE BAGON SHELGON SALAMENCE GIBLE GABITE GARCHOMP DEINO
    ZWEILOUS HYDREIGON GOOMY SLIGGOO GOODRA JANGMO_O HAKAMO_O KOMMO_O
    NOIBAT ARCHEOPS AERODACTYL CRANIDOS RAMPARDOS SHIELDON BASTIODON TYRUNT
    TYRANTRUM AMAURA AURORUS DRACOZOLT ARCTOZOLT DRACOVISH ARCTOVISH GOLETT
    GOLURK BALTOY CLAYDOL YAMASK COFAGRIGUS SIGILYPH ZUBAT GOLBAT CROBAT
    WOOBAT SWOOBAT SABLEYE SPIRITOMB MISDREAVUS MISMAGIUS LITWICK LAMPENT
    CHANDELURE GASTLY HAUNTER GENGAR DRIFLOON DRIFBLIM ROTOM_HEAT KLEFKI BRONZONG
    POLIWAG POLIWHIRL POLIWRATH POLITOED LOTAD LOMBRE LUDICOLO WOOPER
    QUAGSIRE MUDKIP MARSHTOMP SWAMPERT BARBOACH WHISCASH FEEBAS MILOTIC
    TYMPOLE PALPITOAD SEISMITOAD BASCULEGION_M
    """.split()
)

TYPE_BIOMES = {
    "NORMAL": ("City", "Grassland", "Forest", "Mountain"),
    "FIRE": ("Volcanic", "Mountain", "Desert"),
    "WATER": ("City", "Freshwater", "Ocean", "Beach and Coast", "Marsh and Swamp"),
    "ELECTRIC": ("City", "Grassland", "Mountain"),
    "GRASS": ("Grassland", "Forest", "Marsh and Swamp"),
    "ICE": ("Snow and Ice", "Mountain"),
    "FIGHTING": ("City", "Mountain", "Grassland"),
    "POISON": ("City", "Marsh and Swamp", "Cave", "Forest"),
    "GROUND": ("Desert", "Mountain", "Cave"),
    "FLYING": ("City", "Grassland", "Forest", "Mountain", "Freshwater", "Ocean", "Beach and Coast"),
    "PSYCHIC": ("City", "Forest", "Mountain", "Cave"),
    "BUG": ("City", "Grassland", "Forest", "Marsh and Swamp"),
    "ROCK": ("Cave", "Mountain", "Desert", "Beach and Coast"),
    "GHOST": ("City", "Cave", "Forest", "Marsh and Swamp"),
    "DRAGON": ("Mountain", "Cave", "Ocean"),
    "DARK": ("City", "Cave", "Forest", "Marsh and Swamp"),
    "STEEL": ("City", "Cave", "Mountain"),
    "FAIRY": ("City", "Forest", "Grassland"),
}


# A small number of families use C helper macros for their full initializer or
# for their type expression. They are valid canonical species, but cannot be
# recovered from an initializer-only parser. Keep their published base types
# here so the catalog remains complete while retaining a simple, robust reader
# for the ordinary species records.
MACRO_INITIALIZER_SPECIES = {
    "NATIONAL_DEX_ALCREMIE": ("ALCREMIE", "Alcremie", ("FAIRY",), False),
    "NATIONAL_DEX_ARCEUS": ("ARCEUS", "Arceus", ("NORMAL",), True),
    "NATIONAL_DEX_CLEFAIRY": ("CLEFAIRY", "Clefairy", ("FAIRY",), False),
    "NATIONAL_DEX_CLEFABLE": ("CLEFABLE", "Clefable", ("FAIRY",), False),
    "NATIONAL_DEX_CLEFFA": ("CLEFFA", "Cleffa", ("FAIRY",), False),
    "NATIONAL_DEX_FLABEBE": ("FLABEBE", "Flabébé", ("FAIRY",), False),
    "NATIONAL_DEX_FLOETTE": ("FLOETTE", "Floette", ("FAIRY",), False),
    "NATIONAL_DEX_FLORGES": ("FLORGES", "Florges", ("FAIRY",), False),
    "NATIONAL_DEX_FURFROU": ("FURFROU", "Furfrou", ("NORMAL",), False),
    "NATIONAL_DEX_GENESECT": ("GENESECT", "Genesect", ("BUG", "STEEL"), True),
    "NATIONAL_DEX_IGGLYBUFF": ("IGGLYBUFF", "Igglybuff", ("NORMAL", "FAIRY"), False),
    "NATIONAL_DEX_JIGGLYPUFF": ("JIGGLYPUFF", "Jigglypuff", ("NORMAL", "FAIRY"), False),
    "NATIONAL_DEX_MINIOR": ("MINIOR", "Minior", ("ROCK", "FLYING"), False),
    "NATIONAL_DEX_MOTHIM": ("MOTHIM", "Mothim", ("BUG", "FLYING"), False),
    "NATIONAL_DEX_OGERPON": ("OGERPON", "Ogerpon", ("GRASS",), True),
    "NATIONAL_DEX_SCATTERBUG": ("SCATTERBUG", "Scatterbug", ("BUG",), False),
    "NATIONAL_DEX_SPEWPA": ("SPEWPA", "Spewpa", ("BUG",), False),
    "NATIONAL_DEX_SILVALLY": ("SILVALLY", "Silvally", ("NORMAL",), True),
    "NATIONAL_DEX_TOGEPI": ("TOGEPI", "Togepi", ("FAIRY",), False),
    "NATIONAL_DEX_UNOWN": ("UNOWN", "Unown", ("PSYCHIC",), False),
    "NATIONAL_DEX_VIVILLON": ("VIVILLON", "Vivillon", ("BUG", "FLYING"), False),
    "NATIONAL_DEX_WIGGLYTUFF": ("WIGGLYTUFF", "Wigglytuff", ("NORMAL", "FAIRY"), False),
}


# Form-specific typings determine membership in the general biome pools.
WILD_FORM_VARIANTS = {
    "DEERLING_SPRING": ("DEERLING_SUMMER", "DEERLING_AUTUMN", "DEERLING_WINTER"),
    "BURMY_PLANT": ("BURMY_SANDY", "BURMY_TRASH"),
    "ROCKRUFF": ("ROCKRUFF_OWN_TEMPO",),
    "RATTATA": ("RATTATA_ALOLA",),
    "DIGLETT": ("DIGLETT_ALOLA",),
    "MEOWTH": ("MEOWTH_ALOLA", "MEOWTH_GALAR"),
    "ZIGZAGOON": ("ZIGZAGOON_GALAR",),
    "WOOPER": ("WOOPER_PALDEA",),
}

REGIONAL_TYPES = {
    "RATTATA_ALOLA": ("DARK", "NORMAL"),
    "DIGLETT_ALOLA": ("GROUND", "STEEL"),
    "MEOWTH_ALOLA": ("DARK",),
    "MEOWTH_GALAR": ("STEEL",),
    "ZIGZAGOON_GALAR": ("DARK", "NORMAL"),
    "WOOPER_PALDEA": ("POISON", "GROUND"),
}


@dataclass(frozen=True)
class Species:
    constant: str
    name: str
    national_dex: str
    types: tuple[str, ...]
    excluded: bool


def c_initializer_blocks(text: str):
    """Yield SPECIES_* constant names and their complete brace blocks."""
    # Restrict this to explicit brace initializers. Without the brace, a macro
    # initializer (such as an Unown form) could incorrectly consume the next
    # ordinary species block.
    pattern = re.compile(r"^[ \t]*\[SPECIES_([A-Z0-9_]+)\][ \t]*=[ \t]*\r?\n[ \t]*\{", re.MULTILINE)
    for match in pattern.finditer(text):
        start = match.end() - 1
        depth = 0
        for index in range(start, len(text)):
            if text[index] == "{":
                depth += 1
            elif text[index] == "}":
                depth -= 1
                if depth == 0:
                    yield match.group(1), text[start:index + 1]
                    break


def get_field(pattern: str, block: str) -> str | None:
    match = re.search(pattern, block, re.DOTALL)
    return match.group(1) if match else None


def read_canonical_species() -> list[Species]:
    by_national_dex: dict[str, Species] = {}
    for path in sorted(SPECIES_INFO_DIR.glob("gen_*_families.h")):
        for constant, block in c_initializer_blocks(path.read_text()):
            if "_MEGA" in constant:
                continue
            national_dex = get_field(r"\.natDexNum\s*=\s*(NATIONAL_DEX_[A-Z0-9_]+)", block)
            name = get_field(r'\.speciesName\s*=\s*_\("([^"]+)"\)', block)
            types_field = get_field(r"\.types\s*=\s*MON_TYPES\(([^)]*)\)", block)
            if not national_dex or not name or not types_field or national_dex in by_national_dex:
                continue
            types = tuple(re.findall(r"TYPE_([A-Z]+)", types_field))
            if not types:
                continue
            excluded = (
                constant in LEGENDARY_SPECIES
                or ".isMythical = TRUE" in block
                or ".isUltraBeast = TRUE" in block
                or ".isParadox = TRUE" in block
            )
            by_national_dex[national_dex] = Species(constant, name, national_dex, types, excluded)
    for national_dex, (constant, name, types, excluded) in MACRO_INITIALIZER_SPECIES.items():
        by_national_dex.setdefault(national_dex, Species(constant, name, national_dex, types, excluded))
    return sorted(by_national_dex.values(), key=lambda species: int(species.national_dex.rsplit("_", 1)[-1]) if species.national_dex.rsplit("_", 1)[-1].isdigit() else species.name)


def species_biomes(species: Species) -> tuple[str, ...]:
    biomes = {biome for species_type in species.types for biome in TYPE_BIOMES[species_type]}
    if species.constant in UNDERWATER_SPECIES:
        biomes.add("Underwater")
    if species.constant in EARLY_LAND_SPECIES:
        biomes.add("Early Land")
    if species.constant in EARLY_WATER_SPECIES:
        biomes.add("Early Water")
    if species.constant in SNOW_LAND_SPECIES:
        biomes.add("Snow Land")
    if species.constant in SNOW_WATER_SPECIES:
        biomes.add("Snow Water")
    if species.constant in MOUNTAIN_LAND_SPECIES:
        biomes.add("Mountain Land")
    if species.constant in MOUNTAIN_WATER_SPECIES:
        biomes.add("Mountain Water")
    if species.constant in FAIRY_CAVE_SPECIES:
        biomes.add("Fairy Cave")
    if species.constant in RAINY_LAND_SPECIES:
        biomes.add("Rainy Land")
    if species.constant in RAINY_WATER_SPECIES:
        biomes.add("Rainy Water")
    if species.constant in BUG_FOREST_SPECIES:
        biomes.add("Bug Forest")
    if species.constant in WOODLAND_SPECIES:
        biomes.add("Woodland")
    if species.constant in DAMP_GRASSLAND_SPECIES:
        biomes.add("Damp Grassland")
    if species.constant in COASTAL_LAND_SPECIES:
        biomes.add("Coastal Land")
    if species.constant in COASTAL_SURF_SPECIES:
        biomes.add("Coastal Surf")
    if species.constant in COASTAL_FISHING_SPECIES:
        biomes.add("Coastal Fishing")
    return tuple(biome for biome in BIOME_ORDER if biome in biomes)


def write_csv(species: list[Species]) -> int:
    eligible = [entry for entry in species if not entry.excluded]
    canonical_by_constant = {entry.constant: entry for entry in eligible}
    for canonical, variants in WILD_FORM_VARIANTS.items():
        source = canonical_by_constant[canonical]
        eligible.extend(
            Species(variant, source.name, source.national_dex, REGIONAL_TYPES.get(variant, source.types), False)
            for variant in variants
        )
    entries_by_biome: dict[str, list[Species]] = defaultdict(list)
    for entry in eligible:
        for biome in species_biomes(entry):
            entries_by_biome[biome].append(entry)

    uncovered = [entry for entry in eligible if not species_biomes(entry)]
    if uncovered:
        raise RuntimeError(f"Eligible species without a biome: {uncovered}")
    with OUTPUT_CSV.open("w", newline="") as output:
        writer = csv.writer(output, lineterminator="\n")
        writer.writerow(("biome", "species_constant", "species_name", "national_dex", "types"))
        for biome in BIOME_ORDER:
            for entry in sorted(entries_by_biome[biome], key=lambda entry: entry.name.casefold()):
                writer.writerow((biome, f"SPECIES_{entry.constant}", entry.name, entry.national_dex, "/".join(entry.types)))
    return len(eligible)


def main() -> int:
    species = read_canonical_species()
    if not species:
        raise RuntimeError("No canonical species could be read")
    eligible_count = write_csv(species)
    print(f"Wrote {OUTPUT_CSV.relative_to(REPO_ROOT)} ({eligible_count} eligible catalog species).")
    return 0


if __name__ == "__main__":
    sys.exit(main())
