#include "global.h"
#include "random.h"
#include "field_weather.h"
#include "fieldmap.h"
#include "metatile_behavior.h"
#include "constants/metatile_behaviors.h"
#include "constants/region_map_sections.h"
#include "constants/weather.h"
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

TEST("League approach pools favor fighters on the pass and dragons in the cavern")
{
    static const struct {
        const enum Species *pool;
        u16 size, minBst, eligible, fighting, dragon, steel;
    } cases[] = {
        {sForkBiomePool_WARRIORS_PASS_LAND, ARRAY_COUNT(sForkBiomePool_WARRIORS_PASS_LAND), 465, 98, 31, 2, 8},
        {sForkBiomePool_WARRIORS_PASS_WATER, ARRAY_COUNT(sForkBiomePool_WARRIORS_PASS_WATER), 465, 38, 6, 1, 1},
        {sForkBiomePool_ANCIENT_DRAGON_CAVERN, ARRAY_COUNT(sForkBiomePool_ANCIENT_DRAGON_CAVERN), 480, 73, 1, 10, 19},
    };

    for (u32 i = 0; i < ARRAY_COUNT(cases); i++)
    {
        u32 total = 0, fighting = 0, dragon = 0, steel = 0;
        for (u32 j = 0; j < cases[i].size; j++)
        {
            enum Species species = cases[i].pool[j];
            u16 bst = GetSpeciesBst(species);
            if (bst < cases[i].minBst || bst > 560)
                continue;
            EXPECT(ForkRandomizerCatalog_IsWithinGeneration(species, GEN_9, NATIONAL_DEX_PECHARUNT));
            enum Type first = gSpeciesInfo[species].types[0];
            enum Type second = gSpeciesInfo[species].types[1];
            total++;
            fighting += first == TYPE_FIGHTING || second == TYPE_FIGHTING;
            dragon += first == TYPE_DRAGON || second == TYPE_DRAGON;
            steel += first == TYPE_STEEL || second == TYPE_STEEL;
        }
        EXPECT_EQ(total, cases[i].eligible);
        EXPECT_EQ(fighting, cases[i].fighting);
        EXPECT_EQ(dragon, cases[i].dragon);
        EXPECT_EQ(steel, cases[i].steel);
    }
    EXPECT(!ForkRandomizerCatalog_IsWithinGeneration(SPECIES_TAUROS_PALDEA_COMBAT, GEN_8, NATIONAL_DEX_ENAMORUS));
    EXPECT(!ForkRandomizerCatalog_IsWithinGeneration(SPECIES_DECIDUEYE_HISUI, GEN_7, NATIONAL_DEX_MELMETAL));
}

