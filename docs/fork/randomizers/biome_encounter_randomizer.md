# Biome encounter randomizer

Each [LGFR encounter table](../reference/biome_encounter_assignments.csv) specifies a map,
method, biome, inclusive BST band and slot count. Land, Surf, fishing and Rock Smash share
one inclusive BST range across all floors of a named LGFR location. The game
uses compiled assignments. At Mt. Ember, Rock Smash uses Cave Land at the same
440–540 BST as Volcanic land encounters so even Gen 3 has enough candidates.
The [species catalog](../reference/biome_species_catalog.csv) allows overlapping memberships.
See the [encounter rules](../../player/randomizers.md) for generation, type and slot filters.

## Biomes

The shared catalog contains these pools. Some have no Kanto assignments.

- City
- Grassland
- Forest
- Bug Forest
- Underground Path
- Woodland
- Damp Grassland
- Cave Land
- Cave Water
- Fairy Cave
- Mountain (legacy maps only)
- Mountain Land
- Mountain Water
- Desert
- Beach/coast (legacy maps only)
- Coastal Land
- Coastal Surf
- Coastal Fishing
- Marsh/swamp
- Volcanic
- Snow/ice
- Icy Cave Land
- Icy Cave Water
- Freshwater
- Ocean (legacy assignments)
- Ocean Surf
- Ocean Fishing
- Underwater
- Early Land
- Early Water
- Snow Land
- Snow Water
- Savanna Land
- Savanna Water
- Rainy Land
- Rainy Water
- Thunderstorm Land
- Thunderstorm Water
- Twilight Town
- Haunted Tower
- Haunted House
- Sand Beach
- Warrior’s Pass Land
- Warrior’s Pass Water
- Ancient Dragon Cavern
- Sun Coast Land
- Sun Coast Surf
- Sun Coast Fishing
- Smog Land
- Smog Water

Viridian Forest uses Bug Forest at 170–290 BST. With all nine generations
enabled, 20 of the 26 eligible Pokémon are Bug types. Pichu, Pidgey,
Hoothoot, Seedot, Budew and Morelull provide the remaining variety.
The usual three randomized slots have no fixed type quota.

Wiglett is exclusive to aquatic pools. Early Land and Early Water share other shoreline species and include Pokémon up to 290 BST.
Pallet Town, Viridian City and Routes 1 and 21 use Early Land at 150–250 BST.
Pallet Town, Viridian City and Route 21 also use Early Water at 150–250 BST.

A two-tile opening in the fence south of Pallet leads to Route 21’s northern
grass without Surf. Grass levels match Route 1 (2–5) in both versions.
North and South share one catch allowance. Both sections
use Pallet’s full eligible roster of 58 grass and 10 water entries with all
generations enabled. Each section draws three for grass, three for Surf and
six for the Rod, without replacement within each method.

Routes 2 and 22 use Early Land at 170–290 BST. Route 22 also uses
Early Water at the same range. Surf and fishing both draw from the full Early Water pool.

All eleven Kanto towns, cities and Indigo Plateau contain wild encounter grass.
The land tables use each location's existing biome and BST range with wild
Pokémon levels appropriate to that part of the story. The grass and water
encounters in the same town share one catch allowance.

### Form rules

For biome and route selection, Wishiwashi counts as **398 BST**, the rounded mean of
Solo (175) and School (620). It can appear only in bands containing 398, which excludes
both early pools. Shedinja remains eligible for Early Land at 236 BST.

Early Land includes both extra Burmy cloaks, Own Tempo Rockruff, Alolan Rattata,
Diglett and Meowth, Galarian Meowth and Zigzagoon, and Paldean Wooper. Regional forms
use their own types and debut generation. Paldean Wooper, Bidoof, Dreepy and Tynamo
can appear in both early habitats.

## Per-save generation

At new-game initialization, the feature creates a per-save encounter seed. For
each map encounter table and encounter method, it deterministically derives
replacement species from that seed, map identity, method, and slot. This avoids
storing every route table in the save while ensuring contents never depend on
map visit order.

The game filters the pool first, then draws uniformly without replacement.
Each eligible species or form has the same chance of filling each randomized
slot. The normal encounter weights still determine how often players see
each selected species. Updating from the previous selection algorithm can
change the species in existing saves.

Maps in the same biome draw from the same candidate pool, but receive their own
randomized species tables. They may overlap by chance or by intentional
weighting, but are not required to be identical. Maps retain their own encounter
rate and level ranges.

## Updating the references

