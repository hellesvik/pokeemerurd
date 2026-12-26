import importlib.util
import csv
import re
import sys
import struct
import json
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
SPEC = importlib.util.spec_from_file_location(
    "generate_biome_encounter_data",
    ROOT / "tools/generate_biome_encounter_data.py",
)
GENERATOR = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(GENERATOR)
CATALOG_SPEC = importlib.util.spec_from_file_location(
    "generate_biome_species_catalog",
    ROOT / "tools/generate_biome_species_catalog.py",
)
CATALOG_GENERATOR = importlib.util.module_from_spec(CATALOG_SPEC)
sys.modules[CATALOG_SPEC.name] = CATALOG_GENERATOR
CATALOG_SPEC.loader.exec_module(CATALOG_GENERATOR)


class CityBiomeTests(unittest.TestCase):
    def test_species_catalog_excludes_mega_forms(self):
        species = CATALOG_GENERATOR.read_canonical_species()

        self.assertFalse(
            [entry.constant for entry in species if entry.constant.endswith("_MEGA")]
        )
        species_constants = {entry.constant for entry in species}
        self.assertIn("CLEFABLE", species_constants)
        self.assertIn("FLOETTE", species_constants)
        with CATALOG_GENERATOR.OUTPUT_CSV.open(newline="") as catalog:
            constants = [row["species_constant"] for row in csv.DictReader(catalog)]
        self.assertFalse([constant for constant in constants if constant.endswith("_MEGA")])
        self.assertIsNone(
            re.search(r"SPECIES_[A-Z0-9_]*_MEGA(?:,|\s)", GENERATOR.OUTPUT.read_text())
        )

    def test_all_deerling_forms_are_in_the_encounter_catalog(self):
        expected = {
            "SPECIES_DEERLING_SPRING",
            "SPECIES_DEERLING_SUMMER",
            "SPECIES_DEERLING_AUTUMN",
            "SPECIES_DEERLING_WINTER",
        }
        with CATALOG_GENERATOR.OUTPUT_CSV.open(newline="") as catalog:
            constants = {row["species_constant"] for row in csv.DictReader(catalog)}

        self.assertTrue(expected <= constants)

    def test_town_and_city_encounters_use_city_biome(self):
        maps = (
            "MAP_LITTLEROOT_TOWN",
            "MAP_OLDALE_TOWN",
            "MAP_DEWFORD_TOWN",
            "MAP_LAVARIDGE_TOWN",
            "MAP_FALLARBOR_TOWN",
            "MAP_VERDANTURF_TOWN",
            "MAP_PETALBURG_CITY",
            "MAP_RUSTBORO_CITY",
            "MAP_SLATEPORT_CITY",
            "MAP_MAUVILLE_CITY",
            "MAP_LILYCOVE_CITY",
            "MAP_MOSSDEEP_CITY",
            "MAP_SOOTOPOLIS_CITY",
            "MAP_EVER_GRANDE_CITY",
        )

        for map_name in maps:
            for method in ("land_mons", "water_mons", "rock_smash_mons", "fishing_mons"):
                with self.subTest(map_name=map_name, method=method):
                    self.assertEqual(GENERATOR.biome_for(map_name, method), "City")

    def test_fortree_uses_forest_biome(self):
        for method in ("land_mons", "water_mons", "rock_smash_mons", "fishing_mons"):
            with self.subTest(method=method):
                self.assertEqual(GENERATOR.biome_for("MAP_FORTREE_CITY", method), "Forest")

    def test_pacifidlog_uses_ocean_biome(self):
        for method in ("land_mons", "water_mons", "rock_smash_mons", "fishing_mons"):
            with self.subTest(method=method):
                self.assertEqual(GENERATOR.biome_for("MAP_PACIFIDLOG_TOWN", method), "Ocean")

    def test_new_mauville_uses_city_biome(self):
        maps = ("MAP_NEW_MAUVILLE_ENTRANCE", "MAP_NEW_MAUVILLE_INSIDE")

        for map_name in maps:
            for method in ("land_mons", "water_mons", "rock_smash_mons", "fishing_mons"):
                with self.subTest(map_name=map_name, method=method):
                    self.assertEqual(GENERATOR.biome_for(map_name, method), "City")


