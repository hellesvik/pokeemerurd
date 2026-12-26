# LGFR biome work

Apply these defaults when creating, reviewing or assigning biomes anywhere in
this repository. Explicit user instructions take precedence.

## Build the habitat first

- Consider all nine generations. Include every species or form that plausibly
  lives there. Never trim or pad a pool to match another biome's size.
- Judge each evolutionary stage and regional form by habitat, behavior,
  appearance and lore. Look beyond typing for less obvious inhabitants.
  Use each form's own types and debut generation.
- Allow overlap wherever it makes ecological sense. Check neighboring areas
  for excessive repetition and look for overlooked local species.
- Build the full habitat before applying local BST limits. Preserve established
  inclusive bands unless asked to change them. Use one BST range for land, Surf,
  fishing and Rock Smash across all floors and sections of a named LGFR
  location. Resolve candidate shortages through habitat selection.
- Use the game's encounter BST rules. Wishiwashi counts as 398 BST, the rounded
  mean of Solo and School. Shedinja remains eligible where it fits.

## Assign encounters

- Design for a Nuzlocke with one catch per named location across methods and
  floors. Follow [LGFR progression](docs/fork/balance.md) through the first
  Champion victory. A viable team should be possible without optional areas,
  boat trips or postgame encounters.
- Inspect the map's actual encounter methods. Create Land and Water pools where
  both habitats exist. Amphibious and shoreline species can belong to both.
  Split Surf and Fishing when they represent distinct habitats.
- Surf and fishing have no universal type filter. Rock Smash requires at least
  one Rock, Ground or Steel type. Preserve ordinary encounter exclusions for
  Legendary, Mythical, Ultra Beast and Paradox Pokémon.
- Give themed habitats a recognizable identity with varied supporting species.
  Measure type representation after BST and generation filtering. Keep uniform
  selection without replacement. Avoid quotas, guaranteed species and extra
  weighting unless requested.
- Consider overworld weather and its battle effects. Change weather only when
  requested. Preserve unrelated assignments, levels, rates and progression.

## Implement and verify

- Edit curated species and map assignments in the generators. Register new
  biomes consistently in both generators, the runtime and the test enums.
  Regenerate the reference CSVs and compiled tables in this order.

  ```sh
  python3 tools/generate_biome_species_catalog.py
  python3 tools/generate_biome_encounter_data.py
  ```

- Update the [biome guide](docs/fork/randomizers/biome_encounter_randomizer.md).
  Review generated changes for unintended effects on neighboring maps and
  shared pools. Add regression tests for assignments and habitat characteristics.
- Check every supported generation cap from Gen 3 through Gen 9. Each assigned
  method needs enough distinct eligible entries for three land, Surf or Rock
  Smash selections, or six fishing selections with the single Rod. Run
  `make -j6 check TESTS='Every biome assignment*'` and relevant focused tests.

## Use the encounter slideshow as the review status list

- The [LGFR slideshow](docs/fork/slides/LGFR-through-Route-10.pdf) records
  which locations the user has chosen to review. A missing slide means the
  location is pending. Preserve gaps in story progression.
- Add a slide only when the user explicitly selects that location for biome
  work or asks to include it in the deck. A shared biome, passing mention,
  map adjacency or story order does not authorize adding a location.
- When encounter data changes, refresh affected slides already in the PDF.
  Keep unreviewed locations out even when their in-game tables change.
  Keep one slide per named catch location across all floors.
- Use the approved Route 10 layout. Show the actual map, a short habitat
  summary, relevant weather and battle effects, encounter methods, BST range,
  eligible counts and all eligible Gen 1–9 sprites in compact, unlabeled rows.
  Combine Surf and fishing only when their eligible pools match. Omit the
  guide banner and footer.
- Deliver one updated PDF. Render and inspect changed pages for clipping and
  missing sprites. Verify the counts, ranges and methods against the regenerated
  tables and game filters. Report any slide you could not refresh or verify.

## Report results

For each new or substantially revised biome, distinguish the full catalog count
(including forms), eligible entries per location and method, and distinct
selections per save. Give the BST range and use all nine generations for
reported counts unless requested otherwise. Include counts and percentages
for relevant dominant types, significant overlap with neighboring habitats,
and notable inclusions or exclusions. Identify any verification left incomplete.
