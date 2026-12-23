#include "global.h"
#include "event_data.h"
#include "pokemon.h"
#include "script_pokemon_util.h"
#include "test/test.h"
#include "wild_encounter.h"
#include "fork_encounter_randomizer.h"
#include "fork_run.h"
#include "fork_randomizer_catalog.h"
#include "constants/map_groups.h"
#include "constants/event_objects.h"

enum ForkEncounterBiomeForTest
{
    FORK_BIOME_CITY,
    FORK_BIOME_GRASSL,
    FORK_BIOME_FOREST,
    FORK_BIOME_MOUNTAIN,
    FORK_BIOME_CAVE,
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
    FORK_BIOME_BUG_FOREST,
    FORK_BIOME_WOODLAND,
    FORK_BIOME_DAMP_GRASSLAND,
    FORK_BIOME_COASTAL_LAND,
    FORK_BIOME_COASTAL_SURF,
    FORK_BIOME_COASTAL_FISHING,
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

#include "../src/data/fork_biome_encounter_data.h"

static u16 GetSpeciesBst(enum Species species)
{
    return gSpeciesInfo[species].baseHP
         + gSpeciesInfo[species].baseAttack
         + gSpeciesInfo[species].baseDefense
         + gSpeciesInfo[species].baseSpeed
         + gSpeciesInfo[species].baseSpAttack
         + gSpeciesInfo[species].baseSpDefense;
}

TEST("Early biome species have at most 290 BST")
{
    for (u32 i = 0; i < ARRAY_COUNT(sForkBiomePool_EARLY_LAND); i++)
        EXPECT_LE(GetSpeciesBst(sForkBiomePool_EARLY_LAND[i]), 290);

    for (u32 i = 0; i < ARRAY_COUNT(sForkBiomePool_EARLY_WATER); i++)
    {
        EXPECT_NE(sForkBiomePool_EARLY_WATER[i], SPECIES_WISHIWASHI_SOLO);
        EXPECT_LE(GetSpeciesBst(sForkBiomePool_EARLY_WATER[i]), 290);
    }
}

TEST("Mt. Moon uses Fairy Cave on every floor with a varied encounter pool")
{
    static const u16 floors[] = {MAP_MT_MOON_1F, MAP_MT_MOON_B1F, MAP_MT_MOON_B2F};

    for (u32 floor = 0; floor < ARRAY_COUNT(floors); floor++)
    {
        u32 matches = 0;
        for (u32 i = 0; i < ARRAY_COUNT(sForkEncounterAssignments); i++)
        {
            const struct ForkEncounterAssignment *entry = &sForkEncounterAssignments[i];
            if (entry->mapGroup != MAP_GROUP(floors[floor]) || entry->mapNum != MAP_NUM(floors[floor])
             || entry->area != WILD_AREA_LAND)
                continue;
            EXPECT_EQ(entry->biome, FORK_BIOME_FAIRY_CAVE);
            EXPECT_EQ(entry->minBst, 200);
            EXPECT_EQ(entry->maxBst, 300);
            EXPECT_EQ(entry->slots, 3);
            matches++;
        }
        EXPECT_EQ(matches, 1);
    }

    for (u8 generation = GEN_3; generation <= GEN_9; generation++)
    {
        u32 eligible = 0;
        ForkConfigureGameplayOptions(FALSE, FALSE, FORK_FAINT_RULE_WHITEOUT,
            FALSE, FALSE, FALSE, FALSE, FALSE, TRUE, FALSE, generation, TRUE, FALSE);
        for (u32 i = 0; i < ARRAY_COUNT(sForkBiomePool_FAIRY_CAVE); i++)
        {
            enum Species species = sForkBiomePool_FAIRY_CAVE[i];
            u16 bst = GetSpeciesBst(species);
            if (bst >= 200 && bst <= 300 && ForkRandomizerCatalog_IsWithinGeneration(species, generation, GetForkMaxNationalDex()))
                eligible++;
        }
        EXPECT_GE(eligible, 14);
        if (generation == GEN_3)
            EXPECT_EQ(eligible, 14);
        if (generation == GEN_9)
            EXPECT_EQ(eligible, 28);
    }
}

TEST("Rainy biomes have enough eligible species across generations")
{
    EXPECT_EQ(ARRAY_COUNT(sForkBiomePool_RAINY_LAND), 70);
    EXPECT_EQ(ARRAY_COUNT(sForkBiomePool_RAINY_WATER), 49);

    for (u8 generation = GEN_3; generation <= GEN_9; generation++)
    {
        u32 land[2] = {0};
        u32 waterCount = 0;
        ForkConfigureGameplayOptions(FALSE, FALSE, FORK_FAINT_RULE_WHITEOUT,
            FALSE, FALSE, FALSE, FALSE, FALSE, TRUE, FALSE, generation, TRUE, FALSE);
        u16 maxDex = GetForkMaxNationalDex();

        for (u32 i = 0; i < ARRAY_COUNT(sForkBiomePool_RAINY_LAND); i++)
        {
            enum Species species = sForkBiomePool_RAINY_LAND[i];
            u16 bst = GetSpeciesBst(species);
            if (!ForkRandomizerCatalog_IsWithinGeneration(species, generation, maxDex))
                continue;
            if (gSpeciesInfo[species].types[0] == TYPE_ELECTRIC || gSpeciesInfo[species].types[1] == TYPE_ELECTRIC)
                EXPECT(species == SPECIES_ELECTRIKE || species == SPECIES_MANECTRIC
                    || species == SPECIES_WATTREL || species == SPECIES_KILOWATTREL);
            // Cerulean and Route 24, then Route 25.
            for (u32 j = 0; j < ARRAY_COUNT(land); j++)
                if (bst >= 220 + 10 * j && bst <= 320 + 10 * j)
                    land[j]++;
        }
        for (u32 i = 0; i < ARRAY_COUNT(sForkBiomePool_RAINY_WATER); i++)
        {
            enum Species species = sForkBiomePool_RAINY_WATER[i];
            u16 bst = GetSpeciesBst(species);
            if (bst < 150 || bst > 400 || !ForkRandomizerCatalog_IsWithinGeneration(species, generation, maxDex))
                continue;
            waterCount++;
        }
        for (u32 j = 0; j < ARRAY_COUNT(land); j++)
            EXPECT_GE(land[j], 11);
        EXPECT_GE(waterCount, 15);
        if (generation == GEN_9)
        {
            EXPECT_EQ(land[0], 26);
            EXPECT_EQ(land[1], 27);
            EXPECT_EQ(waterCount, 24);
        }
    }
}

TEST("Woodland and Damp Grassland retain their route-specific encounter variety")
{
    static const struct
    {
        u16 map;
        u8 biome;
        u16 minBst;
        u16 count;
    } routes[] = {
        {MAP_ROUTE5, FORK_BIOME_DAMP_GRASSLAND, 240, 149},
        {MAP_ROUTE6, FORK_BIOME_WOODLAND, 250, 143},
        {MAP_ROUTE7, FORK_BIOME_WOODLAND, 280, 123},
        {MAP_ROUTE8, FORK_BIOME_WOODLAND, 280, 123},
        {MAP_ROUTE11, FORK_BIOME_WOODLAND, 250, 143},
    };

    for (u32 i = 0; i < ARRAY_COUNT(routes); i++)
    {
        u32 matches = 0;
        for (u32 j = 0; j < ARRAY_COUNT(sForkEncounterAssignments); j++)
        {
            const struct ForkEncounterAssignment *entry = &sForkEncounterAssignments[j];
            if (entry->area != WILD_AREA_LAND || entry->mapGroup != MAP_GROUP(routes[i].map)
             || entry->mapNum != MAP_NUM(routes[i].map))
                continue;
            matches++;
            EXPECT_EQ(entry->biome, routes[i].biome);
            EXPECT_EQ(entry->minBst, routes[i].minBst);
            EXPECT_EQ(entry->maxBst, routes[i].minBst + 100);
            bool8 mixed = entry->biome == FORK_BIOME_DAMP_GRASSLAND;
            const enum Species *pool = mixed ? sForkBiomePool_DAMP_GRASSLAND : sForkBiomePool_WOODLAND;
            u32 size = mixed ? ARRAY_COUNT(sForkBiomePool_DAMP_GRASSLAND) : ARRAY_COUNT(sForkBiomePool_WOODLAND);
            u32 eligible = 0;
            for (u32 k = 0; k < size; k++)
            {
                u16 bst = GetSpeciesBst(pool[k]);
                if (bst >= entry->minBst && bst <= entry->maxBst)
                    eligible++;
            }
            EXPECT_EQ(eligible, routes[i].count);
        }
        EXPECT_EQ(matches, 1);
    }
}

TEST("Viridian Forest keeps a Bug-heavy pool in every generation")
{
    u32 matches = 0;
    for (u32 i = 0; i < ARRAY_COUNT(sForkEncounterAssignments); i++)
    {
        const struct ForkEncounterAssignment *entry = &sForkEncounterAssignments[i];
        if (entry->mapGroup != MAP_GROUP(MAP_VIRIDIAN_FOREST) || entry->mapNum != MAP_NUM(MAP_VIRIDIAN_FOREST))
            continue;
        EXPECT_EQ(entry->biome, FORK_BIOME_BUG_FOREST);
        EXPECT_EQ(entry->minBst, 170);
        EXPECT_EQ(entry->maxBst, 290);
        matches++;
    }
    EXPECT_EQ(matches, 1);

    for (u8 generation = GEN_3; generation <= GEN_9; generation++)
    {
        u32 bugs = 0, total = 0;
        ForkConfigureGameplayOptions(FALSE, FALSE, FORK_FAINT_RULE_WHITEOUT,
            FALSE, FALSE, FALSE, FALSE, FALSE, TRUE, FALSE, generation, TRUE, FALSE);
        u16 maxDex = GetForkMaxNationalDex();
        for (u32 i = 0; i < ARRAY_COUNT(sForkBiomePool_BUG_FOREST); i++)
        {
            enum Species species = sForkBiomePool_BUG_FOREST[i];
            if (!ForkRandomizerCatalog_IsWithinGeneration(species, generation, maxDex))
                continue;
            EXPECT_GE(GetSpeciesBst(species), 170);
            EXPECT_LE(GetSpeciesBst(species), 290);
            total++;
            if (gSpeciesInfo[species].types[0] == TYPE_BUG || gSpeciesInfo[species].types[1] == TYPE_BUG)
                bugs++;
        }
        EXPECT_GE(total, 16);
        EXPECT_GE(bugs * 10, total * 7);
        EXPECT_LT(bugs, total);
    }
}

TEST("Vermilion City uses coastal pools for grass, Surf and fishing")
{
    u32 grass = 0, surf = 0, fishing = 0;
    u32 candidates = 0;
    for (u32 i = 0; i < ARRAY_COUNT(sForkBiomePool_COASTAL_LAND); i++)
    {
        u16 bst = GetSpeciesBst(sForkBiomePool_COASTAL_LAND[i]);
        if (bst >= 250 && bst <= 350)
            candidates++;
    }
    EXPECT_EQ(candidates, 79);

    for (u32 i = 0; i < ARRAY_COUNT(sForkEncounterAssignments); i++)
    {
        const struct ForkEncounterAssignment *entry = &sForkEncounterAssignments[i];
        if (entry->mapGroup != MAP_GROUP(MAP_VERMILION_CITY) || entry->mapNum != MAP_NUM(MAP_VERMILION_CITY))
            continue;
        if (entry->area == WILD_AREA_LAND)
        {
            EXPECT_EQ(entry->biome, FORK_BIOME_COASTAL_LAND);
            EXPECT_EQ(entry->minBst, 250);
            EXPECT_EQ(entry->maxBst, 350);
            grass++;
        }
        else
        {
            EXPECT_EQ(entry->biome, entry->area == WILD_AREA_WATER ? FORK_BIOME_COASTAL_SURF : FORK_BIOME_COASTAL_FISHING);
            EXPECT_EQ(entry->minBst, 150);
            EXPECT_EQ(entry->maxBst, 400);
            surf += entry->area == WILD_AREA_WATER;
            fishing += entry->area == WILD_AREA_FISHING;
        }
    }
    EXPECT_EQ(grass, 1);
    EXPECT_EQ(surf, 1);
    EXPECT_EQ(fishing, 1);
}

TEST("Every biome assignment has enough distinct candidates in every generation")
{
    for (u8 generation = GEN_3; generation <= GEN_9; generation++)
    {
        ForkConfigureGameplayOptions(FALSE, FALSE, FORK_FAINT_RULE_WHITEOUT,
            FALSE, FALSE, FALSE, FALSE, FALSE, TRUE, FALSE, generation, TRUE, FALSE);
        gSaveBlock3Ptr->forkEncounterRandomizerSeed = 0x4153534E;

        for (u32 assignmentIndex = 0; assignmentIndex < ARRAY_COUNT(sForkEncounterAssignments); assignmentIndex++)
        {
            const struct ForkEncounterAssignment *assignment = &sForkEncounterAssignments[assignmentIndex];
            enum Species selected[FORK_FISHING_RANDOMIZED_SLOT_COUNT];

            EXPECT_LE(assignment->slots, ARRAY_COUNT(selected));
            for (u8 slot = 0; slot < assignment->slots; slot++)
            {
                u8 encounterSlot = slot;

                if (assignment->area == WILD_AREA_FISHING && slot >= 4)
                    encounterSlot++;
                selected[slot] = ResolveForkRandomizedEncounterSpecies(
                    assignment->mapGroup, assignment->mapNum, assignment->area,
                    encounterSlot, SPECIES_NONE);
                if (selected[slot] == SPECIES_WISHIWASHI_SOLO)
                {
                    EXPECT_LE(assignment->minBst, 398);
                    EXPECT_GE(assignment->maxBst, 398);
                }
                if (selected[slot] == SPECIES_NONE)
                {
                    Test_MgbaPrintf("Empty biome assignment: gen=%d index=%d map=%d/%d area=%d slot=%d\n",
                        generation, assignmentIndex, assignment->mapGroup, assignment->mapNum, assignment->area, slot);
                    for (u8 previous = 0; previous < slot; previous++)
                        Test_MgbaPrintf("  selected[%d]=%S (%d)\n", previous,
                            gSpeciesInfo[selected[previous]].speciesName, selected[previous]);
                }
                EXPECT_NE(selected[slot], SPECIES_NONE);
                for (u8 previous = 0; previous < slot; previous++)
                {
                    if (selected[slot] == selected[previous])
                        Test_MgbaPrintf("Duplicate biome assignment: gen=%d index=%d map=%d/%d area=%d slots=%d/%d species=%d\n",
                            generation, assignmentIndex, assignment->mapGroup, assignment->mapNum,
                            assignment->area, previous, slot, selected[slot]);
                    EXPECT_NE(selected[slot], selected[previous]);
                }
            }
        }
    }
}

TEST("Biome encounter randomizer is stable for one save seed")
{
    enum Species first;
    enum Species second;

    gSaveBlock3Ptr->forkEncounterRandomizerSeed = 0x12345678;
    first = ResolveForkRandomizedEncounterSpecies(MAP_GROUP(MAP_ROUTE101), MAP_NUM(MAP_ROUTE101), WILD_AREA_LAND, 0, SPECIES_ZIGZAGOON);
    second = ResolveForkRandomizedEncounterSpecies(MAP_GROUP(MAP_ROUTE101), MAP_NUM(MAP_ROUTE101), WILD_AREA_LAND, 0, SPECIES_ZIGZAGOON);

    EXPECT_EQ(first, second);
}

TEST("Static encounter script helpers use the battle resolver result")
{
    enum Species expected;

    gSaveBlock3Ptr->forkEncounterRandomizerSeed = 0x53505254;
    gSpecialVar_0x8004 = SPECIES_REGICE;
    expected = ResolveForkRandomizedStaticEncounterSpecies(SPECIES_REGICE);

    EXPECT_EQ(GetForkRandomizedStaticEncounterSpeciesForScript(), expected);
    EXPECT_EQ(GetForkRandomizedStaticEncounterGraphicsId(), expected + OBJ_EVENT_MON);
}

TEST("Randomized legendary static slots give normal species three perfect IVs")
{
    enum Species randomized = SPECIES_NONE;
    u32 seed;
    u32 perfectIvs = 0;

    ForkConfigureGameplayOptions(FALSE, FALSE, FORK_FAINT_RULE_WHITEOUT,
        FALSE, FALSE, FALSE, FALSE, FALSE, TRUE, FALSE, GEN_9, TRUE, FALSE);
    for (seed = 1; seed < 10000; seed++)
    {
        gSaveBlock3Ptr->forkEncounterRandomizerSeed = seed;
        randomized = ResolveForkRandomizedStaticEncounterSpecies(SPECIES_RAYQUAZA);
        if (gSpeciesInfo[randomized].perfectIVCount == 0)
            break;
    }
    EXPECT_LT(seed, 10000);

    CreateScriptedWildMon(SPECIES_RAYQUAZA, 45, ITEM_NONE);
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_SPECIES), randomized);
    for (u32 stat = 0; stat < NUM_STATS; stat++)
    {
        if (GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_HP_IV + stat) == MAX_PER_STAT_IVS)
            perfectIvs++;
    }
    EXPECT_GE(perfectIvs, 3);
}