TEST("Route 21 and Pallet have the same starting encounter choices")
{
    for (u32 water = 0; water < 2; water++)
    {
        const enum Species *pool = water ? sForkBiomePool_EARLY_WATER : sForkBiomePool_EARLY_LAND;
        u32 size = water ? ARRAY_COUNT(sForkBiomePool_EARLY_WATER) : ARRAY_COUNT(sForkBiomePool_EARLY_LAND);
        u32 count = 0;
        for (u32 i = 0; i < size; i++)
        {
            u16 bst = GetSpeciesBst(pool[i]);
            if (bst >= 150 && bst <= 250)
                count++;
        }
        EXPECT_EQ(count, water ? 10 : 58);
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

TEST("Smog density changes across connected routes without restarting fog")
{
    static const struct {
        u16 section;
        u8 density;
    } path[] = {
        {MAPSEC_CELADON_CITY, 4},
        {MAPSEC_ROUTE_12, 6},
        {MAPSEC_ROUTE_13, 9},
        {MAPSEC_ROUTE_12, 6},
        {MAPSEC_ROUTE_13, 9},
    };

    gWeatherPtr->currWeather = WEATHER_FOG_HORIZONTAL;
    gWeatherPtr->initStep = 2;
    Weather_SetBlendCoeffs(0, 16);
    for (u32 i = 0; i < ARRAY_COUNT(path); i++)
    {
        gMapHeader.regionMapSectionId = path[i].section;
        for (u32 frame = 0; frame < 60; frame++)
            FogHorizontal_Main();
        EXPECT_EQ(gWeatherPtr->currBlendEVA, path[i].density);
        EXPECT_EQ(gWeatherPtr->currBlendEVB, 16 - path[i].density);
    }
}

TEST("Cinnabar land encounters use walkable deep sand on the south beach")
{
    // The default Emerald test ROM does not link Kanto map layouts.
    static const u16 blocks[] = INCBIN_U16("data/layouts/CinnabarIsland_Frlg/map.bin");
    static const u32 primary[] = INCBIN_U32("data/tilesets/primary/general_frlg/metatile_attributes.bin");
    static const u32 secondary[] = INCBIN_U32("data/tilesets/secondary/cinnabar_island_frlg/metatile_attributes.bin");
    u32 sand = 0;
    EXPECT_EQ(ARRAY_COUNT(blocks), 24 * 20);
    for (u32 i = 0; i < ARRAY_COUNT(blocks); i++)
    {
        u32 id = UNPACK_METATILE(blocks[i]);
        EXPECT(id < ARRAY_COUNT(primary) + ARRAY_COUNT(secondary));
        u32 attrs = id < ARRAY_COUNT(primary) ? primary[id] : secondary[id - ARRAY_COUNT(primary)];
        u32 behavior = ExtractMetatileAttribute(attrs, METATILE_ATTRIBUTE_BEHAVIOR, TRUE);
        if (!MetatileBehavior_IsLandWildEncounter(behavior))
            continue;
        EXPECT_EQ(behavior, MB_DEEP_SAND);
        EXPECT_EQ(UNPACK_COLLISION(blocks[i]), 0);
        EXPECT(i / 24 >= 12 && i / 24 <= 14 && i % 24 >= 8 && i % 24 <= 14);
        sand++;
    }
    EXPECT_EQ(sand, 16);
}

TEST("Savanna keeps Normal types prominent and expands the reserve at 490 BST")
{
    static const struct {
        u16 cap, land, normal, water, waterTypes;
    } cases[] = {
        {450, 97, 27, 17, 13},
        {490, 169, 53, 34, 26},
    };

    for (u32 i = 0; i < ARRAY_COUNT(cases); i++)
    {
        for (u32 water = 0; water < 2; water++)
        {
            const enum Species *pool = water ? sForkBiomePool_SAVANNA_WATER : sForkBiomePool_SAVANNA_LAND;
            u32 size = water ? ARRAY_COUNT(sForkBiomePool_SAVANNA_WATER) : ARRAY_COUNT(sForkBiomePool_SAVANNA_LAND);
            enum Type type = water ? TYPE_WATER : TYPE_NORMAL;
            u32 total = 0, matches = 0;
            for (u32 j = 0; j < size; j++)
            {
                enum Species species = pool[j];
                u16 bst = GetSpeciesBst(species);
                if (bst < 350 || bst > cases[i].cap)
                    continue;
                total++;
                if (gSpeciesInfo[species].types[0] == type || gSpeciesInfo[species].types[1] == type)
                    matches++;
            }
            EXPECT_EQ(total, water ? cases[i].water : cases[i].land);
            EXPECT_EQ(matches, water ? cases[i].waterTypes : cases[i].normal);
        }
    }
}

TEST("Smog pools mix Dark and Poison species with other eligible encounters")
{
    static const struct {
        u16 minBst, maxBst, total, darkOrPoison;
        bool8 water;
    } cases[] = {
        {300, 400, 61, 31, FALSE}, // Celadon
        {300, 400, 21,  7, TRUE},
        {320, 420, 58, 30, FALSE}, // Route 12
        {320, 420, 15,  4, TRUE},
        {330, 440, 58, 28, FALSE}, // Route 13
        {330, 440, 12,  4, TRUE},
    };

    for (u32 i = 0; i < ARRAY_COUNT(cases); i++)
    {
        const enum Species *pool = cases[i].water ? sForkBiomePool_SMOG_WATER : sForkBiomePool_SMOG_LAND;
        u32 size = cases[i].water ? ARRAY_COUNT(sForkBiomePool_SMOG_WATER) : ARRAY_COUNT(sForkBiomePool_SMOG_LAND);
        u32 total = 0, darkOrPoison = 0;
        for (u32 j = 0; j < size; j++)
        {
            enum Species species = pool[j];
            u16 bst = GetSpeciesBst(species);
            if (bst < cases[i].minBst || bst > cases[i].maxBst)
                continue;
            total++;
            enum Type first = gSpeciesInfo[species].types[0];
            enum Type second = gSpeciesInfo[species].types[1];
            if (first == TYPE_DARK || first == TYPE_POISON || second == TYPE_DARK || second == TYPE_POISON)
                darkOrPoison++;
        }
        EXPECT_EQ(total, cases[i].total);
        EXPECT_EQ(darkOrPoison, cases[i].darkOrPoison);
    }
}

TEST("Saffron City draws from the curated urban roster at 340 to 440 BST")
{
    u32 eligible = 0, maps = 0;
    for (u32 i = 0; i < ARRAY_COUNT(sForkBiomePool_CITY); i++)
    {
        u16 bst = GetSpeciesBst(sForkBiomePool_CITY[i]);
        if (bst >= 340 && bst <= 440)
            eligible++;
    }
    EXPECT_EQ(eligible, 73);
    for (u32 i = 0; i < ARRAY_COUNT(sForkEncounterAssignments); i++)
    {
        const struct ForkEncounterAssignment *entry = &sForkEncounterAssignments[i];
        if (entry->mapGroup == MAP_GROUP(MAP_SAFFRON_CITY) && entry->mapNum == MAP_NUM(MAP_SAFFRON_CITY)
            && entry->area == WILD_AREA_LAND)
        {
            EXPECT_EQ(entry->biome, FORK_BIOME_CITY);
            EXPECT_EQ(entry->minBst, 340);
            EXPECT_EQ(entry->maxBst, 440);
            maps++;
        }
    }
    EXPECT_EQ(maps, 1);
}

TEST("Lavender Town and Pokemon Tower mix ghosts with other encounters")
{
    for (u32 tower = 0; tower < 2; tower++)
    {
        const enum Species *pool = tower ? sForkBiomePool_HAUNTED_TOWER : sForkBiomePool_TWILIGHT_TOWN;
        u32 size = tower ? ARRAY_COUNT(sForkBiomePool_HAUNTED_TOWER) : ARRAY_COUNT(sForkBiomePool_TWILIGHT_TOWN);
        u32 total = 0, ghosts = 0;
        for (u32 i = 0; i < size; i++)
        {
            enum Species species = pool[i];
            u16 bst = GetSpeciesBst(species);
            if (bst < 290 || bst > 390)
                continue;
            total++;
            if (gSpeciesInfo[species].types[0] == TYPE_GHOST || gSpeciesInfo[species].types[1] == TYPE_GHOST)
                ghosts++;
        }
        EXPECT_EQ(total, tower ? 27 : 30);
        EXPECT_EQ(ghosts, tower ? 15 : 11);
    }
}

TEST("Thunderstorm biomes retain the intended Electric share after BST filtering")
{
    static const struct {
        const enum Species *pool;
        u16 size, minBst, maxBst, total, electric;
    } cases[] = {
        { sForkBiomePool_THUNDERSTORM_LAND, ARRAY_COUNT(sForkBiomePool_THUNDERSTORM_LAND), 260, 360, 50, 15 },
        { sForkBiomePool_THUNDERSTORM_LAND, ARRAY_COUNT(sForkBiomePool_THUNDERSTORM_LAND), 270, 370, 49, 16 },
        { sForkBiomePool_THUNDERSTORM_WATER, ARRAY_COUNT(sForkBiomePool_THUNDERSTORM_WATER), 270, 370, 18, 4 },
    };

    for (u32 i = 0; i < ARRAY_COUNT(cases); i++)
    {
        u32 total = 0, electric = 0;
        for (u32 j = 0; j < cases[i].size; j++)
        {
            enum Species species = cases[i].pool[j];
            u16 bst = GetSpeciesBst(species);
            if (bst < cases[i].minBst || bst > cases[i].maxBst)
                continue;
            total++;
            if (gSpeciesInfo[species].types[0] == TYPE_ELECTRIC || gSpeciesInfo[species].types[1] == TYPE_ELECTRIC)
                electric++;
        }
        EXPECT_EQ(total, cases[i].total);
        EXPECT_EQ(electric, cases[i].electric);
    }
}

TEST("Rainy biomes have enough eligible species across generations")
{
    EXPECT_EQ(ARRAY_COUNT(sForkBiomePool_RAINY_LAND), 70);
    EXPECT_EQ(ARRAY_COUNT(sForkBiomePool_RAINY_WATER), 49);

    for (u8 generation = GEN_3; generation <= GEN_9; generation++)
    {
        u32 land[2] = {0};
        u32 waterCount[2] = {0};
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
            if (!ForkRandomizerCatalog_IsWithinGeneration(species, generation, maxDex))
                continue;
            for (u32 j = 0; j < ARRAY_COUNT(waterCount); j++)
                if (bst >= 220 + 10 * j && bst <= 320 + 10 * j)
                    waterCount[j]++;
        }
        for (u32 j = 0; j < ARRAY_COUNT(land); j++)
            EXPECT_GE(land[j], 11);
        for (u32 j = 0; j < ARRAY_COUNT(waterCount); j++)
            EXPECT_GE(waterCount[j], FORK_FISHING_RANDOMIZED_SLOT_COUNT);
        if (generation == GEN_9)
        {
            EXPECT_EQ(land[0], 26);
            EXPECT_EQ(land[1], 27);
            EXPECT_EQ(waterCount[0], 16);
            EXPECT_EQ(waterCount[1], 17);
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
            EXPECT_EQ(entry->minBst, 250);
            EXPECT_EQ(entry->maxBst, 350);
            surf += entry->area == WILD_AREA_WATER;
            fishing += entry->area == WILD_AREA_FISHING;
        }
    }
    EXPECT_EQ(grass, 1);
    EXPECT_EQ(surf, 1);
    EXPECT_EQ(fishing, 1);
}

TEST("Biome encounter randomizer draws from filtered Underground Path ranks")
{
    ForkConfigureGameplayOptions(FALSE, FALSE, FORK_FAINT_RULE_WHITEOUT,
        FALSE, FALSE, FALSE, FALSE, FALSE, TRUE, FALSE, GEN_9, TRUE, FALSE);
    for (u32 t = 0; t < 2; t++)
    {
        u8 group = t ? MAP_GROUP(MAP_UNDERGROUND_PATH_EAST_WEST_TUNNEL) : MAP_GROUP(MAP_UNDERGROUND_PATH_NORTH_SOUTH_TUNNEL);
        u8 map = t ? MAP_NUM(MAP_UNDERGROUND_PATH_EAST_WEST_TUNNEL) : MAP_NUM(MAP_UNDERGROUND_PATH_NORTH_SOUTH_TUNNEL);
        enum Species candidates[ARRAY_COUNT(sForkBiomePool_UNDERGROUND_PATH)];
        u32 count = 0;
        for (u32 i = 0; i < ARRAY_COUNT(sForkBiomePool_UNDERGROUND_PATH); i++)
        {
            enum Species species = sForkBiomePool_UNDERGROUND_PATH[i];
            u16 bst = GetSpeciesBst(species);
            if (bst >= (t ? 280 : 240) && bst <= (t ? 380 : 340))
                candidates[count++] = species;
        }
        EXPECT_EQ(count, t ? 48 : 56);
        for (u32 seed = 1; seed <= 64; seed++)
        {
            rng_value_t rng = LocalRandomSeed(seed);
            u32 roll = LocalRandom(&rng);
            while (roll >= (65536u / count) * count)
                roll = LocalRandom(&rng);
            gSaveBlock3Ptr->forkEncounterRandomizerSeed = seed ^ ((u32)group << 24) ^ ((u32)map << 16) ^ (WILD_AREA_LAND << 8);
            EXPECT_EQ(ResolveForkRandomizedEncounterSpecies(group, map, WILD_AREA_LAND, 0, SPECIES_NONE), candidates[roll % count]);
        }
    }
}

TEST("Every biome assignment has enough distinct candidates in every generation")
{
    u8 generation = GEN_3;
    for (u8 gen = GEN_3; gen <= GEN_9; gen++)
        PARAMETRIZE { generation = gen; }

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

TEST("Biome encounter randomizer preserves six distinct fishing species")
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

extern u16 TestGenerateLocalFishingMon(void);

TEST("Single Rod reaches all six species at local encounter levels")
{
    // Kanto wild tables are only compiled into FireRed and LeafGreen.
    const u16 map = IS_FRLG ? MAP_VIRIDIAN_CITY : MAP_ROUTE104;
    static const u8 slots[] = {0, 1, 2, 3, 5, 6};
    enum Species expected[ARRAY_COUNT(slots)];
    bool8 seen[ARRAY_COUNT(slots)] = {FALSE};
    ForkConfigureGameplayOptions(FALSE, FALSE, FORK_FAINT_RULE_OFF,
        FALSE, FALSE, FALSE, FALSE, FALSE, TRUE, FALSE, GEN_9, TRUE, FALSE);
    gSaveBlock1Ptr->location.mapGroup = MAP_GROUP(map);
    gSaveBlock1Ptr->location.mapNum = MAP_NUM(map);
    gSaveBlock3Ptr->forkEncounterRandomizerSeed = 0x524F44;
    EXPECT_NE(GetCurrentMapWildMonHeaderId(), HEADER_NONE);
    for (u32 slot = 0; slot < ARRAY_COUNT(slots); slot++)
        expected[slot] = ResolveForkRandomizedEncounterSpecies(MAP_GROUP(map),
            MAP_NUM(map), WILD_AREA_FISHING, slots[slot], SPECIES_NONE);
    for (u32 attempt = 0; attempt < 96; attempt++)
    {
        enum Species species = TestGenerateLocalFishingMon();
        u32 slot;
        for (slot = 0; slot < ARRAY_COUNT(slots); slot++)
            if (species == expected[slot])
                break;
        EXPECT_LT(slot, ARRAY_COUNT(slots));
        if (slot < ARRAY_COUNT(slots))
            seen[slot] = TRUE;
        u32 level = GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_LEVEL);
        EXPECT_GE(level, IS_FRLG ? 2 : 3);
        EXPECT_LE(level, 5);
    }
    for (u32 slot = 0; slot < ARRAY_COUNT(slots); slot++)
        EXPECT(seen[slot]);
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
