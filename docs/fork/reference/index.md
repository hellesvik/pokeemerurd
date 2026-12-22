# Reference data

This directory contains generated or reviewable data used by the fork's biome
encounter randomizer:

- [Biome species catalog](./biome_species_catalog.csv) lists eligible species
  by biome and generation constraints.
- [Biome encounter assignments](./biome_encounter_assignments.csv) lists the
  map, encounter method, and biome assignments for LeafGreen and FireRed (Kanto and Sevii).

Regenerate the catalog before the encounter assignments. The catalog also feeds
the game build. Run these commands from the repository root to refresh the references.

```sh
python3 tools/generate_biome_species_catalog.py
python3 tools/generate_biome_encounter_data.py
python3 tools/generate_frlg_boss_reference.py
python3 tools/generate_evolution_reference.py
```

See the [boss teams](../../player/boss_battles.md) and [evolution guide](../../player/pokemon_evolution_methods.md).
The [biome encounter randomizer](../randomizers/biome_encounter_randomizer.md)
explains how they are consumed.