class UnderwaterBiomeTests(unittest.TestCase):
    def test_underwater_maps_use_underwater_biome(self):
        encounter_data = GENERATOR.json.loads(GENERATOR.ENCOUNTERS.read_text())[
            "wild_encounter_groups"
        ][0]["encounters"]
        underwater_encounters = [
            entry for entry in encounter_data if entry["map"].startswith("MAP_UNDERWATER_")
        ]

        self.assertTrue(underwater_encounters)
        for entry in underwater_encounters:
            for method in GENERATOR.METHODS:
                if method in entry:
                    with self.subTest(map_name=entry["map"], method=method):
                        self.assertEqual(
                            GENERATOR.biome_for(entry["map"], method), "Underwater"
                        )

    def test_underwater_pool_is_curated_and_has_at_least_200_species(self):
        species = CATALOG_GENERATOR.read_canonical_species()
        underwater_species = {
            entry.constant
            for entry in species
            if "Underwater" in CATALOG_GENERATOR.species_biomes(entry)
        }

        self.assertGreaterEqual(len(underwater_species), 200)
        self.assertIn("MAGIKARP", underwater_species)
        self.assertIn("ABOMASNOW", underwater_species)
        self.assertIn("DRAGONITE", underwater_species)
        self.assertIn("CHANDELURE", underwater_species)
        self.assertNotIn("WINGULL", underwater_species)


class StoryProgressionBstTests(unittest.TestCase):
    def test_method_specific_ranges_supply_unique_encounter_slots(self):
        self.assertEqual(
            GENERATOR.bst_range_for_encounter("MAP_ROUTE103", "fishing_mons"),
            (160, 270),
        )
        self.assertEqual(
            GENERATOR.bst_range_for_encounter("MAP_ROUTE103", "land_mons"),
            (160, 260),
        )

        for method in ("water_mons", "fishing_mons"):
            with self.subTest(method=method):
                self.assertEqual(
                    GENERATOR.bst_range_for_encounter(
                        "MAP_SHOAL_CAVE_LOW_TIDE_ENTRANCE_ROOM", method
                    ),
                    (290, 535),
                )
        self.assertEqual(
            GENERATOR.bst_range_for_encounter(
                "MAP_SHOAL_CAVE_LOW_TIDE_ENTRANCE_ROOM", "land_mons"
            ),
            (380, 480),
        )

    def test_bst_ranges_follow_main_story_order(self):
        expected = (
            ("MAP_ROUTE101", (150, 250)),
            ("MAP_ROUTE103", (160, 260)),
            ("MAP_ROUTE102", (170, 270)),
            ("MAP_ROUTE104", (180, 280)),
            ("MAP_PETALBURG_WOODS", (180, 280)),
            ("MAP_ROUTE116", (190, 290)),
            ("MAP_RUSTURF_TUNNEL", (190, 290)),
            ("MAP_ROUTE105", (200, 300)),
            ("MAP_ROUTE106", (200, 300)),
            ("MAP_DEWFORD_TOWN", (200, 300)),
            ("MAP_GRANITE_CAVE_1F", (210, 310)),
            ("MAP_ROUTE107", (220, 320)),
            ("MAP_ROUTE108", (220, 320)),
            ("MAP_ROUTE109", (220, 320)),
            ("MAP_SLATEPORT_CITY", (230, 330)),
            ("MAP_ROUTE110", (240, 340)),
            ("MAP_MAUVILLE_CITY", (250, 350)),
            ("MAP_ROUTE117", (250, 350)),
            ("MAP_ROUTE111", (260, 360)),
            ("MAP_ROUTE112", (260, 360)),
            ("MAP_FIERY_PATH", (260, 360)),
            ("MAP_ROUTE113", (270, 370)),
            ("MAP_ROUTE114", (280, 380)),
            ("MAP_METEOR_FALLS_1F_1R", (290, 390)),
            ("MAP_ROUTE115", (290, 390)),
            ("MAP_JAGGED_PASS", (300, 400)),
            ("MAP_LAVARIDGE_TOWN", (300, 400)),
            ("MAP_PETALBURG_CITY", (300, 400)),
            ("MAP_ROUTE118", (310, 410)),
            ("MAP_ROUTE119", (320, 420)),
            ("MAP_FORTREE_CITY", (320, 420)),
            ("MAP_ROUTE120", (330, 430)),
            ("MAP_ROUTE121", (340, 440)),
            ("MAP_ROUTE122", (340, 440)),
            ("MAP_MT_PYRE_1F", (340, 440)),
            ("MAP_ROUTE123", (350, 450)),
            ("MAP_LILYCOVE_CITY", (350, 450)),
            ("MAP_ROUTE124", (360, 460)),
            ("MAP_MOSSDEEP_CITY", (370, 470)),
            ("MAP_ROUTE125", (380, 480)),
            ("MAP_ROUTE127", (390, 490)),
            ("MAP_ROUTE128", (400, 500)),
            ("MAP_SEAFLOOR_CAVERN_ROOM1", (410, 510)),
            ("MAP_ROUTE126", (420, 520)),
            ("MAP_SOOTOPOLIS_CITY", (430, 530)),
            ("MAP_ROUTE129", (440, 540)),
            ("MAP_ROUTE130", (450, 550)),
            ("MAP_ROUTE131", (460, 560)),
            ("MAP_SKY_PILLAR_1F", (460, 560)),
            ("MAP_EVER_GRANDE_CITY", (470, 560)),
            ("MAP_VICTORY_ROAD_1F", (490, 560)),
        )

        previous = (0, 0)
        for map_name, bst_range in expected:
            with self.subTest(map_name=map_name):
                self.assertEqual(GENERATOR.bst_range_for(map_name), bst_range)
                self.assertGreaterEqual(bst_range[0], previous[0])
                self.assertGreaterEqual(bst_range[1], previous[1])
                previous = bst_range