TEST("Biome encounter randomizer obeys the configured place BST cap")
{
    enum Species species;
    u16 cap;

    gSaveBlock3Ptr->forkEncounterRandomizerSeed = 0x2468ACE0;
    cap = GetForkEncounterRandomizerBstCap(MAP_GROUP(MAP_ROUTE101), MAP_NUM(MAP_ROUTE101), WILD_AREA_LAND);
    species = ResolveForkRandomizedEncounterSpecies(MAP_GROUP(MAP_ROUTE101), MAP_NUM(MAP_ROUTE101), WILD_AREA_LAND, 3, SPECIES_ZIGZAGOON);

    EXPECT_NE(cap, 0);
    EXPECT_LE(GetSpeciesBst(species), cap);
}

TEST("Biome encounter randomizer uses route-specific BST ranges")
{
    EXPECT_EQ(GetForkEncounterRandomizerBstMin(MAP_GROUP(MAP_ROUTE101), MAP_NUM(MAP_ROUTE101), WILD_AREA_LAND), 150);
    EXPECT_EQ(GetForkEncounterRandomizerBstCap(MAP_GROUP(MAP_ROUTE101), MAP_NUM(MAP_ROUTE101), WILD_AREA_LAND), 250);
    EXPECT_EQ(GetForkEncounterRandomizerBstMin(MAP_GROUP(MAP_VICTORY_ROAD_1F), MAP_NUM(MAP_VICTORY_ROAD_1F), WILD_AREA_LAND), 490);
    EXPECT_EQ(GetForkEncounterRandomizerBstCap(MAP_GROUP(MAP_VICTORY_ROAD_1F), MAP_NUM(MAP_VICTORY_ROAD_1F), WILD_AREA_LAND), 560);
}

