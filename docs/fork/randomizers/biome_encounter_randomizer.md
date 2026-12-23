# Biome encounter randomizer

Each [LGFR encounter table](../reference/biome_encounter_assignments.csv) specifies a map,
method, biome, inclusive BST band and slot count. The game uses compiled assignments.
The [species catalog](../reference/biome_species_catalog.csv) allows overlapping memberships.
See the [encounter rules](../../player/randomizers.md) for generation, type and slot filters.

## Biomes

The shared catalog contains these pools. Some have no Kanto assignments.

- City
- Grassland
- Forest
- Bug Forest
- Woodland
- Damp Grassland
- Cave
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
- Freshwater
- Ocean
- Underwater
- Early Land
- Early Water
- Snow Land
- Snow Water
- Rainy Land
- Rainy Water

Viridian Forest uses Bug Forest at 170–290 BST. With all nine generations
enabled, 20 of the 26 eligible Pokémon are Bug types. Pichu, Pidgey,
Hoothoot, Seedot, Budew and Morelull provide the remaining variety.
The usual three randomized slots have no fixed type quota.

Early Land and Early Water share shoreline species and include Pokémon up to 290 BST.
Pallet Town, Viridian City and Route 1 use Early Land at 150–250 BST.
Pallet Town and Viridian City also use Early Water at 150–250 BST.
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

The derived table must be stable for that save. Its results must not depend on
the order in which maps are visited or encounters occur.

Maps in the same biome draw from the same candidate pool, but receive their own
randomized species tables. They may overlap by chance or by intentional
weighting, but are not required to be identical. Maps retain their own encounter
rate and level ranges.

## Updating the references

Run `python3 tools/generate_biome_species_catalog.py` before
`python3 tools/generate_biome_encounter_data.py`. The latter publishes LGFR rows and
builds the shared game header. [Planned BST bands](../balance.md) are design targets.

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
| Route 4 Surf and fishing | 150–400 | 22 each |

**Pewter City and both routes** share Bunnelby, Cleffa, Diglett, Alolan Diglett,
Fletchling, Makuhita, Meditite, Nacli, Noibat, Poochyena, Rockruff, Own Tempo
Rockruff, Roggenrola, Rolycoly, Rookidee, Shinx, Spearow, Starly, Taillow,
Whismur, Wooloo and Zubat.

**Routes 3 and 4** also include Bonsly and Riolu.

**Route 4 grass** additionally includes Bagon, Binacle, Geodude, Gible,
Jangmo-o, Larvitar, Machop, Mankey, Numel, Sandshrew, Swablu, Timburr and Tinkatink.

**Route 4 Surf and fishing** both draw from Azurill, Barboach, Binacle, Buizel,
Chewtle, Corphish, Dewpider, Dratini, Ducklett, Feebas, Goldeen, Magikarp, Marill,
Mudkip, Palpitoad, Poliwag, Poliwhirl, Psyduck, Squirtle, Surskit, Tympole
and Wooper.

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

| Location | Grass BST | Rainy Land | Rainy Water Surf | Rainy Water fishing |
|---|---:|---:|---:|---:|
| Cerulean City | 220–320 | 26 | 24 | 24 |
| Route 24 | 220–320 | 26 | 24 | 24 |
| Route 25 | 230–330 | 27 | 24 | 24 |

Water encounters use 150–400 BST. Wattrel qualifies for both methods.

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

Coastal Land includes 229 entries across tide pools, estuary mudflats, dunes,
coastal vegetation, windswept bluffs and working docks. Choose species by
habitat suitability before applying the route’s BST limits. Pool sizes can
vary freely across biomes.
Coastal Surf has 147 entries including seabirds, surface swimmers and
shoreline wildlife. Coastal Fishing has 115 entries concentrated around
fish, crustaceans, reef and seabed species. Both include Inkay and Dratini.
Wingull is exclusive to Surf and Tynamo to fishing among these two pools.

| Method | Biome | BST | Eligible entries with all generations |
|---|---|---:|---:|
| Grass | Coastal Land | 250–350 | 79 |
| Surf | Coastal Surf | 150–400 | 61 |
| Fishing | Coastal Fishing | 150–400 | 47 |

Grass offers 75 distinct species across 79 entries, counting regional forms
of Rattata, Meowth and Diglett separately. Wishiwashi qualifies for both at its mixed BST of 398.
