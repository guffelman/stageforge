import type {Kind} from "../state/protocol";
import {COLORS} from "./Icon";

export const CREATURE_COLOR = "#c9489b";

export const KIND_NAMES: Record<Kind, {one: string; many: string}> = {
  spawn: {one: "Arrival point", many: "Arrival points"},
  exit: {one: "Exit", many: "Exits"},
  actor: {one: "Actor", many: "Actors"},
  door: {one: "Door", many: "Doors"},
  chest: {one: "Chest", many: "Chests"},
  area: {one: "Area", many: "Areas"},
  model: {one: "Model", many: "Models"},
  creature: {one: "Creature", many: "Creatures"},
  numberedExit: {one: "Exit by number", many: "Exits by number"},
  light: {one: "Light, sky and music", many: "Light, sky and music"},
  lamp: {one: "Lamp", many: "Lamps"},
  prop: {one: "Prop", many: "Props"},
  pathPoint: {one: "Path point", many: "Path points"},
};

export const KINDS = Object.keys(KIND_NAMES) as Kind[];

export const KIND_COLORS: Record<Kind, string> = {
  spawn: COLORS.arrival,
  exit: COLORS.exit,
  actor: COLORS.actor,
  door: COLORS.door,
  chest: COLORS.chest,
  area: COLORS.area,
  model: COLORS.stage,
  creature: CREATURE_COLOR,
  numberedExit: COLORS.exit,
  light: COLORS.light,
  lamp: COLORS.light,
  prop: COLORS.actor,
  pathPoint: COLORS.path,
};
