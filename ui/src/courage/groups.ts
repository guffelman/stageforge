import table from "../../game/actor_groups.json";
import {COLORS, type IconName} from "../controls/Icon";
import {CREATURE_COLOR} from "../controls/kinds";
import type {Kind} from "../state/protocol";

export interface Group {
  title: string;
  icon: IconName;
  color: string;
}

export const GROUPS = {
  player: {title: "Link", icon: "person", color: COLORS.stage},
  arrivals: {title: "Arrival points", icon: "arrival", color: COLORS.arrival},
  exits: {title: "Exits", icon: "exit", color: COLORS.exit},
  people: {title: "People", icon: "person", color: "#e8b48a"},
  enemies: {title: "Enemies", icon: "enemy", color: COLORS.remove},
  bosses: {title: "Bosses", icon: "enemy", color: "#c9489b"},
  animals: {title: "Animals", icon: "animal", color: "#b98a5a"},
  bugs: {title: "Bugs", icon: "animal", color: "#d9c24a"},
  items: {title: "Items", icon: "item", color: "#6fd3a0"},
  chests: {title: "Chests", icon: "chest", color: COLORS.chest},
  carry: {title: "Pots, crates and barrels", icon: "actor", color: "#c98d57"},
  doors: {title: "Doors and gates", icon: "door", color: COLORS.door},
  switches: {title: "Switches and targets", icon: "switch", color: "#ff9d6c"},
  lights: {title: "Torches and lamps", icon: "light", color: COLORS.light},
  objects: {title: "Objects", icon: "actor", color: COLORS.actor},
  creatures: {title: "Your creatures", icon: "person", color: CREATURE_COLOR},
  models: {title: "Your models", icon: "piece", color: COLORS.stage},
  props: {title: "Your props", icon: "actor", color: COLORS.stage},
  areas: {title: "Areas and triggers", icon: "area", color: COLORS.area},
  weather: {title: "Weather and effects", icon: "weather", color: COLORS.water},
  sky: {title: "Light, sky and music", icon: "light", color: COLORS.light},
  paths: {title: "Paths", icon: "path", color: COLORS.path},
  files: {title: "Room models", icon: "stage", color: COLORS.stage},
  scripts: {title: "Scripts", icon: "script", color: "#a3b8ff"},
} satisfies Record<string, Group>;

export type GroupKey = keyof typeof GROUPS;
export const GROUP_KEYS = Object.keys(GROUPS) as GroupKey[];
export const ACTOR_GROUPS = GROUP_KEYS.filter((key) => key in table);
export const HERO = "Link";
export const PLAYER = "live player";

const groupOfActor = new Map(
  Object.entries(table).flatMap(([group, names]) => names.map((name): [string, GroupKey] => [name, group as GroupKey])),
);

const GROUP_OF_KIND: Partial<Record<Kind, GroupKey>> = {
  spawn: "arrivals",
  exit: "exits",
  numberedExit: "exits",
  door: "doors",
  chest: "chests",
  model: "models",
  prop: "props",
  creature: "creatures",
  light: "sky",
  lamp: "lights",
  pathPoint: "paths",
};

export function groupOf(name: string, kind: Kind): GroupKey {
  if (name === PLAYER) return "player";
  return GROUP_OF_KIND[kind] ?? groupOfActor.get(name) ?? (kind === "area" ? "areas" : "objects");
}