class WiglettHabitatTests(unittest.TestCase):
    def test_wiglett_only_uses_water_pools(self):
        with CATALOG_GENERATOR.OUTPUT_CSV.open() as source:
            pools = {row["biome"] for row in csv.DictReader(source)
                     if row["species_constant"] == "SPECIES_WIGLETT"}
        self.assertTrue({"Early Water", "Coastal Surf", "Coastal Fishing"} <= pools)
        with GENERATOR.ASSIGNMENTS_CSV.open() as source:
            for row in csv.DictReader(source):
                if row["biome"] in pools:
                    self.assertIn(row["encounter_method"], ("WILD_AREA_WATER", "WILD_AREA_FISHING"), row)


class CampaignCoverageTests(unittest.TestCase):
    def test_habitat_additions(self):
        expected = {
            "Cave Land": {"FERROSEED"},
            "Sun Coast Land": {"HIPPOPOTAS", "GLIGAR", "LARVESTA", "MINIOR"},
            "Icy Cave Land": {"ARCTOZOLT"},
            "Savanna Land": {"ORANGURU", "MARACTUS"},
            "Warriors Pass Land": {"STONJOURNER"},
            "Haunted House": {"INDEEDEE_M"},
            "Sand Beach": {"COMFEY", "KLAWF"},
        }
        with CATALOG_GENERATOR.OUTPUT_CSV.open() as source:
            catalog = list(csv.DictReader(source))
        for biome, additions in expected.items():
            present = {row["species_constant"].removeprefix("SPECIES_")
                       for row in catalog if row["biome"] == biome}
            self.assertFalse(additions - present, biome)

    def test_harbor_and_tunnel_ranges(self):
        with GENERATOR.ASSIGNMENTS_CSV.open() as source:
            rows = list(csv.DictReader(source))
        for location, bounds in (("MAP_VERMILION_CITY", (250, 355)),
                                 ("MAP_ROCK_TUNNEL_1F", (270, 385)),
                                 ("MAP_ROCK_TUNNEL_B1F", (270, 385))):
            self.assertEqual({(int(r["min_bst"]), int(r["max_bst"]))
                              for r in rows if r["map"] == location}, {bounds})