Run `python3 tools/generate_biome_species_catalog.py` before
`python3 tools/generate_biome_encounter_data.py`. The latter publishes LGFR rows and
builds the shared game header. [Planned BST bands](../balance.md) are design targets.

## City encounters

City has 303 curated entries across all nine generations. The roster includes
companions, street scavengers, rooftop birds, park wildlife and species drawn
to power lines, workshops and buildings. Saffron’s grass can yield Porygon,
Kadabra, Machoke and both Persian forms. Each map draws three distinct land
entries per save. The table counts eligible forms before those draws.

| Land location | BST | Eligible | Most frequent type | Shared with Saffron |
|---|---:|---:|---|---:|
| Saffron City | 340–440 | 73 | Normal 21 (29%) | 73 |
| Power Plant | 370–470 | 81 | Normal 24 (30%) | 53 |

Flying types account for 18 of Saffron’s 73 entries (25%). The City pool
does not supply LGFR water encounters.

## Mountain encounters around Mt. Moon

Mountain Land covers rocky foothills and cliffs. Mountain Water covers streams
and lakes. Binacle and Barbaracle belong to both pools.

With all nine generations enabled, the following Pokémon qualify before the
randomizer selects each map's slots. Counts include distinct forms.

| Location and method | BST | Eligible entries |
|---|---:|---:|
| Pewter City grass | 180–280 | 22 |
| Route 3 grass | 190–290 | 24 |
| Route 4 grass | 210–310 | 37 |
| Route 4 Surf and fishing | 210–310 | 13 each |

**Pewter City and both routes** share Bunnelby, Cleffa, Diglett, Alolan Diglett,
Fletchling, Makuhita, Meditite, Nacli, Noibat, Poochyena, Rockruff, Own Tempo
Rockruff, Roggenrola, Rolycoly, Rookidee, Shinx, Spearow, Starly, Taillow,
Whismur, Wooloo and Zubat.

**Routes 3 and 4** also include Bonsly and Riolu.

**Route 4 grass** additionally includes Bagon, Binacle, Geodude, Gible,
Jangmo-o, Larvitar, Machop, Mankey, Numel, Sandshrew, Swablu, Timburr and Tinkatink.

**Route 4 Surf and fishing** both draw from Barboach, Binacle, Chewtle,
Corphish, Dewpider, Dratini, Ducklett, Marill, Mudkip, Poliwag, Surskit,
Tympole and Wooper.

## Cave Land and Cave Water

Cave Land covers burrowers, bats, mineral dwellers, fungi and other species
found in dark passages. Its 170 entries supply land and Rock Smash tables
in ordinary caves. Diglett’s Cave B1F has only land encounters. With all
generations enabled, 56 entries fit its 250–350 BST range, including both
Diglett forms. Each save draws three distinct entries.

Rock Tunnel uses Cave Land at 270–385 BST on both floors. With all nine
generations, 57 entries qualify on land, including 47 shared with Diglett’s
Cave. On B1F, 33 of those entries also qualify for Rock Smash through a
Rock, Ground or Steel type. Each floor draws three land entries per save
and B1F draws three Rock Smash entries. Both floors share one catch.

Cave Water covers underground streams, pools and flooded caverns. Its 96
entries supply Surf and fishing in Cerulean Cave. Specialized habitats
such as Mt. Moon and the Underground Paths keep their own pools.

## Fairy Cave in Mt. Moon

Mt. Moon 1F, B1F and B2F each draw three distinct species from the same
200–300 BST pool. The floors share one catch allowance.

With the Gen 3 limit, 14 Pokémon qualify. They are Baltoy, Cleffa, Duskull,
Geodude, Igglybuff, Jigglypuff, Kirlia, Marill, Paras, Shroomish, Snubbull,
Togepi, Whismur and Zubat.

With all nine generations, 28 Pokémon qualify. The additional 14 are Bronzor,
Chingling, Cottonee, Foongus, Gothita, Hatenna, Impidimp, Litwick, Milcery,
Morelull, Munna, Noibat, Roggenrola and Tinkatink.

Clefairy belongs to Fairy Cave but exceeds Mt. Moon's limit at 323 BST.

## Thunderstorms on Routes 9 and 10

Both outdoor routes use thunderstorm weather, which starts rain and Electric
Terrain in battle. Route 10 uses the same weather on both sides of Rock Tunnel.

Thunderstorm Land expands Rainy Land with Electric families and rocky foothill
species for 128 entries. Thunderstorm Water adds the Chinchou, Tynamo and
Tadbulb families to Rainy Water for 56 entries. Each eligible entry has equal
selection weight. A particular save can have no Electric encounters.

