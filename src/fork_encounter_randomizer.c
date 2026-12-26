#include "global.h"
#include "event_data.h"
#include "fork_encounter_randomizer.h"
#include "fork_run.h"
#include "fork_randomizer_catalog.h"
#include "pokemon.h"
#include "random.h"
#include "constants/event_objects.h"

#define FORK_ENCOUNTER_RANDOMIZER_VERSION 1

enum ForkEncounterBiome
{
    FORK_BIOME_CITY,
    FORK_BIOME_GRASSL,
    FORK_BIOME_FOREST,
    FORK_BIOME_MOUNTAIN,
    FORK_BIOME_CAVE_LAND,
    FORK_BIOME_CAVE_WATER,
    FORK_BIOME_DESERT,
    FORK_BIOME_VOLCANIC,
    FORK_BIOME_SNOW__ICE,
    FORK_BIOME_MARSH__SWAMP,
    FORK_BIOME_FRESHWATER,
    FORK_BIOME_OCEAN,
    FORK_BIOME_BEACH__COAST,
    FORK_BIOME_UNDERWATER,
    FORK_BIOME_EARLY_LAND,
    FORK_BIOME_EARLY_WATER,
    FORK_BIOME_SNOW_LAND,
    FORK_BIOME_SNOW_WATER,
    FORK_BIOME_MOUNTAIN_LAND,
    FORK_BIOME_MOUNTAIN_WATER,
    FORK_BIOME_FAIRY_CAVE,
    FORK_BIOME_RAINY_LAND,
    FORK_BIOME_RAINY_WATER,
    FORK_BIOME_THUNDERSTORM_LAND,
    FORK_BIOME_THUNDERSTORM_WATER,
    FORK_BIOME_TWILIGHT_TOWN,
    FORK_BIOME_HAUNTED_TOWER,
    FORK_BIOME_SUN_COAST_LAND,
    FORK_BIOME_SUN_COAST_SURF,
    FORK_BIOME_SUN_COAST_FISHING,
    FORK_BIOME_SMOG_LAND,
    FORK_BIOME_SMOG_WATER,
    FORK_BIOME_BUG_FOREST,
    FORK_BIOME_WOODLAND,
    FORK_BIOME_DAMP_GRASSLAND,
    FORK_BIOME_COASTAL_LAND,
    FORK_BIOME_COASTAL_SURF,
    FORK_BIOME_COASTAL_FISHING,
    FORK_BIOME_UNDERGROUND_PATH,
    FORK_BIOME_SAVANNA_LAND,
    FORK_BIOME_SAVANNA_WATER,
    FORK_BIOME_OCEAN_SURF,
    FORK_BIOME_OCEAN_FISHING,
    FORK_BIOME_ICY_CAVE_LAND,
    FORK_BIOME_ICY_CAVE_WATER,
    FORK_BIOME_HAUNTED_HOUSE,
    FORK_BIOME_SAND_BEACH,
    FORK_BIOME_WARRIORS_PASS_LAND,
    FORK_BIOME_WARRIORS_PASS_WATER,
    FORK_BIOME_ANCIENT_DRAGON_CAVERN,
};

struct ForkEncounterAssignment
{
    u8 mapGroup;
    u8 mapNum;
    u8 area;
    u8 biome;
    u16 minBst;
    u16 maxBst;
    u8 slots;
};

#include "data/fork_biome_encounter_data.h"

static const struct ForkEncounterAssignment sAquaHideoutElectrodeAssignment =
{
    MAP_GROUP(MAP_AQUA_HIDEOUT_B1F),
    MAP_NUM(MAP_AQUA_HIDEOUT_B1F),
    WILD_AREA_LAND,
    FORK_BIOME_UNDERWATER,
    350,
    450,
    1,
};