class LeagueApproachTests(unittest.TestCase):
    def test_pass_and_cavern_assignments(self):
        with GENERATOR.ASSIGNMENTS_CSV.open() as source:
            rows = list(csv.DictReader(source))
        expected = {"MAP_ROUTE23": {
            "WILD_AREA_LAND": ("Warriors Pass Land", 465, 560),
            "WILD_AREA_WATER": ("Warriors Pass Water", 465, 560),
            "WILD_AREA_FISHING": ("Warriors Pass Water", 465, 560),
        }}
        for floor in ("1F_FRLG", "2F", "3F"):
            expected["MAP_VICTORY_ROAD_" + floor] = {
                "WILD_AREA_LAND": ("Ancient Dragon Cavern", 480, 560),
            }
        for area, methods in expected.items():
            actual = {r["encounter_method"]: (r["biome"], int(r["min_bst"]), int(r["max_bst"]))
                      for r in rows if r["map"] == area}
            self.assertEqual(actual, methods)

    def test_pass_and_cavern_habitats(self):
        with CATALOG_GENERATOR.OUTPUT_CSV.open() as source:
            catalog = list(csv.DictReader(source))
        for name, roster, examples in (
            ("Warriors Pass Land", CATALOG_GENERATOR.WARRIORS_PASS_LAND_SPECIES,
             {"TAUROS_PALDEA_COMBAT", "MIENSHAO", "DUBWOOL", "STARAPTOR", "GOGOAT"}),
            ("Warriors Pass Water", CATALOG_GENERATOR.WARRIORS_PASS_WATER_SPECIES,
             {"TAUROS_PALDEA_AQUA", "POLIWRATH", "MILOTIC", "FLOATZEL", "QUAQUAVAL"}),
            ("Ancient Dragon Cavern", CATALOG_GENERATOR.ANCIENT_DRAGON_CAVERN_SPECIES,
             {"HAXORUS", "DURALUDON", "CROBAT", "STEELIX", "CLAYDOL", "TYRANTRUM"}),
        ):
            actual = {r["species_constant"].removeprefix("SPECIES_") for r in catalog if r["biome"] == name}
            self.assertEqual(actual, roster)
            self.assertTrue(examples <= actual)


class Route21Tests(unittest.TestCase):
    def test_both_sections_match_pallet(self):
        with GENERATOR.ASSIGNMENTS_CSV.open() as source:
            rows = list(csv.DictReader(source))
        for name in ("MAP_ROUTE21_NORTH", "MAP_ROUTE21_SOUTH", "MAP_PALLET_TOWN"):
            methods = {r["encounter_method"]: (r["biome"], r["min_bst"], r["max_bst"])
                       for r in rows if r["map"] == name}
            self.assertEqual(methods, {
                "WILD_AREA_LAND": ("Early Land", "150", "250"),
                "WILD_AREA_WATER": ("Early Water", "150", "250"),
                "WILD_AREA_FISHING": ("Early Water", "150", "250"),
            })

    def test_route21_grass_matches_route1_levels(self):
        data = json.loads((ROOT / "src/data/wild_encounters.json").read_text())
        levels = {e["base_label"]: [(m["min_level"], m["max_level"]) for m in e["land_mons"]["mons"]]
                  for group in data["wild_encounter_groups"] for e in group["encounters"]
                  if e.get("map") in ("MAP_ROUTE1", "MAP_ROUTE21_NORTH", "MAP_ROUTE21_SOUTH")}
        for version in ("FireRed", "LeafGreen"):
            for section in ("North", "South"):
                self.assertEqual(levels[f"sRoute21{section}_{version}"], levels[f"sRoute1_{version}"])

    def test_fence_opening_leads_to_grass(self):
        def blocks(name):
            data = (ROOT / f"data/layouts/{name}_Frlg/map.bin").read_bytes()
            return [value for value, in struct.iter_unpack("<H", data)]

        town = blocks("PalletTown")
        north = blocks("Route21_North")
        for x in (12, 13):
            path = [town[-24 + x]] + [north[y * 24 + x] for y in range(6)]
            self.assertTrue(all(block & 0xFC00 == 0x3000 for block in path))
            self.assertEqual(path[-1] & 0x3FF, 0xD)
        for x in (11, 14):
            self.assertTrue(north[x] & 0xC00)


class CinnabarTests(unittest.TestCase):
    def test_island_and_mansion_assignments(self):
        with GENERATOR.ASSIGNMENTS_CSV.open() as source:
            rows = list(csv.DictReader(source))
        areas = {"MAP_CINNABAR_ISLAND": {
            "WILD_AREA_LAND": "Sand Beach",
            "WILD_AREA_WATER": "Ocean Surf",
            "WILD_AREA_FISHING": "Ocean Fishing",
        }}
        for floor in ("1F", "2F", "3F", "B1F"):
            areas["MAP_POKEMON_MANSION_" + floor] = {"WILD_AREA_LAND": "Haunted House"}
        for area, expected in areas.items():
            actual = {r["encounter_method"]: (r["biome"], r["min_bst"], r["max_bst"])
                      for r in rows if r["map"] == area}
            self.assertEqual(actual, {k: (v, "420", "520") for k, v in expected.items()})

    def test_beach_and_haunted_house_catalogs(self):
        with CATALOG_GENERATOR.OUTPUT_CSV.open() as source:
            rows = list(csv.DictReader(source))
        for biome, roster, examples in (
            ("Sand Beach", CATALOG_GENERATOR.SAND_BEACH_SPECIES,
             {"PALOSSAND", "KINGLER", "DUGTRIO_ALOLA", "MAGCARGO", "TORKOAL"}),
            ("Haunted House", CATALOG_GENERATOR.HAUNTED_HOUSE_SPECIES,
             {"POLTEAGEIST_PHONY", "GENGAR", "ROTOM_HEAT", "PORYGON2", "WEEZING"}),
        ):
            actual = {r["species_constant"].removeprefix("SPECIES_") for r in rows if r["biome"] == biome}
            self.assertEqual(actual, roster)
            self.assertTrue(examples <= actual)
            self.assertFalse({"WIGLETT", "MEWTWO"} & actual)


