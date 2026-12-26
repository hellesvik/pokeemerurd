#!/usr/bin/env python3
"""Generate the compiled biome encounter pools and explicit map assignments."""

from __future__ import annotations

import csv
import json
from collections import defaultdict
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
CATALOG = ROOT / "docs/fork/reference/biome_species_catalog.csv"
ENCOUNTERS = ROOT / "src/data/wild_encounters.json"
OUTPUT = ROOT / "src/data/fork_biome_encounter_data.h"
ASSIGNMENTS_CSV = ROOT / "docs/fork/reference/biome_encounter_assignments.csv"

BIOMES = ("City", "Grassland", "Forest", "Mountain", "Cave Land", "Cave Water", "Desert", "Volcanic", "Snow and Ice", "Marsh and Swamp", "Freshwater", "Ocean", "Beach and Coast", "Underwater", "Early Land", "Early Water", "Snow Land", "Snow Water", "Mountain Land", "Mountain Water", "Fairy Cave", "Rainy Land", "Rainy Water", "Thunderstorm Land", "Thunderstorm Water", "Twilight Town", "Haunted Tower", "Sun Coast Land", "Sun Coast Surf", "Sun Coast Fishing", "Smog Land", "Smog Water", "Bug Forest", "Woodland", "Damp Grassland", "Coastal Land", "Coastal Surf", "Coastal Fishing", "Underground Path", "Savanna Land", "Savanna Water", "Ocean Surf", "Ocean Fishing", "Icy Cave Land", "Icy Cave Water", "Haunted House", "Sand Beach", "Warriors Pass Land", "Warriors Pass Water", "Ancient Dragon Cavern")
BIOME_ENUM = {biome: "FORK_BIOME_" + biome.upper().replace(" ", "_").replace("AND", "") for biome in BIOMES}
BIOME_ENUM["Warriors Pass Land"] = "FORK_BIOME_WARRIORS_PASS_LAND"
BIOME_ENUM["Sand Beach"] = "FORK_BIOME_SAND_BEACH"
BIOME_ENUM["Icy Cave Land"] = "FORK_BIOME_ICY_CAVE_LAND"
BIOME_ENUM["Savanna Land"] = "FORK_BIOME_SAVANNA_LAND"
BIOME_ENUM["Smog Land"] = "FORK_BIOME_SMOG_LAND"
BIOME_ENUM["Sun Coast Land"] = "FORK_BIOME_SUN_COAST_LAND"
BIOME_ENUM["Cave Land"] = "FORK_BIOME_CAVE_LAND"
BIOME_ENUM["Woodland"] = "FORK_BIOME_WOODLAND"
BIOME_ENUM["Damp Grassland"] = "FORK_BIOME_DAMP_GRASSLAND"
BIOME_ENUM["Coastal Land"] = "FORK_BIOME_COASTAL_LAND"
BIOME_ENUM["Thunderstorm Land"] = "FORK_BIOME_THUNDERSTORM_LAND"
BIOME_ENUM["Rainy Land"] = "FORK_BIOME_RAINY_LAND"
BIOME_ENUM["Mountain Land"] = "FORK_BIOME_MOUNTAIN_LAND"
BIOME_ENUM["Snow Land"] = "FORK_BIOME_SNOW_LAND"
BIOME_ENUM["Early Land"] = "FORK_BIOME_EARLY_LAND"
METHODS = {
    "land_mons": ("WILD_AREA_LAND", "FORK_LAND_RANDOMIZED_SLOT_COUNT"),
    "water_mons": ("WILD_AREA_WATER", "FORK_WATER_RANDOMIZED_SLOT_COUNT"),
    "rock_smash_mons": ("WILD_AREA_ROCKS", "FORK_ROCK_RANDOMIZED_SLOT_COUNT"),
    "fishing_mons": ("WILD_AREA_FISHING", "FORK_FISHING_RANDOMIZED_SLOT_COUNT"),
}


