import type {Tile} from "./AssetBrowser";
import {COLORS} from "./Icon";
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
  "tboxA0", "tboxB0", "item", "Obj_tbo", "Obj_kbn", "carry", "Obj_rock", "Obj_lp", "E_oc", "E_yd", "E_dn", "E_sm",
];

export function basicTiles(actors: Actor[]): Tile[] {
  const known = new Set(actors.map(({name}) => name));
  const common = COMMON.filter((name) => known.has(name)).map((name): Tile => ({
    name,
    title: actorTitle(name),
    note: name,
    icon: "actor",
    color: COLORS.actor,
    command: {type: "add", name},
  }));
  return [...PLACES, ...common];
}