static u16 GetSpeciesBst(enum Species species)
{
    return gSpeciesInfo[species].baseHP
         + gSpeciesInfo[species].baseAttack
         + gSpeciesInfo[species].baseDefense
         + gSpeciesInfo[species].baseSpeed
         + gSpeciesInfo[species].baseSpAttack
         + gSpeciesInfo[species].baseSpDefense;
}

static u16 GetBiomeBst(enum Species species)
{
    // Schooling changes Wishiwashi's strength in battle. Round the midpoint up.
    if (species == SPECIES_WISHIWASHI_SOLO || species == SPECIES_WISHIWASHI_SCHOOL)
        return (GetSpeciesBst(SPECIES_WISHIWASHI_SOLO) + GetSpeciesBst(SPECIES_WISHIWASHI_SCHOOL) + 1) / 2;

    return GetSpeciesBst(species);
}

static const struct ForkEncounterAssignment *FindAssignment(u8 mapGroup, u8 mapNum, enum WildPokemonArea area)
{
    u32 i;
    for (i = 0; i < ARRAY_COUNT(sForkEncounterAssignments); i++)
    {
        const struct ForkEncounterAssignment *assignment = &sForkEncounterAssignments[i];
        if (assignment->mapGroup == mapGroup && assignment->mapNum == mapNum && assignment->area == area)
            return assignment;
    }
    return NULL;
}

