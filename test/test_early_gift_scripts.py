import unittest
import json
import struct
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]


class EarlyGiftScriptTests(unittest.TestCase):
    def test_oldale_employee_gives_rod_once(self):
        script = (ROOT / "data/maps/OldaleTown/scripts.inc").read_text()

        self.assertIn("giveitem ITEM_ROD", script)
        self.assertIn("setflag FLAG_RECEIVED_OLD_ROD", script)
        self.assertIn("goto_if_set FLAG_RECEIVED_OLD_ROD", script)
        self.assertIn("A ROD lets you fish", script)

    def test_viridian_fisherman_covers_the_entrance(self):
        map_dir = ROOT / "data/maps/ViridianCity_Frlg"
        map_data = json.loads((map_dir / "map.json").read_text())
        fisherman = next(obj for obj in map_data["object_events"] if obj.get("local_id") == "LOCALID_VIRIDIAN_FISHERMAN")
        self.assertEqual((fisherman["x"], fisherman["y"]), (17, 29))
        self.assertEqual(fisherman["graphics_id"], "OBJ_EVENT_GFX_FISHER")
        map_blocks = struct.unpack("<1920H", (ROOT / "data/layouts/ViridianCity_Frlg/map.bin").read_bytes())
        walkable = {x for x in range(48) if map_blocks[30 * 48 + x] & 0xFC00 == 0x3000}
        triggers = {obj["x"] for obj in map_data["coord_events"] if obj["var"] == "VAR_MAP_SCENE_VIRIDIAN_FISHERMAN" and obj["y"] == 30}
        self.assertEqual(walkable, triggers)
        script = (map_dir / "scripts.inc").read_text()
        gift = script.split("ViridianCity_EventScript_FishermanGift::", 1)[1].split("ViridianCity_EventScript_FishermanBagFull::", 1)[0]
        self.assertIn("giveitem ITEM_ROD", gift)
        self.assertIn("call ViridianCity_EventScript_RodAlreadyOwned", gift)
        self.assertNotIn("MSGBOX_YESNO", gift)

    def test_retired_rod_gifts_are_removed(self):
        for script_path in (ROOT / "data/maps").glob("*/scripts.inc"):
            script = script_path.read_text()
            self.assertNotIn("giveitem ITEM_GOOD_ROD", script, str(script_path))
            self.assertNotIn("giveitem ITEM_SUPER_ROD", script, str(script_path))
            self.assertNotIn("additem ITEM_GOOD_ROD", script, str(script_path))
            self.assertNotIn("additem ITEM_SUPER_ROD", script, str(script_path))
        house = json.loads((ROOT / "data/maps/VermilionCity_House1_Frlg/map.json").read_text())
        self.assertEqual(house["object_events"], [])

    def test_dewford_fisherman_gives_potion_once(self):
        script = (ROOT / "data/maps/DewfordTown/scripts.inc").read_text()

        self.assertIn("giveitem ITEM_POTION", script)
        self.assertIn("setflag FLAG_RECEIVED_POTION_OLDALE", script)
        self.assertIn("goto_if_set FLAG_RECEIVED_POTION_OLDALE", script)
        self.assertIn("I traded my ROD for this.", script)


if __name__ == "__main__":
    unittest.main()
