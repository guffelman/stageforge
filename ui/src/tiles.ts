import {COLORS, type IconName} from "./Icon";
import {KIND_COLORS} from "./kinds";
import {actorTitle, stageTitle} from "./names";
import type {Actor, Command, Piece, Places, Tab} from "./protocol";

export interface Tile {
  name: string;
  title: string;
  note: string;
  icon: IconName;
  color: string;
  command: Command;
  picture?: string | null;
  onRemove?: Command;
}

const LINKS: Tile[] = [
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

const SURROUNDINGS: Tile[] = [
  {
    name: "light",
    title: "Light and sky",
    note: "for your stages",
    icon: "light",
    color: COLORS.light,
    command: {type: "addLight"},
  },
  {
    name: "weather",
    title: "Weather",
    note: "rain, snow, mist",
    icon: "weather",
    color: COLORS.water,
    command: {type: "addWeather"},
  },
];

const SHAPES: Tile[] = [
  {
    name: "land",
    title: "Land",
    note: "to shape and paint",
    icon: "stage",
    color: COLORS.stage,
    command: {type: "addLand"},
  },
  {
    name: "block",
    title: "Block",
    note: "for your stages",
    icon: "actor",
    color: COLORS.stage,
    command: {type: "addShape", shape: "block"},
  },
  {
    name: "water",
    title: "Water",
    note: "for your stages",
    icon: "water",
    color: COLORS.water,
    command: {type: "addShape", shape: "water"},
  },
  {
    name: "barrier",
    title: "Invisible barrier",
    note: "for your stages",
    icon: "solid",
    color: COLORS.remove,
    command: {type: "addShape", shape: "barrier"},
  },
];

const COMMON = [
  "tboxA0", "tboxB0", "item", "carry00", "carry02", "carry04", "candlL2", "fireWd2", "stone", "stoneB", "Pumpkin",
  "Obj_kn2", "SwAreaS", "AND_SW2", "EvtArea", "ClearB", "E_oc", "E_rd", "E_dn", "E_hb", "E_ba", "E_sm2", "E_yd", "Ni",
  "Npc_ne", "Cow",
];

const actorTile = (actor: Actor, note: string): Tile => ({
  name: actor.name,
  title: actorTitle(actor.name),
  note,
  icon: "actor",
  color: KIND_COLORS[actor.kind],
  command: {type: "add", name: actor.name},
});

function basicTiles(actors: Actor[]): Tile[] {
  const known = new Map(actors.map((actor) => [actor.name, actor]));
  return [...LINKS, ...SHAPES, ...SURROUNDINGS, ...COMMON.flatMap((name) => known.get(name) ?? []).map((actor) => actorTile(actor, actor.name))];
}

const NEW_STAGE: Tile = {
  name: "new",
  title: "New stage",
  note: "your own",
  icon: "add",
  color: COLORS.white,
  command: {type: "create"},
};

function stageTiles({stages, own}: Places): Tile[] {
  const tile = (name: string, title: string, note: string): Tile => ({
    name,
    title,
    note,
    icon: "stage",
    color: COLORS.stage,
    command: {type: "open", stage: name},
  });
  return [
    NEW_STAGE,
    ...own.map((name) => tile(name, name, "yours")),
    ...stages.map((name) => tile(name, stageTitle(name), name)),
  ];
}

const actorTiles = (actors: Actor[]) =>
  actors.map((actor) => actorTile(actor, actor.uses > 0 ? `${actor.name}, ${actor.uses}x` : actor.name));

const pieceTiles = (pieces: Piece[]) =>
  pieces.map(({title, stage, own, picture}): Tile => ({
    name: title,
    title,
    note: stageTitle(stage),
    icon: "piece",
    color: COLORS.stage,
    command: {type: "addPiece", title},
    picture,
    onRemove: own ? {type: "removePiece", title} : undefined,
  }));

export function tilesOf(tab: Tab, places: Places, actors: Actor[], pieces: Piece[]): Tile[] {
  switch (tab) {
    case "stages": return stageTiles(places);
    case "basics": return basicTiles(actors);
    case "pieces": return pieceTiles(pieces);
    case "actors": return actorTiles(actors);
  }
}