static const enum Species *GetBiomePool(u8 biome, u16 *count)
{
    switch (biome)
    {
    case FORK_BIOME_CITY: *count = ARRAY_COUNT(sForkBiomePool_CITY); return sForkBiomePool_CITY;
    case FORK_BIOME_GRASSL: *count = ARRAY_COUNT(sForkBiomePool_GRASSL); return sForkBiomePool_GRASSL;
    case FORK_BIOME_FOREST: *count = ARRAY_COUNT(sForkBiomePool_FOREST); return sForkBiomePool_FOREST;
    case FORK_BIOME_MOUNTAIN: *count = ARRAY_COUNT(sForkBiomePool_MOUNTAIN); return sForkBiomePool_MOUNTAIN;
    case FORK_BIOME_CAVE_LAND: *count = ARRAY_COUNT(sForkBiomePool_CAVE_LAND); return sForkBiomePool_CAVE_LAND;
    case FORK_BIOME_CAVE_WATER: *count = ARRAY_COUNT(sForkBiomePool_CAVE_WATER); return sForkBiomePool_CAVE_WATER;
    case FORK_BIOME_DESERT: *count = ARRAY_COUNT(sForkBiomePool_DESERT); return sForkBiomePool_DESERT;
    case FORK_BIOME_VOLCANIC: *count = ARRAY_COUNT(sForkBiomePool_VOLCANIC); return sForkBiomePool_VOLCANIC;
    case FORK_BIOME_SNOW__ICE: *count = ARRAY_COUNT(sForkBiomePool_SNOW__ICE); return sForkBiomePool_SNOW__ICE;
    case FORK_BIOME_MARSH__SWAMP: *count = ARRAY_COUNT(sForkBiomePool_MARSH__SWAMP); return sForkBiomePool_MARSH__SWAMP;
    case FORK_BIOME_FRESHWATER: *count = ARRAY_COUNT(sForkBiomePool_FRESHWATER); return sForkBiomePool_FRESHWATER;
    case FORK_BIOME_OCEAN: *count = ARRAY_COUNT(sForkBiomePool_OCEAN); return sForkBiomePool_OCEAN;
    case FORK_BIOME_UNDERWATER: *count = ARRAY_COUNT(sForkBiomePool_UNDERWATER); return sForkBiomePool_UNDERWATER;
    case FORK_BIOME_EARLY_LAND: *count = ARRAY_COUNT(sForkBiomePool_EARLY_LAND); return sForkBiomePool_EARLY_LAND;
    case FORK_BIOME_EARLY_WATER: *count = ARRAY_COUNT(sForkBiomePool_EARLY_WATER); return sForkBiomePool_EARLY_WATER;
    case FORK_BIOME_SNOW_LAND: *count = ARRAY_COUNT(sForkBiomePool_SNOW_LAND); return sForkBiomePool_SNOW_LAND;
    case FORK_BIOME_SNOW_WATER: *count = ARRAY_COUNT(sForkBiomePool_SNOW_WATER); return sForkBiomePool_SNOW_WATER;
    case FORK_BIOME_MOUNTAIN_LAND: *count = ARRAY_COUNT(sForkBiomePool_MOUNTAIN_LAND); return sForkBiomePool_MOUNTAIN_LAND;
    case FORK_BIOME_MOUNTAIN_WATER: *count = ARRAY_COUNT(sForkBiomePool_MOUNTAIN_WATER); return sForkBiomePool_MOUNTAIN_WATER;
    case FORK_BIOME_FAIRY_CAVE: *count = ARRAY_COUNT(sForkBiomePool_FAIRY_CAVE); return sForkBiomePool_FAIRY_CAVE;
    case FORK_BIOME_RAINY_LAND: *count = ARRAY_COUNT(sForkBiomePool_RAINY_LAND); return sForkBiomePool_RAINY_LAND;
    case FORK_BIOME_RAINY_WATER: *count = ARRAY_COUNT(sForkBiomePool_RAINY_WATER); return sForkBiomePool_RAINY_WATER;
    case FORK_BIOME_THUNDERSTORM_LAND: *count = ARRAY_COUNT(sForkBiomePool_THUNDERSTORM_LAND); return sForkBiomePool_THUNDERSTORM_LAND;
    case FORK_BIOME_THUNDERSTORM_WATER: *count = ARRAY_COUNT(sForkBiomePool_THUNDERSTORM_WATER); return sForkBiomePool_THUNDERSTORM_WATER;
    case FORK_BIOME_TWILIGHT_TOWN: *count = ARRAY_COUNT(sForkBiomePool_TWILIGHT_TOWN); return sForkBiomePool_TWILIGHT_TOWN;
    case FORK_BIOME_HAUNTED_TOWER: *count = ARRAY_COUNT(sForkBiomePool_HAUNTED_TOWER); return sForkBiomePool_HAUNTED_TOWER;
    case FORK_BIOME_SUN_COAST_LAND: *count = ARRAY_COUNT(sForkBiomePool_SUN_COAST_LAND); return sForkBiomePool_SUN_COAST_LAND;
    case FORK_BIOME_SUN_COAST_SURF: *count = ARRAY_COUNT(sForkBiomePool_SUN_COAST_SURF); return sForkBiomePool_SUN_COAST_SURF;
    case FORK_BIOME_SUN_COAST_FISHING: *count = ARRAY_COUNT(sForkBiomePool_SUN_COAST_FISHING); return sForkBiomePool_SUN_COAST_FISHING;
    case FORK_BIOME_SMOG_LAND: *count = ARRAY_COUNT(sForkBiomePool_SMOG_LAND); return sForkBiomePool_SMOG_LAND;
    case FORK_BIOME_SMOG_WATER: *count = ARRAY_COUNT(sForkBiomePool_SMOG_WATER); return sForkBiomePool_SMOG_WATER;
    case FORK_BIOME_BUG_FOREST: *count = ARRAY_COUNT(sForkBiomePool_BUG_FOREST); return sForkBiomePool_BUG_FOREST;
    case FORK_BIOME_WOODLAND: *count = ARRAY_COUNT(sForkBiomePool_WOODLAND); return sForkBiomePool_WOODLAND;
    case FORK_BIOME_DAMP_GRASSLAND: *count = ARRAY_COUNT(sForkBiomePool_DAMP_GRASSLAND); return sForkBiomePool_DAMP_GRASSLAND;
    case FORK_BIOME_COASTAL_LAND: *count = ARRAY_COUNT(sForkBiomePool_COASTAL_LAND); return sForkBiomePool_COASTAL_LAND;
    case FORK_BIOME_COASTAL_SURF: *count = ARRAY_COUNT(sForkBiomePool_COASTAL_SURF); return sForkBiomePool_COASTAL_SURF;
    case FORK_BIOME_COASTAL_FISHING: *count = ARRAY_COUNT(sForkBiomePool_COASTAL_FISHING); return sForkBiomePool_COASTAL_FISHING;
    case FORK_BIOME_UNDERGROUND_PATH: *count = ARRAY_COUNT(sForkBiomePool_UNDERGROUND_PATH); return sForkBiomePool_UNDERGROUND_PATH;
    case FORK_BIOME_SAVANNA_LAND: *count = ARRAY_COUNT(sForkBiomePool_SAVANNA_LAND); return sForkBiomePool_SAVANNA_LAND;
    case FORK_BIOME_SAVANNA_WATER: *count = ARRAY_COUNT(sForkBiomePool_SAVANNA_WATER); return sForkBiomePool_SAVANNA_WATER;
    case FORK_BIOME_OCEAN_SURF: *count = ARRAY_COUNT(sForkBiomePool_OCEAN_SURF); return sForkBiomePool_OCEAN_SURF;
    case FORK_BIOME_OCEAN_FISHING: *count = ARRAY_COUNT(sForkBiomePool_OCEAN_FISHING); return sForkBiomePool_OCEAN_FISHING;
    case FORK_BIOME_ICY_CAVE_LAND: *count = ARRAY_COUNT(sForkBiomePool_ICY_CAVE_LAND); return sForkBiomePool_ICY_CAVE_LAND;
    case FORK_BIOME_ICY_CAVE_WATER: *count = ARRAY_COUNT(sForkBiomePool_ICY_CAVE_WATER); return sForkBiomePool_ICY_CAVE_WATER;
    case FORK_BIOME_HAUNTED_HOUSE: *count = ARRAY_COUNT(sForkBiomePool_HAUNTED_HOUSE); return sForkBiomePool_HAUNTED_HOUSE;
    case FORK_BIOME_SAND_BEACH: *count = ARRAY_COUNT(sForkBiomePool_SAND_BEACH); return sForkBiomePool_SAND_BEACH;
    case FORK_BIOME_WARRIORS_PASS_LAND: *count = ARRAY_COUNT(sForkBiomePool_WARRIORS_PASS_LAND); return sForkBiomePool_WARRIORS_PASS_LAND;
    case FORK_BIOME_WARRIORS_PASS_WATER: *count = ARRAY_COUNT(sForkBiomePool_WARRIORS_PASS_WATER); return sForkBiomePool_WARRIORS_PASS_WATER;
    case FORK_BIOME_ANCIENT_DRAGON_CAVERN: *count = ARRAY_COUNT(sForkBiomePool_ANCIENT_DRAGON_CAVERN); return sForkBiomePool_ANCIENT_DRAGON_CAVERN;
    default: *count = ARRAY_COUNT(sForkBiomePool_BEACH__COAST); return sForkBiomePool_BEACH__COAST;
    }
}