class IcyCaveTests(unittest.TestCase):
    def test_seafoam_floors(self):
        with GENERATOR.ASSIGNMENTS_CSV.open() as source:
            rows = list(csv.DictReader(source))
        for floor in ("1F", "B1F", "B2F", "B3F", "B4F"):
            methods = {r["encounter_method"]: (r["biome"], int(r["min_bst"]), int(r["max_bst"]))
                       for r in rows if r["map"] == "MAP_SEAFOAM_ISLANDS_" + floor}
            expected = {"WILD_AREA_LAND": ("Icy Cave Land", 390, 515)}
            if floor in ("B3F", "B4F"):
                for method in ("WILD_AREA_WATER", "WILD_AREA_FISHING"):
                    expected[method] = ("Icy Cave Water", 390, 515)
            self.assertEqual(methods, expected)

    def test_icy_cave_species(self):
        with CATALOG_GENERATOR.OUTPUT_CSV.open() as source:
            rows = list(csv.DictReader(source))
        land, water = ({r["species_constant"].removeprefix("SPECIES_") for r in rows
                        if r["biome"] == biome} for biome in ("Icy Cave Land", "Icy Cave Water"))
        self.assertEqual(land, CATALOG_GENERATOR.ICY_CAVE_LAND_SPECIES)
        self.assertEqual(water, CATALOG_GENERATOR.ICY_CAVE_WATER_SPECIES)
        self.assertTrue({"DEWGONG", "SEALEO", "EISCUE_ICE"} <= land & water)
        self.assertTrue({"SANDSLASH_ALOLA", "FROSLASS", "GOLBAT"} <= land - water)
        self.assertTrue({"METANG", "DURANT", "FERROTHORN", "PERRSERKER"} <= land - water)
        self.assertNotIn("KLANG", land)
        self.assertTrue({"LANTURN", "RELICANTH", "QWILFISH_HISUI"} <= water - land)
        self.assertFalse({"ARTICUNO", "PELIPPER"} & (land | water))


class OceanTests(unittest.TestCase):
    def test_ocean_routes(self):
        with GENERATOR.ASSIGNMENTS_CSV.open() as source:
            rows = list(csv.DictReader(source))
        for route, low in (("MAP_ROUTE19", 380), ("MAP_ROUTE20", 390)):
            methods = {r["encounter_method"]: (r["biome"], int(r["min_bst"]), int(r["max_bst"]))
                       for r in rows if r["map"] == route}
            self.assertEqual(methods, {
                "WILD_AREA_WATER": ("Ocean Surf", low, low + 100),
                "WILD_AREA_FISHING": ("Ocean Fishing", low, low + 100),
            })
        self.assertEqual(GENERATOR.kanto_biome("MAP_SSANNE_EXTERIOR", "water_mons"), "Ocean")

    def test_ocean_methods(self):
        with CATALOG_GENERATOR.OUTPUT_CSV.open() as source:
            rows = list(csv.DictReader(source))
        surf, rod = ({r["species_constant"].removeprefix("SPECIES_") for r in rows
                      if r["biome"] == biome} for biome in ("Ocean Surf", "Ocean Fishing"))
        self.assertEqual(surf, CATALOG_GENERATOR.OCEAN_SURF_SPECIES)
        self.assertEqual(rod, CATALOG_GENERATOR.OCEAN_FISHING_SPECIES)
        self.assertTrue({"QWILFISH", "QWILFISH_HISUI", "WISHIWASHI_SOLO", "MANTINE"} <= surf & rod)
        self.assertTrue({"PELIPPER", "KILOWATTREL", "SEALEO"} <= surf - rod)
        self.assertTrue({"CORSOLA", "CORSOLA_GALAR", "HUNTAIL", "GOREBYSS"} <= rod - surf)
        self.assertFalse({"DODRIO", "GABITE", "BIBAREL"} & (surf | rod))


