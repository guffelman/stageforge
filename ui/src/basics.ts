import type {Tile} from "./AssetBrowser";
import {COLORS} from "./Icon";
import {KIND_COLORS, kindOf} from "./kinds";
import {actorTitle} from "./names";
import type {Actor} from "./protocol";

const PLACES: Tile[] = [
  {name: "exit", title: "Exit", note: "walk into it", icon: "exit", color: COLORS.exit, command: {type: "addExit"}},
  {
    name: "arrival",
    title: "Arrival point",
    note: "where Link appears",
    icon: "arrival",
    color: COLORS.arrival,
    command: {type: "addArrival"},
  },
];

const COMMON = [
  "tboxA0", "tboxB0", "item", "carry00", "carry02", "carry04", "candlL2", "fireWd2", "stone", "stoneB", "Pumpkin",
  "Obj_kn2", "SwAreaS", "AND_SW2", "EvtArea", "ClearB", "E_oc", "E_rd", "E_dn", "E_hb", "E_ba", "E_sm2", "E_yd", "Ni",
  "Npc_ne", "Cow",
];

export const actorTile = (actor: Actor, note: string): Tile => ({
  name: actor.name,
  title: actorTitle(actor.name),
  note,
  icon: "actor",
  color: KIND_COLORS[kindOf(actor)],
  command: {type: "add", name: actor.name},
});

export function basicTiles(actors: Actor[]): Tile[] {
  const known = new Map(actors.map((actor) => [actor.name, actor]));
  return [...PLACES, ...COMMON.flatMap((name) => known.get(name) ?? []).map((actor) => actorTile(actor, actor.name))];
}
