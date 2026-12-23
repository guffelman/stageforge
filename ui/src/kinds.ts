const LAYERS = "0123456789abcde";

export const KIND_NAMES = {
  spawn: "Spawns",
  actor: "Actors",
  door: "Doors",
  chest: "Chests",
  area: "Areas",
  model: "Models",
} as const;

export type Kind = keyof typeof KIND_NAMES;

export const KINDS = Object.keys(KIND_NAMES) as Kind[];

export function kindOf(tag: string): Kind {
  if (tag === "PLYR") return "spawn";
  if (tag === "MODL") return "model";
  if (tag.startsWith("TRE")) return "chest";
  if (tag.startsWith("Doo")) return "door";
  if (tag.startsWith("SCO") || tag === "TGSC") return "area";
  return "actor";
}

export function layerOf(tag: string): number | null {
  const layer = LAYERS.indexOf(tag.charAt(3));
  return layer < 0 ? null : layer;
}