TEST("Biome encounter randomizer assigns BST ranges to newly grassy cities")
{
    EXPECT_EQ(GetForkEncounterRandomizerBstMin(MAP_GROUP(MAP_LITTLEROOT_TOWN), MAP_NUM(MAP_LITTLEROOT_TOWN), WILD_AREA_LAND), 150);
    EXPECT_EQ(GetForkEncounterRandomizerBstCap(MAP_GROUP(MAP_LITTLEROOT_TOWN), MAP_NUM(MAP_LITTLEROOT_TOWN), WILD_AREA_LAND), 250);
    EXPECT_EQ(GetForkEncounterRandomizerBstMin(MAP_GROUP(MAP_OLDALE_TOWN), MAP_NUM(MAP_OLDALE_TOWN), WILD_AREA_LAND), 150);
    EXPECT_EQ(GetForkEncounterRandomizerBstCap(MAP_GROUP(MAP_OLDALE_TOWN), MAP_NUM(MAP_OLDALE_TOWN), WILD_AREA_LAND), 250);
    EXPECT_EQ(GetForkEncounterRandomizerBstMin(MAP_GROUP(MAP_RUSTBORO_CITY), MAP_NUM(MAP_RUSTBORO_CITY), WILD_AREA_LAND), 180);
    EXPECT_EQ(GetForkEncounterRandomizerBstCap(MAP_GROUP(MAP_RUSTBORO_CITY), MAP_NUM(MAP_RUSTBORO_CITY), WILD_AREA_LAND), 280);
    EXPECT_EQ(GetForkEncounterRandomizerBstMin(MAP_GROUP(MAP_MAUVILLE_CITY), MAP_NUM(MAP_MAUVILLE_CITY), WILD_AREA_LAND), 250);
    EXPECT_EQ(GetForkEncounterRandomizerBstCap(MAP_GROUP(MAP_MAUVILLE_CITY), MAP_NUM(MAP_MAUVILLE_CITY), WILD_AREA_LAND), 350);
    EXPECT_EQ(GetForkEncounterRandomizerBstMin(MAP_GROUP(MAP_VERDANTURF_TOWN), MAP_NUM(MAP_VERDANTURF_TOWN), WILD_AREA_LAND), 250);
    EXPECT_EQ(GetForkEncounterRandomizerBstCap(MAP_GROUP(MAP_VERDANTURF_TOWN), MAP_NUM(MAP_VERDANTURF_TOWN), WILD_AREA_LAND), 350);
    EXPECT_EQ(GetForkEncounterRandomizerBstMin(MAP_GROUP(MAP_FALLARBOR_TOWN), MAP_NUM(MAP_FALLARBOR_TOWN), WILD_AREA_LAND), 270);
    EXPECT_EQ(GetForkEncounterRandomizerBstCap(MAP_GROUP(MAP_FALLARBOR_TOWN), MAP_NUM(MAP_FALLARBOR_TOWN), WILD_AREA_LAND), 370);
    EXPECT_EQ(GetForkEncounterRandomizerBstMin(MAP_GROUP(MAP_LAVARIDGE_TOWN), MAP_NUM(MAP_LAVARIDGE_TOWN), WILD_AREA_LAND), 300);
    EXPECT_EQ(GetForkEncounterRandomizerBstCap(MAP_GROUP(MAP_LAVARIDGE_TOWN), MAP_NUM(MAP_LAVARIDGE_TOWN), WILD_AREA_LAND), 400);
    EXPECT_EQ(GetForkEncounterRandomizerBstMin(MAP_GROUP(MAP_FORTREE_CITY), MAP_NUM(MAP_FORTREE_CITY), WILD_AREA_LAND), 320);
    EXPECT_EQ(GetForkEncounterRandomizerBstCap(MAP_GROUP(MAP_FORTREE_CITY), MAP_NUM(MAP_FORTREE_CITY), WILD_AREA_LAND), 420);
}