class SavannaTests(unittest.TestCase):
    def test_savanna_maps(self):
        with GENERATOR.ASSIGNMENTS_CSV.open() as source:
            rows = list(csv.DictReader(source))
        for location in ("FuchsiaCity", "SafariZone_Center", "SafariZone_East",
                         "SafariZone_North", "SafariZone_West"):
            data = json.loads((ROOT / f"data/maps/{location}_Frlg/map.json").read_text())
            self.assertIn(data["weather"], ("WEATHER_SUNNY", "WEATHER_NONE"))
            high = 450 if location == "FuchsiaCity" else 490
            methods = {r["encounter_method"]: (r["biome"], int(r["min_bst"]), int(r["max_bst"]))
                       for r in rows if r["map"] == data["id"]}
            self.assertEqual(methods, {
                "WILD_AREA_LAND": ("Savanna Land", 350, high),
                "WILD_AREA_WATER": ("Savanna Water", 350, high),
                "WILD_AREA_FISHING": ("Savanna Water", 350, high),
            })

    def test_savanna_catalog(self):
        with CATALOG_GENERATOR.OUTPUT_CSV.open() as source:
            rows = list(csv.DictReader(source))
        for biome, roster, examples in (
            ("Savanna Land", CATALOG_GENERATOR.SAVANNA_LAND_SPECIES,
             {"CHANSEY", "FURRET", "GIRAFARIG", "TROPIUS", "ZANGOOSE", "SEVIPER"}),
            ("Savanna Water", CATALOG_GENERATOR.SAVANNA_WATER_SPECIES,
             {"DRAGONAIR", "SEAKING", "CROCONAW", "QUAGSIRE", "WHISCASH"}),
        ):
            actual = {r["species_constant"].removeprefix("SPECIES_") for r in rows if r["biome"] == biome}
            self.assertEqual(actual, roster)
            self.assertTrue(examples <= actual)


class SnowHabitatTests(unittest.TestCase):
    def test_snow_maps_and_pools(self):
        with GENERATOR.ASSIGNMENTS_CSV.open() as source:
            rows = list(csv.DictReader(source))
        for location, low in (("Route14", 300), ("Route15", 350)):
            data = json.loads((ROOT / f"data/maps/{location}_Frlg/map.json").read_text())
            self.assertEqual(data["weather"], "WEATHER_SNOW")
            methods = {r["encounter_method"]: (r["biome"], int(r["min_bst"]), int(r["max_bst"]))
                       for r in rows if r["map"] == data["id"]}
            expected = {"WILD_AREA_LAND": ("Snow Land", low, 440 if location == "Route14" else 450)}
            self.assertEqual(methods, expected)

        with CATALOG_GENERATOR.OUTPUT_CSV.open() as source:
            catalog = list(csv.DictReader(source))
        for biome, roster in (("Snow Land", CATALOG_GENERATOR.SNOW_LAND_SPECIES),
                              ("Snow Water", CATALOG_GENERATOR.SNOW_WATER_SPECIES)):
            actual = {r["species_constant"].removeprefix("SPECIES_") for r in catalog if r["biome"] == biome}
            self.assertEqual(actual, roster)


class SmogTests(unittest.TestCase):
    def test_outdoor_weather_and_available_methods(self):
        with GENERATOR.ASSIGNMENTS_CSV.open() as source:
            rows = list(csv.DictReader(source))
        for location in ("CeladonCity", "Route12", "Route13"):
            if location == "Route13":
                self.assertEqual({(r["min_bst"], r["max_bst"]) for r in rows
                                  if r["map"] == "MAP_ROUTE13"}, {("330", "440")})
            data = json.loads((ROOT / f"data/maps/{location}_Frlg/map.json").read_text())
            self.assertEqual(data["weather"], "WEATHER_FOG_HORIZONTAL")
            methods = {r["encounter_method"]: r["biome"] for r in rows if r["map"] == data["id"]}
            expected = {"WILD_AREA_LAND": "Smog Land"}
            expected.update(WILD_AREA_WATER="Smog Water", WILD_AREA_FISHING="Smog Water")
            self.assertEqual(methods, expected)


