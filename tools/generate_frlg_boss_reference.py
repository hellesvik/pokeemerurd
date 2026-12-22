"""Publish first-clear LeafGreen and FireRed teams from the trainer parties."""

from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
OUTPUT = ROOT / "docs/player/boss_battles.md"
BATTLES = {
    "RIVAL_OAKS_LAB": "Oak’s Lab rival",
    "LEADER_BROCK": "Brock",
    "RIVAL_CERULEAN": "Cerulean rival",
    "LEADER_MISTY": "Misty",
    "RIVAL_SS_ANNE": "S.S. Anne rival",
    "LEADER_LT_SURGE": "Lt. Surge",
    "RIVAL_POKEMON_TOWER": "Pokémon Tower rival",
    "BOSS_GIOVANNI": "Rocket Hideout Giovanni",
    "LEADER_ERIKA": "Erika",
    "RIVAL_SILPH": "Silph Co. rival",
    "BOSS_GIOVANNI_2": "Silph Co. Giovanni",
    "LEADER_KOGA": "Koga",
    "LEADER_SABRINA": "Sabrina",
    "LEADER_BLAINE": "Blaine",
    "LEADER_GIOVANNI": "Viridian Gym Giovanni",
    "RIVAL_ROUTE22_LATE": "Route 22 final rival",
    "ELITE_FOUR_LORELEI": "Lorelei",
    "ELITE_FOUR_BRUNO": "Bruno",
    "ELITE_FOUR_AGATHA": "Agatha",
    "ELITE_FOUR_LANCE": "Lance",
    "CHAMPION_FIRST": "Champion",
}


def render():
    source = (ROOT / "src/data/trainers_frlg.party").read_text()
    parties = dict(re.findall(r"^=== TRAINER_(\w+) ===\n(.*?)(?=^=== |\Z)", source, re.M | re.S))
    lines = [
        "# Kanto boss teams", "",
        "These are the current first-clear trainer parties. Rival variants are labeled by the rival’s original starter.",
        "Levels belong to the opposing Pokémon. See [player caps](../fork/gameplay/level_limits.md) for your team.",
        "A dash in the moves column means the trainer data leaves move selection to the game.", "",
    ]
    for key, title in BATTLES.items():
        lines.extend([f"## {title}", ""])
        has_variants = key.startswith("RIVAL_") or key == "CHAMPION_FIRST"
        variants = ("SQUIRTLE", "BULBASAUR", "CHARMANDER") if has_variants else ("",)
        for starter in variants:
            trainer = key
            if starter:
                trainer += "_" + starter
                lines.extend([f"### {starter.title()} line", ""])
            lines.extend(["| Pokémon | Level | Held item | Moves |", "| --- | ---: | --- | --- |"])
            team = parties[trainer].strip().split("\n\n")[1:]
            if not team:
                raise ValueError(f"Missing party for {trainer}")
            for block in team:
                name, _, item = block.splitlines()[0].partition(" @ ")
                level = re.search(r"^Level: (\d+)", block, re.M)[1]
                moves = ", ".join(re.findall(r"^- (.+)", block, re.M))
                lines.append(f"| {name} | {level} | {item or '—'} | {moves or '—'} |")
            lines.append("")
    return "\n".join(lines)


if __name__ == "__main__":
    OUTPUT.write_text(render())