TEST("Surf randomizer can select non-Water Flying Pokémon")
{
    bool8 foundFlyingNonWater = FALSE;

    for (u32 seed = 1; seed <= 512 && !foundFlyingNonWater; seed++)
    {
        gSaveBlock3Ptr->forkEncounterRandomizerSeed = seed;
        for (u8 slot = 0; slot < 3; slot++)
        {
            enum Species species = ResolveForkRandomizedEncounterSpecies(
                MAP_GROUP(MAP_ROUTE118), MAP_NUM(MAP_ROUTE118), WILD_AREA_WATER, slot, SPECIES_TENTACOOL);
            bool8 isWater = gSpeciesInfo[species].types[0] == TYPE_WATER || gSpeciesInfo[species].types[1] == TYPE_WATER;
            bool8 isFlying = gSpeciesInfo[species].types[0] == TYPE_FLYING || gSpeciesInfo[species].types[1] == TYPE_FLYING;

            if (isFlying && !isWater)
                foundFlyingNonWater = TRUE;
        }
    }

    EXPECT(foundFlyingNonWater);
}

TEST("Coastal Surf and fishing accept non-Water non-Flying species from their own pools")
{
    static const enum WildPokemonArea methods[] = { WILD_AREA_WATER, WILD_AREA_FISHING };
    ForkConfigureGameplayOptions(FALSE, FALSE, FORK_FAINT_RULE_WHITEOUT,
        FALSE, FALSE, FALSE, FALSE, FALSE, TRUE, FALSE, GEN_9, TRUE, FALSE);
    for (u32 i = 0; i < ARRAY_COUNT(methods); i++)
    {
        bool8 surf = methods[i] == WILD_AREA_WATER;
        const enum Species *pool = surf ? sForkBiomePool_COASTAL_SURF : sForkBiomePool_COASTAL_FISHING;
        u32 count = surf ? ARRAY_COUNT(sForkBiomePool_COASTAL_SURF) : ARRAY_COUNT(sForkBiomePool_COASTAL_FISHING);
        bool8 found = FALSE;
        for (u32 seed = 1; seed <= 128; seed++)
        {
            gSaveBlock3Ptr->forkEncounterRandomizerSeed = seed;
            enum Species species = ResolveForkRandomizedEncounterSpecies(
                MAP_GROUP(MAP_VERMILION_CITY), MAP_NUM(MAP_VERMILION_CITY), methods[i], 0, SPECIES_NONE);
            u32 j = 0;
            while (j < count && pool[j] != species)
                j++;
            EXPECT_LT(j, count);
            enum Type type1 = gSpeciesInfo[species].types[0];
            enum Type type2 = gSpeciesInfo[species].types[1];
            if (type1 != TYPE_WATER && type2 != TYPE_WATER && type1 != TYPE_FLYING && type2 != TYPE_FLYING)
                found = TRUE;
        }
        EXPECT(found);
    }
}