| Location and method | BST | Eligible with all generations | Electric |
|---|---:|---:|---:|
| Route 9 grass | 260–360 | 50 | 15 |
| Route 10 grass | 270–370 | 49 | 16 |
| Route 10 Surf and fishing, each | 270–370 | 18 | 4 |

## Rainy encounters around Cerulean

Cerulean City and Routes 24 and 25 use Rainy Land in grass and standard
rain (`WEATHER_RAIN`) outdoors. Cerulean City and Routes 24 and 25 also use
Rainy Water for Surf and fishing. Cerulean Gym retains its indoor weather.

Rainy Land has 70 entries for wet grasslands, including fungi, amphibians and
Electric types. Rainy Water has 49 entries for rivers and ponds. The pools
share 38 entries, including Lotad, Surskit and Buizel. See the Rainy Land and
Rainy Water rows in the [species catalog](../reference/biome_species_catalog.csv)
for the full lists.

These counts show eligible species with all nine generations enabled, using
the current BST bands before randomized slot selection. Electrike and Wattrel
are the only Electric types within these grass ranges. Manectric and
Kilowattrel remain in the pool above the current caps.

| Location | BST | Rainy Land | Rainy Water Surf | Rainy Water fishing |
|---|---:|---:|---:|---:|
| Cerulean City | 220–320 | 26 | 16 | 16 |
| Route 24 | 220–320 | 26 | 16 | 16 |
| Route 25 | 230–330 | 27 | 17 | 17 |

Wattrel qualifies for both methods.

## Woodland and Damp Grassland

Woodland mixes 162 forest and meadow species. Route 5 uses Damp Grassland,
the union of Woodland and Rainy Land. The 12 shared entries appear once,
giving 220 candidates before BST and generation filters.

| Location | Grass biome | BST | Eligible with all generations |
|---|---|---:|---:|
| Route 5 | Damp Grassland | 240–340 | 149 |
| Routes 6 and 11 | Woodland | 250–350 | 143 |
| Routes 7 and 8 | Woodland | 280–380 | 123 |

Route 5 has only grass encounters. Rain fades from ten active drops in
Cerulean to five on Route 5 and returns to ten on the way back. Battles
use standard rain. Route 6 keeps Freshwater and Route 11 keeps Ocean.

## Vermilion City

Coastal Land includes 228 entries across tide pools, estuary mudflats, dunes,
coastal vegetation, windswept bluffs and working docks. Choose species by
habitat suitability before applying the route’s BST limits. Pool sizes can
vary freely across biomes.
Coastal Surf has 147 entries including seabirds, surface swimmers and
shoreline wildlife. Coastal Fishing has 115 entries concentrated around
fish, crustaceans, reef and seabed species. Both include Inkay and Dratini.
Wingull is exclusive to Surf and Tynamo to fishing among these two pools.

| Method | Biome | BST | Eligible entries with all generations |
|---|---|---:|---:|
| Grass | Coastal Land | 250–355 | 84 |
| Surf | Coastal Surf | 250–355 | 52 |
| Fishing | Coastal Fishing | 250–355 | 40 |

Grass offers 80 distinct species across 84 entries, counting regional forms
of Rattata, Meowth and Diglett separately. Wishiwashi exceeds the city’s cap at its mixed BST of 398.

## Underground Paths

Both pedestrian tunnels use the 144-entry Underground Path biome, with
urban vermin, bats, burrowers, industrial Pokémon and other species suited
to dark, enclosed passages.

| Location | BST | Wild levels | Eligible entries with all generations |
|---|---:|---:|---:|
| North–south (Routes 5 and 6) | 240–340 | 10–16 | 56 |
| East–west (Routes 7 and 8) | 280–380 | 15–22 | 48 |

Each passage has three save-seeded species, a low encounter rate of 5, and
its own catch allowance. The tunnel floor tiles support indoor wild
encounters. Entrance buildings and stairs remain safe.


## Lavender Town and Pokémon Tower

Both locations keep 290–390 BST. With all generations enabled, Twilight Town
has 30 eligible entries out of 98, including 11 Ghost types. Vulpix, Houndour
and Zorua share the town grass with woodland spirits. Haunted Tower has 27
eligible entries out of 66, including 15 Ghost types. Bronzor, Baltoy and
Unown join the ghosts among the memorials.

The pools share 15 eligible entries, including Cubone. Each map draws three
distinct species per save with no type quota. Floors 3F–7F share one catch
allowance, separate from the town. The Silph Scope requirement still applies.

## Sun Coast on Cycling Road