static bool8 IsRockSmashSpecies(enum Species species)
{
    enum Type type1 = gSpeciesInfo[species].types[0];
    enum Type type2 = gSpeciesInfo[species].types[1];
    return type1 == TYPE_ROCK || type2 == TYPE_ROCK || type1 == TYPE_GROUND || type2 == TYPE_GROUND || type1 == TYPE_STEEL || type2 == TYPE_STEEL;
}

static u16 GetForkMaxNationalDexForGen(u8 maxGen)
{
    switch (maxGen)
    {
    case GEN_1:
        return NATIONAL_DEX_MEW;
    case GEN_2:
        return NATIONAL_DEX_CELEBI;
    case GEN_3:
        return NATIONAL_DEX_DEOXYS;
    case GEN_4:
        return NATIONAL_DEX_ARCEUS;
    case GEN_5:
        return NATIONAL_DEX_GENESECT;
    case GEN_6:
        return NATIONAL_DEX_VOLCANION;
    case GEN_7:
        return NATIONAL_DEX_MELMETAL;
    case GEN_8:
        return NATIONAL_DEX_ENAMORUS;
    default:
        return NATIONAL_DEX_PECHARUNT;
    }
}

static bool8 IsWithinForkMaxGeneration(enum Species species)
{
    u8 maxGen = ForkGetRandomizerMaxGen();
    if (maxGen > FORK_MAX_GEN_MONS)
        maxGen = FORK_MAX_GEN_MONS;
    return ForkRandomizerCatalog_IsWithinGeneration(species, maxGen, GetForkMaxNationalDexForGen(maxGen));
}