TEST("Underwater randomizer can select exotic non-Water non-Flying species")
{
    bool8 foundExotic = FALSE;

    for (u32 seed = 1; seed <= 1024 && !foundExotic; seed++)
    {
        gSaveBlock3Ptr->forkEncounterRandomizerSeed = seed;
        for (u8 slot = 0; slot < 3; slot++)
        {
            enum Species species = ResolveForkRandomizedEncounterSpecies(
                MAP_GROUP(MAP_UNDERWATER_ROUTE126), MAP_NUM(MAP_UNDERWATER_ROUTE126),
                WILD_AREA_WATER, slot, SPECIES_TENTACOOL);
            bool8 isWater = gSpeciesInfo[species].types[0] == TYPE_WATER || gSpeciesInfo[species].types[1] == TYPE_WATER;
            bool8 isFlying = gSpeciesInfo[species].types[0] == TYPE_FLYING || gSpeciesInfo[species].types[1] == TYPE_FLYING;

            if (!isWater && !isFlying)
                foundExotic = TRUE;
        }
    }

    EXPECT(foundExotic);
}

TEST("Biome encounter randomizer avoids duplicate species within one land table")
{
    enum Species species[3];
    u32 i;
    u32 j;

    gSaveBlock3Ptr->forkEncounterRandomizerSeed = 0x0BADF00D;
    for (i = 0; i < ARRAY_COUNT(species); i++)
        species[i] = ResolveForkRandomizedEncounterSpecies(MAP_GROUP(MAP_ROUTE101), MAP_NUM(MAP_ROUTE101), WILD_AREA_LAND, i, SPECIES_ZIGZAGOON);
    for (i = 0; i < ARRAY_COUNT(species); i++)
        for (j = i + 1; j < ARRAY_COUNT(species); j++)
            EXPECT_NE(species[i], species[j]);
}