class UrbanRosterTests(unittest.TestCase):
    def test_urban_regional_forms_keep_their_types_and_habitats(self):
        forms = {"SPECIES_RATICATE_ALOLA": "DARK/NORMAL",
                 "SPECIES_LINOONE_GALAR": "DARK/NORMAL",
                 "SPECIES_WEEZING_GALAR": "POISON/FAIRY"}
        with CATALOG_GENERATOR.OUTPUT_CSV.open() as source:
            rows = list(csv.DictReader(source))
        for biome in ("City", "Smog Land"):
            self.assertEqual({r["species_constant"]: r["types"] for r in rows
                              if r["biome"] == biome and r["species_constant"] in forms}, forms)

    def test_city_uses_curated_species(self):
        with CATALOG_GENERATOR.OUTPUT_CSV.open() as source:
            city = {r["species_constant"].removeprefix("SPECIES_")
                    for r in csv.DictReader(source) if r["biome"] == "City"}
        self.assertEqual(city, CATALOG_GENERATOR.CITY_SPECIES)
        self.assertTrue({"PIDOVE", "MEOWTH", "PORYGON", "TRUBBISH"} <= city)
        self.assertFalse({"WIGLETT", "WAILORD", "SHARPEDO"} & city)
        self.assertEqual(GENERATOR.kanto_biome("MAP_SAFFRON_CITY", "land_mons"), "City")


class SunCoastTests(unittest.TestCase):
    def test_sun_coast_methods_and_ranges(self):
        methods = {"WILD_AREA_LAND": "Land"}
        with GENERATOR.ASSIGNMENTS_CSV.open() as source:
            rows = list(csv.DictReader(source))
        with CATALOG_GENERATOR.OUTPUT_CSV.open() as source:
            catalog = list(csv.DictReader(source))
        for number, low in ((16, 290), (17, 330), (18, 340)):
            route = f"MAP_ROUTE{number}"
            data = json.loads((ROOT / f"data/maps/Route{number}_Frlg/map.json").read_text())
            self.assertEqual(data["weather"], "WEATHER_SUNNY")
            assignments = {r["encounter_method"]: r for r in rows if r["map"] == route}
            self.assertEqual(set(assignments), set(methods))
            for method, suffix in methods.items():
                entry = assignments[method]
                self.assertEqual(entry["biome"], "Sun Coast " + suffix)
                self.assertEqual((int(entry["min_bst"]), int(entry["max_bst"])), (low, 420 if number == 16 else low + 100))
        for suffix in ("Land", "Surf", "Fishing"):
            pool = {r["species_constant"].removeprefix("SPECIES_") for r in catalog
                    if r["biome"] == "Sun Coast " + suffix}
            self.assertEqual(pool, getattr(CATALOG_GENERATOR, f"SUN_COAST_{suffix.upper()}_SPECIES"))


class LavenderTests(unittest.TestCase):
    def test_town_and_all_wild_tower_floors(self):
        expected = {"MAP_LAVENDER_TOWN": "Twilight Town"}
        expected.update({f"MAP_POKEMON_TOWER_{floor}F": "Haunted Tower" for floor in range(3, 8)})
        with GENERATOR.ASSIGNMENTS_CSV.open() as source:
            actual = {row["map"]: row["biome"] for row in csv.DictReader(source)
                      if row["map"] in expected and row["encounter_method"] == "WILD_AREA_LAND"}
        self.assertEqual(actual, expected)


class LocationBstTests(unittest.TestCase):
    def test_all_lgfr_methods_and_floors_share_one_location_range(self):
        sections = {}
        for path in (ROOT / "data/maps").glob("*Frlg/map.json"):
            data = json.loads(path.read_text())
            sections[data["id"]] = data["region_map_section"]

        ranges = {}
        with GENERATOR.ASSIGNMENTS_CSV.open() as source:
            for row in csv.DictReader(source):
                name = row["map"]
                with self.subTest(map=name, method=row["encounter_method"]):
                    band = (int(row["min_bst"]), int(row["max_bst"]))
                    self.assertEqual(band, GENERATOR.kanto_range(name))
                    self.assertEqual(band, ranges.setdefault(sections[name], band))
        self.assertTrue(ranges)