Routes 16–18 use clear weather and Sun Coast Land. Its 180 entries come
from dry scrub, coastal grass and tidal flats. Each route draws three
distinct grass encounters per save. Cycling Road has no Surf or fishing
tables, so Sun Coast Surf (125 entries) and Fishing (102) remain unused.

| Route | BST | Eligible | Fire |
|---|---|---:|---:|
| 16 | 290–420 | 72 | 19 (26%) |
| 17 | 330–430 | 42 | 11 (26%) |
| 18 | 340–440 | 42 | 11 (26%) |

## Snow on Routes 14 and 15

Snow Land covers 102 species and forms, including Ice types, winter wildlife
and cold-adapted mammals and birds. Snow Water has 62 entries. The outdoor
maps use Gen 9 snow, which boosts Ice-type Defense by 50% without hail damage.

| Location | BST | Eligible with all generations | Ice types | Draws per save |
|---|---|---:|---:|---:|
| Route 14 grass | 300–440 | 40 | 16 (40%) | 3 |
| Route 15 grass | 350–450 | 25 | 7 (28%) | 3 |

The routes share 23 land entries. Route 14 includes Stufful, while Route 15
gains Alolan Sandslash and Piloswine.

## Savanna in Fuchsia City and the Safari Zone

Savanna Land covers 387 species and forms from open grass, scattered trees
and dry scrub. Savanna Water covers 94 freshwater and watering-hole species
and forms. Both locations have clear weather with no battle effect.

| Location | BST | Grass | Normal | Surf and Rod, each | Water type |
|---|---|---:|---:|---:|---:|
| Fuchsia City | 350–450 | 97 | 27 (28%) | 17 | 13 (76%) |
| Safari Zone, each section | 350–490 | 169 | 53 (31%) | 34 | 26 (76%) |

With all nine generations, Fuchsia shares 13 grass entries with Route 15
and 15 with Route 18. The reserve includes every Fuchsia candidate plus
72 more on land and 17 more in water. Chansey and Dragonair qualify in both.
Girafarig, Zangoose, Seviper and Tropius qualify only in the reserve here.
Kangaskhan and Tauros qualify only in the reserve.

Each map draws three grass, three Surf and six Rod entries uniformly without
replacement within each method. Unusual finds have no extra weighting.
Fuchsia has one catch allowance. Center, East, North and West share a second
allowance across the entire Safari Zone.

## Open ocean on Routes 19 and 20

Ocean Surf has 82 species and forms, including seabirds, marine mammals and
open-water swimmers. Ocean Fishing has 87, including reef dwellers, deep-sea
fish and animals living among rocks and kelp. Other maps retain their original
Ocean assignments. Both routes keep clear weather.

| Route | BST | Surf (Water types) | Rod (Water types) | Both methods | Distinct across methods |
|---|---|---:|---:|---:|---:|
| 19 | 380–480 | 27 (22, 81%) | 24 (18, 75%) | 16 | 35 |
| 20 | 390–490 | 32 (24, 75%) | 32 (25, 78%) | 19 | 45 |

With all nine generations, every Route 19 candidate also qualifies on Route 20.
Mantine, Malamar and Barraskewda join both methods there. Kilowattrel and
Bombirdier join Surf, while Gorebyss, Huntail, Relicanth, Slowbro and Slowking
join fishing. Both routes offer both Qwilfish forms and Wishiwashi (398 BST)
through either method. Both Corsola forms are Rod-only, with Galarian Corsola
available from Gen 8. Each route draws three Surf and six Rod species per save,
uniformly without replacement within each method, with one catch per route.

## Seafoam Islands

All five floors share one catch allowance and a 390–515 BST band. Indoor
weather stays clear. Icy Cave Land includes 109 species and forms from
frozen ledges, mineral seams and bat roosts. Icy Cave Water includes 89
from the underground channels and their rocky banks.

| Method | Floors | Eligible through Gen 9 | Dominant type | Draws per floor per save |
|---|---|---:|---|---:|
| Land | 1F through B4F | 50 | 21 Ice (42%), 8 Steel (16%) | 3 |
| Surf | B3F and B4F | 42 | 29 Water (69%) | 3 |
| Rod | B3F and B4F | 42 | 29 Water (69%) | 6 |

Eight species, including Dewgong and Sealeo, qualify on both land and water,
leaving 84 distinct entries. The channels share 29 eligible entries with
Route 20 across its two methods. Alolan Sandslash,
Froslass and Arctibax appear on land. Metang, Durant, Ferrothorn and
Perrserker join Lairon and Alolan Sandslash as eligible Steel types. Articuno stays out of randomized pools.

## Cinnabar Island and Pokémon Mansion