static bool8 IsRegularEncounterSpecies(enum Species species)
{
    const struct SpeciesInfo *speciesInfo = &gSpeciesInfo[species];

    return IsWithinForkMaxGeneration(species)
        && !speciesInfo->isRestrictedLegendary
        && !speciesInfo->isSubLegendary
        && !speciesInfo->isMythical
        && !speciesInfo->isUltraBeast
        && !speciesInfo->isParadox;
}

u16 GetForkMaxNationalDex(void)
{
    return GetForkMaxNationalDexForGen(ForkGetRandomizerMaxGen());
}

static enum Species SelectEncounterSpecies(const struct ForkEncounterAssignment *assignment, u8 mapGroup, u8 mapNum, enum WildPokemonArea area, u8 slot, u8 randomSalt, enum Species fallback)
{
    u8 eligible[(NUM_SPECIES + 7) / 8] = {0};
    u16 count;
    const enum Species *pool = GetBiomePool(assignment->biome, &count);
    u16 remaining = 0;
    rng_value_t rng = LocalRandomSeed(gSaveBlock3Ptr->forkEncounterRandomizerSeed ^ ((u32)mapGroup << 24) ^ ((u32)mapNum << 16) ^ ((u32)area << 8) ^ randomSalt);

    for (u16 i = 0; i < count; i++)
    {
        enum Species species = pool[i];
        u16 bst = GetBiomeBst(species);
        if (bst >= assignment->minBst && bst <= assignment->maxBst
         && IsRegularEncounterSpecies(species)
         && (area != WILD_AREA_ROCKS || IsRockSmashSpecies(species)))
        {
            eligible[i / 8] |= 1 << (i % 8);
            remaining++;
        }
    }

    // Replay the same draws without replacement up to the requested slot.
    if (slot >= remaining)
        return fallback;
    for (u8 draw = 0; draw <= slot; draw++)
    {
        // Reject the incomplete final interval so every rank has equal weight.
        u32 limit = 65536u - (65536u % remaining);
        u32 rank;
        do
            rank = LocalRandom(&rng);
        while (rank >= limit);
        rank %= remaining;

        for (u16 i = 0; i < count; i++)
        {
            u8 mask = 1 << (i % 8);
            if ((eligible[i / 8] & mask) && rank-- == 0)
            {
                if (draw == slot)
                    return pool[i];
                eligible[i / 8] &= ~mask;
                remaining--;
                break;
            }
        }
    }
    return fallback;
}

static enum Species SelectSpeciesFromBstRange(u16 minBst, u16 maxBst, bool8 allowSpecial, bool8 evolvableFirstStageOnly, u32 salt, enum Species fallback)
{
    enum Species selected = fallback;
    rng_value_t rng = LocalRandomSeed(gSaveBlock3Ptr->forkEncounterRandomizerSeed ^ salt);
    u8 hasPreEvolution[(NUM_SPECIES + 7) / 8] = {0};
    u16 candidateCount = 0;
    u16 candidateIndex;