class ThunderstormTests(unittest.TestCase):
    def test_outdoor_routes_and_encounter_methods(self):
        for route in ("Route9", "Route10"):
            data = json.loads((ROOT / f"data/maps/{route}_Frlg/map.json").read_text())
            self.assertEqual(data["weather"], "WEATHER_RAIN_THUNDERSTORM")
            self.assertEqual(GENERATOR.kanto_biome(data["id"], "land_mons"), "Thunderstorm Land")
        for method in ("water_mons", "fishing_mons"):
            self.assertEqual(GENERATOR.kanto_biome("MAP_ROUTE10", method), "Thunderstorm Water")
        self.assertEqual(GENERATOR.kanto_biome("MAP_ROCK_TUNNEL_1F", "land_mons"), "Cave Land")
        self.assertEqual(GENERATOR.kanto_biome("MAP_POWER_PLANT", "land_mons"), "City")


class CaveBiomeTests(unittest.TestCase):
    def test_cave_methods_and_specialized_maps(self):
        for method in ("land_mons", "rock_smash_mons"):
            self.assertEqual(GENERATOR.kanto_biome("MAP_DIGLETTS_CAVE_B1F", method), "Cave Land")
        for method in ("water_mons", "fishing_mons"):
            self.assertEqual(GENERATOR.kanto_biome("MAP_CERULEAN_CAVE_1F", method), "Cave Water")
        self.assertEqual(GENERATOR.kanto_biome("MAP_MT_MOON_1F", "land_mons"), "Fairy Cave")

    def test_generated_pools_match_curated_lists(self):
        with (ROOT / "docs/fork/reference/biome_species_catalog.csv").open() as source:
            rows = list(csv.DictReader(source))
        for biome, expected in (("Cave Land", CATALOG_GENERATOR.CAVE_LAND_SPECIES),
                                ("Cave Water", CATALOG_GENERATOR.CAVE_WATER_SPECIES)):
            actual = {row["species_constant"].removeprefix("SPECIES_") for row in rows if row["biome"] == biome}
            self.assertEqual(actual, expected)
        self.assertTrue({"DIGLETT", "DIGLETT_ALOLA"} <= CATALOG_GENERATOR.CAVE_LAND_SPECIES)


class UndergroundPathTests(unittest.TestCase):
    def test_both_tunnels_have_encounter_floors_and_tables(self):
        encounters = json.loads(GENERATOR.ENCOUNTERS.read_text())["wild_encounter_groups"][0]["encounters"]
        attributes = (ROOT / "data/tilesets/secondary/underground_path_frlg/metatile_attributes.bin").read_bytes()
        layouts = {entry["id"]: entry for entry in json.loads((ROOT / "data/layouts/layouts.json").read_text())["layouts"]}
        sections = set()
        for direction, label, bst, levels in (
            ("NORTH_SOUTH", "NorthSouth", (240, 340), (10, 16)),
            ("EAST_WEST", "EastWest", (280, 380), (15, 22)),
        ):
            map_name = f"MAP_UNDERGROUND_PATH_{direction}_TUNNEL"
            self.assertEqual(GENERATOR.kanto_biome(map_name, "land_mons"), "Underground Path")
            self.assertEqual(GENERATOR.kanto_range(map_name), bst)
            entries = [entry for entry in encounters if entry.get("map") == map_name]
            self.assertEqual(len(entries), 2)
            for entry in entries:
                table = entry["land_mons"]
                self.assertEqual(table["encounter_rate"], 5)
                self.assertEqual(len(table["mons"]), 12)
                for mon in table["mons"]:
                    self.assertEqual((mon["min_level"], mon["max_level"]), levels)
            map_data = json.loads((ROOT / f"data/maps/UndergroundPath_{label}Tunnel_Frlg/map.json").read_text())
            sections.add(map_data["region_map_section"])
            layout = layouts[map_data["layout"]]
            blocks = (ROOT / layout["blockdata_filepath"]).read_bytes()
            warps = {(warp["x"], warp["y"]) for warp in map_data["warp_events"]}
            for index, (block,) in enumerate(struct.iter_unpack("<H", blocks)):
                if block & 0xFC00 != 0x3000:
                    continue
                tile = block & 0x3FF
                behavior = struct.unpack_from("<I", attributes, (tile - 640) * 4)[0] & 0x1FF
                position = (index % layout["width"], index // layout["width"])
                if position in warps:
                    self.assertNotEqual(behavior, 11)
                else:
                    self.assertEqual(behavior, 11)
        self.assertEqual(len(sections), 2)


if __name__ == "__main__":
    unittest.main()
