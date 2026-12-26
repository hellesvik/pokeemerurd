# Randomizer guide

## Wild encounters

All ordinary encounter methods use the current map's biome, its inclusive BST
range, and the selected maximum generation. Legendary, Mythical, Ultra Beast,
and Paradox Pokémon are excluded from these ordinary pools. Randomization
changes species only: the original encounter rates and level ranges remain.
Each map and method receives its own deterministic selections for that save.

| Encounter type | Species and slot rules |
| --- | --- |
| Land, including grass and cave floors | Three distinct species from the map's biome and BST range. The normal twelve weighted slots repeat those three species. No additional type requirement. |
| Surf | Three distinct species from the map's biome and BST range. The normal five weighted slots repeat those three species. |
| Fishing | Six distinct species from the map's biome and BST range. The single Rod can fish all six with equal probability. Fishing levels follow local grass encounters, or Surf levels where grass is unavailable. |
| Rock Smash | Three distinct Rock-, Ground-, or Steel-type species from the map's biome and BST range. The normal weighted slots repeat those three species. |
| Hatched Eggs | One first-stage species that can evolve, selected from any biome using BST 100–550. Species with no evolutions are excluded. The result is chosen when the Egg hatches. Ordinary special-species exclusions apply. |

Wishiwashi counts as **398 BST** for wild encounter ranges, averaging Solo and School forms.

Surf and fishing have no type restrictions. Vermilion City assigns a separate
coastal pool to each method. Where the methods share a biome, both can draw
from its full eligible roster.

Oak offers three distinct seeded starters. See [gifts, trades and fossils](../fork/randomizers/gift_pokemon_and_fossils.md)
and [current encounter ranges](../fork/reference/biome_encounter_assignments.csv).
All methods share the area's [catch allowance](nuzlocke.md).

## Item randomizer

Item Balls, hidden items, and Gym Leader item gifts are randomized in every startup mode.
Single-purpose evolution items, Mega Stones, and species-specific form items
appear only when their Pokémon can actually be obtained from the Pokémon
randomizer in the selected generation range. Randomized special static
encounters and obtainable pre-evolutions count; Pokémon excluded by the BST
rules do not. Items requiring multiple Pokémon require all of them. Evolution
items with battle-held effects remain available regardless, and all Mega
Stones are excluded when Mega Evolution is disabled.
Celadon Department Store 2F sells evolution stones and the Linking Cord.

## Ability randomizer

Eligible evolutionary families receive one deterministic ability.
Exceptions exist, including boss battles and form change abilities.
More info is available in the [Ability Randomizer documentation](../fork/randomizers/ability_randomizer.md).

## Gen 9 TMs

TM001–TM229 have fixed Scarlet/Violet move assignments, including the DLC.
The item randomizer changes where TMs appear.
Celadon Department Store 2F sells eight seeded TMs, one copy of each per save.
TMs are consumed unless **Reusable TMs** is enabled in Custom; HMs stay reusable.
The TM/HM pocket holds all 229 TMs and eight HMs. See [Gen 9 TMs](../fork/randomizers/tm_randomizer.md).