    if (evolvableFirstStageOnly)
    {
        for (enum Species source = SPECIES_BULBASAUR; source < NUM_SPECIES; source++)
        {
            const struct Evolution *evolutions;

            if (!IsSpeciesEnabled(source))
                continue;
            evolutions = GetSpeciesEvolutions(source);
            if (evolutions == NULL)
                continue;
            for (u16 i = 0; evolutions[i].method != EVOLUTIONS_END; i++)
            {
                enum Species target = SanitizeSpeciesId(evolutions[i].targetSpecies);

                if (IsSpeciesEnabled(target))
                    hasPreEvolution[target / 8] |= 1 << (target % 8);
            }
        }
    }

    for (enum Species species = SPECIES_BULBASAUR; species < NUM_SPECIES; species++)
    {
        // The expanded species enum contains disabled placeholder entries.
        // Check that a slot is enabled before asking form helpers to inspect it.
        if (!IsSpeciesEnabled(species)
         || species != GET_BASE_SPECIES_ID(species)
         || !IsWithinForkMaxGeneration(species)
         || (evolvableFirstStageOnly && (hasPreEvolution[species / 8] & (1 << (species % 8))))
         || (evolvableFirstStageOnly && GetSpeciesEvolutions(species) == NULL)
         || GetSpeciesBst(species) < minBst
         || GetSpeciesBst(species) > maxBst)
            continue;
        if (!allowSpecial && !IsRegularEncounterSpecies(species))
            continue;
        candidateCount++;
    }

    if (candidateCount == 0)
        return fallback;
    candidateIndex = LocalRandom(&rng) % candidateCount;
    for (enum Species species = SPECIES_BULBASAUR; species < NUM_SPECIES; species++)
    {
        if (!IsSpeciesEnabled(species)
         || species != GET_BASE_SPECIES_ID(species)
         || !IsWithinForkMaxGeneration(species)
         || (evolvableFirstStageOnly && (hasPreEvolution[species / 8] & (1 << (species % 8))))
         || (evolvableFirstStageOnly && GetSpeciesEvolutions(species) == NULL)
         || GetSpeciesBst(species) < minBst
         || GetSpeciesBst(species) > maxBst
         || (!allowSpecial && !IsRegularEncounterSpecies(species)))
            continue;
        if (candidateIndex-- == 0)
        {
            selected = species;
            break;
        }
    }
    return selected;
}

static bool8 IsSpecialStaticEncounter(enum Species species)
{
    return species == SPECIES_ARTICUNO || species == SPECIES_ZAPDOS
        || species == SPECIES_MOLTRES || species == SPECIES_MEWTWO
        || species == SPECIES_MEW || species == SPECIES_LUGIA || species == SPECIES_HO_OH
        || species == SPECIES_REGIROCK
        || species == SPECIES_REGICE
        || species == SPECIES_REGISTEEL
        || species == SPECIES_GROUDON
        || species == SPECIES_KYOGRE
        || species == SPECIES_RAYQUAZA;
}

void InitForkEncounterRandomizerSeed(void)
{
    gSaveBlock3Ptr->forkEncounterRandomizerSeed = Random32() ^ 0xB10E5EED;
    gSaveBlock3Ptr->forkEncounterRandomizerVersion = FORK_ENCOUNTER_RANDOMIZER_VERSION;
}

u16 GetForkEncounterRandomizerBstCap(u8 mapGroup, u8 mapNum, enum WildPokemonArea area)
{
    const struct ForkEncounterAssignment *assignment = FindAssignment(mapGroup, mapNum, area);
    return assignment == NULL ? 0 : assignment->maxBst;
}

u16 GetForkEncounterRandomizerBstMin(u8 mapGroup, u8 mapNum, enum WildPokemonArea area)
{
    const struct ForkEncounterAssignment *assignment = FindAssignment(mapGroup, mapNum, area);
    return assignment == NULL ? 0 : assignment->minBst;
}

