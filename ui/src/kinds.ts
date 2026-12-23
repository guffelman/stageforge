import type {ListedObject} from "./protocol";

const LAYERS = "0123456789abcde";
const EXIT_AREAS = new Set(["scnChg", "scnChg2"]);

export const KIND_NAMES = {
  spawn: "Arrival points",
  exit: "Exits",
  actor: "Actors",
  door: "Doors",
  chest: "Chests",
  area: "Areas",
  model: "Models",
  story: "Exits by number",
} as const;

export type Kind = keyof typeof KIND_NAMES;

export const KINDS = Object.keys(KIND_NAMES) as Kind[];

export const isExitRow = ({tag}: {tag: string}) => tag === "SCLS";

export function kindOf({tag, name, placed}: Pick<ListedObject, "tag" | "name" | "placed">): Kind {
  if (tag === "PLYR") return "spawn";
  if (tag === "MODL") return "model";
  if (tag === "SCLS") return placed ? "exit" : "story";
  if (EXIT_AREAS.has(name)) return "exit";
  if (tag.startsWith("TRE")) return "chest";
  if (tag.startsWith("Doo")) return "door";
  if (tag.startsWith("SCO") || tag === "TGSC") return "area";
  return "actor";
}

export function layerOf(tag: string): number | null {
  const layer = LAYERS.indexOf(tag.charAt(3));
  return layer < 0 ? null : layer;
}