def biome_for(name: str, method: str) -> str:
    upper = name.upper()
    if "UNDERWATER" in upper:
        return "Underwater"
    if "SHOAL_CAVE" in upper:
        return "Snow and Ice"
    if "LAVARIDGE_TOWN" in upper:
        return "Volcanic"
    if any(token in upper for token in ("DEWFORD_TOWN", "LILYCOVE_CITY", "MOSSDEEP_CITY", "SOOTOPOLIS_CITY")):
        return "Beach and Coast"
    if "EVER_GRANDE_CITY" in upper:
        return "Mountain"
    if "PACIFIDLOG_TOWN" in upper:
        return "Ocean"
    if "FORTREE_CITY" in upper:
        return "Forest"
    if "NEW_MAUVILLE" in upper:
        return "City"
    if "_TOWN" in upper or "_CITY" in upper:
        return "City"
    if method in ("water_mons", "fishing_mons"):
        if any(token in upper for token in ("ROUTE105", "ROUTE106", "ROUTE107", "ROUTE108", "ROUTE109", "ROUTE124", "ROUTE125", "ROUTE126", "ROUTE127", "ROUTE128", "ROUTE129", "ROUTE130", "ROUTE131", "ROUTE132", "ROUTE133", "ROUTE134", "PACIFIDLOG", "DEWFORD", "SLATEPORT", "LILYCOVE", "MOSSDEEP", "SOOTOPOLIS", "EVER_GRANDE", "SEAFLOOR", "UNDERWATER", "ABANDONED_SHIP", "MARINE_CAVE", "NAVEL_ROCK", "BIRTH_ISLAND")):
            return "Ocean"
        if any(token in upper for token in ("CAVE", "CAVERN", "TUNNEL", "VICTORY_ROAD", "METEOR_FALLS")):
            return "Cave Water"
        return "Freshwater"
    if any(token in upper for token in ("DESERT", "ROUTE111", "MIRAGE_TOWER")):
        return "Desert"
    if any(token in upper for token in ("FIERY", "LAVARIDGE", "CHIMNEY", "JAGGED", "ROUTE113", "VOLCANO")):
        return "Volcanic"
    if any(token in upper for token in ("CAVE", "CAVERN", "TUNNEL", "UNDERWATER", "SEAFLOOR", "ORIGIN", "SHOAL", "VICTORY_ROAD", "GRANITE", "METEOR_FALLS", "ALTERING")):
        return "Cave Land"
    if any(token in upper for token in ("MT_", "SKY_PILLAR", "ROUTE112", "ROUTE114", "ROUTE115", "ROUTE128")):
        return "Mountain"
    if any(token in upper for token in ("SNOW", "GLACIER", "ICEFALL")):
        return "Snow and Ice"
    if any(token in upper for token in ("MARSH", "SWAMP", "SAFARI", "ROUTE120", "ROUTE121", "ROUTE122")):
        return "Marsh and Swamp"
    if any(token in upper for token in ("WOODS", "FOREST", "ROUTE119", "PETALBURG")):
        return "Forest"
    if any(token in upper for token in ("BEACH", "ROUTE104", "ROUTE109", "ROUTE110", "ROUTE118", "ROUTE123", "SHORE")):
        return "Beach and Coast"
    return "Grassland"