static u8 GetRandomizedEncounterSlot(enum WildPokemonArea area, u8 slot)
{
    if (area != WILD_AREA_FISHING)
        return slot % FORK_LAND_RANDOMIZED_SLOT_COUNT;

    // Preserve deterministic selection for the six existing fishing slots.
    if (slot < 2)
        return slot;
    if (slot < 5)
        return 2 + (slot - 2) % 2;
    return 4 + (slot - 5) % 2;
}

enum Species ResolveForkRandomizedEncounterSpecies(u8 mapGroup, u8 mapNum, enum WildPokemonArea area, u8 slot, enum Species fallback)
{
    if (!ForkAreRandomEncountersEnabled())
        return fallback;
    const struct ForkEncounterAssignment *assignment = FindAssignment(mapGroup, mapNum, area);
    u8 randomizedSlot;

    if (assignment == NULL)
        return fallback;
    randomizedSlot = GetRandomizedEncounterSlot(area, slot);
    if (randomizedSlot >= assignment->slots)
        return fallback;
    return SelectEncounterSpecies(assignment, mapGroup, mapNum, area, randomizedSlot, 0, fallback);
}

enum Species ResolveForkRandomizedEggSpecies(enum Species fallback)
{
    if (!ForkAreRandomEncountersEnabled())
        return fallback;
    return SelectSpeciesFromBstRange(100, 550, FALSE, TRUE, 0x45474700 ^ fallback, fallback);
}

enum Species ResolveForkRandomizedStaticEncounterSpecies(enum Species fallback)
{
    const struct ForkEncounterAssignment *assignment;
    enum Species species;

    if (!ForkAreRandomEncountersEnabled())
        return fallback;
    if (IsSpecialStaticEncounter(fallback))
        return SelectSpeciesFromBstRange(550, 600, TRUE, FALSE, 0x53544154 ^ fallback, fallback);

    if (fallback == SPECIES_ELECTRODE
     && gSaveBlock1Ptr->location.mapGroup == MAP_GROUP(MAP_AQUA_HIDEOUT_B1F)
     && gSaveBlock1Ptr->location.mapNum == MAP_NUM(MAP_AQUA_HIDEOUT_B1F))
        assignment = &sAquaHideoutElectrodeAssignment;
    else
        assignment = FindAssignment(gSaveBlock1Ptr->location.mapGroup, gSaveBlock1Ptr->location.mapNum, WILD_AREA_LAND);
    if (assignment == NULL)
        return fallback;
    species = SelectEncounterSpecies(assignment,
        gSaveBlock1Ptr->location.mapGroup,
        gSaveBlock1Ptr->location.mapNum,
        WILD_AREA_LAND,
        0,
        0x80,
        fallback);
    return species;
}

u16 GetForkRandomizedStaticEncounterSpeciesForScript(void)
{
    return ResolveForkRandomizedStaticEncounterSpecies(gSpecialVar_0x8004);
}

u16 GetForkRandomizedStaticEncounterGraphicsId(void)
{
    enum Species fallback = gSpecialVar_0x8004;

    if (ForkAreRandomEncountersEnabled())
        return ResolveForkRandomizedStaticEncounterSpecies(fallback) + OBJ_EVENT_MON;

    switch (fallback)
    {
    case SPECIES_REGIROCK:
        return OBJ_EVENT_GFX_REGIROCK;
    case SPECIES_REGICE:
        return OBJ_EVENT_GFX_REGICE;
    case SPECIES_REGISTEEL:
        return OBJ_EVENT_GFX_REGISTEEL;
    case SPECIES_RAYQUAZA:
        return OBJ_EVENT_GFX_RAYQUAZA_STILL;
    default:
        return fallback + OBJ_EVENT_MON;
    }
}

enum Species ResolveForkRandomizedGiftSpecies(enum Species fallback, u32 salt)
{
    if (!ForkAreRandomEncountersEnabled())
        return fallback;
    return SelectSpeciesFromBstRange(100, 550, FALSE, TRUE, 0x4B474946 ^ salt ^ fallback, fallback);
}