TEST("Biome encounter randomizer maps every land slot onto three randomized species")
{
    enum Species species[LAND_WILD_COUNT];
    u32 i;

    gSaveBlock3Ptr->forkEncounterRandomizerSeed = 0x0BADF00D;
    for (i = 0; i < ARRAY_COUNT(species); i++)
        species[i] = ResolveForkRandomizedEncounterSpecies(MAP_GROUP(MAP_ROUTE101), MAP_NUM(MAP_ROUTE101), WILD_AREA_LAND, i, SPECIES_ZIGZAGOON);

    EXPECT_NE(species[0], species[1]);
    EXPECT_NE(species[0], species[2]);
    EXPECT_NE(species[1], species[2]);
    for (i = 3; i < ARRAY_COUNT(species); i++)
        EXPECT_EQ(species[i], species[i % 3]);
}

TEST("Biome encounter randomizer gives each fishing rod two randomized species")
{
    enum Species species[FISH_WILD_COUNT];
    const u8 representativeSlots[] = {0, 1, 2, 3, 5, 6};
    u32 i;
    u32 j;

    gSaveBlock3Ptr->forkEncounterRandomizerSeed = 0x0BADF00D;
    for (i = 0; i < ARRAY_COUNT(species); i++)
        species[i] = ResolveForkRandomizedEncounterSpecies(MAP_GROUP(MAP_ROUTE118), MAP_NUM(MAP_ROUTE118), WILD_AREA_FISHING, i, SPECIES_TENTACOOL);

    EXPECT_NE(species[0], species[1]);
    EXPECT_NE(species[2], species[3]);
    EXPECT_EQ(species[2], species[4]);
    EXPECT_NE(species[5], species[6]);
    EXPECT_EQ(species[5], species[7]);
    EXPECT_EQ(species[6], species[8]);
    EXPECT_EQ(species[5], species[9]);
    for (i = 0; i < ARRAY_COUNT(representativeSlots); i++)
        for (j = i + 1; j < ARRAY_COUNT(representativeSlots); j++)
            EXPECT_NE(species[representativeSlots[i]], species[representativeSlots[j]]);
}