def bst_range_for(name: str) -> tuple[int, int]:
    upper = name.upper()
    if "VICTORY_ROAD" in upper:
        return 490, 560
    ranges = (
        (("ROUTE101", "LITTLEROOT", "OLDALE"), (150, 250)),
        (("ROUTE103",), (160, 260)),
        (("ROUTE102",), (170, 270)),
        (("ROUTE104", "RUSTBORO_CITY", "PETALBURG_WOODS"), (180, 280)),
        (("ROUTE116", "RUSTURF_TUNNEL"), (190, 290)),
        (("ROUTE105", "ROUTE106", "DEWFORD"), (200, 300)),
        (("GRANITE_CAVE",), (210, 310)),
        (("ROUTE107", "ROUTE108", "ROUTE109"), (220, 320)),
        (("SLATEPORT_CITY",), (230, 330)),
        (("ROUTE110",), (240, 340)),
        (("ROUTE117", "MAUVILLE_CITY", "VERDANTURF_TOWN"), (250, 350)),
        (("ROUTE111", "ROUTE112", "FIERY_PATH", "MIRAGE_TOWER"), (260, 360)),
        (("ROUTE113", "FALLARBOR_TOWN"), (270, 370)),
        (("ROUTE114",), (280, 380)),
        (("METEOR_FALLS", "ROUTE115"), (290, 390)),
        (("JAGGED_PASS", "LAVARIDGE_TOWN", "PETALBURG_CITY"), (300, 400)),
        (("ROUTE118",), (310, 410)),
        (("NEW_MAUVILLE", "ABANDONED_SHIP"), (310, 410)),
        (("ROUTE119", "SAFARI_ZONE", "FORTREE_CITY"), (320, 420)),
        (("ROUTE120",), (330, 430)),
        (("ROUTE121", "ROUTE122", "MT_PYRE"), (340, 440)),
        (("ROUTE123", "LILYCOVE"), (350, 450)),
        (("ROUTE124", "UNDERWATER_ROUTE124", "MAGMA_HIDEOUT"), (360, 460)),
        (("MOSSDEEP_CITY",), (370, 470)),
        (("ROUTE125", "SHOAL_CAVE"), (380, 480)),
        (("ROUTE127",), (390, 490)),
        (("ROUTE128",), (400, 500)),
        (("SEAFLOOR_CAVERN",), (410, 510)),
        (("ROUTE126", "UNDERWATER_ROUTE126"), (420, 520)),
        (("CAVE_OF_ORIGIN", "SOOTOPOLIS_CITY"), (430, 530)),
        (("ROUTE129",), (440, 540)),
        (("ROUTE130",), (450, 550)),
        (("ROUTE131", "ROUTE132", "ROUTE133", "ROUTE134", "SKY_PILLAR", "PACIFIDLOG"), (460, 560)),
        (("EVER_GRANDE",), (470, 560)),
        (("ARTISAN_CAVE", "ALTERING_CAVE", "DESERT_UNDERPASS"), (490, 560)),
    )
    for tokens, bst_range in ranges:
        if any(token in upper for token in tokens):
            return bst_range
    return 450, 550


def bst_range_for_encounter(name: str, method: str) -> tuple[int, int]:
    min_bst, max_bst = bst_range_for(name)
    if name == "MAP_ROUTE103" and method == "fishing_mons":
        max_bst = 270
    if "SHOAL_CAVE" in name and method in ("water_mons", "fishing_mons"):
        min_bst, max_bst = 290, 535
    return min_bst, max_bst


EARLY_RANGES = {
    "MAP_PALLET_TOWN": (150, 250),
    "MAP_ROUTE21_NORTH": (150, 250),
    "MAP_ROUTE21_SOUTH": (150, 250),
    "MAP_ROUTE1": (150, 250),
    "MAP_VIRIDIAN_CITY": (150, 250),
    "MAP_ROUTE2": (170, 290),
    "MAP_ROUTE22": (170, 290),
    "MAP_VIRIDIAN_FOREST": (170, 290),
}


def kanto_range(name: str) -> tuple[int, int]:
    if name == "MAP_UNDERGROUND_PATH_NORTH_SOUTH_TUNNEL":
        return 240, 340
    if name.startswith("MAP_SAFARI_ZONE_"):
        return 350, 490
    if name.startswith("MAP_ROCK_TUNNEL_"):
        return 270, 385
    if name.startswith("MAP_SEAFOAM_ISLANDS_"):
        return 390, 515
    if name == "MAP_VERMILION_CITY":
        return 250, 355
    if name in ("MAP_VICTORY_ROAD_1F_FRLG", "MAP_VICTORY_ROAD_2F", "MAP_VICTORY_ROAD_3F"):
        return 480, 560
    if name == "MAP_UNDERGROUND_PATH_EAST_WEST_TUNNEL":
        return 280, 380
    if name in EARLY_RANGES:
        return EARLY_RANGES[name]

    # Exact route matching avoids confusing Route 1 with Routes 10-19/101.
    route = name.removeprefix("MAP_ROUTE").split("_")[0]
    if route.isdigit():
        n = int(route)
        if n == 13:
            return 330, 440
        if n == 14:
            return 300, 440
        if n == 16:
            return 290, 420
        bands = {3:190, 4:210, 24:220, 25:230,
                 5:240, 6:250, 11:250, 9:260, 10:270, 7:280, 8:280,
                 12:320, 15:350, 17:330, 18:340,
                 19:380, 20:390, 23:465}
        if n in bands:
            lo = bands[n]
            return lo, min(lo + 100, 560)
    for tokens, lo in (
        (("PEWTER",), 180),
        (("MT_MOON",), 200), (("CERULEAN_CITY",), 220),
        (("DIGLETTS", "VERMILION", "SSANNE"), 250),
        (("LAVENDER", "POKEMON_TOWER"), 290),
        (("CELADON", "ROCKET_HIDEOUT"), 300),
        (("SAFFRON", "SILPH"), 340), (("FUCHSIA",), 350),
        (("POWER_PLANT",), 370),
        (("CINNABAR", "POKEMON_MANSION"), 420),
        (("VICTORY_ROAD", "INDIGO"), 490), (("CERULEAN_CAVE",), 490),
        (("ONE_ISLAND", "TWO_ISLAND", "THREE_ISLAND", "MT_EMBER"), 440),
    ):
        if any(token in name for token in tokens):
            return lo, min(lo + 100, 560)
    return 460, 560  # Postgame Sevii locations.


