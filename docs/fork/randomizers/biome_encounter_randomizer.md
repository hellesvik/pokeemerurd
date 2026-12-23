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
- Cave
- Fairy Cave
- Mountain (legacy maps only)
- Mountain Land
- Mountain Water
- Desert
- Beach/coast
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

Cerulean City and Routes 24 and 25 use Snow Land in grass and Snow Water for
Surf and fishing. Land encounters have 220–320 BST in Cerulean and on Route 24,
and 230–330 BST on Route 25. Water encounters have 150–400 BST throughout.
The pools overlap for shoreline species such as Spheal and Piplup. The existing
Snow/ice pool remains separate.

These three outdoor maps use `WEATHER_SNOW`. Gen 9 Snow raises Ice types'
Defense by 50% and deals no end-of-turn damage. Cerulean Gym stays indoors
with its existing weather.

Early Land and Early Water share shoreline species and include Pokémon up to 290 BST.
Pallet Town, Viridian City and Route 1 use Early Land at 150–250 BST.
Pallet Town and Viridian City also use Early Water at 150–250 BST.
Routes 2 and 22 and Viridian Forest use Early Land at 170–290 BST. Route 22 also uses
Early Water at the same range. Surf draws from the full curated Early Water pool.
Fishing accepts Water types and Azurill there so six species qualify even through Gen 3.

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
| Route 4 Surf and fishing | 150–400 | 20 each |

**Pewter City and both routes** share Bunnelby, Cleffa, Diglett, Alolan Diglett,
Fletchling, Makuhita, Meditite, Nacli, Noibat, Poochyena, Rockruff, Own Tempo
Rockruff, Roggenrola, Rolycoly, Rookidee, Shinx, Spearow, Starly, Taillow,
Whismur, Wooloo and Zubat.

**Routes 3 and 4** also include Bonsly and Riolu.

**Route 4 grass** additionally includes Bagon, Binacle, Geodude, Gible,
Jangmo-o, Larvitar, Machop, Mankey, Numel, Sandshrew, Swablu, Timburr and Tinkatink.

**Route 4 Surf and fishing** both draw from Barboach, Binacle, Buizel,
Chewtle, Corphish, Dewpider, Ducklett, Feebas, Goldeen, Magikarp, Marill,
Mudkip, Palpitoad, Poliwag, Poliwhirl, Psyduck, Squirtle, Surskit, Tympole
and Wooper. Dratini belongs to Mountain Water but its Dragon typing excludes
it from Surf (Water or Flying) and fishing (Water).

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
