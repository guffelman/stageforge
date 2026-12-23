import {COLORS} from "./Icon";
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

export const KIND_COLORS: Record<Kind, string> = {
  spawn: COLORS.arrival,
  exit: COLORS.exit,
  actor: COLORS.actor,
  door: COLORS.door,
  chest: COLORS.chest,
  area: COLORS.area,
  model: COLORS.stage,
  story: COLORS.quiet,
};

export const isExitRow = ({tag}: {tag: string}) => tag === "SCLS";

export function kindOf({tag, name, placed = false}: Pick<ListedObject, "tag" | "name"> & {placed?: boolean}): Kind {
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