TEST("Area encounter state is stored in the fork save block")
{
    mapsec_u8_t mapSecId = 42;

    ForkResetAreaEncounterState();
    ForkSetAreaEncounterSpent(mapSecId);

    EXPECT((gSaveBlock3Ptr->forkAreaEncounterSpent[mapSecId / 8] & (1 << (mapSecId % 8))) != 0);
}

TEST("Biome encounter randomizer defaults to Generation 3 species")
{
    gSaveBlock3Ptr->forkEncounterRandomizerSeed = 0x10203040;

    for (u8 slot = 0; slot < 3; slot++)
    {
        enum Species species = ResolveForkRandomizedEncounterSpecies(
            MAP_GROUP(MAP_ROUTE101), MAP_NUM(MAP_ROUTE101), WILD_AREA_LAND, slot, SPECIES_ZIGZAGOON);

        EXPECT_LE((u16)gSpeciesInfo[species].natDexNum, NATIONAL_DEX_DEOXYS);
    }
}

TEST("Configured encounter generation can reach Generation 8")
{
    ForkConfigureGameplayOptions(FALSE, FALSE, FORK_FAINT_RULE_WHITEOUT, FALSE, FALSE, FALSE, FALSE, FALSE, TRUE, FALSE, GEN_8, TRUE, FALSE);

    EXPECT_EQ(GetForkMaxNationalDex(), NATIONAL_DEX_ENAMORUS);
}