def kanto_biome(name: str, method: str) -> str:
    if name == "MAP_ROUTE23":
        return "Warriors Pass Water" if method in ("water_mons", "fishing_mons") else "Warriors Pass Land"
    if name in ("MAP_VICTORY_ROAD_1F_FRLG", "MAP_VICTORY_ROAD_2F", "MAP_VICTORY_ROAD_3F"):
        return "Ancient Dragon Cavern"
    if name.startswith("MAP_POKEMON_MANSION_"):
        return "Haunted House"
    if name == "MAP_CINNABAR_ISLAND" and method == "land_mons":
        return "Sand Beach"
    if name.startswith("MAP_SEAFOAM_ISLANDS_"):
        return "Icy Cave Water" if method in ("water_mons", "fishing_mons") else "Icy Cave Land"
    if name in ("MAP_ROUTE19", "MAP_ROUTE20", "MAP_CINNABAR_ISLAND") and method in ("water_mons", "fishing_mons"):
        return "Ocean Surf" if method == "water_mons" else "Ocean Fishing"
    if name == "MAP_FUCHSIA_CITY" or name.startswith("MAP_SAFARI_ZONE_"):
        return "Savanna Water" if method in ("water_mons", "fishing_mons") else "Savanna Land"
    if name in ("MAP_ROUTE14", "MAP_ROUTE15"):
        return "Snow Water" if method in ("water_mons", "fishing_mons") else "Snow Land"
    if name in ("MAP_CELADON_CITY", "MAP_ROUTE12", "MAP_ROUTE13"):
        return "Smog Water" if method in ("water_mons", "fishing_mons") else "Smog Land"
    if name in ("MAP_ROUTE16", "MAP_ROUTE17", "MAP_ROUTE18"):
        if method == "water_mons":
            return "Sun Coast Surf"
        if method == "fishing_mons":
            return "Sun Coast Fishing"
        return "Sun Coast Land"
    if name == "MAP_LAVENDER_TOWN":
        return "Twilight Town"
    if name.startswith("MAP_POKEMON_TOWER_"):
        return "Haunted Tower"
    if name in ("MAP_ROUTE9", "MAP_ROUTE10"):
        return "Thunderstorm Water" if method in ("water_mons", "fishing_mons") else "Thunderstorm Land"
    if name in ("MAP_UNDERGROUND_PATH_NORTH_SOUTH_TUNNEL", "MAP_UNDERGROUND_PATH_EAST_WEST_TUNNEL"):
        return "Underground Path"
    if name == "MAP_VERMILION_CITY":
        if method == "water_mons":
            return "Coastal Surf"
        if method == "fishing_mons":
            return "Coastal Fishing"
        return "Coastal Land"
    if method == "land_mons":
        if name == "MAP_ROUTE5":
            return "Damp Grassland"
        if name in ("MAP_ROUTE6", "MAP_ROUTE7", "MAP_ROUTE8", "MAP_ROUTE11"):
            return "Woodland"
    if name in ("MAP_CERULEAN_CITY", "MAP_ROUTE24", "MAP_ROUTE25"):
        return "Rainy Water" if method in ("water_mons", "fishing_mons") else "Rainy Land"
    if name in ("MAP_PEWTER_CITY", "MAP_ROUTE3", "MAP_ROUTE4"):
        return "Mountain Water" if method in ("water_mons", "fishing_mons") else "Mountain Land"
    if name == "MAP_VIRIDIAN_FOREST":
        return "Bug Forest"
    if name in EARLY_RANGES:
        return "Early Water" if method in ("water_mons", "fishing_mons") else "Early Land"
    if any(x in name for x in ("CAVE", "TUNNEL", "CHAMBER", "VICTORY_ROAD")) and "ICEFALL" not in name:
        return "Cave Water" if method in ("water_mons", "fishing_mons") else "Cave Land"
    if method in ("water_mons", "fishing_mons"):
        return "Freshwater" if any(x in name for x in ("CERULEAN", "ROUTE24", "ROUTE25", "ROUTE6", "FOUR_ISLAND")) else "Ocean"
    if "ICEFALL" in name:
        return "Snow and Ice"
    if "MT_EMBER" in name:
        # Volcanic alone has only Camerupt for Gen 3 Rock Smash at 440–540.
        return "Cave Land" if method == "rock_smash_mons" else "Volcanic"
    if "FOREST" in name:
        return "Forest"
    if name in ("MAP_MT_MOON_1F", "MAP_MT_MOON_B1F", "MAP_MT_MOON_B2F"):
        return "Fairy Cave"
    if any(x in name for x in ("CITY", "TOWN", "MANSION", "TOWER", "POWER_PLANT")):
        return "City"
    return "Grassland"