The 16 rippled tiles on the beach south of the lab use Emerald’s Route 111
deep sand and trigger land encounters. The old grass beside the Mansion is
ordinary ground. Sand Beach mixes shorebirds, burrowing species and tidal
wildlife with Fire types from the island’s volcanic slopes. Haunted House
combines spirits, scavengers and Pokémon associated with the ruined laboratory.

Every method uses 420–520 BST. Counts include forms through Gen 9.

| Area and method | Biome | Catalog | Eligible | Type counts | Draws per map |
|---|---|---:|---:|---|---:|
| Island sand | Sand Beach | 155 | 64 | 18 Water (28%), 18 Rock (28%), 12 Fire (19%) | 3 |
| Island Surf | Ocean Surf | 82 | 34 | 24 Water (71%) | 3 |
| Island Rod | Ocean Fishing | 87 | 43 | 31 Water (72%) | 6 |
| Mansion 1F, 2F, 3F and B1F | Haunted House | 176 | 71 | 20 Ghost (28%), 15 Psychic (21%), 13 Dark (18%) | 3 |

The island has 97 distinct candidates across methods. Surf and fishing
share 25 entries. Route 20 shares 24 Surf and 26 Rod entries with Cinnabar.
Drifblim, Magmar, Ninetales and both Marowak forms can appear on the sand
or in the Mansion. The island has one catch allowance across all methods.
The four Mansion floors share a separate allowance. Weather is unchanged.

## Route 23 and Victory Road

Warrior’s Pass pairs martial artists with grazing herds, cliff birds and
territorial predators. The pools between the badge gates support strong
swimmers and shoreline wildlife. Victory Road’s Ancient Dragon Cavern
combines dragon nests with ore seams, fossil beds, bat roosts and ancient
guardians. Route 23 stays clear and the cavern has no weather effect.

| Location and method | Catalog | BST | Eligible through Gen 9 | Draws per save |
|---|---:|---|---:|---:|
| Route 23 grass | 221 | 465–560 | 98 | 3 |
| Route 23 Surf | 96 | 465–560 | 38 | 3 |
| Route 23 Rod | 96 | 465–560 | 38 | 6 |
| Victory Road 1F, 2F and 3F | 189 | 480–560 | 73 | 3 per floor |

Route 23 grass has 31 Fighting types (32%) including all three Paldean Tauros
breeds. Normal and Flying each have 16 entries (16%). Altaria and
Cyclizar are the only eligible land Dragons. The water pool has 33 Water
types (87%) and six Fighting types (16%). Aqua Breed Tauros, Flamigo and
Toxicroak also qualify on land, leaving 133 distinct entries and one catch
across the pass.

The cavern has 22 Rock (30%), 19 Steel (26%) and ten Dragon entries (14%).
Druddigon, Noivern, Tyrantrum and Duraludon qualify. Dragonite and Garchomp exceed
the cap. Lucario is the only Fighting
type (1%). Fifteen land entries are also available on Route 23. All three
floors share one catch allowance. Each method draws uniformly without
replacement on its own map.

## Smog in Celadon and on Routes 12 and 13

Smog Land has 206 entries from neglected lots, roadside vegetation, industrial
sites and city streets. Smog Water has 73 entries for the pond and coastline, including
both Grimer forms, Croagunk and Skrelp. Counts below include all nine
generations. Dark/Poison dual types count once in the last column.

| Location | Smog | BST | Eligible | Dark or Poison |
|---|---|---|---:|---:|
| Celadon grass | Light | 300–400 | 61 | 31 (51%) |
| Celadon Surf and fishing, each | Light | 300–400 | 21 | 7 (33%) |
| Route 12 grass | Medium | 320–420 | 58 | 30 (52%) |
| Route 12 Surf and fishing, each | Medium | 320–420 | 15 | 4 (27%) |
| Route 13 grass | Heavy | 330–440 | 58 | 28 (48%) |
| Route 13 Surf and fishing, each | Heavy | 330–440 | 12 | 4 (33%) |

Both regular and Hisuian Qwilfish qualify for Surf and fishing on Route 13 at the 440 BST cap.

Alolan Raticate (413 BST) and Galarian Linoone (420 BST) qualify in Saffron
and on Routes 12 and 13. Both exceed Celadon’s cap.

Routes 12 and 13 share 48 eligible land entries and eight water entries.
Each map draws three grass encounters, three Surf encounters and six Rod
encounters per save, sharing one catch allowance.

The three outdoor maps use horizontal fog with a grey-purple palette and
varying opacity. Battles start with Misty Terrain at all three densities.
Other foggy maps retain their original appearance.
