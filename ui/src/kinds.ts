import {COLORS} from "./Icon";
import type {Kind} from "./protocol";

export const KIND_NAMES: Record<Kind, {one: string; many: string}> = {
  spawn: {one: "Arrival point", many: "Arrival points"},
  exit: {one: "Exit", many: "Exits"},
  actor: {one: "Actor", many: "Actors"},
  door: {one: "Door", many: "Doors"},
  chest: {one: "Chest", many: "Chests"},
  area: {one: "Area", many: "Areas"},
  model: {one: "Model", many: "Models"},
  numberedExit: {one: "Exit by number", many: "Exits by number"},
  light: {one: "Light and sky", many: "Light and sky"},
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
  numberedExit: COLORS.exit,
  light: COLORS.light,
  pathPoint: COLORS.path,
};