def main() -> None:
    pools: dict[str, list[str]] = defaultdict(list)
    with CATALOG.open(newline="") as catalog:
        for row in csv.DictReader(catalog):
            pools[row["biome"]].append(row["species_constant"])
    encounter_data = json.loads(ENCOUNTERS.read_text())["wild_encounter_groups"][0]["encounters"]
    assignments = []
    frlg_assignments = set()
    for entry in encounter_data:
        kanto = "FireRed" in entry["base_label"] or "LeafGreen" in entry["base_label"]
        for field, (area, slots) in METHODS.items():
            if field in entry:
                row = (entry["map"], area,
                       kanto_biome(entry["map"], field) if kanto else biome_for(entry["map"], field),
                       *(kanto_range(entry["map"]) if kanto else bst_range_for_encounter(entry["map"], field)), slots)
                if kanto:
                    frlg_assignments.add(row)
                if row not in assignments:
                    assignments.append(row)
    lines = ["// Auto-generated by tools/generate_biome_encounter_data.py.", ""]
    for biome in BIOMES:
        identifier = BIOME_ENUM[biome].replace("FORK_BIOME_", "")
        lines.append(f"static const enum Species sForkBiomePool_{identifier}[] =")
        lines.append("{")
        lines.extend(f"    {species}," for species in sorted(set(pools[biome])))
        lines.extend(["};", ""])
    lines.append("static const struct ForkEncounterAssignment sForkEncounterAssignments[] =")
    lines.append("{")
    for map_name, area, biome, min_bst, max_bst, slots in assignments:
        lines.append(f"    {{ MAP_GROUP({map_name}), MAP_NUM({map_name}), {area}, {BIOME_ENUM[biome]}, {min_bst}, {max_bst}, {slots} }},")
    lines.extend(["};", ""])
    OUTPUT.write_text("\n".join(lines))
    with ASSIGNMENTS_CSV.open("w", newline="") as output:
        writer = csv.writer(output, lineterminator="\n")
        writer.writerow(("map", "encounter_method", "biome", "min_bst", "max_bst", "slot_count"))
        for map_name, area, biome, min_bst, max_bst, slots in assignments:
            if (map_name, area, biome, min_bst, max_bst, slots) in frlg_assignments:
                writer.writerow((map_name, area, biome, min_bst, max_bst, slots))
    print(f"Wrote {OUTPUT.relative_to(ROOT)} and {ASSIGNMENTS_CSV.relative_to(ROOT)} ({len(assignments)} compiled assignments, {len(frlg_assignments)} published).")


if __name__ == "__main__":
    main()