TEST("Egg randomizer selects an evolvable first-stage species within the egg BST range")
{
    for (u32 seed = 1; seed <= 128; seed++)
    {
        enum Species species;

        gSaveBlock3Ptr->forkEncounterRandomizerSeed = seed;
        species = ResolveForkRandomizedEggSpecies(SPECIES_WYNAUT);

        EXPECT_GE(GetSpeciesBst(species), 100);
        EXPECT_LE(GetSpeciesBst(species), 550);
        EXPECT(!gSpeciesInfo[species].isRestrictedLegendary);
        EXPECT(!gSpeciesInfo[species].isSubLegendary);
        EXPECT(!gSpeciesInfo[species].isMythical);
        EXPECT_EQ(GetSpeciesPreEvolution(species), SPECIES_NONE);
        EXPECT_NE(GetSpeciesEvolutions(species), NULL);
    }
}

TEST("Static encounter randomizer uses its route BST range")
{
    enum Species species;

    gSaveBlock1Ptr->location.mapGroup = MAP_GROUP(MAP_ROUTE120);
    gSaveBlock1Ptr->location.mapNum = MAP_NUM(MAP_ROUTE120);
    gSaveBlock3Ptr->forkEncounterRandomizerSeed = 0x99AABBCC;
    species = ResolveForkRandomizedStaticEncounterSpecies(SPECIES_KECLEON);

    EXPECT_GE(GetSpeciesBst(species), 330);
    EXPECT_LE(GetSpeciesBst(species), 430);
}

TEST("Aqua Hideout Electrode uses the Underwater biome and a progression BST range")
{
    enum Species species;
    bool8 foundInUnderwaterPool = FALSE;

    gSaveBlock1Ptr->location.mapGroup = MAP_GROUP(MAP_AQUA_HIDEOUT_B1F);
    gSaveBlock1Ptr->location.mapNum = MAP_NUM(MAP_AQUA_HIDEOUT_B1F);
    gSaveBlock3Ptr->forkEncounterRandomizerSeed = 0xA0A0B1F0;
    species = ResolveForkRandomizedStaticEncounterSpecies(SPECIES_ELECTRODE);

    for (u32 i = 0; i < ARRAY_COUNT(sForkBiomePool_UNDERWATER); i++)
        if (sForkBiomePool_UNDERWATER[i] == species)
            foundInUnderwaterPool = TRUE;

    EXPECT_NE(species, SPECIES_ELECTRODE);
    EXPECT(foundInUnderwaterPool);
    EXPECT_GE(GetSpeciesBst(species), 350);
    EXPECT_LE(GetSpeciesBst(species), 450);
}

TEST("Special static encounter randomizer permits legendary BST range")
{
    enum Species species;

    gSaveBlock3Ptr->forkEncounterRandomizerSeed = 0xDDEEFF00;
    species = ResolveForkRandomizedStaticEncounterSpecies(SPECIES_REGIROCK);

    EXPECT_GE(GetSpeciesBst(species), 550);
    EXPECT_LE(GetSpeciesBst(species), 600);
}
